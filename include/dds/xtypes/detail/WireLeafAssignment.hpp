// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once

#include "TypeMetadata.hpp"
#include <optional>

namespace dds::xtypes::detail {

constexpr bool wire_leaf_kind(Kind kind) noexcept {
    return is_primitive(kind) || kind==Kind::String8 || kind==Kind::String16;
}

// DDS-XTypes 1.3 Tables 15–16: 같은 primitive 종류 또는 같은 문자열 폭.
// 문자열의 개별 값 길이와 key bound 판정은 호출자가 별도로 수행한다.
constexpr std::optional<bool> wire_leaf_assignment(Kind target,Kind source) noexcept {
    if(!wire_leaf_kind(target) || !wire_leaf_kind(source))return std::nullopt;
    return target==source;
}

} // namespace dds::xtypes::detail
