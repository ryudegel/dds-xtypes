#pragma once
// R2 DESIGN ONLY: Optional IDL type frontend; no mandatory core runtime dependency
#include "FRONT_SPI.hpp"
#include "BLD_SCOPE.hpp"
namespace dds::xtypes::design_r2 {
Status parse_idl(const SourceText&, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&) noexcept;
Status parse_idl(const SourceText&, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&, ParseFailure*) noexcept;
}
