// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "TypeObject.hpp"

namespace dds::xtypes::draft {
// DDS 제품은 discovery/transport/등록 생명주기/QoS를 소유한다.
// 이 인터페이스는 TypeLookup 요청에 대한 로컬 type cache 계약일 뿐 RTPS 구현이 아니다.
class TypeLookupStore final {
public:
    TypeLookupStore();
    ~TypeLookupStore();
    TypeLookupStore(const TypeLookupStore&)=delete;
    TypeLookupStore& operator=(const TypeLookupStore&)=delete;
    Status insert(const TypeObjectSet&, Limits={});
    Status lookup(const TypeIdentifier&, TypeObjectSet&, Limits={}) const;
private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace dds::xtypes::draft
