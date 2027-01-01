// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "TypeMetadata.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>

namespace dds::xtypes::detail {
// 라벨은 내부 signed/unsigned 64-bit 전체 범위를 보존한다.
// Conversion to Annex B UnionCaseLabelSeq is a separate wire-profile concern.
using DiscriminatorValue = std::variant<std::int64_t, std::uint64_t>;

class DiscriminatorDomain final {
public:
    static DiscriminatorDomain primitive(Kind kind) {
        switch (kind) {
        case Kind::Boolean: return {false, 1};
        case Kind::Byte: case Kind::Char8: case Kind::UInt8: return {false, 8};
        case Kind::Char16: return {false, 16, true};
        case Kind::UInt16: return {false, 16};
        case Kind::UInt32: return {false, 32};
        case Kind::UInt64: return {false, 64};
        case Kind::Int8: return {true, 8};
        case Kind::Int16: return {true, 16};
        case Kind::Int32: return {true, 32};
        case Kind::Int64: return {true, 64};
        default: throw std::invalid_argument("invalid union discriminator kind");
        }
    }
    // Input must be a previously validated enumeration descriptor.
    static DiscriminatorDomain enumeration(const std::vector<EnumLiteral>& literals,
                                           std::size_t max_literals) {
        if (literals.empty()) throw std::invalid_argument("empty discriminator enum");
        if (literals.size() > max_literals) throw std::length_error("discriminator enum budget");
        DiscriminatorDomain d(true, 32);
        d.enum_values_.emplace();
        d.default_value_ = std::int64_t(literals[default_literal_index(literals)].value);
        for (const auto& l : literals)
            if (!d.enum_values_->insert(static_cast<std::uint64_t>(l.value)).second)
                throw std::invalid_argument("duplicate discriminator enum value");
        return d;
    }
    // Canonical internal key: negative signed values convert modulo 2^64.
    // Positive signed and unsigned spellings of one value compare identically.
    std::uint64_t normalize(DiscriminatorValue value) const {
        const auto unsigned_max = (std::numeric_limits<std::uint64_t>::max)();
        const auto high = signed_ ? unsigned_max >> (65-bits_) : unsigned_max >> (64-bits_);
        std::uint64_t key;
        if (const auto* v = std::get_if<std::int64_t>(&value)) {
            if (*v < 0) {
                if (!signed_) throw std::invalid_argument("negative unsigned discriminator");
                const auto low = -static_cast<std::int64_t>(high)-1;
                if (*v < low) throw std::invalid_argument("discriminator out of range");
            } else if (static_cast<std::uint64_t>(*v) > high) {
                throw std::invalid_argument("discriminator out of range");
            }
            key = static_cast<std::uint64_t>(*v);
        } else {
            key = std::get<std::uint64_t>(value);
            if (key > high) throw std::invalid_argument("discriminator out of range");
        }
        // Standalone UTF-16 BMP scalar: a surrogate is not a character.
        if (char16_ && key >= 0xd800u && key <= 0xdfffu)
            throw std::invalid_argument("Char16 surrogate code unit");
        if (enum_values_ && enum_values_->count(key)==0)
            throw std::invalid_argument("unknown discriminator enum value");
        return key;
    }
    // Count must be the number of distinct, already normalized domain values.
    // Avoid computing 2^64 (or 2^32 on a 32-bit size_t).
    bool all_values_covered(std::size_t count) const noexcept {
        if (enum_values_) return count == enum_values_->size();
        if (char16_) return count == 65536u - 2048u;
        if (bits_ >= std::numeric_limits<std::size_t>::digits) return false;
        return count == (std::size_t{1} << bits_);
    }
    // XTypes 1.3 Table 9: initialize the discriminator as its own type.
    DiscriminatorValue default_value() const noexcept { return default_value_; }
    // Conservative Annex B 1.3 numeric subset: never truncate or reinterpret
    // an out-of-range value as signed long. Wider/bit-pattern profiles pending.
    std::int32_t checked_v13_label(DiscriminatorValue value) const {
        normalize(value);
        constexpr auto lo = (std::numeric_limits<std::int32_t>::min)();
        constexpr auto hi = (std::numeric_limits<std::int32_t>::max)();
        if (const auto* v = std::get_if<std::int64_t>(&value)) {
            if (*v < lo || *v > hi) throw std::overflow_error("1.3 label range");
            return static_cast<std::int32_t>(*v);
        }
        const auto v = std::get<std::uint64_t>(value);
        if (v > static_cast<std::uint64_t>(hi)) throw std::overflow_error("1.3 label range");
        return static_cast<std::int32_t>(v);
    }
private:
    DiscriminatorDomain(bool is_signed, unsigned bits, bool char16 = false) : signed_(is_signed), bits_(bits),
        char16_(char16),
        default_value_(is_signed ? DiscriminatorValue{std::int64_t{0}} : DiscriminatorValue{std::uint64_t{0}}) {}
    bool signed_;
    unsigned bits_;
    bool char16_;
    DiscriminatorValue default_value_;
    // An empty unordered_set can allocate a sentinel and buckets on MSVC.
    // Primitive validation must remain allocation-free, including staged writes.
    std::optional<std::unordered_set<std::uint64_t>> enum_values_;
};

struct UnionCaseLabels {
    std::vector<DiscriminatorValue> labels;
    bool is_default = false;
};
struct UnionCaseLimits { std::size_t branches; std::size_t labels; };

// Immutable-by-interface lookup table; indices are local declaration-order
// branch indices, not DDS MemberIds. No TypeArena or runtime value ownership.
class UnionCases final {
public:
    UnionCases(DiscriminatorDomain domain, const std::vector<UnionCaseLabels>& branches,
               UnionCaseLimits limits) : domain_(std::move(domain)) {
        if (branches.empty()) throw std::invalid_argument("empty union branches");
        if (branches.size() > limits.branches) throw std::length_error("union branch budget");
        auto remaining = limits.labels;
        for (std::size_t i=0; i<branches.size(); ++i) {
            const auto& b=branches[i];
            if (b.labels.size() > remaining) throw std::length_error("union label budget");
            remaining -= b.labels.size();
            if (b.labels.empty() && !b.is_default) throw std::invalid_argument("unlabelled union branch");
            if (b.is_default) {
                if (default_) throw std::invalid_argument("duplicate default branch");
                default_ = i;
            }
            for (auto label : b.labels)
                if (!explicit_.emplace(domain_.normalize(label),i).second)
                    throw std::invalid_argument("duplicate union label");
        }
    }
    // IDL source grammar is stricter than the raw XTypes case table.
    // Include every explicit label, even on the default-labelled branch.
    void require_idl_default_reachable() const {
        if (default_ && domain_.all_values_covered(explicit_.size()))
            throw std::invalid_argument("unreachable IDL union default label");
    }
    // 명시 라벨이 discriminator의 유효 domain을 모두 덮으면 default-only는 도달 불가다.
    bool default_reachable() const noexcept {
        return default_.has_value() && !domain_.all_values_covered(explicit_.size());
    }
    std::optional<std::size_t> select(DiscriminatorValue value) const {
        const auto it=explicit_.find(domain_.normalize(value));
        if (it!=explicit_.end()) return it->second;
        return default_;
    }
    DiscriminatorValue default_discriminator() const noexcept { return domain_.default_value(); }
    std::optional<std::size_t> default_selection() const { return select(default_discriminator()); }
    // Explicit labels only. Default designation is a separate member flag.
    std::vector<std::int32_t> checked_v13_labels(const UnionCaseLabels& branch) const {
        std::vector<std::int32_t> labels;
        labels.reserve(branch.labels.size());
        for (auto label : branch.labels) labels.push_back(domain_.checked_v13_label(label));
        std::sort(labels.begin(), labels.end());
        return labels;
    }
private:
    DiscriminatorDomain domain_;
    std::unordered_map<std::uint64_t,std::size_t> explicit_;
    std::optional<std::size_t> default_;
};
} // namespace dds::xtypes::detail
