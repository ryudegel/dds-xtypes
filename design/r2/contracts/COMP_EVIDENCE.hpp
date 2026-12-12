#pragma once
// R2 DESIGN ONLY: Remote evidence matching; not data execution
#include "COMP_NATIVE.hpp"
#include "SCHEMA_EVIDENCE.hpp"
namespace dds::xtypes::design_r2 {
Status check_evidence(const VerifiedTypeEvidence&, const TypeIdentifier&, const TypeRef&, const AssignabilityPolicy&, OperationBudget&, CompatibilityResult&) noexcept;
Status check_evidence_pair(const VerifiedTypeEvidence& target, const TypeIdentifier& target_id, const VerifiedTypeEvidence& source, const TypeIdentifier& source_id, const AssignabilityPolicy&, OperationBudget&, CompatibilityResult&) noexcept;
}
