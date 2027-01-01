// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "TypeMetadata.hpp"
#include <algorithm>
#include <string_view>

namespace dds::xtypes::detail {
// IDL 4.2 resolved local layout. Positions are logical bit offsets,
// not CDR offsets or native C++ bit-field ABI. No wire representation implied.
struct BitfieldSpec {
    std::string name;
    std::uint32_t position;
    std::uint32_t width;
    Kind holder;
};
struct BitsetLayoutLimits {
    std::size_t fields;
    std::uint32_t bits;
};
constexpr unsigned bitfield_holder_width(Kind holder) noexcept {
    switch (holder) {
    case Kind::Boolean: return 1;
    case Kind::Byte: case Kind::Int8: case Kind::UInt8: return 8;
    case Kind::Int16: case Kind::UInt16: return 16;
    case Kind::Int32: case Kind::UInt32: return 32;
    case Kind::Int64: case Kind::UInt64: return 64;
    default: return 0;
    }
}
// Annex B CommonBitfield의 공통 검증. native 1-bit Boolean은 자동 변환하지 않는다.
// 이 검사는 sample의 XCDR 정렬이나 전송 폭을 결정하지 않는다.
constexpr bool valid_wire_bitfield(Kind holder,std::uint32_t width) noexcept {
    return holder!=Kind::Boolean && width && width<=bitfield_holder_width(holder);
}
inline Kind default_bitfield_holder(std::uint32_t width) {
    if (!width || width > 64) throw std::invalid_argument("bitfield width");
    if (width == 1) return Kind::Boolean;
    if (width <= 8) return Kind::Byte;
    if (width <= 16) return Kind::UInt16;
    if (width <= 32) return Kind::UInt32;
    return Kind::UInt64;
}
// Explicit extent includes unnamed reserved bits, including trailing gaps.
// Validate an already resolved declaration; parser computes offsets separately.
// Field positions must fit Annex B's unsigned short. Total extent limit is
// an independent local policy, not an OMG total-bit bound.
inline void validate_bitset_layout(std::string_view name, std::uint32_t extent,
                                   const std::vector<BitfieldSpec>& fields,
                                   BitsetLayoutLimits limits) {
    if (fields.size() > limits.fields || extent > limits.bits)
        throw std::length_error("bitset layout budget");
    if (!valid_complete_name(name)) throw std::invalid_argument("bitset name");
    std::unordered_set<std::string_view> names;
    std::vector<const BitfieldSpec*> ordered;
    ordered.reserve(fields.size());
    for (const auto& field : fields) {
        if (!valid_complete_name(field.name) || !names.insert(field.name).second ||
            !field.width || field.width > bitfield_holder_width(field.holder) ||
            field.position > (std::numeric_limits<std::uint16_t>::max)() ||
            field.position > extent || field.width > extent - field.position)
            throw std::invalid_argument("invalid bitfield descriptor");
        ordered.push_back(&field);
    }
    std::sort(ordered.begin(), ordered.end(), [](const auto* a, const auto* b) {
        return a->position < b->position;
    });
    std::uint32_t end = 0;
    for (const auto* field : ordered) {
        if (field->position < end) throw std::invalid_argument("overlapping bitfields");
        end = field->position + field->width; // checked against extent above
    }
}
} // namespace dds::xtypes::detail
