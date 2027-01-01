// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "StaticBinding.hpp"
#include "SerializationPlan.hpp"
#include "Buffer.hpp"

namespace dds::xtypes::draft {
// 생성된 정적 codec은 특수화된 typed access + dds-cdr Core를 직접 호출한다.
// WirePlan/DynamicData 경유를 강제하지 않는다.
template<class T> struct StaticCodec {
    static Status calculate_serialized_size(const T&, const WireOptions&, std::size_t&, Limits={});
    static Status serialize(const T&, const WireOptions&, Bytes&, Limits={});
    static Status deserialize(ByteView, const WireOptions&, T&, Limits={});
};
} // namespace dds::xtypes::draft
