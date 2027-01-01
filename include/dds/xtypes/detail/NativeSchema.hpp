// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once

#include "ValueLayout.hpp"
#include "WireSchema.hpp"
#include <algorithm>

namespace dds::xtypes::detail {

class NativeSchema final {
public:
    static Status from_type(const TypeRef& source,OperationBudget& budget,WireSchema& out) noexcept;

    static Status from_layout(const ValueLayout& layout,OperationBudget& budget,WireSchema& out) noexcept;

private:
    // 검증된 Arena의 base chain을 따라 실제 절대 위치로 투영한다.
    // Boolean 및 1.3 wire position 범위 밖은 양의 wire 증거로 변환하지 않는다.
    static Status project_bitset(const TypeArena& arena,NodeId id,OperationBudget& budget,
                                 WireSchemaNode& node);
    // 선언 순서는 default 산정에만 사용하고 wire 정규 순서는 값/위치 기준.
    // 삽입 이동 및 검색 비용을 선차감한다.
    static Status enumerated_entry(WireSchemaNode& node,std::int32_t value,std::uint16_t flags,
            const std::string& name,OperationBudget& budget);
    static WireCollectionFlags flags(const CollectionFlags& value) noexcept;
};

} // namespace dds::xtypes::detail
