// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "DynamicTypeSupport.hpp"
#include <dds/core/xtypes/DynamicData.hpp>

namespace dds::core::xtypes::preview_detail {
struct DataCodecAccess {
    using Support=dds::xtypes::detail::DynamicTypeSupport;
    using Options=dds::xtypes::detail::DynamicSupportOptions;
    using Budget=dds::xtypes::detail::OperationBudget;
    using Status=dds::xtypes::detail::Status;
    static Status project_modern_data(const dds::xtypes::detail::BindingDataReference& source,
            Budget& budget,DynamicData& out,dds::xtypes::detail::DataBindingOptions options={}) noexcept {
        auto status=budget.charge(1,1,sizeof(DynamicData));
        if(status!=Status::Ok)return status;
        dds::xtypes::detail::TypeRef type;
        status=source.view_type(type);
        if(status!=Status::Ok)return status;
        out.options_=options;
        out.ref_=source;
        return Status::Ok;
    }
    static Status bind_execution(std::string_view name,const DynamicData& data,const Options& options,Budget& budget,
            std::shared_ptr<const Support>& out,
            dds::xtypes::detail::OwnedSample& sample) noexcept {
        return Support::bind(name,data.ref_,options,budget,out,sample);
    }
    static Status bind(const DynamicData& data,const Options& options,Budget& budget,Support& out) noexcept {
        return Support::bind(data.ref_,options,budget,out);
    }
    static Status serialize(const Support& support,const DynamicData& data,Budget& budget,
                            std::vector<std::uint8_t>& out) noexcept {
        return support.serialize(data.ref_,budget,out);
    }
    static Status deserialize(const Support& support,dds::xtypes::detail::ByteView bytes,
                              const dds::xtypes::detail::BarePrimitiveProfile& rx,const DynamicData& data,
                              Budget& budget) noexcept {
        return support.deserialize_bare_exact(bytes,rx,data.ref_,budget);
    }
    // 동일 native codec의 독립 TX/RX frame admission을 사용한다.
    static Status serialize_framed(const Support& support,const DynamicData& data,Budget& budget,
                                   std::vector<std::uint8_t>& out) noexcept {
        return support.serialize_framed(data.ref_,budget,out);
    }
    static Status deserialize_framed_exact(const Support& support,dds::xtypes::detail::ByteView bytes,
                                           const DynamicData& data,Budget& budget) noexcept {
        return support.deserialize_framed_exact(bytes,data.ref_,budget);
    }
};
}
