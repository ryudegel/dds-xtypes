#pragma once
// R2 DESIGN ONLY: Existing transactional type construction and publication
#include "VIEW.hpp"
#include "MDL.hpp"
#include <dds/xtypes/detail/TypeGraphDraft.hpp>
#include <dds/xtypes/detail/TypeBuilderCore.hpp>
namespace dds::xtypes::design_r2 {
using detail::TypeArenaBuilder; using detail::TypeGraphDraft; using detail::TypeBuilderCore;
Status publish_draft(detail::TypeGraphDraft&, OperationBudget&, std::vector<TypeRef>&) noexcept;
// Insert or update only on the draft, never on published DeclarationMetadata.
Status set_collection_identity(detail::TypeGraphDraft&, const CollectionDeclarationIdentity&, OperationBudget&) noexcept;
}
