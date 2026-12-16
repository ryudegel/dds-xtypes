#pragma once

#include "NativeConversionPlan.hpp"
#include "NativeData.hpp"

namespace dds::xtypes::detail {

class NativeConversion final {
public:
    static Status execute(const NativeConversionPlan& plan,NativeData& target,const NativeData& source,
                          OperationBudget& budget) noexcept;
};

} // namespace dds::xtypes::detail
