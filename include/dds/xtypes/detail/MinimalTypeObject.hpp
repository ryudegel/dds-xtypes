// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "NameValidation.hpp"
#include "TypeObjectDto.hpp"
#include "OperationBudget.hpp"
#include "BitsetLayout.hpp"
#include "WireAssignability.hpp"
#include <limits>
#include <set>
#include <utility>

namespace dds::xtypes::detail { class VerifiedTypeEvidence; }
namespace dds::xtypes::type_object_preview {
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
        require(!text.empty() && text.size()<=detail::max_name_bytes);debit(text.size());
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
            require(m.flags==0 && detail::valid_wire_bitfield(m.holder_type,m.bitcount) && m.position>=end);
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
                detail::AnnotationScalarConstant::validate_primitive(*k,m.default_value);
            } else if (const auto* s=std::get_if<StringIdentifier>(&m.type.value)) {
                const auto kind=s->discriminator<=0x71?Kind::String8:Kind::String16;
                require(m.value_kind==kind);detail::AnnotationScalarConstant::validate_string(kind,s->bound,m.default_value);
            } else {
                require(std::holds_alternative<CompleteHash>(m.type.value) || std::holds_alternative<CompleteComponentMemberId>(m.type.value));
                // Validate the discriminator/value pair even if the referenced type is unresolved.
                const auto value_kind=m.value_kind;
                if (detail::is_primitive(value_kind)) detail::AnnotationScalarConstant::validate_primitive(value_kind,m.default_value);
                else if (value_kind==Kind::String8 || value_kind==Kind::String16)
                    detail::AnnotationScalarConstant::validate_string(value_kind,128,m.default_value);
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
    friend class detail::VerifiedTypeEvidence;
    struct ReferenceObserver {
        virtual void reference(const EquivalenceHash*,const EquivalenceHash&,std::size_t&)=0;
    };
    ReferenceObserver* observer_=nullptr;
    const EquivalenceHash* current_=nullptr;
    std::size_t depth_limit_=65;
    friend class MinimalAssignability;
    friend class MinimalEquivalence;
    friend class MinimalXcdr2Wire;
    MinimalDependencyValidator(const MinimalDependencies& objects,const MinimalComponents& components,std::size_t steps,
            std::optional<MinimalProjectionPolicy> policy={},bool canonical_strings=false,bool require_aggregate_recursion=false)
        :objects_(objects),components_(components),steps_(steps),policy_(policy),canonical_strings_(canonical_strings),
         require_aggregate_recursion_(require_aggregate_recursion) {}
    static void require(bool ok) {
        if (!ok) throw std::invalid_argument("invalid Minimal dependency closure");
    }
    void debit(std::size_t count) {
        if (count>steps_) throw detail::ValidationStepsExceeded("Minimal dependency work limit");
        steps_-=count;
    }
    // True for a Minimal-dependent identifier, false for an EK_BOTH leaf.
    bool identifier(const TypeIdentifier& id,std::size_t depth,Edges* local,bool none=false,bool root=true) {
        if(depth>=depth_limit_ && observer_)throw detail::ValidationStepsExceeded("identity depth");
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
            if(observer_)observer_->reference(current_,h->bytes,steps_);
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
        detail::AnnotationScalarConstant::charge_value(p.default_value,steps_);
        if (const auto* k=std::get_if<Kind>(&resolved.id->value)) {
            require(detail::is_primitive(*k) && p.value_kind==*k);
            detail::AnnotationScalarConstant::validate_primitive(*k,p.default_value);
        } else if (const auto* s=std::get_if<StringIdentifier>(&resolved.id->value)) {
            require(s->discriminator>=0x70 && s->discriminator<=0x73);
            const auto kind=s->discriminator<=0x71?Kind::String8:Kind::String16;
            require(p.value_kind==kind);
            detail::AnnotationScalarConstant::validate_string(kind,s->bound,p.default_value);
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
                    require(m.flags==0 && detail::valid_wire_bitfield(m.holder_type,m.bitcount) && m.position>=end);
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
        const auto previous=object_states_.lower_bound(key);
        if (previous!=object_states_.end() && previous->first==key) {require(previous->second==State::Done);return;}
        const auto found=objects_.find(key);require(found!=objects_.end());
        debit(1);const auto active=object_states_.emplace_hint(previous,key,State::Active);
        // Recursive inserts into std::map do not invalidate this state iterator.
        const auto* parent=current_;current_=&found->first;
        object(found->second,depth,nullptr);active->second=State::Done;
        current_=parent;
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
        const auto previous=component_states_.lower_bound(key);
        if (previous!=component_states_.end() && previous->first==key) {require(previous->second==State::Done);return;}
        // Charge before allocating per-member graph storage; SCC traversal is iterative.
        debit(members.size());debit(members.size());
        const auto active=component_states_.emplace_hint(previous,key,State::Active);Edges local(key,members.size());
        for (std::size_t i=0;i<members.size();++i) {local.from=i;object(members[i],depth,&local);}
        connected(local.forward);connected(local.reverse);
        if (require_aggregate_recursion_) validate_aggregate_cycles(local,members);
        active->second=State::Done;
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
        return compare_identifiers(left,right,steps);
    }
private:
    friend class MinimalXcdr2Wire;
    friend class MinimalAssignability;
    // 일반 Minimal 식별자의 비교에 사용할 수 있는 형태인지 판정한다.
    // SCC 및 Complete 식별자는 이 경계에서 동등성 증거를 발급할 수 없다.
    static bool admits_identifier(const TypeIdentifier& id) noexcept {
        return std::holds_alternative<detail::Kind>(id.value) ||
            std::holds_alternative<StringIdentifier>(id.value) ||
            std::holds_alternative<MinimalHash>(id.value) ||
            std::holds_alternative<TypeIdentifier::PlainCollection>(id.value);
    }

    // 호출자는 형태와 깊이를 검사한다. 일반 해시는 양쪽 전체 의존성의 정규
    // 표현이 검증된 경우에만 전달한다. 비교는 재귀 전체에서 같은 steps를 차감한다.
    // 지원하지 않는 arm에는 Indeterminate를 반환하고 컬렉션으로 변환하지 않는다.
    static Result compare_identifiers(const TypeIdentifier& left,const TypeIdentifier& right,
            std::size_t& steps) {
        if (steps==0) throw std::length_error("Minimal equivalence work limit");
        --steps;
        if (!admits_identifier(left) || !admits_identifier(right)) return Result::Indeterminate;
        if (left.value.index()!=right.value.index()) return Result::NotEquivalent;
        const auto result=[](bool equal) { return equal?Result::Equivalent:Result::NotEquivalent; };
        if (const auto* kind=std::get_if<detail::Kind>(&left.value))
            return result(*kind==std::get<detail::Kind>(right.value));
        if (const auto* str=std::get_if<StringIdentifier>(&left.value)) {
            const auto& other=std::get<StringIdentifier>(right.value);
            return result(str->discriminator==other.discriminator && str->bound==other.bound);
        }
        if (const auto* hash=std::get_if<MinimalHash>(&left.value))
            return result(hash->bytes==std::get<MinimalHash>(right.value).bytes);
        using Collection=TypeIdentifier::PlainCollection;
        const auto* collection=std::get_if<Collection>(&left.value);
        const auto* other=std::get_if<Collection>(&right.value);
        if (!collection || !other) return Result::Indeterminate;
        if (collection->discriminator!=other->discriminator || collection->equivalence_kind!=other->equivalence_kind ||
            collection->element_flags!=other->element_flags || collection->key_flags!=other->key_flags ||
            collection->bounds!=other->bounds || collection->children.size()!=other->children.size())
            return Result::NotEquivalent;
        // 판정 가능한 자식 차이는 확정한다. 차이가 없더라도 미지원 자식이
        // 하나라도 있으면 동일하다는 증거가 생기지 않는다.
        auto comparison=Result::Equivalent;
        for (std::size_t i=0;i<collection->children.size();++i) {
            const auto child=compare_identifiers(collection->children[i],other->children[i],steps);
            if (child==Result::NotEquivalent) return child;
            if (child==Result::Indeterminate) comparison=child;
        }
        return comparison;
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
        return session.run(reader,writer,false,policy);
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
        return session.run(reader,writer,true,policy);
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
    friend class MinimalXcdr2Wire;
    static void validate_encoding(MinimalEncodingVersion encoding) {
        if (encoding!=MinimalEncodingVersion::Xcdr1 && encoding!=MinimalEncodingVersion::Xcdr2)
            throw std::invalid_argument("unknown Minimal encoding version");
    }
    Result compare_nested(const TypeIdentifier& reader,const TypeIdentifier& writer,MinimalEncodingVersion encoding,
            MinimalProjectionPolicy policy,const MinimalEnumEvidenceCatalog& reader_enums,
            const MinimalEnumEvidenceCatalog& writer_enums) {
        nested_=true;encoding_=encoding;
        reader_enums_=&reader_enums;writer_enums_=&writer_enums;
        return run(reader,writer,true,policy);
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
        const auto result=validator.resolve(id); // aliases do not mint identity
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
    using Engine=detail::WireAssignability;
    using Node=detail::WireSchemaNode;
    struct Graph {
        std::vector<Node> nodes;
        Engine::CompactInput evidence;
        std::map<const MinimalTypeObject*,std::uint32_t> indices;
    };
    template<class Bytes> static std::string opaque(const Bytes& bytes){
        return std::string(reinterpret_cast<const char*>(bytes.data()),bytes.size());
    }
    static detail::WireAggregateExt extension(std::uint16_t flags){
        using Ext=detail::WireAggregateExt;
        return flags==1?Ext::Final:flags==2?Ext::Appendable:Ext::Mutable;
    }
    static detail::TryConstruct action(std::uint16_t flags){
        using T=detail::TryConstruct;
        return (flags&3u)==1?T::Discard:(flags&3u)==2?T::UseDefault:T::Trim;
    }
    std::uint32_t project(Graph& graph,Validator& validator,const TypeIdentifier& id,
            const MinimalEnumEvidenceCatalog* enums,bool aggregate,std::size_t depth){
        if(depth>64 || graph.nodes.size()>=UINT32_MAX)throw std::length_error("Minimal graph limit");
        debit();
        const auto v=resolve(validator,id);
        const auto index=static_cast<std::uint32_t>(graph.nodes.size());
        if(v.object && (aggregate || std::holds_alternative<MinimalSequenceType>(*v.object) ||
            std::holds_alternative<MinimalArrayType>(*v.object) || std::holds_alternative<MinimalMapType>(*v.object))){
            auto inserted=graph.indices.emplace(v.object,index);
            if(!inserted.second)return inserted.first->second;
        }
        graph.nodes.emplace_back();
        graph.evidence.verified_ids.emplace_back();
        graph.evidence.collisions.push_back(false);
        Node node;
        const auto child=[&](const TypeIdentifier& ref){return project(graph,validator,ref,enums,nested_,depth+1);};
        std::set<detail::NameHash> names;
        const auto name=[&](const auto& member){
            debit();
            if(!names.insert(member.name_hash).second)graph.evidence.collisions[index]=true;
            return opaque(member.name_hash);
        };
        if(const auto* k=std::get_if<Kind>(&v.id->value))node.kind=*k;
        else if(const auto* str=std::get_if<StringIdentifier>(&v.id->value)){
            node.kind=str->discriminator<=0x71?Kind::String8:Kind::String16;node.bound=str->bound;
        }else if(const auto c=collection(v)){
            node.kind=c->kind;
            if(c->dimensions){debit(c->dimensions->size());node.dimensions=*c->dimensions;}
            else if(const auto* p=std::get_if<TypeIdentifier::PlainCollection>(&v.id->value))node.bound=p->bounds.at(0);
            else if(c->key)node.bound=std::get<MinimalMapType>(*v.object).bound;
            else node.bound=std::get<MinimalSequenceType>(*v.object).bound;
            node.element=child(*c->element);
            if(c->key)node.key=child(*c->key);
            const auto flags=[&](std::uint16_t f){return detail::WireCollectionFlags{bool(f&4u),action(f)};};
            if(const auto* p=std::get_if<TypeIdentifier::PlainCollection>(&v.id->value)){
                node.element_flags=flags(p->element_flags);
                if(c->key)node.key_flags=flags(p->key_flags);
            }else if(const auto* map=std::get_if<MinimalMapType>(v.object)){
                node.element_flags=flags(map->element_flags);node.key_flags=flags(map->key_flags);
            }else if(const auto* seq=std::get_if<MinimalSequenceType>(v.object))node.element_flags=flags(seq->element_flags);
            else node.element_flags=flags(std::get<MinimalArrayType>(*v.object).element_flags);
        }else if(v.object){
            if(const auto* mask=std::get_if<MinimalBitmaskType>(v.object)){
                node.kind=Kind::Bitmask;node.bit_bound=mask->bit_bound;
            }else if(const auto* enumeration=std::get_if<MinimalEnumeratedType>(v.object)){
                node.kind=Kind::Enum;node.bit_bound=enumeration->bit_bound;
                if(const auto* proof=enum_evidence(v,enums)){
                    node.enumerated_ext=proof->extensibility;node.enum_ignore_literal_names=proof->ignore_literal_names;
                }
                for(const auto& l:enumeration->literals)node.enumerated.push_back({l.value,l.flags,name(l)});
            }else if(aggregate){
                if(const auto* structure=std::get_if<MinimalStructType>(v.object)){
                    node.kind=Kind::Structure;node.extensibility=extension(structure->flags);
                    for(const auto* m:flatten(validator,*structure)){
                        const auto f=m->flags;
                        node.members.push_back({m->id,child(m->type),name(*m),bool(f&32u),bool(f&8u),
                            bool(f&4u),action(f),{},false,true,bool(f&16u)});
                    }
                }else if(const auto* u=std::get_if<MinimalUnionType>(v.object)){
                    node.kind=Kind::Union;node.extensibility=extension(u->flags);
                    node.discriminator=child(u->discriminator);node.discriminator_key=bool(u->discriminator_flags&32u);
                    for(const auto& m:u->members){
                        detail::WireAggregateMember branch{m.id,child(m.type),name(m),false,false,
                            bool(m.flags&4u),action(m.flags)};
                        branch.default_branch=bool(m.flags&64u);
                        debit(m.labels.size());
                        for(auto label:m.labels)branch.labels.push_back(static_cast<std::uint64_t>(label));
                        node.members.push_back(std::move(branch));
                    }
                }
            }
            if(verified_equivalence_ && node.kind!=Kind::None){
                if(const auto* h=std::get_if<MinimalHash>(&v.id->value))
                    graph.evidence.verified_ids[index]=opaque(h->bytes);
            }
        }
        graph.nodes[index]=std::move(node);
        return index;
    }
    Result run(const TypeIdentifier& reader,const TypeIdentifier& writer,bool aggregate,MinimalProjectionPolicy policy){
        Graph r,w;
        const auto ri=project(r,reader_,reader,reader_enums_,aggregate,0);
        const auto wi=project(w,writer_,writer,writer_enums_,aggregate,0);
        detail::OperationBudget budget({steps_,steps_,65,(std::numeric_limits<std::size_t>::max)()});
        std::optional<detail::RepresentationId> encoding;
        if(nested_)encoding=encoding_==MinimalEncodingVersion::Xcdr1?
            detail::RepresentationId::Xcdr1:detail::RepresentationId::Xcdr2;
        Engine comparison(r.nodes,w.nodes,budget,encoding,{},false);
        comparison.compact_r_=&r.evidence;comparison.compact_w_=&w.evidence;
        comparison.compact_order_=policy.order==MinimalMemberOrder::DeclarationOrder;
        comparison.compact_defaults_=policy.flags==MinimalMemberFlags::NamedBits;
        detail::WireAssignment decision;
        const auto st=comparison.node(ri,wi,0,decision);
        if(st==detail::Status::NoMemory)throw std::bad_alloc();
        if(st!=detail::Status::Ok)throw std::length_error("Minimal comparison limit");
        using Verdict=detail::WireAssignmentVerdict;
        return decision.verdict==Verdict::Assignable?Result::Assignable:
               decision.verdict==Verdict::NotAssignable?Result::NotAssignable:Result::Indeterminate;
    }
    Validator reader_,writer_;
    std::size_t steps_;
    bool nested_=false;
    bool verified_equivalence_=false;
    MinimalEncodingVersion encoding_=MinimalEncodingVersion::Xcdr2;
    const MinimalEnumEvidenceCatalog* reader_enums_=nullptr;
    const MinimalEnumEvidenceCatalog* writer_enums_=nullptr;
};
} // namespace dds::xtypes::type_object_preview
