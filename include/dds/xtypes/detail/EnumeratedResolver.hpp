// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "BuiltinResolver.hpp"

namespace dds::xtypes::detail {
// Values have already been evaluated by the frontend, without narrowing.
struct EnumLiteralDeclaration {
    std::string name;
    std::optional<std::int64_t> value;
    bool default_literal = false;
};
struct BitFlagDeclaration {
    std::string name;
    std::optional<std::uint64_t> position;
};
// Source declaration budgets, separate from the frozen arena's metadata limits.
struct EnumeratedDeclarationLimits {
    std::size_t literals = 1000000;
};
inline EnumSpec resolve_enum(std::string name,
    const std::vector<EnumLiteralDeclaration>& declarations,
    std::uint32_t bound = 32, Extensibility ext = Extensibility::Appendable,
    EnumeratedDeclarationLimits limits = {}) {
    if (declarations.size() > limits.literals) throw std::length_error("enum declaration budget");
    if (!valid_complete_name(name) || !valid_ext(ext) || bound == 0 || bound > 32 || declarations.empty())
        throw std::invalid_argument("invalid enum declaration");
    EnumSpec result{std::move(name), bound, ext, {}};
    result.literals.reserve(declarations.size());
    // int64 accumulator can represent INT32_MAX + 1. A later explicit
    // value may reset the progression even after the largest Int32 value.
    std::int64_t next = 0;
    for (const auto& d : declarations) {
        const auto value = d.value.value_or(next);
        if (value < (std::numeric_limits<std::int32_t>::min)() ||
            value > (std::numeric_limits<std::int32_t>::max)())
            throw std::invalid_argument("enum literal out of range");
        result.literals.push_back({d.name, static_cast<std::int32_t>(value), d.default_literal});
        next = value + 1;
    }
    validate_enum(result.name, result.bound, result.ext, result.literals);
    return result;
}
// IDL source syntax requires a nonempty bitmask. The arena's more permissive
// local/wire representation is deliberately not changed by this helper.
inline BitmaskSpec resolve_bitmask(std::string name,
    const std::vector<BitFlagDeclaration>& declarations,
    std::uint32_t bound = 32, Extensibility ext = Extensibility::Appendable) {
    if (!valid_complete_name(name) || !valid_ext(ext) || bound == 0 || bound > 64 ||
        declarations.empty() || declarations.size() > bound)
        throw std::invalid_argument("invalid bitmask declaration");
    BitmaskSpec result{std::move(name), bound, ext, {}};
    result.flags.reserve(declarations.size());
    std::uint64_t next = 0;
    for (const auto& d : declarations) {
        const auto position = d.position.value_or(next);
        if (position >= bound) throw std::invalid_argument("bitflag position out of range");
        result.flags.push_back({d.name, static_cast<std::uint32_t>(position)});
        next = position + 1;
    }
    validate_bitmask(result.name, result.bound, result.ext, result.flags);
    return result;
}
} // namespace dds::xtypes::detail
