// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "Model.hpp"

namespace dds::xtypes::draft {
// 코드 생성기가 사용자 타입별로 특수화한다. DynamicData에 의존하지 않는다.
template<class T> struct TypeTraits;
template<class T> TypeRef static_model_type() { return TypeTraits<T>::model_type(); }
template<class T, MemberId Id> struct MemberTraits;
template<class T, MemberId Id> decltype(auto) static_member(T& value) { return MemberTraits<T,Id>::get(value); }
template<class T, MemberId Id> decltype(auto) static_member(const T& value) { return MemberTraits<T,Id>::get(value); }
// 정적 타입의 metadata와 실제 C++ 접근 계약은 분리한다.
// TypeTraits<T>::model_type(), MemberTraits<T,Id>::get(T&)는 구현 단계에서 확정.
} // namespace dds::xtypes::draft
