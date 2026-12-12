#pragma once
// R2 DESIGN ONLY: Host code generator; shares semantic IR
#include "FRONT_SPI.hpp"
#include "IR.hpp"
#include "SCHEMA_NATIVE.hpp"
#include "TOBJ_PROJECT.hpp"
#include "TYPEID.hpp"
#include "CDR.hpp"
#include "SIZE.hpp"
namespace dds::xtypes::design_r2 {
enum class CppMapping { Traditional, Modern };
struct GeneratorOptions { CppMapping mapping; std::string namespace_prefix; IdentityPolicy identity; };
struct GeneratedFile { std::string path, text; };
Status generate_type(const TypeRef&, const GeneratorOptions&, OperationBudget&, std::vector<GeneratedFile>&) noexcept;
Status generate(const ModelDocument&, const GeneratorOptions&, OperationBudget&, std::vector<GeneratedFile>&) noexcept;
}
