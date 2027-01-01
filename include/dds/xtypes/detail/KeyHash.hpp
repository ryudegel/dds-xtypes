// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "MemberId.hpp"
#include "ByteView.hpp"
#include "OperationBudget.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string_view>

namespace dds::xtypes::detail {
using KeyHash = std::array<std::uint8_t,16>;

inline Status digest_md5(ByteView bytes,OperationBudget& budget,Md5Digest& out) noexcept {
    if(bytes.size && !bytes.data)return Status::InvalidArgument;
    const auto st=budget.charge(1+bytes.size/64,0,bytes.size);
    if(st!=Status::Ok)return st;
    out=md5_digest(bytes.size?std::string_view(reinterpret_cast<const char*>(bytes.data),bytes.size):std::string_view{});
    return Status::Ok;
}

// nullopt는 증명된 unbounded만 뜻한다. Unknown proof는 호출자가 거부한다.
inline constexpr bool key_hash_uses_md5(std::optional<std::size_t> schema_max) noexcept {
    return !schema_max || *schema_max>KeyHash{}.size();
}

// DDS-XTypes 1.3 §7.6.8, pp.237–238, steps 5.1/5.2.
// canonical: 호출자가 검증/생성한 encapsulation 없는 PLAIN_CDR2 BE KeyHolder.
// schema_max: 정확한 최대 직렬화 크기. nullopt는 unbounded임이 확인된 경우만.
// 알 수 없는 최대 크기는 호출자가 여기 도달하기 전에 거부한다.
// 정렬/패딩/멤버 순서 및 schema lowering은 상위 계약이며 여기서 추정하지 않는다.
// 입력을 복사하지 않으며 실패 시 호출자의 출력은 변경되지 않는다(값 반환).
inline KeyHash finish_key_hash(std::string_view canonical,
        std::optional<std::size_t> schema_max,
        std::size_t byte_limit=64u*1024u*1024u) {
    if (canonical.size()>byte_limit) throw std::length_error("KeyHolder byte limit");
    if (schema_max && canonical.size()>*schema_max)
        throw std::invalid_argument("KeyHolder exceeds schema maximum");
    // 분기는 현재 표본 길이가 아니라 선언 스키마의 최대 크기로 결정한다.
    if (key_hash_uses_md5(schema_max)) return md5_digest(canonical);
    KeyHash out{};
    for (std::size_t i=0;i<canonical.size();++i)
        out[i]=static_cast<std::uint8_t>(canonical[i]);
    return out;
}
} // namespace dds::xtypes::detail
