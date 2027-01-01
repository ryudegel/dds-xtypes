// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "DynamicData.hpp"
#include "KeyHash.hpp"

namespace dds::xtypes::draft {
// 동적 어댑터에만 DynamicData 접근이 필요하다.
Status calculate_dynamic_key_hash(const DynamicData&, KeyHash& out, Limits={});
} // namespace dds::xtypes::draft
