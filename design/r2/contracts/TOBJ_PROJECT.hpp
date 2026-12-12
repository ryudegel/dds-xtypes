#pragma once
// R2 DESIGN ONLY: Native projection without builder
#include "TOBJ_DTO.hpp"
#include "VIEW.hpp"
#include "TYPEID.hpp"
namespace dds::xtypes::design_r2 {
Status project_objects(const TypeRef&, EquivalenceSelection, const IdentityPolicy&, OperationBudget&, ObjectGraph&) noexcept;
Status plan_identity(const ObjectGraph&, EquivalenceSelection, OperationBudget&, IdentityPlan&) noexcept;
}
