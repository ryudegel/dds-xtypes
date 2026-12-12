#pragma once
#include "TypeObjectImport.hpp"

namespace dds::xtypes::type_object_preview {
// Decoded Annex B records, not a second semantic model or a codec.
struct MinimalAliasType { std::uint16_t flags,related_flags; TypeIdentifier related_type; };
struct MinimalStructMember { std::uint32_t id; std::uint16_t flags; TypeIdentifier type; detail::NameHash name_hash; };
struct MinimalStructType { std::uint16_t flags; TypeIdentifier base; std::vector<MinimalStructMember> members; };
struct MinimalUnionMember { std::uint32_t id; std::uint16_t flags; TypeIdentifier type; std::vector<std::int32_t> labels; detail::NameHash name_hash; };
struct MinimalUnionType { std::uint16_t flags,discriminator_flags; TypeIdentifier discriminator; std::vector<MinimalUnionMember> members; };
struct MinimalSequenceType { std::uint16_t flags; std::uint32_t bound; std::uint16_t element_flags; TypeIdentifier element; };
struct MinimalMapType { std::uint16_t flags; std::uint32_t bound; std::uint16_t key_flags; TypeIdentifier key; std::uint16_t element_flags; TypeIdentifier element; };
struct MinimalArrayType { std::uint16_t flags; std::vector<std::uint32_t> dimensions; std::uint16_t element_flags; TypeIdentifier element; };
struct MinimalEnumeratedLiteral { std::int32_t value; std::uint16_t flags; detail::NameHash name_hash; };
struct MinimalEnumeratedType { std::uint16_t flags,bit_bound; std::vector<MinimalEnumeratedLiteral> literals; };
struct MinimalBitflag { std::uint16_t position,flags; detail::NameHash name_hash; };
struct MinimalBitmaskType { std::uint16_t flags,bit_bound; std::vector<MinimalBitflag> bits; };
struct MinimalBitfield { std::uint16_t position,flags; std::uint8_t bitcount; detail::Kind holder_type; detail::NameHash name_hash; };
struct MinimalBitsetType { std::uint16_t flags; std::vector<MinimalBitfield> fields; };
struct MinimalAnnotationParameter { std::uint16_t flags; TypeIdentifier type; detail::NameHash name_hash; detail::Kind value_kind; detail::AnnotationValue default_value; };
struct MinimalAnnotationType { std::uint16_t flags; std::vector<MinimalAnnotationParameter> parameters; };
using MinimalTypeObject=std::variant<MinimalAliasType,MinimalStructType,MinimalUnionType,MinimalSequenceType,
    MinimalMapType,MinimalArrayType,MinimalEnumeratedType,MinimalBitmaskType,MinimalBitsetType,MinimalAnnotationType>;
struct CompleteToMinimalIds {
    std::map<EquivalenceHash,MinimalHash> objects,components;
};
// 1.3 §7.3.4.5 vs Annex B ordering, and 0x003f vs named mask bits.
// The default rejects disagreement; explicit alternatives are not conformance claims.
enum class MinimalMemberOrder { RequireAgreement, AnnexBMemberId, DeclarationOrder };
enum class MinimalMemberFlags { RequireAgreement, AnnexBNumericMask, NamedBits };
struct MinimalProjectionPolicy {
    MinimalMemberOrder order=MinimalMemberOrder::RequireAgreement;
    MinimalMemberFlags flags=MinimalMemberFlags::RequireAgreement;
};
class MinimalProjection final {
    using Kind=detail::Kind;
    using Collection=TypeIdentifier::PlainCollection;
public:
    // No source declaration witnesses needed. Caller owns decoded-input semantic
    // validation and identity mappings; this is not a closure validator.
    static MinimalTypeObject project(const CompleteTypeObject& input,const CompleteToMinimalIds& ids,
            std::size_t steps=1000000,MinimalProjectionPolicy policy={}) {
        MinimalProjection session(ids,steps,policy);
        return std::visit([&](const auto& v)->MinimalTypeObject {return session.object(v);},input);
    }
    // 순서를 바꾸지 않고 동일한 작업량 예산으로 SCC 전체를 투영한다.
    // 이름 정렬과 Complete identity 검증은 별도의 호출자 계약이다.
    static std::vector<MinimalTypeObject> project_ordered_component(
            const std::vector<CompleteTypeObject>& input,const CompleteToMinimalIds& ids,
            std::size_t steps=1000000,MinimalProjectionPolicy policy={}) {
        MinimalProjection session(ids,steps,policy);
        session.debit(input.size());
        std::vector<MinimalTypeObject> result;
        result.reserve(input.size());
        for (const auto& object:input)
            result.push_back(std::visit([&](const auto& v)->MinimalTypeObject {return session.object(v);},object));
        return result;
    }
private:
    MinimalProjection(const CompleteToMinimalIds& ids,std::size_t steps,MinimalProjectionPolicy policy)
        :ids_(ids),steps_(steps),policy_(policy) {}
    static void require(bool ok) {if (!ok) throw std::invalid_argument("invalid or unsupported Minimal projection input");}
    void debit(std::size_t n) {if (n>steps_) throw std::length_error("Minimal projection work limit");steps_-=n;}
    detail::NameHash name(std::string_view text) {
        require(!text.empty() && text.size()<=256);debit(text.size());
        for (std::size_t i=0;i<text.size();++i) {
            const auto c=text[i];require((c>='a' && c<='z') || (c>='A' && c<='Z') || c=='_' || (i!=0 && c>='0' && c<='9'));
        }
        return detail::name_hash_bytes(text);
    }
    static std::uint16_t type_flags(std::uint16_t flags,bool aggregate=false) {
        if (!aggregate) {require(flags==0);return 0;}
        const auto ext=flags&7u;require(!(flags&~0x1fu) && (ext==1 || ext==2 || ext==4));
        return static_cast<std::uint16_t>(ext);
    }
    std::uint16_t member_flags(std::uint16_t flags,std::uint16_t allowed,bool action=true) const {
        require(!(flags&~allowed) && (!action || (flags&3u)!=0));
        const auto numeric=static_cast<std::uint16_t>(flags&0x003fu),named=static_cast<std::uint16_t>(flags&0x007bu);
        switch (policy_.flags) {
        case MinimalMemberFlags::RequireAgreement:require(numeric==named);return numeric;
        case MinimalMemberFlags::AnnexBNumericMask:return numeric;
        case MinimalMemberFlags::NamedBits:return named;
        }
        throw std::invalid_argument("unknown Minimal flag policy");
    }
    template<class Members> void member_order(Members& members) {
        bool increasing=true;std::set<std::uint32_t> seen;std::optional<std::uint32_t> last;
        for (const auto& m:members) {
            debit(1);require(detail::valid_member_id(m.id,detail::MemberIdRange::StrictV13) && seen.insert(m.id).second);
            if (last && m.id<=*last) increasing=false;
            last=m.id;
        }
        switch (policy_.order) {
        case MinimalMemberOrder::RequireAgreement:require(increasing);break;
        case MinimalMemberOrder::DeclarationOrder:break;
        case MinimalMemberOrder::AnnexBMemberId:
            if (!increasing) std::sort(members.begin(),members.end(),[&](const auto& a,const auto& b){debit(1);return a.id<b.id;});
            break;
        default:throw std::invalid_argument("unknown Minimal order policy");
        }
    }
    static const MinimalHash& mapped(const std::map<EquivalenceHash,MinimalHash>& map,const EquivalenceHash& hash) {
        const auto it=map.find(hash);require(it!=map.end());return it->second;
    }
    static bool minimal_hash(const TypeIdentifier& v) {
        if (std::holds_alternative<MinimalHash>(v.value) || std::holds_alternative<MinimalComponentMemberId>(v.value)) return true;
        const auto* c=std::get_if<Collection>(&v.value);return c && c->equivalence_kind==0xf1;
    }
    void dimensions(const std::vector<std::uint32_t>& bounds,bool small=false) {
        require(!bounds.empty() && bounds.size()<=32);debit(bounds.size());
        for (const auto n:bounds) require(n && (!small || n<=255));
    }
    TypeIdentifier identifier(const TypeIdentifier& input,std::size_t depth=0,bool none=false) {
        if (depth>64) throw std::length_error("Minimal identifier nesting limit");
        debit(1);
        if (const auto* k=std::get_if<Kind>(&input.value)) {require(detail::is_primitive(*k) || (none && *k==Kind::None));return {*k};}
        if (const auto* s=std::get_if<StringIdentifier>(&input.value)) {
            require(s->discriminator>=0x70 && s->discriminator<=0x73 && ((s->discriminator&1u) || s->bound<=255));return {*s};
        }
        if (const auto* h=std::get_if<CompleteHash>(&input.value)) return {mapped(ids_.objects,h->bytes)};
        if (const auto* c=std::get_if<CompleteComponentMemberId>(&input.value)) {
            require(c->length>=2 && c->index>=1 && c->index<=c->length && c->component.bytes!=EquivalenceHash{});
            return {MinimalComponentMemberId{mapped(ids_.components,c->component.bytes),c->length,c->index}};
        }
        const auto* c=std::get_if<Collection>(&input.value);require(c!=nullptr);
        const auto disc=c->discriminator;const bool small=(disc&1u)==0;
        const bool array=disc==0x90 || disc==0x91,map=disc==0xa0 || disc==0xa1;
        require(array || map || disc==0x80 || disc==0x81);
        require(c->children.size()==(map?2u:1u) && (map || c->key_flags==0));
        if (array) dimensions(c->bounds,small);
        else {require(c->bounds.size()==1 && (!small || c->bounds[0]<=255));debit(1);}
        // Fully descriptive identifiers are shared by both equivalence domains.
        // Plain identifier flags are not TypeObject member flags; retain them.
        require(!(c->element_flags&~7u) && (c->element_flags&3u) &&
            (!map || (!(c->key_flags&~7u) && (c->key_flags&3u))));
        Collection out{disc,0xf3,c->element_flags,c->key_flags,c->bounds,{}};
        for (const auto& child:c->children) {
            auto projected=identifier(child,depth+1);
            if (minimal_hash(projected)) out.equivalence_kind=0xf1;
            out.children.push_back(std::move(projected));
        }
        require(c->equivalence_kind==(out.equivalence_kind==0xf1?0xf2:0xf3));
        return {std::move(out)};
    }
    MinimalAliasType object(const CompleteAliasType& v) {
        require(v.related_flags==0);return {type_flags(v.flags),0,identifier(v.related_type)};
    }
    MinimalStructType object(const CompleteStructType& v) {
        MinimalStructType out{type_flags(v.flags,true),identifier(v.base,0,true),{}};
        debit(v.members.size());out.members.reserve(v.members.size());
        for (const auto& m:v.members) out.members.push_back({m.id,member_flags(m.flags,0x3f),identifier(m.type),name(m.name)});
        member_order(out.members);return out;
    }
    MinimalUnionType object(const CompleteUnionType& v) {
        MinimalUnionType out{type_flags(v.flags,true),member_flags(v.discriminator_flags,0x23),identifier(v.discriminator),{}};
        debit(v.members.size());out.members.reserve(v.members.size());
        for (const auto& m:v.members) {
            debit(m.labels.size());require(std::is_sorted(m.labels.begin(),m.labels.end()) && std::adjacent_find(m.labels.begin(),m.labels.end())==m.labels.end());
            out.members.push_back({m.id,member_flags(m.flags,0x47),identifier(m.type),m.labels,name(m.name)});
        }
        member_order(out.members);return out;
    }
    MinimalSequenceType object(const CompleteSequenceType& v) {
        return {type_flags(v.flags),v.bound,member_flags(v.element_flags,7),identifier(v.element)};
    }
    MinimalMapType object(const CompleteMapType& v) {
        return {type_flags(v.flags),v.bound,member_flags(v.key_flags,7),identifier(v.key),member_flags(v.element_flags,7),identifier(v.element)};
    }
    MinimalArrayType object(const CompleteArrayType& v) {
        dimensions(v.dimensions);return {type_flags(v.flags),v.dimensions,member_flags(v.element_flags,7),identifier(v.element)};
    }
    MinimalEnumeratedType object(const CompleteEnumeratedType& v) {
        require(v.bit_bound>=1 && v.bit_bound<=32 && !v.literals.empty());
        MinimalEnumeratedType out{type_flags(v.flags),v.bit_bound,{}};
        debit(v.literals.size());out.literals.reserve(v.literals.size());std::optional<std::int32_t> last;bool seen_default=false;
        for (const auto& m:v.literals) {
            require(detail::enum_fits_holder(v.bit_bound,m.value) && (!last || m.value>*last));last=m.value;
            require(!(seen_default && (m.flags&0x40u)));seen_default=seen_default || (m.flags&0x40u);
            out.literals.push_back({m.value,member_flags(m.flags,0x40,false),name(m.name)});
        }
        return out;
    }
    MinimalBitmaskType object(const CompleteBitmaskType& v) {
        require(v.bit_bound>=1 && v.bit_bound<=64);
        MinimalBitmaskType out{type_flags(v.flags),v.bit_bound,{}};
        debit(v.bits.size());out.bits.reserve(v.bits.size());std::optional<std::uint16_t> last;
        for (const auto& m:v.bits) {
            require(m.flags==0 && m.position<v.bit_bound && (!last || m.position>*last));last=m.position;
            out.bits.push_back({m.position,0,name(m.name)});
        }
        return out;
    }
    MinimalBitsetType object(const CompleteBitsetType& v) {
        MinimalBitsetType out{type_flags(v.flags),{}};
        debit(v.fields.size());out.fields.reserve(v.fields.size());std::uint32_t end=0;
        for (const auto& m:v.fields) {
            require(m.flags==0 && m.holder_type!=Kind::Boolean && m.bitcount &&
                m.bitcount<=detail::bitfield_holder_width(m.holder_type) && m.position>=end);
            end=std::uint32_t(m.position)+m.bitcount;
            out.fields.push_back({m.position,0,m.bitcount,m.holder_type,name(m.name)});
        }
        return out;
    }
    MinimalAnnotationType object(const CompleteAnnotationType& v) {
        MinimalAnnotationType out{type_flags(v.flags),{}};
        debit(v.parameters.size());out.parameters.reserve(v.parameters.size());
        for (const auto& m:v.parameters) {
            require(m.flags==0);
            // Direct scalars are validated; dependent alias/enum values remain a caller contract.
            if (const auto* text=std::get_if<std::string>(&m.default_value)) {require(text->size()<=128);debit(text->size());}
            else if (const auto* wide=std::get_if<std::u16string>(&m.default_value)) {require(wide->size()<=128);debit(wide->size()*2);}
            else debit(16);
            if (const auto* k=std::get_if<Kind>(&m.type.value)) {
                require(*k==m.value_kind && detail::is_primitive(*k));
                detail::AnnotationConstant::validate(detail::PrimitiveSpec{*k},m.default_value,steps_);
            } else if (const auto* s=std::get_if<StringIdentifier>(&m.type.value)) {
                const auto kind=s->discriminator<=0x71?Kind::String8:Kind::String16;
                require(m.value_kind==kind);detail::AnnotationConstant::validate(detail::StringSpec{kind,s->bound},m.default_value,steps_);
            } else {
                require(std::holds_alternative<CompleteHash>(m.type.value) || std::holds_alternative<CompleteComponentMemberId>(m.type.value));
                // Validate the discriminator/value pair even if the referenced type is unresolved.
                const auto value_kind=m.value_kind;
                if (detail::is_primitive(value_kind)) detail::AnnotationConstant::validate(detail::PrimitiveSpec{value_kind},m.default_value,steps_);
                else if (value_kind==Kind::String8 || value_kind==Kind::String16)
                    detail::AnnotationConstant::validate(detail::StringSpec{value_kind,128},m.default_value,steps_);
                else if (value_kind==Kind::Enum) {
                    const auto* value=std::get_if<std::int64_t>(&m.default_value);
                    require(value && *value>=(std::numeric_limits<std::int32_t>::min)() && *value<=(std::numeric_limits<std::int32_t>::max)());
                } else require(false);
            }
            out.parameters.push_back({0,identifier(m.type),name(m.name),m.value_kind,detail::clone_annotation_value(m.default_value)});
        }
        std::sort(out.parameters.begin(),out.parameters.end(),[&](const auto& a,const auto& b){debit(1);return a.name_hash<b.name_hash;});
        require(std::adjacent_find(out.parameters.begin(),out.parameters.end(),[](const auto& a,const auto& b){return a.name_hash==b.name_hash;})==out.parameters.end());
        return out;
    }
    const CompleteToMinimalIds& ids_;
    std::size_t steps_;
    MinimalProjectionPolicy policy_;
};

using MinimalDependencies=std::map<EquivalenceHash,MinimalTypeObject>;
using MinimalComponents=std::map<EquivalenceHash,std::vector<MinimalTypeObject>>;

// Validate the reachable decoded reference closure only, not object semantics,
// canonical hash bytes, SCC order or assignability.
class MinimalDependencyValidator final {
    using Collection=TypeIdentifier::PlainCollection;
    enum class State { Active, Done };
    using States=std::map<EquivalenceHash,State>;
    struct Edges {
        const EquivalenceHash& key;
        std::vector<std::vector<std::size_t>> forward,reverse;
        std::size_t from=0;
        Edges(const EquivalenceHash& id,std::size_t size):key(id),forward(size),reverse(size) {}
    };
public:
    static void validate(const TypeIdentifier& root,const MinimalDependencies& objects,
            const MinimalComponents& components={},std::size_t steps=1000000) {
        MinimalDependencyValidator session(objects,components,steps);
        session.identifier(root,0,nullptr);
    }
    // The receiver can validate the decoded object fields without inventing
    // source names, declaration order or a second TypeArena.
    static void validate_objects(const TypeIdentifier& root,const MinimalDependencies& objects,
            const MinimalComponents& components={},std::size_t steps=1000000,
            MinimalProjectionPolicy policy={}) {
        if (policy.order!=MinimalMemberOrder::RequireAgreement && policy.order!=MinimalMemberOrder::AnnexBMemberId &&
            policy.order!=MinimalMemberOrder::DeclarationOrder) throw std::invalid_argument("unknown Minimal order policy");
        if (policy.flags!=MinimalMemberFlags::RequireAgreement && policy.flags!=MinimalMemberFlags::AnnexBNumericMask &&
            policy.flags!=MinimalMemberFlags::NamedBits) throw std::invalid_argument("unknown Minimal flag policy");
        MinimalDependencyValidator session(objects,components,steps,policy,false,true);
        session.identifier(root,0,nullptr);
    }
private:
    friend class MinimalAssignability;
    friend class MinimalEquivalence;
    friend class MinimalXcdr2;
    MinimalDependencyValidator(const MinimalDependencies& objects,const MinimalComponents& components,std::size_t steps,
            std::optional<MinimalProjectionPolicy> policy={},bool canonical_strings=false,bool require_aggregate_recursion=false)
        :objects_(objects),components_(components),steps_(steps),policy_(policy),canonical_strings_(canonical_strings),
         require_aggregate_recursion_(require_aggregate_recursion) {}
    static void require(bool ok) {
        if (!ok) throw std::invalid_argument("invalid Minimal dependency closure");
    }
    void debit(std::size_t count) {
        if (count>steps_) throw std::length_error("Minimal dependency work limit");
        steps_-=count;
    }
    // True for a Minimal-dependent identifier, false for an EK_BOTH leaf.
    bool identifier(const TypeIdentifier& id,std::size_t depth,Edges* local,bool none=false,bool root=true) {
        if (depth>64) throw std::length_error("Minimal dependency depth limit");
        debit(1);
        if (const auto* k=std::get_if<detail::Kind>(&id.value)) {
            require(detail::is_primitive(*k) || (none && *k==detail::Kind::None));return false;
        }
        if (const auto* s=std::get_if<StringIdentifier>(&id.value)) {
            require(s->discriminator>=0x70 && s->discriminator<=0x73);
            const bool large=(s->discriminator&1u)!=0;
            require(large?(!canonical_strings_ || s->bound>255):s->bound<=255);
            return false;
        }
        if (const auto* h=std::get_if<MinimalHash>(&id.value)) {
            visit_object(h->bytes,depth);
            if (policy_ && !root) require(!std::holds_alternative<MinimalAnnotationType>(objects_.at(h->bytes)));
            return true;
        }
        if (const auto* c=std::get_if<MinimalComponentMemberId>(&id.value)) {
            require(c->length>=2 && c->index>=1 && c->index<=c->length && c->component.bytes!=EquivalenceHash{});
            const auto found=components_.find(c->component.bytes);
            require(found!=components_.end() && found->second.size()==static_cast<std::size_t>(c->length));
            if (policy_ && !root) require(!std::holds_alternative<MinimalAnnotationType>(found->second[static_cast<std::size_t>(c->index-1)]));
            if (local && local->key==c->component.bytes) {
                debit(2);const auto to=static_cast<std::size_t>(c->index-1);
                local->forward[local->from].push_back(to);local->reverse[to].push_back(local->from);
            } else visit_component(found->first,found->second,depth);
            return true;
        }
        const auto* c=std::get_if<Collection>(&id.value);require(c!=nullptr);
        const auto disc=c->discriminator;const bool small=(disc&1u)==0;
        const bool array=disc==0x90 || disc==0x91,map=disc==0xa0 || disc==0xa1;
        require(array || map || disc==0x80 || disc==0x81);
        require(c->children.size()==(map?2u:1u) && (map || c->key_flags==0));
        require(!(c->element_flags&~7u) && (c->element_flags&3u) &&
            (!map || (!(c->key_flags&~7u) && (c->key_flags&3u))));
        require(array?(!c->bounds.empty() && c->bounds.size()<=32):c->bounds.size()==1);
        debit(c->bounds.size());
        for (auto b:c->bounds) require((!array || b!=0) && (!small || b<=255));
        bool dependent=false;
        for (const auto& child:c->children) if (identifier(child,depth+1,local,false,false)) dependent=true;
        if (policy_ && map) map_key(c->children[1]);
        require(c->equivalence_kind==(dependent?0xf1:0xf3));return dependent;
    }
    using Kind=detail::Kind;
    void flags(std::uint16_t value,std::uint16_t allowed,bool action=true) const {
        const auto mask=[&] {
            switch (policy_->flags) {
            case MinimalMemberFlags::RequireAgreement:return 0x003bu;
            case MinimalMemberFlags::AnnexBNumericMask:return 0x003fu;
            case MinimalMemberFlags::NamedBits:return 0x007bu;
            }
            throw std::invalid_argument("unknown Minimal flag policy");
        }();
        require(!(value&~(allowed&mask)) && (!action || (value&3u)));
    }
    template<class Members> void member_ids(const Members& members) {
        std::set<std::uint32_t> seen;
        std::optional<std::uint32_t> last;
        debit(members.size());
        for (const auto& m:members) {
            require(detail::valid_member_id(m.id,detail::MemberIdRange::StrictV13) && seen.insert(m.id).second);
            if (policy_->order!=MinimalMemberOrder::DeclarationOrder) require(!last || m.id>*last);
            last=m.id;
        }
    }
    // Resolve only bounded alias chains for fields whose target kind matters.
    // Reference validation runs first, but do not assume SCC peers were visited.
    const MinimalTypeObject* target(const TypeIdentifier& id) {
        debit(1);
        if (const auto* hash=std::get_if<MinimalHash>(&id.value)) {
            const auto it=objects_.find(hash->bytes);require(it!=objects_.end());return &it->second;
        }
        if (const auto* c=std::get_if<MinimalComponentMemberId>(&id.value)) {
            const auto it=components_.find(c->component.bytes);
            require(c->length>=2 && c->index>=1 && c->index<=c->length && it!=components_.end() &&
                it->second.size()==static_cast<std::size_t>(c->length));
            return &it->second[static_cast<std::size_t>(c->index-1)];
        }
        return nullptr;
    }
    struct Resolved {const TypeIdentifier* id;const MinimalTypeObject* object;};
    Resolved resolve(const TypeIdentifier& id) {
        auto current=&id;
        std::set<const MinimalTypeObject*> aliases;
        for (unsigned depth=0;depth<=64;++depth) {
            const auto* obj=target(*current);
            const auto* alias=obj?std::get_if<MinimalAliasType>(obj):nullptr;
            if (!alias) return {current,obj};
            require(aliases.insert(obj).second);
            current=&alias->related_type;
        }
        throw std::length_error("Minimal alias resolution limit");
    }
    // Same supported key subset as the shared TypeArena preview.
    void map_key(const TypeIdentifier& id) {
        const auto key=resolve(id);
        if (std::holds_alternative<StringIdentifier>(key.id->value)) return;
        const auto* kind=std::get_if<Kind>(&key.id->value);
        require(kind && (*kind==Kind::Int8 || *kind==Kind::UInt8 || *kind==Kind::Int16 || *kind==Kind::UInt16 ||
            *kind==Kind::Int32 || *kind==Kind::UInt32 || *kind==Kind::Int64 || *kind==Kind::UInt64));
    }
    void array_bounds(const std::vector<std::uint32_t>& bounds) {
        require(!bounds.empty() && bounds.size()<=32);debit(bounds.size());
        for (const auto n:bounds) require(n!=0);
    }
    void annotation_default(const MinimalAnnotationParameter& p) {
        const auto resolved=resolve(p.type);
        if (const auto* str=std::get_if<std::string>(&p.default_value)) require(str->size()<=128);
        if (const auto* wide=std::get_if<std::u16string>(&p.default_value)) require(wide->size()<=128);
        detail::AnnotationConstant::charge_value(p.default_value,steps_);
        if (const auto* k=std::get_if<Kind>(&resolved.id->value)) {
            require(detail::is_primitive(*k) && p.value_kind==*k);
            detail::AnnotationConstant::validate(detail::PrimitiveSpec{*k},p.default_value,steps_);
        } else if (const auto* s=std::get_if<StringIdentifier>(&resolved.id->value)) {
            require(s->discriminator>=0x70 && s->discriminator<=0x73);
            const auto kind=s->discriminator<=0x71?Kind::String8:Kind::String16;
            require(p.value_kind==kind);
            detail::AnnotationConstant::validate(detail::StringSpec{kind,s->bound},p.default_value,steps_);
        } else {
            const auto* en=resolved.object?std::get_if<MinimalEnumeratedType>(resolved.object):nullptr;
            const auto* val=std::get_if<std::int64_t>(&p.default_value);
            require(en && val && p.value_kind==Kind::Enum);
            debit(en->literals.size());
            require(std::any_of(en->literals.begin(),en->literals.end(),[&](const auto& l){return l.value==*val;}));
        }
    }
    void union_checks(const MinimalUnionType& v) {
        require(!v.members.empty());flags(v.discriminator_flags,0x23u);
        require((v.discriminator_flags&3u)!=3u);
        member_ids(v.members);
        const auto disc=resolve(v.discriminator);
        const auto* primitive=std::get_if<Kind>(&disc.id->value);
        const auto* en=disc.object?std::get_if<MinimalEnumeratedType>(disc.object):nullptr;
        require(primitive || en);
        std::optional<detail::DiscriminatorDomain> domain;
        std::set<std::int32_t> enum_values;
        if (primitive) domain=detail::DiscriminatorDomain::primitive(*primitive);
        else {
            debit(en->literals.size());require(!en->literals.empty());
            for (const auto& l:en->literals) require(enum_values.insert(l.value).second);
        }
        std::set<std::int32_t> labels;
        bool seen_default=false;
        for (const auto& m:v.members) {
            flags(m.flags,0x47u);debit(m.labels.size());
            // The numeric mask loses the default bit. An empty label sequence
            // can be a default-only branch under that explicit policy.
            const bool is_default=(m.flags&0x40u) || (m.labels.empty() && policy_->flags==MinimalMemberFlags::AnnexBNumericMask);
            require(!m.labels.empty() || is_default);
            require(!(seen_default && is_default));seen_default=seen_default || is_default;
            require(std::is_sorted(m.labels.begin(),m.labels.end()));
            for (const auto label:m.labels) {
                require(labels.insert(label).second);
                if (domain) (void)domain->normalize(std::int64_t{label});
                else require(enum_values.count(label)!=0);
            }
        }
    }
    void struct_checks(const MinimalStructType& v) {
        member_ids(v.members);
        const auto* k=std::get_if<Kind>(&v.base.value);
        const bool has_base=!k || *k!=Kind::None;
        for (const auto& m:v.members) {
            flags(m.flags,0x3fu);
            require(!(m.flags&0x20u) || (!(m.flags&8u) && (m.flags&0x10u) && !has_base));
        }
        if (!has_base) return;
        std::set<const MinimalStructType*> bases{&v};
        std::set<std::uint32_t> ids;
        debit(v.members.size());for (const auto& m:v.members) ids.insert(m.id);
        auto current=&v.base;
        for (;;) {
            const auto base=resolve(*current);
            const auto* structure=base.object?std::get_if<MinimalStructType>(base.object):nullptr;
            require(structure && structure->flags==v.flags && bases.insert(structure).second);
            debit(structure->members.size());
            for (const auto& m:structure->members) require(ids.insert(m.id).second);
            current=&structure->base;
            const auto* kind=std::get_if<Kind>(&current->value);
            if (kind && *kind==Kind::None) return;
        }
    }
    void object_checks(const MinimalTypeObject& value) {
        std::visit([&](const auto& v) {
            using T=std::decay_t<decltype(v)>;
            if constexpr (std::is_same_v<T,MinimalStructType> || std::is_same_v<T,MinimalUnionType>)
                require(v.flags==1 || v.flags==2 || v.flags==4);
            else require(v.flags==0);
            if constexpr (std::is_same_v<T,MinimalAliasType>) {require(v.related_flags==0);(void)resolve(v.related_type);}
            else if constexpr (std::is_same_v<T,MinimalStructType>) struct_checks(v);
            else if constexpr (std::is_same_v<T,MinimalUnionType>) union_checks(v);
            else if constexpr (std::is_same_v<T,MinimalSequenceType>) flags(v.element_flags,7u);
            else if constexpr (std::is_same_v<T,MinimalArrayType>) {flags(v.element_flags,7u);array_bounds(v.dimensions);}
            else if constexpr (std::is_same_v<T,MinimalMapType>) {flags(v.key_flags,7u);flags(v.element_flags,7u);map_key(v.key);}
            else if constexpr (std::is_same_v<T,MinimalEnumeratedType>) {
                require(v.bit_bound>=1 && v.bit_bound<=32 && !v.literals.empty());debit(v.literals.size());
                std::optional<std::int32_t> last;bool seen_default=false;
                for (const auto& m:v.literals) {
                    flags(m.flags,0x40u,false);
                    require(detail::enum_fits_holder(v.bit_bound,m.value) && (!last || m.value>*last));last=m.value;
                    require(!(seen_default && (m.flags&0x40u)));seen_default=seen_default || (m.flags&0x40u);
                }
            } else if constexpr (std::is_same_v<T,MinimalBitmaskType>) {
                require(v.bit_bound>=1 && v.bit_bound<=64);debit(v.bits.size());
                std::optional<std::uint16_t> last;
                for (const auto& m:v.bits) {
                    require(m.flags==0 && m.position<v.bit_bound && (!last || m.position>*last));last=m.position;
                }
            } else if constexpr (std::is_same_v<T,MinimalBitsetType>) {
                debit(v.fields.size());std::uint32_t end=0;
                for (const auto& m:v.fields) {
                    require(m.flags==0 && m.holder_type!=Kind::Boolean && m.bitcount &&
                        m.bitcount<=detail::bitfield_holder_width(m.holder_type) && m.position>=end);
                    end=std::uint32_t(m.position)+m.bitcount;
                }
            } else if constexpr (std::is_same_v<T,MinimalAnnotationType>) {
                debit(v.parameters.size());std::optional<detail::NameHash> last;
                for (const auto& p:v.parameters) {
                    require(p.flags==0 && (!last || p.name_hash>*last));last=p.name_hash;
                    annotation_default(p);
                }
            }
        },value);
    }
    void object(const MinimalTypeObject& value,std::size_t depth,Edges* local) {
        debit(1);
        const auto ref=[&](const TypeIdentifier& id,bool none=false){identifier(id,depth+1,local,none,false);};
        std::visit([&](const auto& v) {
            using T=std::decay_t<decltype(v)>;
            if constexpr (std::is_same_v<T,MinimalAliasType>) ref(v.related_type);
            else if constexpr (std::is_same_v<T,MinimalStructType>) {
                ref(v.base,true);debit(v.members.size());for (const auto& m:v.members) ref(m.type);
            } else if constexpr (std::is_same_v<T,MinimalUnionType>) {
                ref(v.discriminator);debit(v.members.size());for (const auto& m:v.members) ref(m.type);
            } else if constexpr (std::is_same_v<T,MinimalSequenceType> || std::is_same_v<T,MinimalArrayType>) ref(v.element);
            else if constexpr (std::is_same_v<T,MinimalMapType>) {ref(v.key);ref(v.element);}
            else if constexpr (std::is_same_v<T,MinimalAnnotationType>) {
                debit(v.parameters.size());for (const auto& m:v.parameters) ref(m.type);
            }
            // Enum/bitmask/bitset have no TypeIdentifier references.
        },value);
        if (policy_) object_checks(value);
    }
    void visit_object(const EquivalenceHash& key,std::size_t depth) {
        const auto previous=object_states_.find(key);
        if (previous!=object_states_.end()) {require(previous->second==State::Done);return;}
        const auto found=objects_.find(key);require(found!=objects_.end());
        debit(1);object_states_.emplace(key,State::Active);
        object(found->second,depth,nullptr);object_states_.at(key)=State::Done;
    }
    void connected(const std::vector<std::vector<std::size_t>>& edges) {
        debit(edges.size());std::vector<bool> seen(edges.size());
        std::vector<std::size_t> pending{0};seen[0]=true;std::size_t count=0;
        while (!pending.empty()) {
            const auto from=pending.back();pending.pop_back();++count;
            debit(edges[from].size());
            for (const auto to:edges[from]) if (!seen[to]) {seen[to]=true;pending.push_back(to);}
        }
        require(count==edges.size());
    }
    // Like TypeArena's recursive-shape check, every cycle must pass a
    // struct/union. A Minimal record has no FQN; this proves aggregate kind
    // only, not name order or inline-vs-external legality. The induced graph
    // catches aggregate-free subcycles even inside a larger aggregate SCC.
    void validate_aggregate_cycles(const Edges& local,const std::vector<MinimalTypeObject>& members) {
        const auto n=members.size();
        debit(n);debit(n);debit(n);
        std::vector<bool> included(n);
        std::vector<std::size_t> incoming(n,0),ready;
        std::size_t count=0;
        for (std::size_t i=0;i<n;++i) {
            included[i]=!std::holds_alternative<MinimalStructType>(members[i]) &&
                !std::holds_alternative<MinimalUnionType>(members[i]);
            if (included[i]) ++count;
        }
        for (std::size_t i=0;i<n;++i) if (included[i]) {
            debit(local.forward[i].size());
            for (const auto to:local.forward[i]) if (included[to]) ++incoming[to];
        }
        for (std::size_t i=0;i<n;++i) if (included[i] && incoming[i]==0) ready.push_back(i);
        for (std::size_t i=0;i<ready.size();++i) {
            debit(local.forward[ready[i]].size());
            for (const auto to:local.forward[ready[i]]) if (included[to] && --incoming[to]==0) ready.push_back(to);
        }
        require(ready.size()==count);
    }
    void visit_component(const EquivalenceHash& key,const std::vector<MinimalTypeObject>& members,std::size_t depth) {
        const auto previous=component_states_.find(key);
        if (previous!=component_states_.end()) {require(previous->second==State::Done);return;}
        // Charge before allocating per-member graph storage; SCC traversal is iterative.
        debit(members.size());debit(members.size());
        component_states_.emplace(key,State::Active);Edges local(key,members.size());
        for (std::size_t i=0;i<members.size();++i) {local.from=i;object(members[i],depth,&local);}
        connected(local.forward);connected(local.reverse);
        if (require_aggregate_recursion_) validate_aggregate_cycles(local,members);
        component_states_.at(key)=State::Done;
    }
    const MinimalDependencies& objects_;
    const MinimalComponents& components_;
    std::size_t steps_;
    std::optional<MinimalProjectionPolicy> policy_;
    bool canonical_strings_;
    bool require_aggregate_recursion_;
    States object_states_,component_states_;
};
enum class MinimalEquivalenceResult { Equivalent, NotEquivalent, Indeterminate };

class MinimalEquivalence final {
    using Result=MinimalEquivalenceResult;
public:
    // §7.3.4.7. 자체 기술 식별자는 직접 비교한다. 해시가 필요한 경우에는
    // 수신 객체의 구조 검사만으로 동등성을 확정할 수 없다.
    static Result check(const TypeIdentifier& left,const TypeIdentifier& right,
            const MinimalDependencies& left_objects={},const MinimalDependencies& right_objects={},
            const MinimalComponents& left_components={},const MinimalComponents& right_components={},
            std::size_t steps=1000000) {
        MinimalDependencyValidator l(left_objects,left_components,steps,MinimalProjectionPolicy{},true);
        MinimalDependencyValidator r(right_objects,right_components,steps,MinimalProjectionPolicy{},true);
        const bool left_hashed=l.identifier(left,0,nullptr);
        const bool right_hashed=r.identifier(right,0,nullptr);
        if (left_hashed || right_hashed) return Result::Indeterminate;
        return equal_identifiers(left,right,steps)?Result::Equivalent:Result::NotEquivalent;
    }
private:
    friend class MinimalXcdr2;
    friend class MinimalAssignability;
    // 두 식별자의 형태/깊이 검증 후 호출한다. 해시 경로는 두 전체
    // 의존성 집합의 정규 표현이 검증된 경우에만 이 비교에 넘긴다.
    static bool equal_identifiers(const TypeIdentifier& left,const TypeIdentifier& right,std::size_t& steps) {
        if (steps==0) throw std::length_error("Minimal equivalence work limit");
        --steps;
        if (left.value.index()!=right.value.index()) return false;
        if (const auto* kind=std::get_if<detail::Kind>(&left.value))
            return *kind==std::get<detail::Kind>(right.value);
        if (const auto* str=std::get_if<StringIdentifier>(&left.value)) {
            const auto& other=std::get<StringIdentifier>(right.value);
            return str->discriminator==other.discriminator && str->bound==other.bound;
        }
        if (const auto* hash=std::get_if<MinimalHash>(&left.value))
            return hash->bytes==std::get<MinimalHash>(right.value).bytes;
        using Collection=TypeIdentifier::PlainCollection;
        const auto& collection=std::get<Collection>(left.value);
        const auto& other=std::get<Collection>(right.value);
        if (collection.discriminator!=other.discriminator || collection.equivalence_kind!=other.equivalence_kind ||
            collection.element_flags!=other.element_flags || collection.key_flags!=other.key_flags ||
            collection.bounds!=other.bounds || collection.children.size()!=other.children.size()) return false;
        for (std::size_t i=0;i<collection.children.size();++i)
            if (!equal_identifiers(collection.children[i],other.children[i],steps)) return false;
        return true;
    }
};

// Decoded non-aggregate subset of 1.3 Tables 14–18. Received hashes
// are not verified identities and are never used as an equality shortcut.
enum class MinimalCompatibility { Assignable, NotAssignable, Indeterminate };
enum class MinimalEncodingVersion { Xcdr1, Xcdr2 };
// Caller-supplied source evidence, not a field of the Annex B Minimal record.
// Each catalog belongs to one side of the comparison; a received hash does
// not authenticate this evidence or the associated TypeObject.
struct MinimalEnumEvidence {
    detail::Extensibility extensibility;
    bool ignore_literal_names;
};
using MinimalEnumEvidenceCatalog=std::map<EquivalenceHash,MinimalEnumEvidence>;
class MinimalAssignability final {
    using Validator=MinimalDependencyValidator;
    using Result=MinimalCompatibility;
    using Kind=detail::Kind;
    enum class View { Normal, KeyErased, KeyHolder };
    struct CollectionView {
        Kind kind;
        const TypeIdentifier* element;
        const TypeIdentifier* key=nullptr;
        const std::vector<std::uint32_t>* dimensions=nullptr;
    };
public:
    // Reader <- writer. Base compatibility, not QoS or sample construction.
    // Positive results in this subset are also strong: writer leaves and
    // compatible collections are delimited. Budget is per validation pass
    // and comparison, not a global CPU-time bound.
    static Result check_non_aggregate(const TypeIdentifier& reader,const MinimalDependencies& reader_objects,
            const TypeIdentifier& writer,const MinimalDependencies& writer_objects,
            const MinimalComponents& reader_components={},const MinimalComponents& writer_components={},
            std::size_t steps=1000000,MinimalProjectionPolicy policy={}) {
        Validator::validate_objects(reader,reader_objects,reader_components,steps,policy);
        Validator::validate_objects(writer,writer_objects,writer_components,steps,policy);
        MinimalAssignability session(reader_objects,reader_components,writer_objects,writer_components,steps);
        return session.compare(reader,writer,0);
    }
    // Decoded aggregate subset. DeclarationOrder must be backed by actual
    // declaration order for positional rules; an ID-sorted sequence alone
    // is insufficient. Nested aggregates and key-holder transforms remain
    // indeterminate, rather than accepting an unverified identity shortcut.
    static Result check_aggregate(const TypeIdentifier& reader,const MinimalDependencies& reader_objects,
            const TypeIdentifier& writer,const MinimalDependencies& writer_objects,
            const MinimalComponents& reader_components={},const MinimalComponents& writer_components={},
            std::size_t steps=1000000,MinimalProjectionPolicy policy={}) {
        Validator::validate_objects(reader,reader_objects,reader_components,steps,policy);
        Validator::validate_objects(writer,writer_objects,writer_components,steps,policy);
        MinimalAssignability session(reader_objects,reader_components,writer_objects,writer_components,steps);
        const auto r=session.resolve(session.reader_,reader),w=session.resolve(session.writer_,writer);
        const auto* rs=r.object?std::get_if<MinimalStructType>(r.object):nullptr;
        const auto* ws=w.object?std::get_if<MinimalStructType>(w.object):nullptr;
        const auto* ru=r.object?std::get_if<MinimalUnionType>(r.object):nullptr;
        const auto* wu=w.object?std::get_if<MinimalUnionType>(w.object):nullptr;
        if (rs && ws) return session.structure(*rs,*ws,policy);
        if (ru && wu) return session.union_type(*ru,*wu,policy);
        if (rs || ws || ru || wu) return Result::NotAssignable;
        return session.compare(reader,writer,0);
    }
    // Opt-in nested comparison. Strong compatibility is encoding-dependent;
    // verified Minimal equivalence is not available at this decoded boundary.
    static Result check_nested(const TypeIdentifier& reader,const MinimalDependencies& reader_objects,
            const TypeIdentifier& writer,const MinimalDependencies& writer_objects,
            MinimalEncodingVersion encoding,const MinimalComponents& reader_components={},
            const MinimalComponents& writer_components={},std::size_t steps=1000000,
            MinimalProjectionPolicy policy={},const MinimalEnumEvidenceCatalog& reader_enums={},
            const MinimalEnumEvidenceCatalog& writer_enums={}) {
        validate_encoding(encoding);
        Validator::validate_objects(reader,reader_objects,reader_components,steps,policy);
        Validator::validate_objects(writer,writer_objects,writer_components,steps,policy);
        MinimalAssignability session(reader_objects,reader_components,writer_objects,writer_components,steps);
        return session.compare_nested(reader,writer,encoding,policy,reader_enums,writer_enums);
    }
private:
    friend class MinimalXcdr2;
    static void validate_encoding(MinimalEncodingVersion encoding) {
        if (encoding!=MinimalEncodingVersion::Xcdr1 && encoding!=MinimalEncodingVersion::Xcdr2)
            throw std::invalid_argument("unknown Minimal encoding version");
    }
    Result compare_nested(const TypeIdentifier& reader,const TypeIdentifier& writer,MinimalEncodingVersion encoding,
            MinimalProjectionPolicy policy,const MinimalEnumEvidenceCatalog& reader_enums,
            const MinimalEnumEvidenceCatalog& writer_enums) {
        nested_=true;encoding_=encoding;policy_=policy;
        reader_enums_=&reader_enums;writer_enums_=&writer_enums;
        return compare(reader,writer,0);
    }
    bool same_verified_identifier(const TypeIdentifier& reader,const TypeIdentifier& writer) {
        return verified_equivalence_ && MinimalEquivalence::equal_identifiers(reader,writer,steps_);
    }
    MinimalAssignability(const MinimalDependencies& rd,const MinimalComponents& rc,
            const MinimalDependencies& wd,const MinimalComponents& wc,std::size_t steps)
        :reader_(rd,rc,steps),writer_(wd,wc,steps),steps_(steps) {}
    void debit(std::size_t count=1) {
        if (count>steps_) throw std::length_error("Minimal assignability work limit");
        steps_-=count;
    }
    Validator::Resolved resolve(Validator& validator,const TypeIdentifier& id) {
        validator.steps_=steps_;
        const auto result=validator.resolve(id);
        steps_=validator.steps_;
        return result;
    }
    static std::optional<CollectionView> collection(const Validator::Resolved& v) {
        if (v.object) {
            if (const auto* s=std::get_if<MinimalSequenceType>(v.object)) return CollectionView{Kind::Sequence,&s->element};
            if (const auto* m=std::get_if<MinimalMapType>(v.object)) return CollectionView{Kind::Map,&m->element,&m->key};
            if (const auto* a=std::get_if<MinimalArrayType>(v.object)) return CollectionView{Kind::Array,&a->element,nullptr,&a->dimensions};
        } else if (const auto* c=std::get_if<TypeIdentifier::PlainCollection>(&v.id->value)) {
            const auto d=c->discriminator;
            if (d==0x80 || d==0x81) return CollectionView{Kind::Sequence,&c->children[0]};
            if (d==0x90 || d==0x91) return CollectionView{Kind::Array,&c->children[0],nullptr,&c->bounds};
            return CollectionView{Kind::Map,&c->children[0],&c->children[1]};
        }
        return {};
    }
    static Kind bitmask_holder(std::uint16_t bound) noexcept {
        return bound<=8?Kind::UInt8:bound<=16?Kind::UInt16:bound<=32?Kind::UInt32:Kind::UInt64;
    }
    static Result yes_no(bool v) noexcept {return v?Result::Assignable:Result::NotAssignable;}
    static Result combine(Result a,Result b) noexcept {
        if (a==Result::NotAssignable || b==Result::NotAssignable) return Result::NotAssignable;
        if (a==Result::Indeterminate || b==Result::Indeterminate) return Result::Indeterminate;
        return Result::Assignable;
    }
    const MinimalEnumEvidence* enum_evidence(const Validator::Resolved& v,const MinimalEnumEvidenceCatalog* catalog) {
        debit();
        if (!catalog) return nullptr;
        const auto* h=std::get_if<MinimalHash>(&v.id->value);
        if (!h) return nullptr;
        const auto i=catalog->find(h->bytes);
        if (i==catalog->end()) return nullptr;
        const auto ext=i->second.extensibility;
        if (ext!=detail::Extensibility::Final && ext!=detail::Extensibility::Appendable)
            throw std::invalid_argument("invalid enum extensibility evidence");
        return &i->second;
    }
    Result enumeration(const Validator::Resolved& r,const Validator::Resolved& w,
            const MinimalEnumeratedType& re,const MinimalEnumeratedType& we) {
        const auto* a=enum_evidence(r,reader_enums_);
        const auto* b=enum_evidence(w,writer_enums_);
        if (!a || !b) return Result::Indeterminate;
        if (a->extensibility!=b->extensibility) return Result::NotAssignable;
        const bool ignore=a->ignore_literal_names && b->ignore_literal_names;
        const bool final=a->extensibility==detail::Extensibility::Final;
        if (final && re.literals.size()!=we.literals.size()) return Result::NotAssignable;
        debit(re.literals.size());debit(we.literals.size());
        if (!ignore) {
            std::map<detail::NameHash,std::int32_t> names;
            std::set<detail::NameHash> writer_names;
            for (const auto& l:re.literals)
                if (!names.emplace(l.name_hash,l.value).second) return Result::Indeterminate;
            for (const auto& l:we.literals) {
                if (!writer_names.insert(l.name_hash).second) return Result::Indeterminate;
                const auto i=names.find(l.name_hash);
                // Different values under a compact name hash may be a collision.
                if (i!=names.end() && i->second!=l.value) return Result::Indeterminate;
            }
        }
        auto i=re.literals.begin(),j=we.literals.begin();
        while (i!=re.literals.end() && j!=we.literals.end()) {
            debit();
            if (i->value<j->value) {if (final) return Result::NotAssignable;++i;continue;}
            if (j->value<i->value) {if (final) return Result::NotAssignable;++j;continue;}
            if (!ignore && i->name_hash!=j->name_hash) return Result::NotAssignable;
            ++i;++j;
        }
        return yes_no(!final || (i==re.literals.end() && j==we.literals.end()));
    }
    bool delimited(const TypeIdentifier& writer,std::size_t depth) {
        if (depth>64) return false;
        debit();const auto w=resolve(writer_,writer);
        if (std::holds_alternative<Kind>(w.id->value) || std::holds_alternative<StringIdentifier>(w.id->value)) return true;
        if (w.object) {
            if (std::holds_alternative<MinimalBitmaskType>(*w.object) || std::holds_alternative<MinimalEnumeratedType>(*w.object)) return true;
            const auto ext=[&]() -> std::uint16_t {
                if (const auto* v=std::get_if<MinimalStructType>(w.object)) return v->flags;
                if (const auto* v=std::get_if<MinimalUnionType>(w.object)) return v->flags;
                return 0;
            }();
            if (ext) return ext==4 || (ext==2 && encoding_==MinimalEncodingVersion::Xcdr2);
        }
        const auto c=collection(w);
        return c && delimited(*c->element,depth+1) && (!c->key || delimited(*c->key,depth+1));
    }
    Result strong(const TypeIdentifier& r,const TypeIdentifier& w,std::size_t depth) {
        if (depth<=64 && same_verified_identifier(r,w)) return Result::Assignable;
        const auto result=compare(r,w,depth);
        if (result!=Result::Assignable || !nested_) return result;
        // A non-delimited writer might still be equivalent; do not guess.
        return delimited(w,depth)?result:Result::Indeterminate;
    }
    Result compare(const TypeIdentifier& reader,const TypeIdentifier& writer,std::size_t depth,View view=View::Normal) {
        if (depth>64) {
            if (nested_) return Result::Indeterminate;
            throw std::length_error("Minimal assignability depth limit");
        }
        debit();
        const auto r=resolve(reader_,reader),w=resolve(writer_,writer);
        if (view==View::Normal && (!r.object || !std::holds_alternative<MinimalAnnotationType>(*r.object)) &&
            same_verified_identifier(reader,writer)) return Result::Assignable;
        const auto* rp=std::get_if<Kind>(&r.id->value);
        const auto* wp=std::get_if<Kind>(&w.id->value);
        const auto* rs=std::get_if<StringIdentifier>(&r.id->value);
        const auto* ws=std::get_if<StringIdentifier>(&w.id->value);
        const auto* rb=r.object?std::get_if<MinimalBitmaskType>(r.object):nullptr;
        const auto* wb=w.object?std::get_if<MinimalBitmaskType>(w.object):nullptr;
        const auto rc=collection(r),wc=collection(w);
        if (nested_) {
            const auto* rstruct=r.object?std::get_if<MinimalStructType>(r.object):nullptr;
            const auto* wstruct=w.object?std::get_if<MinimalStructType>(w.object):nullptr;
            const auto* runion=r.object?std::get_if<MinimalUnionType>(r.object):nullptr;
            const auto* wunion=w.object?std::get_if<MinimalUnionType>(w.object):nullptr;
            if ((rstruct && wstruct) || (runion && wunion)) {
                debit(active_.size());
                for (const auto& a:active_)
                    if (a.reader==r.object && a.writer==w.object && a.view==view) return Result::Indeterminate;
                active_.push_back({r.object,w.object,view});
                struct Pop {std::vector<ActivePair>& active;~Pop(){active.pop_back();}} pop{active_};
                if (rstruct) return structure(*rstruct,*wstruct,policy_,depth,view);
                return union_type(*runion,*wunion,policy_,depth,view);
            }
            if (rstruct || wstruct || runion || wunion) return Result::NotAssignable;
        }
        if (nested_) {
            const auto* re=r.object?std::get_if<MinimalEnumeratedType>(r.object):nullptr;
            const auto* we=w.object?std::get_if<MinimalEnumeratedType>(w.object):nullptr;
            if (re && we) return enumeration(r,w,*re,*we);
        }
        // Unwitnessed enum, bitset and annotation remain conservative.
        if (!(rp || rs || rb || rc) || !(wp || ws || wb || wc)) return Result::Indeterminate;
        if (rp && wp) return yes_no(*rp==*wp);
        if (rs && ws) return yes_no((rs->discriminator<=0x71)==(ws->discriminator<=0x71));
        if (rb && wb) return yes_no(rb->bit_bound==wb->bit_bound);
        if (rp && wb) return yes_no(*rp==bitmask_holder(wb->bit_bound));
        if (rb && wp) return yes_no(bitmask_holder(rb->bit_bound)==*wp);
        if (!rc || !wc || rc->kind!=wc->kind) return Result::NotAssignable;
        if (rc->kind==Kind::Array) {
            debit(rc->dimensions->size());debit(wc->dimensions->size());
            if (*rc->dimensions!=*wc->dimensions) return Result::NotAssignable;
        }
        // Tables 16–17 do not constrain string/sequence/map bounds here.
        const auto element=strong(*rc->element,*wc->element,depth+1);
        if (element==Result::NotAssignable || !rc->key) return element;
        return combine(element,strong(*rc->key,*wc->key,depth+1));
    }
    template<class Member> using MemberIndex=std::map<std::uint32_t,const Member*>;
    template<class Member> MemberIndex<Member> index(const std::vector<const Member*>& members) {
        MemberIndex<Member> result;
        debit(members.size());
        for (const auto* m:members) result.emplace(m->id,m);
        return result;
    }
    template<class Member> Result names(const MemberIndex<Member>& r,const MemberIndex<Member>& w) {
        // NameHash is a compact observation, not proof of unique IDL names.
        std::map<detail::NameHash,std::uint32_t> hashes;
        Result result=Result::Assignable;
        for (const auto& e:r) {
            debit();
            if (!hashes.emplace(e.second->name_hash,e.first).second) result=Result::Indeterminate;
        }
        std::set<detail::NameHash> writer_names;
        for (const auto& e:w) {
            debit();
            const auto i=r.find(e.first);
            if (i!=r.end() && i->second->name_hash!=e.second->name_hash) return Result::NotAssignable;
            const auto h=hashes.find(e.second->name_hash);
            if ((h!=hashes.end() && h->second!=e.first) || !writer_names.insert(e.second->name_hash).second)
                result=Result::Indeterminate;
        }
        return result;
    }
    std::vector<const MinimalStructMember*> flatten(Validator& validator,const MinimalStructType& root) {
        std::vector<const MinimalStructType*> chain;
        auto current=&root;
        for (;;) {
            debit();chain.push_back(current);
            const auto* k=std::get_if<Kind>(&current->base.value);
            if (k && *k==Kind::None) break;
            // Base kind and cycle were already checked by validate_objects.
            const auto base=resolve(validator,current->base);
            current=&std::get<MinimalStructType>(*base.object);
        }
        std::vector<const MinimalStructMember*> result;
        for (auto i=chain.rbegin();i!=chain.rend();++i) {
            debit((*i)->members.size());
            for (const auto& m:(*i)->members) result.push_back(&m);
        }
        return result;
    }
    static std::uint16_t viewed_flags(const MinimalStructMember& m,View view) noexcept {
        if (view==View::KeyErased) return static_cast<std::uint16_t>(m.flags&~0x20u);
        if (view==View::KeyHolder) return static_cast<std::uint16_t>(m.flags|0x20u);
        return m.flags;
    }
    static bool required(const MinimalStructMember& m,View view) noexcept {
        const auto flags=viewed_flags(m,view);
        return (flags&0x20u) || ((flags&0x10u) && !(flags&8u));
    }
    void filter_holder(std::vector<const MinimalStructMember*>& members,View view) {
        if (view!=View::KeyHolder) return;
        debit(members.size());
        if (std::any_of(members.begin(),members.end(),[](const auto* m){return (m->flags&0x20u)!=0;})) {
            debit(members.size());
            members.erase(std::remove_if(members.begin(),members.end(),[](const auto* m){return !(m->flags&0x20u);}),members.end());
        }
    }
    static std::optional<std::uint32_t> length_bound(const Validator::Resolved& v) {
        if (const auto* s=std::get_if<StringIdentifier>(&v.id->value)) return s->bound;
        if (v.object) {
            if (const auto* s=std::get_if<MinimalSequenceType>(v.object)) return s->bound;
            if (const auto* m=std::get_if<MinimalMapType>(v.object)) return m->bound;
        } else if (const auto* c=std::get_if<TypeIdentifier::PlainCollection>(&v.id->value)) {
            if (c->discriminator==0x80 || c->discriminator==0x81 || c->discriminator==0xa0 || c->discriminator==0xa1)
                return c->bounds[0];
        }
        return {};
    }
    Result key_bounds(const TypeIdentifier& r,const TypeIdentifier& w) {
        const auto reader=resolve(reader_,r),writer=resolve(writer_,w);
        if (nested_ && writer.object) {
            if (const auto* we=std::get_if<MinimalEnumeratedType>(writer.object)) {
                const auto* re=reader.object?std::get_if<MinimalEnumeratedType>(reader.object):nullptr;
                if (!re) return Result::Indeterminate;
                // Table 19 additionally requires every writer key literal.
                debit(re->literals.size());debit(we->literals.size());
                auto i=re->literals.begin();
                Result result=Result::Assignable;
                for (const auto& l:we->literals) {
                    while (i!=re->literals.end() && i->value<l.value) ++i;
                    if (i==re->literals.end() || i->value!=l.value) return Result::NotAssignable;
                    // The meaning of literal identity with ignored names is
                    // not inferred from the numeric value alone for keys.
                    if (i->name_hash!=l.name_hash) result=Result::Indeterminate;
                }
                return result;
            }
        }
        const auto wb=length_bound(writer);
        if (!wb) return Result::Assignable; // other supported leaves have no length rule
        const auto rb=length_bound(reader);
        if (!rb) return Result::Indeterminate;
        return yes_no(*rb==0 || (*wb!=0 && *rb>=*wb));
    }
    Result structure(const MinimalStructType& reader,const MinimalStructType& writer,MinimalProjectionPolicy policy,
            std::size_t depth=0,View view=View::Normal) {
        if (reader.flags!=writer.flags) return Result::NotAssignable;
        auto r=flatten(reader_,reader),w=flatten(writer_,writer);
        filter_holder(r,view);filter_holder(w,view);
        const auto ri=index(r),wi=index(w);
        auto result=names(ri,wi);
        if (result==Result::NotAssignable) return result;
        if (reader.flags==1 && r.size()!=w.size()) return Result::NotAssignable;
        bool common=false;
        for (const auto& e:ri) {
            debit();
            if (wi.find(e.first)==wi.end() && (required(*e.second,view) || reader.flags==1)) return Result::NotAssignable;
        }
        for (const auto& e:wi) {
            debit();const auto i=ri.find(e.first);
            if (i==ri.end()) {
                if (required(*e.second,view) || reader.flags==1) return Result::NotAssignable;
                continue;
            }
            common=true;
            const auto& rm=*i->second;const auto& wm=*e.second;
            const auto member=compare(rm.type,wm.type,depth+1,View::KeyErased);
            result=combine(result,member);
            if (result==Result::NotAssignable) return result;
            if ((viewed_flags(wm,view)&0x20u) && (member==Result::Assignable || (nested_ && member!=Result::NotAssignable))) {
                result=combine(result,key_bounds(rm.type,wm.type));
                if (nested_) {
                    const auto wt=resolve(writer_,wm.type);
                    if (wt.object && std::holds_alternative<MinimalStructType>(*wt.object))
                        result=combine(result,compare(rm.type,wm.type,depth+1,View::KeyHolder));
                    if (wt.object && std::holds_alternative<MinimalUnionType>(*wt.object)) {
                        const auto rt=resolve(reader_,rm.type);
                        const auto* ru=rt.object?std::get_if<MinimalUnionType>(rt.object):nullptr;
                        if (!ru) return Result::NotAssignable;
                        result=combine(result,compare(rm.type,wm.type,depth+1,View::KeyHolder));
                        if (result!=Result::NotAssignable)
                            result=combine(result,union_key_coverage(*ru,std::get<MinimalUnionType>(*wt.object),depth+1));
                    }
                }
            }
            if (result==Result::NotAssignable) return result;
        }
        if (!common) return Result::NotAssignable;
        if (reader.flags!=4) {
            if (policy.order!=MinimalMemberOrder::DeclarationOrder) return Result::Indeterminate;
            const auto count=(std::min)(r.size(),w.size());debit(count);
            for (std::size_t i=0;i<count;++i) {
                if (r[i]->id!=w[i]->id || ((r[i]->flags^w[i]->flags)&8u)) return Result::NotAssignable;
                if (nested_) result=combine(result,strong(r[i]->type,w[i]->type,depth+1));
            }
        }
        return result;
    }
    struct UnionIndex {
        std::vector<const MinimalUnionMember*> members;
        std::map<std::int32_t,const MinimalUnionMember*> labels;
        const MinimalUnionMember* fallback=nullptr;
        const MinimalUnionMember* select(std::int32_t value) const {
            const auto i=labels.find(value);return i==labels.end()?fallback:i->second;
        }
    };
    UnionIndex branches(const MinimalUnionType& v) {
        UnionIndex result;
        debit(v.members.size());
        for (const auto& m:v.members) {
            result.members.push_back(&m);
            if (m.flags&0x40u) result.fallback=&m;
            debit(m.labels.size());
            for (const auto label:m.labels) result.labels.emplace(label,&m);
        }
        return result;
    }
    // Table 19: every writer discriminator selecting a branch must select
    // a reader branch whose KeyHolder is assignable. Partition the primitive
    // domain by the union of explicit labels and one residual default region.
    // No iteration over the potentially 64-bit discriminator domain.
    Result union_key_coverage(const MinimalUnionType& reader,const MinimalUnionType& writer,std::size_t depth) {
        if (depth>64 || policy_.flags!=MinimalMemberFlags::NamedBits) return Result::Indeterminate;
        const auto rd=resolve(reader_,reader.discriminator),wd=resolve(writer_,writer.discriminator);
        const auto* rk=std::get_if<Kind>(&rd.id->value);
        const auto* wk=std::get_if<Kind>(&wd.id->value);
        // Enum discriminator evolution requires source extensibility/name
        // evidence that the current Minimal DTO does not preserve.
        if (!rk || !wk) return Result::Indeterminate;
        if (*rk!=*wk) return Result::NotAssignable;
        const auto domain=detail::DiscriminatorDomain::primitive(*wk);
        const auto r=branches(reader),w=branches(writer);
        Result result=Result::Assignable;
        std::set<std::pair<std::uint32_t,std::uint32_t>> compared;
        const auto pair=[&](const MinimalUnionMember* rm,const MinimalUnionMember* wm) {
            debit();
            if (!wm) return;
            if (!rm) {result=Result::NotAssignable;return;}
            if (compared.emplace(rm->id,wm->id).second)
                result=combine(result,compare(rm->type,wm->type,depth+1,View::KeyHolder));
        };
        std::size_t distinct=w.labels.size();
        for (const auto& e:w.labels) {
            pair(r.select(e.first),e.second);
            if (result==Result::NotAssignable) return result;
        }
        for (const auto& e:r.labels) {
            debit();
            if (w.labels.count(e.first)) continue;
            ++distinct;
            pair(e.second,w.fallback);
            if (result==Result::NotAssignable) return result;
        }
        if (!domain.all_values_covered(distinct)) pair(r.fallback,w.fallback);
        return result;
    }
    Result union_type(const MinimalUnionType& reader,const MinimalUnionType& writer,MinimalProjectionPolicy policy,
            std::size_t depth=0,View view=View::Normal) {
        if (view==View::KeyHolder) {
            // §7.2.2.4.7: if the discriminator is key, remove all branches;
            // otherwise the union holder is the original union.
            const bool rk=(reader.discriminator_flags&0x20u)!=0;
            const bool wk=(writer.discriminator_flags&0x20u)!=0;
            if (rk!=wk || reader.flags!=writer.flags) return Result::NotAssignable;
            if (rk) return strong(reader.discriminator,writer.discriminator,depth+1);
        }
        if (reader.flags!=writer.flags || (view!=View::KeyErased && ((reader.discriminator_flags^writer.discriminator_flags)&0x20u)))
            return Result::NotAssignable;
        auto result=strong(reader.discriminator,writer.discriminator,depth+1);
        if (result==Result::NotAssignable) return result;
        // Only the named-bit policy retains the default designation even
        // when the branch also has explicit labels.
        if (policy.flags!=MinimalMemberFlags::NamedBits) return Result::Indeterminate;
        const auto r=branches(reader),w=branches(writer);
        result=combine(result,names(index(r.members),index(w.members)));
        if (result==Result::NotAssignable) return result;
        bool common=false;
        std::set<std::pair<std::uint32_t,std::uint32_t>> compared;
        const auto pair=[&](const MinimalUnionMember* rm,const MinimalUnionMember* wm) {
            debit();
            if (rm && wm && compared.emplace(rm->id,wm->id).second)
                result=combine(result,compare(rm->type,wm->type,depth+1));
        };
        for (const auto& e:w.labels) {
            debit();const bool explicit_match=r.labels.count(e.first)!=0;
            common=common || explicit_match;
            if (reader.flags==1 && !explicit_match) return Result::NotAssignable;
            pair(r.select(e.first),e.second);
            if (result==Result::NotAssignable) return result;
        }
        for (const auto& e:r.labels) {
            debit();
            if (reader.flags==1 && !w.labels.count(e.first)) return Result::NotAssignable;
            pair(e.second,w.select(e.first));
            if (result==Result::NotAssignable) return result;
        }
        if (reader.flags==1 && bool(r.fallback)!=bool(w.fallback)) return Result::NotAssignable;
        if (reader.flags!=1 && !common) return Result::NotAssignable;
        pair(r.fallback,w.fallback);
        return result;
    }
    struct ActivePair {const MinimalTypeObject* reader;const MinimalTypeObject* writer;View view;};
    std::vector<ActivePair> active_;
    Validator reader_,writer_;
    std::size_t steps_;
    bool nested_=false;
    bool verified_equivalence_=false;
    MinimalEncodingVersion encoding_=MinimalEncodingVersion::Xcdr2;
    MinimalProjectionPolicy policy_={};
    const MinimalEnumEvidenceCatalog* reader_enums_=nullptr;
    const MinimalEnumEvidenceCatalog* writer_enums_=nullptr;
};
} // namespace dds::xtypes::type_object_preview
