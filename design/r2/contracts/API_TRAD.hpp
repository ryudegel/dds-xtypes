#pragma once
// R2 DESIGN ONLY: Independent Traditional PSM; exact Annex C mapping gate open
#include "API_COMMON.hpp"
namespace dds::xtypes::design_r2 {
// Public signature authority: audit/TRADITIONAL_SIGNATURES.tsv (182 records).
// Existing preview is preserved; actual DDS Core adapter binds public ref/allocator/error types.
struct TraditionalTypeReference { TypeRef native; };
struct TraditionalDataReference { BindingDataReference native; };
// Annex C methods delegate to API_COMMON/BLD_CORE/VIEW; no Modern dependency.
// Internal projection seams, not final _ptr/_var signatures. Do not expose native pointers.
Status project_traditional_type(const TypeRef&, OperationBudget&, TraditionalTypeReference&) noexcept;
Status project_traditional_data(const BindingDataReference&, OperationBudget&, TraditionalDataReference&) noexcept;
}
