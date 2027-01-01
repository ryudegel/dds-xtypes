// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once

#include "MinimalXcdr2Wire.hpp"
#include <cstddef>
#include <optional>
#include <stdexcept>

namespace dds::xtypes::type_object_preview {

// Scoped positive evidence for closure-free roots under the currently
// supported Minimal RequireAgreement projection and canonical writer.
class OrdinaryLeafIdentifierMapping final {
public:
    static std::optional<OrdinaryLeafIdentifierMapping> verify(
            const CompleteOrdinaryWireEvidence& complete,const MinimalOrdinaryWireEvidence& minimal,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        if (!complete.dependencies().empty() || !minimal.dependencies().empty()) return std::nullopt;
        try {
            const auto projected=MinimalProjection::project(complete.root(),CompleteToMinimalIds{},steps);
            const auto expected=MinimalXcdr2Wire::encode_object(projected,{},max_bytes,steps);
            const auto actual=MinimalXcdr2Wire::encode_object(minimal.root(),{},max_bytes-expected.size(),steps);
            if (expected!=actual) return std::nullopt;
            return OrdinaryLeafIdentifierMapping(complete.root_id(),minimal.root_id());
        } catch (const std::invalid_argument&) {
            // No mapping is minted for an unsupported projection policy.
            return std::nullopt;
        }
    }

    CompleteHash complete() const noexcept { return complete_; }
    MinimalHash minimal() const noexcept { return minimal_; }

private:
    OrdinaryLeafIdentifierMapping(CompleteHash complete,MinimalHash minimal) noexcept
        : complete_(complete),minimal_(minimal) {}

    CompleteHash complete_;
    MinimalHash minimal_;
};

} // namespace dds::xtypes::type_object_preview
