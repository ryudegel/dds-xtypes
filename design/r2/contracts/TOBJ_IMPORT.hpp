#pragma once
// R2 DESIGN ONLY: Verified Complete to native publication only
#include "TOBJ_DTO.hpp"
#include "TYPEID.hpp"
#include "BLD_CORE.hpp"
namespace dds::xtypes::design_r2 {
Status import_complete(const VerifiedTypeEvidence&, const TypeIdentifier&, OperationBudget&, TypeRef&) noexcept;
}
