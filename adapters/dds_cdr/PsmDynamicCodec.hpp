#pragma once
#include "DynamicExecutionTypeSupport.hpp"
// Build-only explicit extension. Neither public PSM includes the other or Core.
#include <dds/xtypes/traditional/DynamicData.hpp>
#include <dds/core/xtypes/DynamicData.hpp>

namespace dds::xtypes::traditional::preview_detail {
struct DataCodecAccess {
    static native::Status bind_execution(std::string_view name,const DynamicDataRef& data,
            const native::DynamicSupportOptions& options,native::OperationBudget& budget,
            std::shared_ptr<const native::DynamicExecutionTypeSupport>& out,native::OwnedSample& sample) noexcept {
        return data?native::DynamicExecutionTypeSupport::bind(name,data->ref_,options,budget,out,sample)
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
};
}
namespace dds::core::xtypes::preview_detail {
struct DataCodecAccess {
    using Support=dds::xtypes::detail::DynamicTypeSupport;
    using Options=dds::xtypes::detail::DynamicSupportOptions;
    using Budget=dds::xtypes::detail::OperationBudget;
    using Status=dds::xtypes::detail::Status;
    static Status bind_execution(std::string_view name,const DynamicData& data,const Options& options,Budget& budget,
            std::shared_ptr<const dds::xtypes::detail::DynamicExecutionTypeSupport>& out,
            dds::xtypes::detail::OwnedSample& sample) noexcept {
        return dds::xtypes::detail::DynamicExecutionTypeSupport::bind(name,data.ref_,options,budget,out,sample);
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
};
}
