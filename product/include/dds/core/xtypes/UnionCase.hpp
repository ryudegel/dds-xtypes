// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "MemberType.hpp"

namespace dds::core::xtypes {
// One typed label, matching the historical case shape. Nil is separate from
// every possible discriminator value, including integral min/max and false.
template<class T> class UnionCase {
public:
    UnionCase()=default;
    UnionCase(T discriminator,const MemberType& member):discriminator_(discriminator),member_(member) {}
    bool is_nil() const noexcept {return !member_;}
    T discriminator() const {
        if (is_nil()) throw std::invalid_argument("nil union case");
        return discriminator_;
    }
    const MemberType& member() const {
        if (is_nil()) throw std::invalid_argument("nil union case");
        return *member_;
    }
private:
    T discriminator_{};
    std::optional<MemberType> member_;
};
} // namespace dds::core::xtypes
