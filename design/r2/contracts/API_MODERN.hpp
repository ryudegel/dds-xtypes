#pragma once
// R2 DESIGN ONLY: Independent Modern PSM; official archive audit open
#include "API_COMMON.hpp"
namespace dds::xtypes::design_r2 {
// Public source-level signature authority: audit/MODERN_SIGNATURES.ko.md.
// 2012 Reference/DELEGATE mapping is independent of Annex C.
struct ModernTypeDelegate { TypeRef native; };
struct ModernDataDelegate { BindingDataReference native; };
// 2012 value() wrappers use common typed access. Additional operations explicit extensions.
}
