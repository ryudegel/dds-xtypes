// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once

#include <cstddef>
#include <cstdint>
#include <stdexcept>

namespace dds::xtypes::detail {

// The caller supplies a valid span of candidate canonical Boolean octets.
inline bool canonical_boolean_octets(const std::uint8_t* values,std::size_t count) noexcept {
    for(std::size_t i=0;i<count;++i)if(values[i]>1)return false;
    return true;
}

inline void require_boolean_octets(const std::uint8_t* values,std::size_t count) {
    if(!canonical_boolean_octets(values,count)) throw std::invalid_argument("non-canonical Boolean octet");
}

} // namespace dds::xtypes::detail
