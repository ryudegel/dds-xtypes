// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "BuiltinResolver.hpp"

namespace dds::xtypes::detail {
struct InheritedAggregate {
    std::optional<AggregateExt> ext;
    std::vector<std::uint32_t> ids;
};
// Walk already-defined declarations in the same builder. Forward references
// to the base are rejected here; other references may resolve at freeze.
// No mutation or borrowed references escape this function.
template<class Spec, class Arena>
inline InheritedAggregate collect_inherited_aggregate(const Arena& builder,
    std::optional<NodeId> base, std::size_t& steps,
    UnionIdPolicy policy = UnionIdPolicy::SeparateDiscriminator) {
    static_assert(std::is_same_v<Spec, StructSpec> || std::is_same_v<Spec, UnionSpec>);
    InheritedAggregate out;
    std::unordered_set<NodeId> seen;
    std::vector<const Spec*> chain;
    const auto debit = [&](std::size_t n) {
        if (n > steps) throw std::length_error("aggregate source resolution budget");
        steps -= n;
    };
    while (base) {
        debit(1);
        if (!seen.insert(*base).second) throw std::invalid_argument("source base cycle");
        const auto& type = builder.defined_at(*base);
        if (const auto* alias = std::get_if<AliasSpec>(&type)) { base = alias->base; continue; }
        const auto* spec = std::get_if<Spec>(&type);
        if (!spec) throw std::invalid_argument("incompatible source base kind");
        if (out.ext && *out.ext != spec->ext) throw std::invalid_argument("incompatible ancestor extensibility");
        out.ext = spec->ext;
        if constexpr (std::is_same_v<Spec, UnionSpec>) {
            if (spec->id_policy != policy) throw std::invalid_argument("incompatible ancestor union ID policy");
            debit(spec->branches.size());
            for (const auto& b : spec->branches)
                if (b.cases.is_default) throw std::invalid_argument("default in union ancestor");
        } else debit(spec->members.size());
        chain.push_back(spec);
        base = spec->base;
    }
    for (auto it = chain.rbegin(); it != chain.rend(); ++it) {
        if constexpr (std::is_same_v<Spec, UnionSpec>) {
            for (const auto& b : (*it)->branches) out.ids.push_back(b.id);
        } else {
            for (const auto& m : (*it)->members) out.ids.push_back(m.id);
        }
    }
    return out;
}
inline AggregateExt inherited_ext(const InheritedAggregate& inherited,
    const AggregateAnnotations& annotations, AggregateExt fallback) {
    if (inherited.ext && annotations.extensibility && *inherited.ext != *annotations.extensibility)
        throw std::invalid_argument("incompatible derived extensibility");
    return inherited.ext.value_or(fallback);
}
// Preferred source API: derive inherited IDs and omitted extensibility from
// the actual builder, and use its ID range policy. The older resolved-list
// overload remains available for callers that have already performed lowering.
template<class Arena>
inline StructSpec resolve_struct_from_arena(const Arena& builder, std::string name,
    std::optional<NodeId> base, const std::vector<StructMemberDeclaration>& members,
    const AggregateAnnotations& annotations = {}, ScopeDefaults scope = {},
    AggregateExt fallback = AggregateExt::Appendable, std::size_t steps = 1000000) {
    if (members.size() > steps) throw std::length_error("structure source resolution budget");
    steps -= members.size();
    const auto inherited = collect_inherited_aggregate<StructSpec>(builder, base, steps);
    return resolve_struct(std::move(name), base, inherited.ids, members, annotations, scope,
        builder.member_id_range(), inherited_ext(inherited, annotations, fallback));
}
inline StructSpec resolve_struct(const TypeArenaBuilder& builder, std::string name,
    std::optional<NodeId> base, const std::vector<StructMemberDeclaration>& members,
    const AggregateAnnotations& annotations = {}, ScopeDefaults scope = {},
    AggregateExt fallback = AggregateExt::Appendable, std::size_t steps = 1000000) {
    return resolve_struct_from_arena(builder, std::move(name), base, members, annotations, scope, fallback, steps);
}
struct UnionBranchDeclaration {
    std::string name;
    NodeId type;
    UnionCaseLabels cases;
    std::optional<std::uint32_t> id = {};
    AnnotationSetting<std::string> hashid = {};
    AnnotationSetting<bool> external = {};
    AnnotationSetting<TryConstruct> try_construct = {};
};
struct DiscriminatorAnnotations {
    AnnotationSetting<bool> key;
    AnnotationSetting<TryConstruct> try_construct;
};
// Source lowering only. The existing arena freeze remains authoritative for
// discriminator domain, labels, inherited names, references and graph validity.
template<class Arena>
inline UnionSpec resolve_union_from_arena(const Arena& builder, UnionIdPolicy policy,
    std::string name, NodeId discriminator, std::optional<NodeId> base,
    const std::vector<UnionBranchDeclaration>& branches,
    const AggregateAnnotations& annotations = {}, const DiscriminatorAnnotations& disc = {},
    ScopeDefaults scope = {}, AggregateExt fallback = AggregateExt::Appendable,
    std::size_t steps = 1000000) {
    if (!valid_complete_name(name) || branches.empty()) throw std::invalid_argument("invalid union declaration");
    if (branches.size() > steps) throw std::length_error("union source resolution budget");
    steps -= branches.size();
    for (const auto& branch : branches) {
        if (branch.cases.labels.size() > steps) throw std::length_error("union source label budget");
        steps -= branch.cases.labels.size();
    }
    const auto inherited = collect_inherited_aggregate<UnionSpec>(builder, base, steps, policy);
    const auto a = resolve_aggregate_annotations(annotations, scope, inherited_ext(inherited, annotations, fallback));
    const bool key = disc.key.resolve(false, true);
    if (base && key) throw std::invalid_argument("derived union declares key");
    const auto action = disc.try_construct.resolve(TryConstruct::Discard, TryConstruct::UseDefault);
    validate_try_construct(action);
    if (action == TryConstruct::Trim) throw std::invalid_argument("trim on union discriminator");
    std::vector<MemberIdInput> inputs;
    inputs.reserve(branches.size());
    for (const auto& branch : branches) {
        std::optional<std::string> hash;
        if (branch.hashid.present()) hash = branch.hashid.argument().value_or(std::string{});
        inputs.push_back({branch.name, branch.id, std::move(hash)});
    }
    const auto ids = assign_union_branch_ids(policy, a.autoid, inherited.ids, inputs, builder.member_id_range());
    UnionSpec result{std::move(name), a.ext, discriminator, {}, key, a.nested, a.autoid, action, base, policy};
    result.branches.reserve(branches.size());
    for (std::size_t i = 0; i < branches.size(); ++i) {
        const auto& branch = branches[i];
        const auto flags = resolve_collection_flags(branch.try_construct, branch.external);
        result.branches.push_back({ids[i], branch.name, branch.type, branch.cases,
                                   flags.external, false, flags.try_construct});
    }
    return result;
}
inline UnionSpec resolve_union(const TypeArenaBuilder& builder, UnionIdPolicy policy,
    std::string name, NodeId discriminator, std::optional<NodeId> base,
    const std::vector<UnionBranchDeclaration>& branches,
    const AggregateAnnotations& annotations = {}, const DiscriminatorAnnotations& disc = {},
    ScopeDefaults scope = {}, AggregateExt fallback = AggregateExt::Appendable,
    std::size_t steps = 1000000) {
    return resolve_union_from_arena(builder, policy, std::move(name), discriminator, base, branches,
        annotations, disc, scope, fallback, steps);
}
} // namespace dds::xtypes::detail
