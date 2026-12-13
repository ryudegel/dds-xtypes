#pragma once
// R2 DESIGN ONLY: Optional explicit interop, not required by either PSM
#include "API_TRAD.hpp"
#include "API_MODERN.hpp"
namespace dds::xtypes::design_r2 {
// Existing BindingInteropAccess retained: same immutable TypeRef provenance.
// Explicit type projections only; no TypeObject import or byte serialization dependency.
// Nil maps to nil; nonnil retains the exact immutable native snapshot.
Status to_traditional(const ModernTypeDelegate&, OperationBudget&, TraditionalTypeReference&) noexcept;
Status to_modern(const TraditionalTypeReference&, OperationBudget&, ModernTypeDelegate&) noexcept;
// Cross-PSM mutable data/loan aliasing is not part of this extension.
}
