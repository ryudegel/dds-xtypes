#pragma once
// R2 DESIGN ONLY: Native TypeRef to wire-only view
#include "WIRE_SCHEMA.hpp"
#include "VIEW.hpp"
namespace dds::xtypes::design_r2 {
Status schema_from_type(const TypeRef&, OperationBudget&, WireSchema&) noexcept;
}
