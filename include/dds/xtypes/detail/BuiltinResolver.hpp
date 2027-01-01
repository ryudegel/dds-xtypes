// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "TypeArena.hpp"
#include "ScopeDefaults.hpp"

namespace dds::xtypes::detail {
struct AggregateAnnotations {
    // Frontend normalizes shortcuts to this field and diagnoses duplicates.
    std::optional<AggregateExt> extensibility;
    AnnotationSetting<AutoId> autoid;
    AnnotationSetting<bool> nested;
};
struct ResolvedAggregateAnnotations {
    AggregateExt ext;
    AutoId autoid;
    bool nested;
};
inline ResolvedAggregateAnnotations resolve_aggregate_annotations(const AggregateAnnotations& a,
    ScopeDefaults scope = {}, AggregateExt default_ext = AggregateExt::Appendable) {
    const auto ext = a.extensibility.value_or(default_ext);
    if (ext != AggregateExt::Final && ext != AggregateExt::Appendable && ext != AggregateExt::Mutable)
        throw std::invalid_argument("invalid extensibility");
    return {ext, resolve_autoid(a.autoid, scope.autoid), a.nested.resolve(scope.nested, true)};
}
inline CollectionFlags resolve_collection_flags(const AnnotationSetting<TryConstruct>& action = {},
                                                const AnnotationSetting<bool>& external = {}, CollectionFlags prior = {}) {
    const auto resolved = action.resolve(prior.try_construct, TryConstruct::UseDefault);
    validate_try_construct(resolved);
    return {resolved, external.resolve(prior.external, true)};
}
// Resolved builtin edits share source-lowering semantics. Omitted settings
// preserve an existing declaration; bare settings use IDL annotation defaults.
struct StructMemberAnnotations {
    AnnotationSetting<bool> key, optional, must_understand, external, non_serialized;
    AnnotationSetting<TryConstruct> try_construct;
};
inline void apply_struct_member_flags(StructMember& member,const StructMemberAnnotations& a,bool has_base) {
    const bool key=a.key.resolve(member.key,true);
    const bool optional=a.optional.resolve(member.optional,true);
    const bool non_serialized=a.non_serialized.resolve(member.non_serialized,true);
    const bool must_understand=a.must_understand.resolve(member.must_understand || key,true);
    if (key && (optional || non_serialized || !must_understand || has_base))
        throw std::invalid_argument("conflicting key annotation");
    const auto flags=resolve_collection_flags(a.try_construct,a.external,{member.try_construct,member.external});
    member.key=key;member.optional=optional;member.non_serialized=non_serialized;
    member.must_understand=must_understand;member.external=flags.external;member.try_construct=flags.try_construct;
}
struct StructMemberDeclaration {
    std::string name;
    NodeId type;
    std::optional<std::uint32_t> id;
    AnnotationSetting<std::string> hashid;
    AnnotationSetting<bool> key, optional, must_understand, external, non_serialized;
    AnnotationSetting<TryConstruct> try_construct;
};
// Resolved source declarations only. Caller supplies actual base-chain IDs in
// declaration order. TypeArena independently validates references, inheritance,
// collisions and key shape at freeze. No parser or wire projection here.
inline StructSpec resolve_struct(std::string name, std::optional<NodeId> base,
    const std::vector<std::uint32_t>& inherited_ids,
    const std::vector<StructMemberDeclaration>& members,
    const AggregateAnnotations& annotations = {}, ScopeDefaults scope = {},
    MemberIdRange range = MemberIdRange::StrictV13,
    AggregateExt default_ext = AggregateExt::Appendable) {
    if (!valid_complete_name(name) || (!base && !inherited_ids.empty()))
        throw std::invalid_argument("invalid structure declaration");
    const auto a = resolve_aggregate_annotations(annotations, scope, default_ext);
    std::vector<MemberIdInput> inputs;
    inputs.reserve(members.size());
    for (const auto& m : members) {
        std::optional<std::string> hash;
        if (m.hashid.present()) hash = m.hashid.argument().value_or(std::string{});
        inputs.push_back({m.name, m.id, std::move(hash)});
    }
    const auto ids = assign_member_ids(a.autoid, inherited_ids, inputs, range);
    StructSpec result{std::move(name), a.ext, base, {}, a.nested, a.autoid};
    result.members.reserve(members.size());
    for (std::size_t i = 0; i < members.size(); ++i) {
        const auto& m = members[i];
        StructMember member{ids[i],m.name,m.type};
        apply_struct_member_flags(member,{m.key,m.optional,m.must_understand,m.external,m.non_serialized,m.try_construct},bool(base));
        result.members.push_back(std::move(member));
    }
    return result;
}
} // namespace dds::xtypes::detail
