// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "Engine.hpp"
#include <dds/core/xtypes/DynamicData.hpp>
#include <dds/core/xtypes/StructType.hpp>
#include <dds/core/xtypes/UnionType.hpp>
#include <dds/core/xtypes/CollectionTypes.hpp>
#include <dds/core/xtypes/TypeProvider.hpp>
#include <new>
namespace dds::core::xtypes::preview_detail {
struct TypeDelegate {
    runtime::DynamicType value;
    explicit TypeDelegate(runtime::DynamicType t):value(std::move(t)){}
    virtual ~TypeDelegate()=default;
};
struct MemberDelegate {
    runtime::MemberType value;
    DynamicType type;
    explicit MemberDelegate(runtime::MemberType);
};
struct Access {
    static const runtime::DynamicType& get(const DynamicType& t){
        static const runtime::DynamicType nil;
        return t.impl_?t.impl_->value:nil;
    }
    static const runtime::MemberType& get(const MemberType& m){
        if(!m.impl_)throw std::invalid_argument("empty member reference");
        return m.impl_->value;
    }
    static runtime::DynamicData& get(const DynamicData& d){
        static_assert(sizeof(runtime::DynamicData)<=sizeof(d.delegate_));
        static_assert(alignof(runtime::DynamicData)<=alignof(DynamicData));
        return *std::launder(reinterpret_cast<runtime::DynamicData*>(d.delegate_));
    }
    static DynamicData wrap(runtime::DynamicData data){
        DynamicData result;
        get(result)=std::move(data);
        return result;
    }
    static DynamicType wrap(runtime::DynamicType t){
        return t.is_nil()?DynamicType{}:DynamicType(std::make_shared<TypeDelegate>(std::move(t)));
    }
    static MemberType wrap(runtime::MemberType m){return MemberType(std::make_shared<MemberDelegate>(std::move(m)));}
    template<class State> static const State& as(const DynamicType& t){
        auto* ptr=dynamic_cast<const State*>(t.impl_.get());
        if(!ptr)throw std::invalid_argument("invalid type projection");
        return *ptr;
    }
    template<class T> static T project(std::shared_ptr<const TypeDelegate> p){return T(std::move(p));}
};
inline MemberDelegate::MemberDelegate(runtime::MemberType m):value(std::move(m)),type(Access::wrap(value.type())){}
}
