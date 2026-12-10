#pragma once
#include "TypeRef.hpp"

#include <algorithm>
#include <map>
#include <set>

namespace dds::xtypes::type_object_preview {

// Annex B의 디코딩된 입력 중 현재 지원하는 형태. CDR, 해시 계산 및
// DDS 생성 타입은 이 입력 경계 밖에 있으며 LE 바이트를 재구성하지 않는다.
struct CompleteHash {
    std::array<std::uint8_t,14> bytes{};
};
struct StringIdentifier {
    std::uint8_t discriminator;
    std::uint32_t bound;
};
struct TypeIdentifier {
    struct PlainCollection {
        std::uint8_t discriminator;
        std::uint8_t equivalence_kind;
        std::uint16_t element_flags;
        std::uint16_t key_flags;
        // 시퀀스·맵은 한 경계, 배열은 차원 순서의 경계를 저장한다.
        std::vector<std::uint32_t> bounds;
        // 맵은 값, 키 순서이며 시퀀스·배열에는 원소 식별자 하나가 있다.
        std::vector<TypeIdentifier> children;
    };
    std::variant<detail::Kind,StringIdentifier,PlainCollection,CompleteHash> value;
};
struct CompleteTypeDetail {
    std::string type_name;
    // 선택적 주석이 있는 원본을 이 부분 프로젝션으로 가져올 수 없다.
    bool has_annotations=false;
};
struct CompleteAliasType {
    CompleteTypeDetail detail;
    TypeIdentifier related_type;
    bool has_body_annotations=false;
};
struct CompleteStructMember {
    std::uint32_t id;
    std::uint16_t flags;
    TypeIdentifier type;
    std::string name;
    bool has_annotations=false;
};
struct CompleteStructType {
    std::uint16_t flags;
    CompleteTypeDetail detail;
    TypeIdentifier base;
    std::vector<CompleteStructMember> members;
};
struct CompleteUnionMember {
    std::uint32_t id;
    std::uint16_t flags;
    TypeIdentifier type;
    std::vector<std::int32_t> labels;
    std::string name;
    bool has_annotations=false;
};
struct CompleteUnionType {
    std::uint16_t flags;
    CompleteTypeDetail detail;
    std::uint16_t discriminator_flags;
    TypeIdentifier discriminator;
    std::vector<CompleteUnionMember> members;
    bool has_discriminator_annotations=false;
};
using CompleteTypeObject=std::variant<CompleteAliasType,CompleteStructType,CompleteUnionType>;
// 호출자가 출처 및 해시 일치 여부를 검증한 Complete 객체 저장소.
using CompleteDependencies=std::map<std::array<std::uint8_t,14>,CompleteTypeObject>;

} // namespace dds::xtypes::type_object_preview

namespace dds::xtypes::detail {
class CompleteObjectImport final {
    using Identifier=type_object_preview::TypeIdentifier;
    using Hash=type_object_preview::CompleteHash;
    using HashKey=decltype(Hash::bytes);
    using Object=type_object_preview::CompleteTypeObject;
    using Collection=Identifier::PlainCollection;

public:
    static TypeRef import(const Object& root,const type_object_preview::CompleteDependencies& dependencies,
                          ArenaLimits limits) {
        CompleteObjectImport session(dependencies,limits);
        const auto id=session.object(root,0);
        return TypeRef(session.arena_.freeze(),id);
    }

private:
    CompleteObjectImport(const type_object_preview::CompleteDependencies& dependencies,ArenaLimits limits)
        :dependencies_(dependencies),arena_(limits),steps_(limits.validation_steps) {}

    static void validate_name(std::string_view name,bool member) {
        if (name.size()>max_name_bytes) throw std::invalid_argument("Annex B name length");
        for (;;) {
            const auto separator=name.find("::");
            const auto part=name.substr(0,separator);
            if (part.empty() || (part.front()>='0' && part.front()<='9'))
                throw std::invalid_argument("invalid Annex B name component");
            for (const auto ch:part) {
                const auto lower=ascii_lower(ch);
                if ((lower<'a' || lower>'z') && (ch<'0' || ch>'9') && ch!='_')
                    throw std::invalid_argument("invalid Annex B name character");
            }
            if (separator==std::string_view::npos) return;
            if (member) throw std::invalid_argument("qualified Annex B member name");
            name.remove_prefix(separator+2);
        }
    }

    static TryConstruct try_construct(std::uint16_t flags) {
        switch (flags & 3u) {
        case 1:return TryConstruct::Discard;
        case 2:return TryConstruct::UseDefault;
        case 3:return TryConstruct::Trim;
        default:throw std::invalid_argument("invalid Annex B TryConstruct bits");
        }
    }

    static CollectionFlags collection_flags(std::uint16_t flags) {
        if (flags & ~0x7u) throw std::invalid_argument("invalid Annex B collection flags");
        return {try_construct(flags),bool(flags & 0x4u)};
    }

