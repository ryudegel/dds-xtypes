#pragma once
// R2 DESIGN ONLY: Existing transactional type construction and publication
#include "VIEW.hpp"
#include "MDL.hpp"
#include <dds/xtypes/detail/TypeGraphDraft.hpp>
#include <dds/xtypes/detail/TypeBuilderCore.hpp>
namespace dds::xtypes::design_r2 {
using detail::TypeArenaBuilder; using detail::TypeGraphDraft; using detail::TypeBuilderCore;
// Explicit owner-bound roots; preserve input order (duplicates share identity). Empty roots invalid.
// Validate all roots, build one reachable union, freeze and copy metadata once; publish vector only on success.
Status publish_draft(detail::TypeGraphDraft&, const std::vector<detail::TypeGraphDraft::Id>& roots, OperationBudget&, std::vector<TypeRef>&) noexcept;
// Insert or update only on the draft, never on published DeclarationMetadata.
Status set_collection_identity(detail::TypeGraphDraft&, const detail::TypeGraphDraft::Id&, const std::optional<std::string>& declared_name, CollectionIdentityRequirement, OperationBudget&) noexcept;
}
