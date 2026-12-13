#pragma once
// R2 DESIGN ONLY: Independent Modern PSM; official archive audit open
#include "API_COMMON.hpp"
namespace dds::xtypes::design_r2 {
// Historical source-level candidates: audit/MODERN_SIGNATURES.ko.md; R2.3 73-entry overlay.
// Standalone owns Reference/delegate and exception ABI; vendor ABI is not imported.
// 2012 Reference/DELEGATE mapping is independent of Annex C.
struct ModernTypeDelegate { TypeRef native; };
struct ModernDataDelegate { BindingDataReference native; };
// 2012 value() wrappers use common typed access. Additional operations explicit extensions.
// Delegate storage pins borrowed name/member/annotation views; exact standalone Reference ABI pending S05-A/B/C.
Status project_modern_type(const TypeRef&, OperationBudget&, ModernTypeDelegate&) noexcept;
Status project_modern_data(const BindingDataReference&, OperationBudget&, ModernDataDelegate&) noexcept;
}
