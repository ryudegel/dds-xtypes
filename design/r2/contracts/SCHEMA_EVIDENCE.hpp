#pragma once
// R2 DESIGN ONLY: Verified remote evidence to wire-only view
#include "WIRE_SCHEMA.hpp"
#include "TYPEID.hpp"
namespace dds::xtypes::design_r2 {
Status schema_from_evidence(const VerifiedTypeEvidence&, const TypeIdentifier&, OperationBudget&, WireSchema&) noexcept;
}
