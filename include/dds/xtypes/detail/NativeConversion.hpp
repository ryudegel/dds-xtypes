#pragma once

#include "NativeConversionPlan.hpp"
#include "NativeData.hpp"

namespace dds::xtypes::detail {

class NativeConversion final {
public:
    static Status create_writer_scratch(const ValueLayout& writer,const NativeData& target,
                                        DataAccessLimits limits,OperationBudget& budget,NativeData& scratch) noexcept {
        if(!NativeData::available(target.state_) || scratch.state_)return Status::Precondition;
        return NativeData::create_scalar(writer,nullptr,limits,budget,scratch,nullptr,nullptr,
                                         &target.state_->account);
    }
    static Status execute(const NativeConversionPlan& plan,NativeData& target,const NativeData& source,
                          OperationBudget& budget) noexcept;
};

} // namespace dds::xtypes::detail
