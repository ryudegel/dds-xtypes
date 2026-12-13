#pragma once
// R2 DESIGN ONLY: DDS XML adapter; XSD/JSON optional profiles
#include "FRONT_SPI.hpp"
#include "BLD_SCOPE.hpp"
namespace dds::xtypes::design_r2 {
Status parse_xml(const SourceText&, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&) noexcept;
Status parse_xml(const SourceText&, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&, ParseFailure*) noexcept;
}
