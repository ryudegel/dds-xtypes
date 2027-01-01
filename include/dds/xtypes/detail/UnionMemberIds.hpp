// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "MemberId.hpp"

namespace dds::xtypes::detail {
// Explicit source allocation policy, not a wire profile. XTypes 1.3 does
// not unambiguously assign the discriminator's numeric ID (DDSXTY14-74).
// SeparateDiscriminator preserves the existing logical arena convention.
// ReserveZero models the candidate convention in which the discriminator
// occupies ID 0 and sequential root branches start at 1.
enum class UnionIdPolicy { SeparateDiscriminator, ReserveZero };

// inherited_branch_ids excludes the discriminator and is in base-first
// declaration order. The same policy must be used for the whole chain.
// This helper does not remap imported IDs or encode a discriminator header.
inline std::vector<std::uint32_t> assign_union_branch_ids(
        UnionIdPolicy policy, AutoId mode,
        const std::vector<std::uint32_t>& inherited_branch_ids,
        const std::vector<MemberIdInput>& branches,
        MemberIdRange range = MemberIdRange::StrictV13) {
    if (policy != UnionIdPolicy::SeparateDiscriminator && policy != UnionIdPolicy::ReserveZero)
        throw std::invalid_argument("invalid union ID policy");
    for (const auto& branch : branches)
        if (ascii_iequals(branch.name, "discriminator")) throw std::invalid_argument("reserved union name");
    if (policy == UnionIdPolicy::SeparateDiscriminator)
        return assign_member_ids(mode, inherited_branch_ids, branches, range);
    std::vector<std::uint32_t> inherited{0};
    // Include zero even for derived unions, but never change the sequential
    // starting point from the last actual inherited branch when one exists.
    inherited.insert(inherited.end(), inherited_branch_ids.begin(), inherited_branch_ids.end());
    return assign_member_ids(mode, inherited, branches, range);
}
} // namespace dds::xtypes::detail
