#pragma once
#include "DynamicData.hpp"
#include "KeyHash.hpp"

namespace dds::xtypes::draft {
// 동적 어댑터에만 DynamicData 접근이 필요하다.
Status calculate_dynamic_key_hash(const DynamicData&, KeyHash& out, Limits={});
} // namespace dds::xtypes::draft
