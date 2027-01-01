// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "NameValidation.hpp"
#include <cstdint>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>

namespace dds::xtypes::detail {
enum class Kind : std::uint8_t {
    None=0x00, Boolean=0x01, Byte=0x02, Int16=0x03, Int32=0x04, Int64=0x05,
    UInt16=0x06, UInt32=0x07, UInt64=0x08, Float32=0x09, Float64=0x0A,
    Float128=0x0B, Int8=0x0C, UInt8=0x0D, Char8=0x10, Char16=0x11,
    String8=0x20, String16=0x21, Alias=0x30, Enum=0x40, Bitmask=0x41,
    Annotation=0x50, Structure=0x51, Union=0x52, Bitset=0x53,
    Sequence=0x60, Array=0x61, Map=0x62
};
constexpr bool is_primitive(Kind kind) noexcept {
    const auto k = static_cast<std::uint8_t>(kind);
    return (k >= 1 && k <= 0x0D) || k == 0x10 || k == 0x11;
}

// 공통 선언 extent/실행 cap 계산. native layout/host generator/wire plan이
// 같은 수치 규칙을 사용하되 unknown bound는 호출자가 먼저 구분한다.
inline std::uint64_t checked_array_extent(const std::vector<std::uint32_t>& dimensions) {
    if(dimensions.empty())throw std::invalid_argument("empty dimensions");
    std::uint64_t count=1;
    for(auto d:dimensions){
        if(!d)throw std::invalid_argument("zero dimension");
        if(count>(std::numeric_limits<std::uint64_t>::max)()/d)
            throw std::overflow_error("array extent overflow");
        count*=d;
    }
    return count;
}
inline constexpr std::uint64_t bounded_collection_limit(std::uint64_t declared,
                                                       std::uint64_t cap) noexcept {
    return declared && declared<cap?declared:cap;
}

// Explicit metadata only; parser-level identifier and annotation rules are separate.
enum class Extensibility { Final, Appendable };
struct EnumLiteral { std::string name; std::int32_t value; bool is_default = false; };
struct BitFlag { std::string name; std::uint32_t position; };

// Resolved semantic policy, not the ordinal of the IDL annotation enum.
// An omitted annotation means Discard; an annotation without an argument
// means UseDefault. The frontend resolves that distinction.
enum class TryConstruct { Discard, UseDefault, Trim };
struct CollectionFlags {
    TryConstruct try_construct = TryConstruct::Discard;
    bool external = false;
};
inline void validate_try_construct(TryConstruct action) {
    switch (action) {
    case TryConstruct::Discard: case TryConstruct::UseDefault: case TryConstruct::Trim: return;
    default: throw std::invalid_argument("invalid try_construct");
    }
}

inline bool valid_ext(Extensibility ext) noexcept {
    return ext == Extensibility::Final || ext == Extensibility::Appendable;
}
// XTypes 1.3 Table 32: signed holder buckets, not a bit-field width.
inline bool enum_fits_holder(std::uint32_t bound, std::int32_t value) noexcept {
    if (bound == 0 || bound > 32) return false;
    if (bound <= 8) return value >= -128 && value <= 127;
    if (bound <= 16) return value >= -32768 && value <= 32767;
    return true;
}
// Call on validated declaration-ordered literals, before wire sorting.
inline std::size_t default_literal_index(const std::vector<EnumLiteral>& literals) {
    if (literals.empty()) throw std::invalid_argument("empty enumeration");
    for (std::size_t i = 0; i < literals.size(); ++i)
        if (literals[i].is_default) return i;
    return 0;
}
inline void validate_enum(const std::string& name, std::uint32_t bit_bound,
                          Extensibility ext, const std::vector<EnumLiteral>& literals) {
        if (!valid_complete_name(name) || bit_bound == 0 || bit_bound > 32 || literals.empty() || !valid_ext(ext))
            throw std::invalid_argument("invalid enum descriptor");
        std::unordered_set<std::string> names;
        std::unordered_set<std::int32_t> values;
        bool seen_default = false;
        for (const auto& l : literals) {
            if (!valid_complete_name(l.name) || !enum_fits_holder(bit_bound, l.value) ||
                !names.insert(l.name).second || !values.insert(l.value).second ||
                (l.is_default && seen_default))
                throw std::invalid_argument("invalid enum literal");
            seen_default = seen_default || l.is_default;
        }
        // Exact sub-holder bit_bound semantics remain a separate profile decision.
}
inline void validate_bitmask(const std::string& name, std::uint32_t bit_bound,
                             Extensibility ext, const std::vector<BitFlag>& flags) {
        if (!valid_complete_name(name) || bit_bound == 0 || bit_bound > 64 || !valid_ext(ext))
            throw std::invalid_argument("invalid bitmask descriptor");
        std::unordered_set<std::string> names;
        std::uint64_t positions = 0;
        for (const auto& f : flags) {
            if (f.position >= bit_bound || !valid_complete_name(f.name) || !names.insert(f.name).second)
                throw std::invalid_argument("invalid bit flag");
            const auto bit = std::uint64_t{1} << f.position;
            if (positions & bit) throw std::invalid_argument("duplicate bit position");
            positions |= bit;
        }
}
} // namespace dds::xtypes::detail
