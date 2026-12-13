#pragma once
// R2 DESIGN ONLY: Remote evidence matching; not data execution
#include "COMP_NATIVE.hpp"
#include "SCHEMA_EVIDENCE.hpp"
namespace dds::xtypes::design_r2 {
// Each evidence role binds an exact root; references are call-local, never retained.
struct TargetEvidence { const VerifiedTypeEvidence& evidence; const TypeIdentifier& root; };
struct SourceEvidence { const VerifiedTypeEvidence& evidence; const TypeIdentifier& root; };
Status check_evidence(const TypeRef& target, SourceEvidence source, const CompatibilityContext&, OperationBudget&, CompatibilityResult&) noexcept;
Status check_evidence_pair(TargetEvidence target, SourceEvidence source, const CompatibilityContext&, OperationBudget&, CompatibilityResult&) noexcept;
}
