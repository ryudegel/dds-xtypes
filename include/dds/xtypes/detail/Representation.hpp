// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "OperationBudget.hpp"
#include <algorithm>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <vector>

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

enum class RepresentationCompatibility {Matched,Incompatible,Unsupported};
struct RepresentationSelection {
    RepresentationCompatibility compatibility=RepresentationCompatibility::Unsupported;
    std::optional<RepresentationId> selected;
};

// DDS DataRepresentation 값과 로컬 구현 허용 mask를 대조한다. encapsulation 선택은 별도다.
inline Status select_representation(std::int16_t offered,const std::vector<std::int16_t>& accepted,
                                   RepresentationRestriction reader,RepresentationRestriction writer,
                                   RepresentationMask codec_admitted,OperationBudget& budget,
                                   RepresentationSelection& out) noexcept {
    if(const auto work=budget.charge(accepted.size(),accepted.size(),0);work!=Status::Ok) return work;
    RepresentationSelection next;
    if(offered>=static_cast<std::int16_t>(RepresentationId::Xcdr1) &&
       offered<=static_cast<std::int16_t>(RepresentationId::Xcdr2)) {
        const auto id=static_cast<RepresentationId>(offered);
        const auto bit=representation_bit(id);
        if(std::find(accepted.begin(),accepted.end(),offered)==accepted.end() ||
           (reader.effective()&writer.effective()&bit)==0) {
            next.compatibility=RepresentationCompatibility::Incompatible;
        } else if((codec_admitted&bit)!=0) {
            next={RepresentationCompatibility::Matched,id};
        }
    }
    out=next;
    return Status::Ok;
}
} // namespace dds::xtypes::detail
