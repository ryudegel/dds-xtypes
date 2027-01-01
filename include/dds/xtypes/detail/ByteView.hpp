// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <cstddef>
#include <cstdint>

namespace dds::xtypes::detail {
// 빌린 바이트 범위. 호출자는 동기 호출 전체에 걸쳐 실제 유효한 메모리를 제공한다.
// size=0은 nullptr 허용. native block과 CDR의 의미는 각 호출 계약에서 구분한다.
struct ByteView { const std::uint8_t* data; std::size_t size; };
struct MutableByteView { std::uint8_t* data; std::size_t size; };

// Windows/Linux의 flat address 공간에서 주소의 차이만 사용하여 wraparound를 방지한다.
// 임의 포인터의 실제 유효성은 증명하지 않으며, 유효한 호출자 범위가 선행조건이다.
inline bool byte_ranges_overlap(const void* a,std::size_t an,const void* b,std::size_t bn) noexcept {
    if (!an || !bn) return false;
    const auto x=reinterpret_cast<std::uintptr_t>(a);
    const auto y=reinterpret_cast<std::uintptr_t>(b);
    return x<=y?y-x<an:x-y<bn;
}
} // namespace dds::xtypes::detail
