// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "KeyHash.hpp"
#include "StaticBinding.hpp"

namespace dds::xtypes::draft {
// 생성 코드가 typed access와 고정 dds-cdr Core를 통해 KeyHolder를 기록한다.
template<class T> struct StaticKeyHash {
    static Status calculate(const T&, KeyHash& out, Limits={});
};
} // namespace dds::xtypes::draft
