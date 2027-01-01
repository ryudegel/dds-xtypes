// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "Model.hpp"
#include "TypeObject.hpp"

namespace dds::xtypes::draft {
struct AssignabilityPolicy {
    bool ignore_sequence_bounds=false, ignore_string_bounds=false;
    bool ignore_member_names=false, prevent_type_widening=false;
};
enum class Compatibility { Assignable, NotAssignable, Indeterminate };
struct AssignabilityResult { Compatibility compatibility=Compatibility::Indeterminate; std::string reason; std::vector<MemberId> path; };
class Assignability final {
public:
    // 방향: reader(target) <- writer(source). strong assignability는 별도 질의.
    static Status check(const TypeRef& target, const TypeRef& source, const AssignabilityPolicy&, AssignabilityResult&, Limits={});
    static Status check_strong(const TypeRef& target, const TypeRef& source, const AssignabilityPolicy&, AssignabilityResult&, Limits={});
    static Status check(const TypeObjectSet& target, const TypeObjectSet& source, const AssignabilityPolicy&, AssignabilityResult&, Limits={});
};
} // namespace dds::xtypes::draft
