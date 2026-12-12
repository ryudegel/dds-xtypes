#pragma once
// R2 DESIGN ONLY: Existing read-only type handles; sample indices belong to DAT
#include "MDL.hpp"
#include <dds/xtypes/detail/TypeRef.hpp>
#include <dds/xtypes/detail/TypeView.hpp>
namespace dds::xtypes::design_r2 {
using detail::TypeRef; using detail::TypeView; using detail::MemberView;
using detail::Kind; using detail::NodeId;
Status collection_identity(const TypeRef&, OperationBudget&, std::optional<CollectionDeclarationIdentity>&) noexcept;
// Bare arena TypeRef remains supported; metadata-bearing TypeRef must share the same arena.
}
