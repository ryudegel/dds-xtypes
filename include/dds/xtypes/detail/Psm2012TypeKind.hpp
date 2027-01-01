// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "TypeRef.hpp"
#include <optional>

namespace dds::xtypes::detail::psm2012 {
// DDS-PSM-Cxx 1.0 TypeKind.hpp uses category bits, not XTypes 1.3
// TypeIdentifier kind octets. This is an internal translation vocabulary,
// not the final public safe_enum or a second semantic type representation.
enum class TypeKindCode : std::uint16_t {
    NoType=0, Primitive=0x4000, Constructed=0x8000,
    Collection=0x0200, Aggregation=0x0100, Annotation=0x0080,
    Boolean=0x4001, UInt8=0x4002, Int16=0x4003, UInt16=0x4004,
    Int32=0x4005, UInt32=0x4006, Int64=0x4007, UInt64=0x4008,
    Float32=0x4009, Float64=0x400a, Float128=0x400b, Char8=0x400c, Char32=0x400d,
    Enumeration=0x8001, Bitset=0x8002, Alias=0x8003,
    Array=0x8204, Sequence=0x8205, String=0x8206, Map=0x8207,
    Union=0x8108, Structure=0x8109, UnionForward=0x810a, StructureForward=0x810b
};
// Only known concrete codes classify; category constants and arbitrary
// integer casts are not dynamic types. NoType is a sentinel.
constexpr bool is_concrete(TypeKindCode code) noexcept {
    switch (code) {
    case TypeKindCode::Boolean:case TypeKindCode::UInt8:case TypeKindCode::Int16:case TypeKindCode::UInt16:
    case TypeKindCode::Int32:case TypeKindCode::UInt32:case TypeKindCode::Int64:case TypeKindCode::UInt64:
    case TypeKindCode::Float32:case TypeKindCode::Float64:case TypeKindCode::Float128:case TypeKindCode::Char8:case TypeKindCode::Char32:
    case TypeKindCode::Enumeration:case TypeKindCode::Bitset:case TypeKindCode::Alias:case TypeKindCode::Array:
    case TypeKindCode::Sequence:case TypeKindCode::String:case TypeKindCode::Map:case TypeKindCode::Union:
    case TypeKindCode::Structure:case TypeKindCode::UnionForward:case TypeKindCode::StructureForward:return true;
    default:return false;
    }
}
constexpr bool has_category(TypeKindCode code,TypeKindCode category) noexcept {
    if (!is_concrete(code)) return false;
    switch (category) {
    case TypeKindCode::Primitive:case TypeKindCode::Constructed:case TypeKindCode::Collection:
    case TypeKindCode::Aggregation:case TypeKindCode::Annotation:
        return (static_cast<std::uint16_t>(code)&static_cast<std::uint16_t>(category))!=0;
    default:return false;
    }
}
// Strict projections: no choice between the old UINT_8_TYPE and the distinct
// 1.3 Byte/UInt8 kinds; no assumption that Char32 means Char16, or that the
// historical BITSET_TYPE denotes the newer Bitmask or Bitset. String width
// needs element context. Forward declarations are not published TypeRefs.
constexpr std::optional<TypeKindCode> project_kind(Kind kind) noexcept {
    using C=TypeKindCode;
    switch (kind) {
    case Kind::None:return C::NoType;
    case Kind::Boolean:return C::Boolean;
    case Kind::Int16:return C::Int16;case Kind::UInt16:return C::UInt16;
    case Kind::Int32:return C::Int32;case Kind::UInt32:return C::UInt32;
    case Kind::Int64:return C::Int64;case Kind::UInt64:return C::UInt64;
    case Kind::Float32:return C::Float32;case Kind::Float64:return C::Float64;case Kind::Float128:return C::Float128;
    case Kind::Char8:return C::Char8;
    case Kind::Enum:return C::Enumeration;case Kind::Alias:return C::Alias;
    case Kind::Array:return C::Array;case Kind::Sequence:return C::Sequence;case Kind::Map:return C::Map;
    case Kind::String8:return C::String;
    case Kind::Union:return C::Union;case Kind::Structure:return C::Structure;
    default:return std::nullopt;
    }
}
// Inverse only for exact known correspondences. A generic string code alone
// does not tell us its character domain; do not infer a native width.
constexpr std::optional<Kind> resolve_kind(TypeKindCode code,std::optional<Kind> string_element={}) noexcept {
    using C=TypeKindCode;
    if (string_element && code!=C::String) return std::nullopt;
    switch (code) {
    case C::NoType:return Kind::None;
    case C::Boolean:return Kind::Boolean;
    case C::Int16:return Kind::Int16;case C::UInt16:return Kind::UInt16;
    case C::Int32:return Kind::Int32;case C::UInt32:return Kind::UInt32;
    case C::Int64:return Kind::Int64;case C::UInt64:return Kind::UInt64;
    case C::Float32:return Kind::Float32;case C::Float64:return Kind::Float64;case C::Float128:return Kind::Float128;
    case C::Char8:return Kind::Char8;
    case C::Enumeration:return Kind::Enum;case C::Alias:return Kind::Alias;
    case C::Array:return Kind::Array;case C::Sequence:return Kind::Sequence;case C::Map:return Kind::Map;
    case C::String:return string_element==Kind::Char8?std::optional<Kind>(Kind::String8):std::nullopt;
    case C::Union:return Kind::Union;case C::Structure:return Kind::Structure;
    default:return std::nullopt;
    }
}
// Reflect the existing immutable snapshot directly; aliases are not resolved.
inline std::optional<TypeKindCode> project_type(const TypeRef& type) {
    return project_kind(type?binding_kind(type.spec()):Kind::None);
}
// The historical collection sentinel is UINT32_MAX; XTypes 1.3 uses 0.
// A native finite UINT32_MAX cannot round-trip through the legacy interface.
inline constexpr std::uint32_t unbounded=(std::numeric_limits<std::uint32_t>::max)();
constexpr std::optional<std::uint32_t> project_bound(std::uint32_t bound) noexcept {
    if (bound==unbounded) return std::nullopt;
    return bound?bound:unbounded;
}
constexpr std::optional<std::uint32_t> resolve_bound(std::uint32_t bound) noexcept {
    if (bound==0) return std::nullopt;
    return bound==unbounded?0u:bound;
}
} // namespace dds::xtypes::detail::psm2012
