// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <variant>

namespace dds::xtypes::detail {
// COMMON 값 전달 형식이며 CDR 표현이나 native 저장 ABI가 아니다.
// Float128은 native long double이 아닌 MSB-first binary128 비트로 보존한다.
struct Binary128 { std::array<std::uint8_t,16> bits; };
// Char8/16은 unsigned 코드 유닛으로 전달하고 선언 Kind에서 구분한다.
using ScalarValue=std::variant<bool,std::int64_t,std::uint64_t,float,double,
    Binary128,std::string,std::u16string>;
} // namespace dds::xtypes::detail
