#pragma once
// R2 DESIGN ONLY: Optional explicit interop, not required by either PSM
#include "API_TRAD.hpp"
#include "API_MODERN.hpp"
namespace dds::xtypes::design_r2 {
// Existing BindingInteropAccess retained: same immutable TypeRef provenance.
// Explicit projections only; no TypeObject import or byte serialization dependency.
}
