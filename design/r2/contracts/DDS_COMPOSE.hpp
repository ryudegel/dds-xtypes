#pragma once
// R2 DESIGN ONLY: DDS product wiring; optional built-in types registration
#include "SUP_STATIC.hpp"
#include "SUP_DYNAMIC.hpp"
#include "MATCH.hpp"
#include "REGISTRY.hpp"
namespace dds::xtypes::design_r2 {
Status register_builtin_types(TypeRegistry&, OperationBudget&, std::vector<RegistrationToken>&) noexcept;
}
