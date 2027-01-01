// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once

#include "DynamicTypeSupport.hpp"
#include "StaticTypeSupport.hpp"

#include <string>
#include <string_view>
#include <utility>

namespace dds::xtypes::detail {

// 같은 문자 종류의 정적 값을 기존 동적 root owner로 전달한다.
// 각 support가 자기 sample을 pin하고 입력 view는 set_text 호출 밖에 남지 않는다.
template<class Char>
Status copy_text_to_dynamic(const StaticTypeSupport<std::basic_string<Char>>& source_support,
                            const ConstSampleRef& source,
                            const DynamicTypeSupport& target_support,const SampleRef& target,
                            OperationBudget& budget) noexcept {
    using Text=std::basic_string<Char>;
    const auto pin=source_support.lock_sample(source);
    const auto* value=static_cast<const Text*>(pin.get());
    if(!value)return Status::Precondition;
    const auto status=source_support.validate_text_profile(*value,budget);
    if(status!=Status::Ok)return status;
    // 독립적인 목적지 DAT 후보가 성공할 때까지 source 표본을 pin한다.
    return target_support.set_text(target,std::basic_string_view<Char>(*value),budget);
}

// 동적 root가 만든 독립 owning 값을 정적 target에 전달한다.
// 정적 profile을 재검증하고 이미 독립 소유한 표준 allocator 후보를 재사용한다.
template<class Char>
Status copy_text_from_dynamic(const DynamicTypeSupport& source_support,const ConstSampleRef& source,
                              const StaticTypeSupport<std::basic_string<Char>>& target_support,
                              const SampleRef& target,OperationBudget& budget) noexcept {
    std::basic_string<Char> value;
    const auto status=source_support.get_text(source,budget,value);
    if(status!=Status::Ok)return status;
    return target_support.set_text_candidate(target,std::move(value),budget);
}

class TextTypeSupportConversion final {
public:
    template<class Char>
    static Status create_sample(const DynamicTypeSupport& source_support,const NativeData& source,
            const StaticTypeSupport<std::basic_string<Char>>& target_support,std::basic_string<Char>& target,
            OperationBudget& budget) noexcept {
        if(!source || !source_support || source.layout().identity()!=source_support.layout().identity())
            return Status::Precondition;
        ValueInput value{};
        auto st=source.read({},value,budget);if(st!=Status::Ok)return st;
        constexpr auto kind=std::is_same_v<Char,char>?Kind::String8:Kind::String16;
        if(value.kind!=kind)return Status::InvalidArgument;
        auto* text=std::get_if<std::basic_string<Char>>(&value.scalar);
        if(!text)return Status::Error;
        st=target_support.validate_text_profile(*text,budget);
        if(st==Status::Ok)target.swap(*text);
        return st;
    }

    template<class Char>
    static Status create_dynamic_sample(const StaticTypeSupport<std::basic_string<Char>>& source_support,
            const std::basic_string<Char>& source,const DynamicTypeSupport& target_support,NativeData& target,
            OperationBudget& budget) noexcept {
        if(target || !target_support)return Status::Precondition;
        auto st=source_support.validate_text_profile(source,budget);if(st!=Status::Ok)return st;
        NativeData next;
        st=target_support.create_sample(budget,next);if(st!=Status::Ok)return st;
        st=budget.charge(source.size(),1,source.size()*sizeof(Char));if(st!=Status::Ok)return st;
        try{
            constexpr auto kind=std::is_same_v<Char,char>?Kind::String8:Kind::String16;
            st=next.write({},{kind,source},budget);
            if(st==Status::Ok)target=std::move(next);
            return st;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }
};

} // namespace dds::xtypes::detail
