// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "DynamicData.hpp"
#include "SerializationPlan.hpp"
#include "Buffer.hpp"

namespace dds::xtypes::draft {
// wire plan과 runtime storage/access plan의 identity는 분리한다.
class DynamicCodec final {
public:
    static Status bind(std::shared_ptr<const WirePlan>, const DynamicData&, std::shared_ptr<const DynamicCodec>&, Limits={});
    Status calculate_serialized_size(const DynamicData&, std::size_t&, Limits={}) const;
    Status serialize(const DynamicData&, Bytes&, Limits={}) const;
    Status deserialize(ByteView, DynamicData&, Limits={}) const;
private:
    class Impl;
    std::shared_ptr<const Impl> impl_;
};
} // namespace dds::xtypes::draft
