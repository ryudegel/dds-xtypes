#pragma once
// R2 DESIGN ONLY: Explicit static/dynamic bridge
#include "DAT.hpp"
#include "STAT.hpp"
#include "COMP_NATIVE.hpp"
#include "SCHEMA_NATIVE.hpp"
namespace dds::xtypes::design_r2 {
// T must provide reviewed typed access/semantic metadata; no sizeof(T) or wire roundtrip.
// Same semantic type only in the first bridge; evolution requires an explicit separate conversion contract.
// from_native_data uses a private typed candidate and the reviewed StaticPublishTraits<T> preflight/publication; no partial target mutation.
template<class T> Status to_native_data(const T&, NativeData&, OperationBudget&) noexcept;
template<class T> Status from_native_data(const NativeData&, T&, OperationBudget&) noexcept;
}
