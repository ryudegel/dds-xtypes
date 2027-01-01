// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "TypeArena.hpp"
#include "SourceUsage.hpp"

namespace dds::xtypes::detail {
inline bool topic_eligible(const TypeSpec& type) noexcept {
    if (const auto* s=std::get_if<StructSpec>(&type)) return !s->nested;
    if (const auto* u=std::get_if<UnionSpec>(&type)) return !u->nested;
    return false;
}
// Lower explicit @topic before arena publication. Direct aggregate declarations
// only; typedef annotation semantics are deferred. No DDS entity creation.
inline void apply_topic_annotation(TypeSpec& type,const TopicAnnotation& annotation) {
    validate_topic_annotation(annotation);
    if (auto* s=std::get_if<StructSpec>(&type)) s->nested=false;
    else if (auto* u=std::get_if<UnionSpec>(&type)) u->nested=false;
    else throw std::invalid_argument("topic requires aggregate declaration");
}
} // namespace dds::xtypes::detail
