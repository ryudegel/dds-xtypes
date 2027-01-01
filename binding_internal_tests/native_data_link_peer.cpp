// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/NativeData.hpp>
#include <cstdint>

using namespace dds::xtypes::detail;

Status native_data_peer_create(const ValueLayout& layout,OperationBudget& budget,NativeData& out) noexcept {
    return NativeData::create(layout,{},DataAccessLimits{0,0,0,65536},budget,out);
}

Status native_data_peer_address(const NativeData& data,ValueAddress& out,OperationBudget& budget) noexcept {
    return data.resolve_existing({},out,budget);
}

Status native_data_peer_write(NativeData& data,std::int64_t value,OperationBudget& budget) noexcept {
    return data.write({},ValueInput{Kind::Int32,value},budget);
}

Status native_data_peer_commit(StagedWrite& stage,std::int64_t value,OperationBudget& budget) noexcept {
    const auto status=stage.write_root_value(ValueInput{Kind::Int32,value},budget);
    return status==Status::Ok?stage.commit_checked(budget):status;
}
