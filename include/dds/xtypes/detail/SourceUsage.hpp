// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "NameValidation.hpp"
#include "Representation.hpp"
#include <string>

namespace dds::xtypes::detail {
struct TopicAnnotation {
    std::string name;
    std::string platform = "*";
};
inline void validate_topic_annotation(const TopicAnnotation& a) {
    if (!valid_utf8_no_nul(a.name) || (a.platform != "*" && a.platform != "DDS"))
        throw std::invalid_argument("invalid topic annotation");
}
struct TypeUsageLimits { std::size_t entries=100000; std::size_t name_bytes=16u*1024u*1024u; };
// Only explicitly supplied source settings; omission remains distinguishable.
struct SourceUsageSettings {
    std::optional<TopicAnnotation> topic = {};
    std::optional<RepresentationMask> representations = {};
    bool empty() const noexcept { return !topic && !representations; }
};
} // namespace dds::xtypes::detail
