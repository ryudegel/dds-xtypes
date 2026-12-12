#pragma once
// R2 DESIGN ONLY: IDL adapter; no runtime dependency
#include "FRONT_SPI.hpp"
#include "BLD_SCOPE.hpp"
namespace dds::xtypes::design_r2 {
Status parse_idl(const SourceText&, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&) noexcept;
}
