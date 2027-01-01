// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <string>

namespace dds::xtypes::detail {
// Exact finite decimal -> IEEE 754 binary128 (MSB first), round-to-nearest
// ties-to-even. No host floating-point type or platform extension required.
class Binary128Literal final {
public:
    using Bits=std::array<std::uint8_t,16>;
    // 36 significant decimal digits suffice for round-trip of 113-bit binary
    // precision. Round an exact scaled rational, not a host approximation.
    static std::string format(const Bits& bits,std::size_t& steps);
    static Bits parse(std::string_view text,std::size_t& steps);
};
} // namespace dds::xtypes::detail
