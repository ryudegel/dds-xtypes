// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "TypeRef.hpp"

namespace dds::xtypes::detail {
// Table 53 ID/index rules shared by annotation assessment and insertion.
// Missing native IDs cannot establish a public insertion plan.
struct AnnotationMemberInsertion {
    std::uint32_t id;
    std::size_t index;
};
inline std::optional<AnnotationMemberInsertion> plan_annotation_member_insertion(
        const AnnotationSpec& spec,std::string_view name,std::optional<std::uint32_t> id,
        std::size_t requested,std::size_t steps) {
    if (id && !valid_member_id(*id,MemberIdRange::StrictV13)) throw std::invalid_argument("annotation member ID");
    std::optional<std::uint32_t> largest;
    bool missing_id=false;
    for (const auto& p:spec.parameters) {
        if (!steps) throw std::length_error("annotation member work budget");
        --steps;
        if (ascii_iequals(p.name,name) || (id && id==p.member_id)) throw std::invalid_argument("duplicate annotation member");
        if (!p.member_id) missing_id=true;
        else if (!largest || *p.member_id>*largest) largest=p.member_id;
    }
    if (missing_id) return {};
    if (!id) {
        if (largest && *largest>=max_application_member_id) throw std::invalid_argument("annotation member ID exhaustion");
        id=largest?*largest+1u:0u;
    }
    return AnnotationMemberInsertion{*id,(std::min)(requested,spec.parameters.size())};
}

} // namespace dds::xtypes::detail
