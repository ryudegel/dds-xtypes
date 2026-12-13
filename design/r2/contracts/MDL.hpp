#pragma once
// R2 DESIGN ONLY: Existing immutable arena and declaration metadata
#include "FND_GRAPH.hpp"
#include "COMMON.hpp"
#include <dds/xtypes/detail/TypeArena.hpp>
#include <dds/xtypes/detail/DeclarationMetadata.hpp>
namespace dds::xtypes::design_r2 {
using detail::TypeArena; using detail::DeclarationMetadata;
enum class CollectionIdentityRequirement { InferFromSemantics, RequireTypeObject };
// Transient entry for validation/view only. Existing detail::CollectionDeclarationIdentity remains the immutable arena-bound sidecar authority; do not replace or duplicate it.
struct CollectionIdentityEntry {
    detail::NodeId node;
    std::optional<std::string> declared_name;
    CollectionIdentityRequirement requirement;
};
Status validate_collection_identities(const TypeArena&, const std::vector<CollectionIdentityEntry>&, OperationBudget&) noexcept;
}
