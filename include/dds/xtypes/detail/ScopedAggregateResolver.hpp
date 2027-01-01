// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "ScopeArena.hpp"
#include "AggregateResolver.hpp"

namespace dds::xtypes::detail {
// Frontends supply existing resolved declarations plus provenance witnesses.
// Never infer ownership from a numeric NodeId, even when it happens to match.
template<class Declaration>
inline void validate_member_witnesses(const ScopeArenaBuilder& builder,
    const std::vector<Declaration>& declarations, const std::vector<SourceTypeRef>& types,
    std::size_t steps) {
    if (declarations.size() > steps) throw std::length_error("aggregate source resolution budget");
    if (declarations.size() != types.size()) throw std::invalid_argument("member witness count");
    for (std::size_t i = 0; i < types.size(); ++i)
        if (declarations[i].type != builder.local_id(types[i]))
            throw std::invalid_argument("member witness mismatch");
}
// Active source scope determines the canonical name and nearest module defaults.
// Inherited IDs/extensibility come from actual defined descriptors, never from
// a caller-supplied list. The existing checked definition remains authoritative
// for source completeness, exact graph dependencies and arena validation.
inline void define_scoped_struct(ScopeArenaBuilder& builder, const SourceTypeRef& type,
    const std::optional<SourceTypeRef>& base, const std::vector<StructMemberDeclaration>& members,
    const std::vector<SourceTypeRef>& member_types, const AggregateAnnotations& annotations = {},
    AggregateExt fallback = AggregateExt::Appendable, std::size_t steps = 1000000,
    const SourceDefinitionOptions& options = {}) {
    auto name = builder.active_aggregate_name(type, ScopeSymbolKind::Structure);
    const auto defaults = builder.current_defaults();
    const auto base_id = base ? std::optional<NodeId>{builder.local_id(*base)} : std::nullopt;
    validate_member_witnesses(builder, members, member_types, steps);
    auto spec = resolve_struct_from_arena(builder, std::move(name), base_id, members, annotations,
        defaults, fallback, steps);
    std::vector<SourceTypeRef> witnesses;
    const std::size_t prefix = base ? 1u : 0u;
    if (member_types.size() > witnesses.max_size() - prefix)
        throw std::length_error("struct witness count");
    witnesses.reserve(prefix + member_types.size());
    if (base) witnesses.push_back(*base);
    witnesses.insert(witnesses.end(), member_types.begin(), member_types.end());
    builder.define_node(type, std::move(spec), witnesses, options);
}
inline void define_scoped_union(ScopeArenaBuilder& builder, const SourceTypeRef& type,
    UnionIdPolicy policy, const SourceTypeRef& discriminator, const std::optional<SourceTypeRef>& base,
    const std::vector<UnionBranchDeclaration>& branches, const std::vector<SourceTypeRef>& branch_types,
    const AggregateAnnotations& annotations = {}, const DiscriminatorAnnotations& disc = {},
    AggregateExt fallback = AggregateExt::Appendable, std::size_t steps = 1000000,
    const SourceDefinitionOptions& options = {}) {
    auto name = builder.active_aggregate_name(type, ScopeSymbolKind::Union);
    const auto defaults = builder.current_defaults();
    const auto discriminator_id = builder.local_id(discriminator);
    const auto base_id = base ? std::optional<NodeId>{builder.local_id(*base)} : std::nullopt;
    validate_member_witnesses(builder, branches, branch_types, steps);
    auto spec = resolve_union_from_arena(builder, policy, std::move(name), discriminator_id, base_id,
        branches, annotations, disc, defaults, fallback, steps);
    std::vector<SourceTypeRef> witnesses;
    const std::size_t prefix = base ? 2u : 1u;
    if (branch_types.size() > witnesses.max_size() - prefix)
        throw std::length_error("union witness count");
    witnesses.reserve(prefix + branch_types.size());
    witnesses.push_back(discriminator);
    if (base) witnesses.push_back(*base);
    witnesses.insert(witnesses.end(), branch_types.begin(), branch_types.end());
    builder.define_node(type, std::move(spec), witnesses, options);
}
} // namespace dds::xtypes::detail
