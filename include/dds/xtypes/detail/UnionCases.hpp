#pragma once
#include "TypeMetadata.hpp"
#include <optional>
#include <unordered_map>
#include <utility>
#include <variant>

namespace dds::xtypes::detail {
// Resolved label values preserve the entire signed and unsigned 64-bit domain.
// Conversion to Annex B UnionCaseLabelSeq is a separate wire-profile concern.
using DiscriminatorValue = std::variant<std::int64_t, std::uint64_t>;

class DiscriminatorDomain final {
public:
    static DiscriminatorDomain primitive(Kind kind) {
        switch (kind) {
        case Kind::Boolean: return {false, 1};
        case Kind::Byte: case Kind::Char8: case Kind::UInt8: return {false, 8};
        case Kind::Char16: case Kind::UInt16: return {false, 16};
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
        d.enumerated_ = true;
        for (const auto& l : literals)
            if (!d.enum_values_.insert(static_cast<std::uint64_t>(l.value)).second)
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
        if (enumerated_ && enum_values_.count(key)==0)
            throw std::invalid_argument("unknown discriminator enum value");
        return key;
    }
private:
    DiscriminatorDomain(bool is_signed, unsigned bits) : signed_(is_signed), bits_(bits) {}
    bool signed_;
    unsigned bits_;
    bool enumerated_ = false;
    std::unordered_set<std::uint64_t> enum_values_;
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
    std::optional<std::size_t> select(DiscriminatorValue value) const {
        const auto it=explicit_.find(domain_.normalize(value));
        if (it!=explicit_.end()) return it->second;
        return default_;
    }
private:
    DiscriminatorDomain domain_;
    std::unordered_map<std::uint64_t,std::size_t> explicit_;
    std::optional<std::size_t> default_;
};
} // namespace dds::xtypes::detail
