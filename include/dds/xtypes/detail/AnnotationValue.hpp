// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "UnionCases.hpp"
#include <array>
#include <string>
#include <type_traits>
#include <variant>

namespace dds::xtypes::detail {
// Resolved constants, not IDL expressions or Annex B wire discriminants.
// Char8/16, Byte and unsigned integers use uint64_t; enum uses int64_t.
// Float128 is canonical MSB-first binary128 bits, not native long double.
using AnnotationValue = std::variant<bool, std::int64_t, std::uint64_t, float, double,
    std::array<std::uint8_t,16>, std::string, std::u16string>;
// Construct the held alternative directly, rather than copy-constructing a
// variant containing an allocating string. This also avoids a reproduced
// libstdc++ 14 variant-copy unwinding failure on std::bad_alloc.
inline AnnotationValue clone_annotation_value(const AnnotationValue& value) {
    return std::visit([](const auto& v) -> AnnotationValue {
        using T=std::decay_t<decltype(v)>;
        return AnnotationValue(std::in_place_type<T>,v);
    },value);
}
struct AnnotationScalarConstant {
    static void debit(std::size_t& remaining,std::size_t n) {
        if (n>remaining) throw std::length_error("annotation budget");
        remaining-=n;
    }
    static void charge_value(const AnnotationValue& v,std::size_t& bytes) {
        if (const auto* s=std::get_if<std::string>(&v)) debit(bytes,s->size());
        else if (const auto* w=std::get_if<std::u16string>(&v)) {
            if (w->size()>bytes/2) throw std::length_error("annotation value budget");
            debit(bytes,w->size()*2);
        } else debit(bytes,16); // conservative logical scalar charge
    }
    static bool signed_kind(Kind k) noexcept {
        return k==Kind::Int8 || k==Kind::Int16 || k==Kind::Int32 || k==Kind::Int64;
    }
    static void validate_primitive(Kind kind,const AnnotationValue& v) {
        bool ok=false;
        switch(kind) {
        case Kind::Boolean: ok=std::holds_alternative<bool>(v); break;
        case Kind::Float32: ok=std::holds_alternative<float>(v); break;
        case Kind::Float64: ok=std::holds_alternative<double>(v); break;
        case Kind::Float128: ok=std::holds_alternative<std::array<std::uint8_t,16>>(v); break;
        default:
            if (signed_kind(kind)) {
                if (const auto* x=std::get_if<std::int64_t>(&v)) {
                    DiscriminatorDomain::primitive(kind).normalize(*x); ok=true;
                }
            } else if (const auto* x=std::get_if<std::uint64_t>(&v)) {
                DiscriminatorDomain::primitive(kind).normalize(*x); ok=true;
            }
        }
        if (!ok) throw std::invalid_argument("annotation value type or range");
    }
    static void validate_string(Kind kind,std::uint32_t bound,const AnnotationValue& v) {
        bool ok=false;
        // Local UTF-8 octet / UTF-16 code-unit bounds; validate encoded scalars.
        if (kind==Kind::String8) {
            if (const auto* x=std::get_if<std::string>(&v))
                ok=(!bound || x->size()<=bound) && valid_utf8_no_nul(*x);
        } else if (const auto* x=std::get_if<std::u16string>(&v))
            ok=(!bound || x->size()<=bound) && valid_utf16_no_nul(*x);
        if (!ok) throw std::invalid_argument("annotation value type or range");
    }
};
} // namespace dds::xtypes::detail
