// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "ScopeArena.hpp"
#include "TypeUsage.hpp"

namespace dds::xtypes::detail {
// Use the actual declaration scope, not a caller-supplied module mask.
// This is a declaration query; it does not infer constraints through the
// serialized member graph or select a DataRepresentation QoS policy.
inline RepresentationRestriction scoped_representation_restriction(
    const ScopedTypeModel& model, const SourceTypeRef& type,
    std::optional<RepresentationMask> declared = {}) {
    return {model.declaration_defaults(type).representations, declared};
}
// One derivation path for construction and consistency validation. Anonymous
// nodes have no source declaration and therefore no declaration usage policy.
inline TypeUsageMetadata expected_scoped_usage(const ScopedTypeModel& model, NodeId id,
    std::size_t& remaining) {
    auto context = model.declaration_usage_at(id, remaining);
    if (!context) return {};
    return {std::move(context->second.topic),
        {context->first.representations, context->second.representations}};
}
inline TypeUsageMetadata expected_scoped_usage(const ScopedTypeModel& model, NodeId id) {
    std::size_t remaining = 1000000;
    return expected_scoped_usage(model, id, remaining);
}
inline bool same_scoped_usage(const TypeUsageMetadata& lhs, const TypeUsageMetadata& rhs) {
    if (lhs.representations.enclosing != rhs.representations.enclosing ||
        lhs.representations.declared != rhs.representations.declared ||
        lhs.topic.has_value() != rhs.topic.has_value()) return false;
    return !lhs.topic || (lhs.topic->name == rhs.topic->name && lhs.topic->platform == rhs.topic->platform);
}
// Sparse omission is safe only for truly unrestricted, unannotated types.
inline TypeUsage::Ref build_scoped_type_usage_with_budget(const ScopedTypeModel& model,
    TypeUsageLimits limits, std::size_t& steps) {
    if (model.arena().size() > steps) throw std::length_error("source usage scan budget");
    TypeUsageBuilder builder(model.arena_ref(), limits);
    for (std::size_t i = 0; i < model.arena().size(); ++i) {
        const auto id = static_cast<NodeId>(i);
        const auto expected = expected_scoped_usage(model, id, steps);
        if (!same_scoped_usage(expected, {})) builder.add(id, expected);
    }
    return builder.freeze();
}
inline TypeUsage::Ref build_scoped_type_usage(const ScopedTypeModel& model,
    TypeUsageLimits limits = {}, std::size_t steps = 1000000) {
    return build_scoped_type_usage_with_budget(model,limits,steps);
}
// Compare provenance, not just the resulting bit mask. A missing sidecar is
// acceptable only if every declaration has default usage; imported/raw arena
// metadata may not silently replace explicit source declarations.
inline void validate_scoped_type_usage(const ScopedTypeModel& model,
    const TypeUsage::Ref& usage, std::size_t steps = 1000000) {
    if (usage && usage->arena().get() != model.arena_ref().get())
        throw std::invalid_argument("scoped usage arena mismatch");
    if (model.arena().size() > steps) throw std::length_error("source usage scan budget");
    const TypeUsageMetadata empty{};
    for (std::size_t i = 0; i < model.arena().size(); ++i) {
        const auto id = static_cast<NodeId>(i);
        if (!same_scoped_usage(expected_scoped_usage(model, id, steps), usage ? usage->at(id) : empty))
            throw std::invalid_argument("scoped usage declaration mismatch");
    }
}
} // namespace dds::xtypes::detail