    void debit(std::size_t amount) {
        if (amount>steps_) throw std::length_error("Complete TypeObject work limit");
        steps_-=amount;
    }

    NodeId define(TypeSpec spec) {
        const auto id=arena_.reserve_node();
        arena_.define_node(id,std::move(spec));
        return id;
    }

    NodeId scalar(Kind kind,std::uint32_t bound=0) {
        const auto key=std::make_pair(kind,bound);
        const auto cached=scalars_.find(key);
        if (cached!=scalars_.end()) return cached->second;
        const auto id=kind==Kind::String8 || kind==Kind::String16
            ? define(StringSpec{kind,bound}) : define(PrimitiveSpec{kind});
        scalars_.emplace(key,id);
        return id;
    }

    NodeId string(const type_object_preview::StringIdentifier& id) {
        switch (id.discriminator) {
        case 0x70:case 0x72:
            if (id.bound>255) throw std::invalid_argument("invalid short string bound");
            break;
        case 0x71:case 0x73:break;
        default:throw std::invalid_argument("invalid string identifier discriminator");
        }
        return scalar(id.discriminator<=0x71?Kind::String8:Kind::String16,id.bound);
    }

    static bool uses_complete_hash(const Identifier& id) {
        if (std::holds_alternative<Hash>(id.value)) return true;
        const auto* collection=std::get_if<Collection>(&id.value);
        return collection && collection->equivalence_kind==0xf2;
    }

    NodeId collection(const Collection& input,std::size_t depth) {
        const bool sequence=input.discriminator==0x80 || input.discriminator==0x81;
        const bool array=input.discriminator==0x90 || input.discriminator==0x91;
        const bool map=input.discriminator==0xa0 || input.discriminator==0xa1;
        if ((!sequence && !array && !map) || input.children.size()!=(map?2u:1u) ||
            (!array && input.bounds.size()!=1) || (!map && input.key_flags))
            throw std::invalid_argument("invalid plain collection identifier");
        if (array && (input.bounds.empty() || input.bounds.size()>32))
            throw std::invalid_argument("invalid plain array dimensions");
        debit(input.bounds.size());
        const bool small=(input.discriminator & 1u)==0;
        for (const auto bound:input.bounds) {
            if ((small && bound>255) || (array && !bound))
                throw std::invalid_argument("invalid plain collection bound");
        }
        const bool complete=uses_complete_hash(input.children.front()) ||
            (map && uses_complete_hash(input.children[1]));
        if (input.equivalence_kind!=(complete?0xf2:0xf3))
            throw std::invalid_argument("inconsistent plain collection equivalence kind");
        const auto element_flags=collection_flags(input.element_flags);
        const auto element=identifier(input.children.front(),depth+1);
        if (sequence) return define(SequenceSpec{element,input.bounds.front(),element_flags});
        if (array) return define(ArraySpec{element,input.bounds,element_flags});
        const auto key_flags=collection_flags(input.key_flags);
        const auto key=identifier(input.children[1],depth+1);
        return define(MapSpec{key,element,input.bounds.front(),key_flags,element_flags});
    }

    NodeId identifier(const Identifier& input,std::size_t depth) {
        if (depth>64) throw std::length_error("Complete TypeObject reference nesting");
        debit(1);
        if (const auto* kind=std::get_if<Kind>(&input.value)) {
            // Int8/UInt8은 Annex C Kind에 있고 Annex B 1.3 식별자에는 없다.
            if (!is_primitive(*kind) || *kind==Kind::Int8 || *kind==Kind::UInt8)
                throw std::invalid_argument("invalid Annex B primitive identifier");
            return scalar(*kind);
        }
        if (const auto* value=std::get_if<type_object_preview::StringIdentifier>(&input.value))
            return string(*value);
        if (const auto* value=std::get_if<Collection>(&input.value))
            return collection(*value,depth);
        const auto& key=std::get<Hash>(input.value).bytes;
        const auto cached=resolved_.find(key);
        if (cached!=resolved_.end()) return cached->second;
        const auto dependency=dependencies_.find(key);
        if (dependency==dependencies_.end()) throw std::invalid_argument("missing Complete TypeObject dependency");
        if (!active_.insert(key).second) throw std::invalid_argument("recursive direct TypeObject hash");
        const auto id=object(dependency->second,depth);
        active_.erase(key);
        resolved_.emplace(key,id);
        return id;
    }

    NodeId object(const Object& input,std::size_t depth) {
        debit(1);
        if (const auto* alias=std::get_if<type_object_preview::CompleteAliasType>(&input)) {
            validate_detail(alias->detail);
            if (alias->has_body_annotations) throw std::invalid_argument("unsupported Annex B alias annotations");
            return define(AliasSpec{alias->detail.type_name,identifier(alias->related_type,depth+1)});
        }
        if (const auto* structure=std::get_if<type_object_preview::CompleteStructType>(&input))
            return import_structure(*structure,depth);
        return import_union(std::get<type_object_preview::CompleteUnionType>(input),depth);
    }

