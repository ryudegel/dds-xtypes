// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <dds/xtypes/traditional/DynamicData.hpp>
namespace dds::xtypes::wire {
// XTypes extension. Bare XCDR2 by default, explicit byte order, no encapsulation header.
class DynamicCodec {
    struct Impl;
    std::shared_ptr<Impl> impl_;
public:
    using Data=traditional::DynamicDataRef;
    using Result=traditional::ReturnCode_t;
    DDS_XTYPES_API Result bind(const Data&,bool tx_little,bool rx_little,std::size_t max_bytes,
                               std::size_t max_elements,detail::DataBindingOptions options={},bool xcdr1=false) noexcept;
    // Receive into a sample created from this bound layout.
    DDS_XTYPES_API Result create_sample(Data&) const noexcept;
    DDS_XTYPES_API Result serialize(const Data&,std::vector<std::uint8_t>&) const noexcept;
    DDS_XTYPES_API Result deserialize(const Data&,const std::vector<std::uint8_t>&,bool little_endian) const noexcept;
};
}
