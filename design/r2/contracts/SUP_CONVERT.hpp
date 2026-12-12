#pragma once
// R2 DESIGN ONLY: Explicit static/dynamic bridge
#include "DAT.hpp"
#include "STAT.hpp"
#include "COMP_NATIVE.hpp"
#include "SCHEMA_NATIVE.hpp"
namespace dds::xtypes::design_r2 {
template<class T> Status to_native_data(const T&, NativeData&, OperationBudget&) noexcept;
template<class T> Status from_native_data(const NativeData&, T&, OperationBudget&) noexcept;
}
