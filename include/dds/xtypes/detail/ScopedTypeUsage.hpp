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
// Materialize the usage sidecar for this exact immutable source snapshot.
// Sparse omission is safe only for truly unrestricted, unannotated types.
inline TypeUsage::Ref build_scoped_type_usage(const ScopedTypeModel& model,
    TypeUsageLimits limits = {}, std::size_t steps = 1000000) {
    if (model.arena().size() > steps) throw std::length_error("source usage scan budget");
    TypeUsageBuilder builder(model.arena_ref(), limits);
    for (std::size_t i = 0; i < model.arena().size(); ++i) {
        const auto id = static_cast<NodeId>(i);
        const auto type = model.named_type_at(id);
        if (!type) continue;
        const auto& declared = model.declared_usage(*type);
        const auto restriction = scoped_representation_restriction(model, *type, declared.representations);
        if (!declared.empty() || restriction.enclosing != all_representations)
            builder.add(id, {declared.topic, restriction});
    }
    return builder.freeze();
}
} // namespace dds::xtypes::detail
