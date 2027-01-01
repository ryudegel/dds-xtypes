// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <cstdint>

namespace dds::core::xtypes {
// DDS-PSM-Cxx 1.0 category-coded kind values, not XTypes 1.3 wire tags.
struct TypeKind_def {
    enum type : std::uint16_t {
        NO_TYPE=0, PRIMITIVE_TYPE=0x4000, CONSTRUCTED_TYPE=0x8000,
        COLLECTION_TYPE=0x0200, AGGREGATION_TYPE=0x0100, ANNOTATION_TYPE=0x0080,
        BOOLEAN_TYPE=0x4001, UINT_8_TYPE=0x4002, INT_16_TYPE=0x4003, UINT_16_TYPE=0x4004,
        INT_32_TYPE=0x4005, UINT_32_TYPE=0x4006, INT_64_TYPE=0x4007, UINT_64_TYPE=0x4008,
        FLOAT_32_TYPE=0x4009, FLOAT_64_TYPE=0x400a, FLOAT_128_TYPE=0x400b,
        CHAR_8_TYPE=0x400c, CHAR_32_TYPE=0x400d, ENUMERATION_TYPE=0x8001,
        BITSET_TYPE=0x8002, ALIAS_TYPE=0x8003, ARRAY_TYPE=0x8204, SEQUENCE_TYPE=0x8205,
        STRING_TYPE=0x8206, MAP_TYPE=0x8207, UNION_TYPE=0x8108, STRUCTURE_TYPE=0x8109,
        UNION_FWD_DECL_TYPE=0x810a, STRUCTURE_FWD_DECL_TYPE=0x810b
    };
};
// Preview of the TypeKind safe-enumeration value contract. The shared DDS
// core safe_enum template is not provided by this standalone XTypes library.
class TypeKind : public TypeKind_def {
public:
    constexpr TypeKind(type value) noexcept:value_(value) {}
    constexpr type underlying() const noexcept {return value_;}
    constexpr bool operator==(TypeKind b) const noexcept {return value_==b.value_;}
    constexpr bool operator!=(TypeKind b) const noexcept {return !(*this==b);}
    constexpr bool operator<(TypeKind b) const noexcept {return value_<b.value_;}
    constexpr bool operator>(TypeKind b) const noexcept {return b<*this;}
    constexpr bool operator<=(TypeKind b) const noexcept {return !(b<*this);}
    constexpr bool operator>=(TypeKind b) const noexcept {return !(*this<b);}
private:
    type value_;
};
} // namespace dds::core::xtypes
