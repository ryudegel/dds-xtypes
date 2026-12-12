#pragma once
// R2 DESIGN ONLY: Existing immutable arena and declaration metadata
#include "FND_GRAPH.hpp"
#include "COMMON.hpp"
#include <dds/xtypes/detail/TypeArena.hpp>
#include <dds/xtypes/detail/DeclarationMetadata.hpp>
namespace dds::xtypes::design_r2 {
using detail::TypeArena; using detail::DeclarationMetadata;
enum class CollectionIdentityRequirement { InferFromSemantics, RequireTypeObject };
// Sparse arena-bound declaration sidecar; no duplicate shape or annotation authority.
struct CollectionDeclarationIdentity {
    detail::NodeId node;
    std::optional<std::string> declared_name;
    CollectionIdentityRequirement requirement;
};
Status validate_collection_identities(const TypeArena&, const std::vector<CollectionDeclarationIdentity>&, OperationBudget&) noexcept;
}
