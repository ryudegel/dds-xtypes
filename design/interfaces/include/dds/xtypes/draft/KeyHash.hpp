// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "Buffer.hpp"
#include "Model.hpp"

namespace dds::xtypes::draft {
using KeyHash = std::array<std::uint8_t,16>;

// 입력은 헤더 없는 PLAIN_CDR2 BE KeyHolder 바이트다. max_size가 비어
// 있으면 타입이 unbounded임이 확인되었다는 뜻이다. 크기를 알 수 없는
// 호출자는 이 단계에 진입하기 전에 오류를 반환한다.
Status finish_key_hash(ByteView, std::optional<std::size_t> max_size, KeyHash& out, Limits={});
} // namespace dds::xtypes::draft
