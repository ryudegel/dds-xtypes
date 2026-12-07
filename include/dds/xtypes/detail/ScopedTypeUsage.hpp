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
} // namespace dds::xtypes::detail
