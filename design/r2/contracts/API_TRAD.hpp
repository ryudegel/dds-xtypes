#pragma once
// R2 DESIGN ONLY: Independent Traditional PSM; exact Annex C mapping gate open
#include "API_COMMON.hpp"
namespace dds::xtypes::design_r2 {
// Source candidates: audit/TRADITIONAL_SIGNATURES.tsv (182 records); R2.3 per-method overlay.
// Standalone owns its public reference/allocator/error ABI. Vendor ABI is not imported.
// Existing preview is preserved; standalone public ref/allocator/error mapping still needs exact normative validation.
struct TraditionalTypeReference { TypeRef native; };
struct TraditionalDataReference { BindingDataReference native; };
// Annex C methods delegate to API_COMMON/BLD_CORE/VIEW; no Modern dependency.
// Internal projection seams, not final _ptr/_var signatures. Do not expose native pointers.
Status project_traditional_type(const TypeRef&, OperationBudget&, TraditionalTypeReference&) noexcept;
Status project_traditional_data(const BindingDataReference&, OperationBudget&, TraditionalDataReference&) noexcept;
}
