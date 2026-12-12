#pragma once
#include "AnnotationMemberInsertion.hpp"
#include "DescriptorProperties.hpp"

namespace dds::xtypes::detail {
// Read-only contextual assessment. No mutation, no public ReturnCode mapping,
// no assertion that graph-wide publication or add_member will succeed.
struct MemberInsertionPlan {
    DescriptorPropertyCheck status=DescriptorPropertyCheck::Invalid;
    std::optional<std::uint32_t> id;
    std::size_t local_index=0;
    std::size_t effective_index=0;
};
inline void debit_descriptor_context(std::size_t& steps,std::size_t n=1) {
    if (n>steps) throw std::length_error("descriptor context budget");
    steps-=n;
}
inline DescriptorPropertyCheck check_type_descriptor_context(const TypeDescriptorProperties& descriptor,
        std::size_t steps=1000000) {
    using C=DescriptorPropertyCheck;
    const auto local=descriptor.check_properties(steps);
    if (local==C::Invalid || descriptor.kind!=Kind::Map) return local;
    // Match the current arena-supported key subset, not every legal IDL key.
    switch (descriptor.key_element_type.kind(steps)) {
    case Kind::Int8:case Kind::UInt8:case Kind::Int16:case Kind::UInt16:
    case Kind::Int32:case Kind::UInt32:case Kind::Int64:case Kind::UInt64:
    case Kind::String8:case Kind::String16:return local;
    default:return C::Unsupported;
    }
}
// Shared, bounded planning for implicit enumerated values/positions. The
// caller supplies the current Enum owner (if already frozen); an empty
// transitional Enum still requires the existing prospective-reference check
// at transactional publication. No descriptor reference is invented here.
struct EnumeratedInsertionPlan {
    DescriptorPropertyCheck status=DescriptorPropertyCheck::Invalid;
    std::size_t index=0;
    std::int64_t value=0;
};
inline EnumeratedInsertionPlan plan_enumerated_insertion(const TypeSpec& spec,
        const MemberDescriptorProperties& candidate,std::size_t steps=3000000) {
    using C=DescriptorPropertyCheck;
    const auto kind=binding_kind(spec);
    if (kind!=Kind::Enum && kind!=Kind::Bitmask) return {C::Unsupported,0,0};
    const auto local=candidate.check_properties(kind,true,steps);
    if (local!=C::ValidSubset) return {local,0,0};
    if (candidate.default_value && !candidate.default_value->empty()) return {C::Unsupported,0,0};
    if (const auto* e=std::get_if<EnumSpec>(&spec)) {
        const auto index=(std::min)(std::size_t(candidate.index),e->literals.size());
        const auto value=index?std::int64_t(e->literals[index-1].value)+1:0;
        if (value>(std::numeric_limits<std::int32_t>::max)() ||
                !enum_fits_holder(e->bound,static_cast<std::int32_t>(value))) return {};
        for (const auto& member:e->literals) {
            debit_descriptor_context(steps);
            if (member.name==candidate.name || member.value==value) return {};
        }
        return {C::ValidSubset,index,value};
    }
    const auto& b=std::get<BitmaskSpec>(spec);
    const auto index=(std::min)(std::size_t(candidate.index),b.flags.size());
    const auto position=index?std::uint64_t(b.flags[index-1].position)+1:0;
    if (position>=b.bound || position>=64) return {};
    for (const auto& member:b.flags) {
        debit_descriptor_context(steps);
        if (member.name==candidate.name || member.position==position) return {};
    }
    return {C::ValidSubset,index,static_cast<std::int64_t>(position)};
}
inline MemberInsertionPlan assess_member_insertion(const TypeView& owner,const MemberDescriptorProperties& candidate,
        std::size_t steps=3000000) {
    using C=DescriptorPropertyCheck;
    // Table 55: alias insertion has the behavior of the resolved base.
    const auto root=owner.model_type().resolve_alias(steps);const auto kind=binding_kind(root.spec());
    if (kind==Kind::Annotation) {
        const auto local=candidate.check_properties(kind,true,steps);
        if (local!=C::ValidSubset) return {local,{},0,0};
        try {
            const auto plan=plan_annotation_member_insertion(std::get<AnnotationSpec>(root.spec()),
                candidate.name,candidate.id,candidate.index,steps);
            if (!plan) return {C::Unsupported,{},0,0};
            return {C::ValidSubset,plan->id,plan->index,plan->index};
        } catch (const std::invalid_argument&) {return {};}
    }
    if (kind==Kind::Enum || kind==Kind::Bitmask) {
        const auto plan=plan_enumerated_insertion(root.spec(),candidate,steps);
        if (plan.status!=C::ValidSubset) return {plan.status,{},0,0};
        if (kind==Kind::Enum && !same_resolved_declaration(candidate.type.type,root,steps)) return {};
        return {C::ValidSubset,{},plan.index,plan.index};
    }
    if (kind!=Kind::Structure && kind!=Kind::Union) return {C::Unsupported,{},0,0};
    const auto local=candidate.check_properties(kind,true,steps);
    if (local!=C::ValidSubset) return {local,{},0,0};
    const auto* structure=std::get_if<StructSpec>(&root.spec());
    const auto* union_type=std::get_if<UnionSpec>(&root.spec());
    const auto local_count=structure?structure->members.size():union_type->branches.size();
    const auto siblings=owner.get_all_members(steps);
    debit_descriptor_context(steps,siblings.size());
    const auto prefix=siblings.size()-local_count;
    const auto insertion=(std::min)(std::size_t(candidate.index),siblings.size());
    // Existing base declarations cannot be shifted by editing the derived type.
    if (insertion<prefix) return {C::Unsupported,{},0,0};
    const bool reserve_zero=union_type && union_type->id_policy==UnionIdPolicy::ReserveZero;
    if (union_type && ascii_iequals(candidate.name,"discriminator")) return {};
    if (candidate.id && reserve_zero && *candidate.id==0) return {};
    std::optional<std::uint32_t> largest;
    std::optional<DiscriminatorDomain> domain;
    std::unordered_set<std::uint64_t> proposed_labels;
    try {
        if (union_type) {
            const auto disc=root.related(union_type->discriminator).resolve_alias(steps);
            if (const auto* e=std::get_if<EnumSpec>(&disc.spec())) {
                debit_descriptor_context(steps,e->literals.size());
                domain=DiscriminatorDomain::enumeration(e->literals,e->literals.size());
            } else domain=DiscriminatorDomain::primitive(binding_kind(disc.spec()));
            for (auto label:candidate.label) {
                debit_descriptor_context(steps);
                proposed_labels.insert(domain->normalize(label));
            }
        }
        for (const auto& sibling:siblings) {
            const auto sid=sibling.get_id();
            if (!sid) throw std::logic_error("aggregate sibling without ID");
            if (candidate.id==sid || candidate.name==sibling.get_name()) return {};
            if (!largest || *sid>*largest) largest=sid;
            if (domain) {
                const auto declaring=sibling.declaring_type();
                const auto& branch=std::get<UnionSpec>(declaring.spec()).branches.at(sibling.site().index);
                if (candidate.default_label && branch.cases.is_default) return {};
                for (const auto& label:branch.cases.labels) {
                    debit_descriptor_context(steps);
                    if (proposed_labels.count(domain->normalize(label))) return {};
                }
            }
        }
    } catch (const std::invalid_argument&) {return {};}
    auto id=candidate.id;
    if (!id) {
        if (largest && *largest>=max_application_member_id) return {};
        id=largest?*largest+1u:(reserve_zero?1u:0u);
    }
    return {C::ValidSubset,id,insertion-prefix,insertion};
}
// Validate the projection of an existing frozen member. This is a contextual
// consistency check, not an add_member simulation or proof of all source
// annotations. Frozen arena construction has already validated sibling IDs,
// names, union labels, enum values and bit positions.
inline DescriptorPropertyCheck check_existing_member_descriptor(const MemberView& member,std::size_t steps=3000000) {
    using C=DescriptorPropertyCheck;
    const auto site=member.site().kind;
    if (site==AnnotationSiteKind::Bitfield || site==AnnotationSiteKind::Discriminator) return C::Unsupported;
    const auto owner=member.declaring_type();const auto kind=binding_kind(owner.spec());
    const auto descriptor=MemberDescriptorProperties::from(member,steps);
    const auto local=descriptor.check_properties(kind,false,steps);
    if (kind==Kind::Annotation && local==C::Unsupported && descriptor.type.type) {
        const auto& spec=std::get<AnnotationSpec>(owner.spec());
        const auto resolved=descriptor.type.type.resolve_alias(steps);
        if (representation_mask_parameter(spec.name,spec.parameters.size(),descriptor.name,resolved.spec()) &&
                descriptor.id && valid_member_id(*descriptor.id,MemberIdRange::StrictV13) && !descriptor.default_value &&
                descriptor.label.empty() && !descriptor.default_label && descriptor_identifier(descriptor.name,false)) return C::ValidSubset;
    }
    if (local!=C::ValidSubset) return local;
    if (kind==Kind::Enum && (!descriptor.type.type || !descriptor.type.type.same_snapshot(owner))) return C::Invalid;
    if (kind==Kind::Bitmask) {
        const auto& spec=std::get<BitmaskSpec>(owner.spec());
        if (member.site().index>=spec.flags.size() || spec.flags[member.site().index].position>=spec.bound) return C::Invalid;
    }
    return C::ValidSubset;
}
} // namespace dds::xtypes::detail
