// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "DescriptorProperties.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

namespace dds::xtypes::detail {
// Read-only contextual assessment. No mutation, no public ReturnCode mapping,
// no assertion that graph-wide publication or add_member will succeed.
struct MemberInsertionPlan {
    DescriptorPropertyCheck status=DescriptorPropertyCheck::Invalid;
    std::optional<std::uint32_t> id;
    std::size_t local_index=0;
    std::size_t effective_index=0;
};
DescriptorPropertyCheck check_type_descriptor_context_with_name(const TypeDescriptorProperties& descriptor,
        std::string_view effective_name,std::size_t steps);
inline DescriptorPropertyCheck check_type_descriptor_context(const TypeDescriptorProperties& descriptor,
        std::size_t steps=1000000) {
    return check_type_descriptor_context_with_name(descriptor,descriptor.name,steps);
}
// Shared, bounded planning for implicit enumerated values/positions. The
// caller supplies the current Enum owner (if already frozen); an empty
// transitional Enum still requires the existing prospective-reference check
// at transactional publication. No descriptor reference is invented here.
struct EnumeratedInsertionPlan {
    DescriptorPropertyCheck status=DescriptorPropertyCheck::Invalid;
    std::size_t index=0;
    std::int64_t value=0;
};
EnumeratedInsertionPlan plan_enumerated_insertion(const TypeSpec& spec,
        const MemberDescriptorProperties& candidate,std::size_t steps=3000000);
MemberInsertionPlan assess_member_insertion(const TypeView& owner,const MemberDescriptorProperties& candidate,
        std::size_t steps=3000000);
// Validate the projection of an existing frozen member. This is a contextual
// consistency check, not an add_member simulation or proof of all source
// annotations. Frozen arena construction has already validated sibling IDs,
// names, union labels, enum values and bit positions.
DescriptorPropertyCheck check_existing_member_descriptor(const MemberView& member,std::size_t steps=3000000);
} // namespace dds::xtypes::detail
