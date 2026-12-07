#pragma once
#include <cstdint>
#include <optional>
#include <stdexcept>

namespace dds::xtypes::detail {
using RepresentationMask = std::uint32_t;
enum class RepresentationId : std::int16_t { Xcdr1=0, Xml=1, Xcdr2=2 };
inline constexpr RepresentationMask all_representations = 0xffffffffu;
inline constexpr RepresentationMask known_representations = 0x7u;
inline RepresentationMask representation_bit(RepresentationId id) {
    switch (id) {
    case RepresentationId::Xcdr1: return 1u;
    case RepresentationId::Xml: return 2u;
    case RepresentationId::Xcdr2: return 4u;
    }
    throw std::invalid_argument("unknown standard representation ID");
}
// Local conservative scope policy: intersection, not a claim of a normative
// override rule. Preserve unknown bits; support negotiation is separate.
inline RepresentationMask restrict_representation_scope(RepresentationMask enclosing,
    std::optional<RepresentationMask> declared = {}) noexcept {
    return enclosing & declared.value_or(all_representations);
}
struct RepresentationRestriction {
    RepresentationMask enclosing = all_representations;
    std::optional<RepresentationMask> declared;
    RepresentationMask effective() const noexcept {
        return restrict_representation_scope(enclosing,declared);
    }
    RepresentationMask available(RepresentationMask implemented) const noexcept {
        return effective() & implemented & known_representations;
    }
    // Preserve source declarations even with an empty mask. Consumers must
    // explicitly check availability before selecting an encoding.
    RepresentationMask require_available(RepresentationMask implemented) const {
        if (!effective()) throw std::invalid_argument("empty allowed representation mask");
        const auto usable = available(implemented);
        if (!usable) throw std::invalid_argument("no implemented allowed representation");
        return usable;
    }
    bool permits(RepresentationId id) const { return (effective() & representation_bit(id)) != 0; }
};
} // namespace dds::xtypes::detail
