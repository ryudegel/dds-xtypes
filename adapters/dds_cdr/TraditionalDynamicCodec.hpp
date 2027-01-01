// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "DynamicTypeSupport.hpp"
#include <dds/xtypes/traditional/DynamicData.hpp>

namespace dds::xtypes::traditional::preview_detail {
struct DataCodecAccess {
    static native::Status project_traditional_data(const native::BindingDataReference& source,
            native::OperationBudget& budget,DynamicDataRef& out,native::DataBindingOptions options={}) noexcept {
        auto status=budget.charge(1,1,sizeof(DynamicData));
        if(status!=native::Status::Ok)return status;
        native::TypeRef type;
        status=source.view_type(type);
        if(status!=native::Status::Ok)return status;
        try{
            DynamicDataRef next(new DynamicData(options,source));
            out.swap(next);
            return native::Status::Ok;
        }catch(const std::bad_alloc&){return native::Status::NoMemory;}
         catch(...){return native::Status::Error;}
    }
    static native::Status bind_execution(std::string_view name,const DynamicDataRef& data,
            const native::DynamicSupportOptions& options,native::OperationBudget& budget,
            std::shared_ptr<const native::DynamicTypeSupport>& out,native::OwnedSample& sample) noexcept {
        return data?native::DynamicTypeSupport::bind(name,data->ref_,options,budget,out,sample)
                   :native::Status::InvalidArgument;
    }
    static native::Status bind(const DynamicDataRef& data,const native::DynamicSupportOptions& options,
                               native::OperationBudget& budget,native::DynamicTypeSupport& out) noexcept {
        return data?native::DynamicTypeSupport::bind(data->ref_,options,budget,out):native::Status::InvalidArgument;
    }
    static native::Status serialize(const native::DynamicTypeSupport& support,const DynamicDataRef& data,
                                    native::OperationBudget& budget,std::vector<std::uint8_t>& out) noexcept {
        return data?support.serialize(data->ref_,budget,out):native::Status::InvalidArgument;
    }
    static native::Status deserialize(const native::DynamicTypeSupport& support,native::ByteView bytes,
                                      const native::BarePrimitiveProfile& rx,const DynamicDataRef& data,
                                      native::OperationBudget& budget) noexcept {
        return data?support.deserialize_bare_exact(bytes,rx,data->ref_,budget):native::Status::InvalidArgument;
    }
    // 명시적 framed 경로. 기존 serialize/deserialize는 bare 의미를 유지한다.
    static native::Status serialize_framed(const native::DynamicTypeSupport& support,const DynamicDataRef& data,
                                           native::OperationBudget& budget,std::vector<std::uint8_t>& out) noexcept {
        return data?support.serialize_framed(data->ref_,budget,out):native::Status::InvalidArgument;
    }
    static native::Status deserialize_framed_exact(const native::DynamicTypeSupport& support,native::ByteView bytes,
                                                   const DynamicDataRef& data,native::OperationBudget& budget) noexcept {
        return data?support.deserialize_framed_exact(bytes,data->ref_,budget):native::Status::InvalidArgument;
    }
};
}