    NodeId import_structure(const type_object_preview::CompleteStructType& structure,std::size_t depth) {
        validate_detail(structure.detail);
        if (structure.flags & ~0x1fu) throw std::invalid_argument("invalid Annex B struct flags");
        const auto ext=aggregate_ext(structure.flags);
        debit(structure.members.size());
        std::optional<NodeId> base;
        const auto* base_kind=std::get_if<Kind>(&structure.base.value);
        if (!base_kind || *base_kind!=Kind::None) base=identifier(structure.base,depth+1);
        StructSpec spec{structure.detail.type_name,ext,base,{},
            bool(structure.flags & 0x8u),(structure.flags & 0x10u)?AutoId::Hash:AutoId::Sequential};
        spec.members.reserve(structure.members.size());
        for (const auto& member:structure.members) {
            validate_name(member.name,true);
            if (member.has_annotations || (member.flags & ~0x3fu))
                throw std::invalid_argument("unsupported Annex B struct member");
            const auto action=try_construct(member.flags);
            spec.members.push_back({member.id,member.name,identifier(member.type,depth+1),
                bool(member.flags & 0x20u),bool(member.flags & 0x8u),bool(member.flags & 0x10u),
                bool(member.flags & 0x4u),action});
        }
        return define(std::move(spec));
    }

    NodeId import_union(const type_object_preview::CompleteUnionType& input,std::size_t depth) {
        validate_detail(input.detail);
        if ((input.flags & ~0x1fu) || (input.discriminator_flags & ~0x23u) ||
            input.has_discriminator_annotations)
            throw std::invalid_argument("unsupported Annex B union flags or discriminator annotations");
        const auto ext=aggregate_ext(input.flags);
        const auto action=try_construct(input.discriminator_flags);
        debit(input.members.size());
        const auto discriminator=identifier(input.discriminator,depth+1);
        const auto resolved=resolve_alias_node(discriminator,[&](NodeId id) -> const TypeSpec& {
            return arena_.defined_at(id);
        },steps_);
        const auto* primitive=std::get_if<PrimitiveSpec>(&arena_.defined_at(resolved));
        if (!primitive) throw std::invalid_argument("unsupported Annex B discriminator type");
        const auto domain=DiscriminatorDomain::primitive(primitive->kind);
        const bool signed_labels=AnnotationConstant::signed_kind(primitive->kind);
        UnionSpec result{input.detail.type_name,ext,discriminator,{},
            bool(input.discriminator_flags & 0x20u),bool(input.flags & 0x8u),
            (input.flags & 0x10u)?AutoId::Hash:AutoId::Sequential,action};
        result.branches.reserve(input.members.size());
        for (const auto& member:input.members) {
            validate_name(member.name,true);
            if (member.has_annotations || (member.flags & ~0x47u))
                throw std::invalid_argument("unsupported Annex B union member");
            debit(member.labels.size());
            if (!std::is_sorted(member.labels.begin(),member.labels.end()))
                throw std::invalid_argument("unordered Annex B union labels");
            UnionCaseLabels cases;
            cases.is_default=bool(member.flags & 0x40u);
            cases.labels.reserve(member.labels.size());
            for (const auto label:member.labels) {
                const auto normalized=domain.normalize(std::int64_t{label});
                if (signed_labels) cases.labels.emplace_back(std::int64_t{label});
                else cases.labels.emplace_back(normalized);
            }
            result.branches.push_back({member.id,member.name,identifier(member.type,depth+1),std::move(cases),
                bool(member.flags & 0x4u),false,try_construct(member.flags)});
        }
        return define(std::move(result));
    }

    static void validate_detail(const type_object_preview::CompleteTypeDetail& value) {
        validate_name(value.type_name,false);
        if (value.has_annotations) throw std::invalid_argument("unsupported Annex B type annotations");
    }

    static AggregateExt aggregate_ext(std::uint16_t flags) {
        switch (flags & 7u) {
        case 1:return AggregateExt::Final;
        case 2:return AggregateExt::Appendable;
        case 4:return AggregateExt::Mutable;
        default:throw std::invalid_argument("invalid Annex B aggregate extensibility");
        }
    }

    const type_object_preview::CompleteDependencies& dependencies_;
    TypeArenaBuilder arena_;
    std::size_t steps_;
    std::map<std::pair<Kind,std::uint32_t>,NodeId> scalars_;
    std::map<HashKey,NodeId> resolved_;
    std::set<HashKey> active_;
};
} // namespace dds::xtypes::detail
