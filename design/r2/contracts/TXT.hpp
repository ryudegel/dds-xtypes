#pragma once
// R2 DESIGN ONLY: Optional typed sample text exchange
#include "DAT.hpp"
namespace dds::xtypes::design_r2 {
enum class DataSyntax { Xml, Json };
Status read_text(DataSyntax, std::string_view, NativeData&, OperationBudget&) noexcept;
Status write_text(DataSyntax, const NativeData&, OperationBudget&, std::string&) noexcept;
}
