#pragma once

#include "DynamicExecutionTypeSupport.hpp"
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
                            const DynamicExecutionTypeSupport& target_support,const SampleRef& target,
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
Status copy_text_from_dynamic(const DynamicExecutionTypeSupport& source_support,const ConstSampleRef& source,
                              const StaticTypeSupport<std::basic_string<Char>>& target_support,
                              const SampleRef& target,OperationBudget& budget) noexcept {
    std::basic_string<Char> value;
    const auto status=source_support.get_text(source,budget,value);
    if(status!=Status::Ok)return status;
    return target_support.set_text_candidate(target,std::move(value),budget);
}

} // namespace dds::xtypes::detail
