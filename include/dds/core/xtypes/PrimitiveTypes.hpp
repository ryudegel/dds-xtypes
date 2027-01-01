// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "DynamicType.hpp"

namespace dds::core::xtypes {
template<class T> class TPrimitiveType : public DynamicType {
public:
    // 정적 타입 생성도 native snapshot에서 kind 및 이름을 반영하는 같은 경로를 사용한다.
    TPrimitiveType():DynamicType(reflect(dds::xtypes::detail::psm2012::primitive_type<T>(limits()))) {}
};
template<class T> TPrimitiveType<T> PrimitiveType() {
    static const TPrimitiveType<T> value;
    return value;
}
} // namespace dds::core::xtypes
