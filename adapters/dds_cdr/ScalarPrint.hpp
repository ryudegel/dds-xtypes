#pragma once
#include <dds/xtypes/detail/OperationBudget.hpp>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <new>
#include <string>
#include <string_view>
#include <stdexcept>
#include <type_traits>

namespace dds::xtypes::detail {
// Locale에 독립적인 기본 scalar token. caller stack의 수명 안에서만 view를 사용한다.
template<class T>
Status scalar_token_view(T value,char (&chars)[32],std::string_view& token) noexcept {
    static_assert(std::is_integral_v<T> && sizeof(T)<=sizeof(std::uint64_t));
    if constexpr(std::is_same_v<T,bool>)token=value?"true":"false";
    else{
        const auto result=std::to_chars(chars,chars+sizeof(chars),value);
        if(result.ec!=std::errc{})return Status::Error;
        token={chars,static_cast<std::size_t>(result.ptr-chars)};
    }
    return Status::Ok;
}
// 후보에만 토큰을 붙인다. 전체 출력 한도와 논리 작업량을 먼저 확인한다.
inline Status append_diagnostic_text(std::string& candidate,std::string_view token,std::size_t max_chars,
                                     OperationBudget& budget,std::size_t items=0) noexcept {
    if(candidate.size()>max_chars || token.size()>max_chars-candidate.size())return Status::LimitExceeded;
    const auto st=budget.charge(token.size(),items,token.size());
    if(st!=Status::Ok)return st;
    try{
        if(!token.empty())candidate.append(token.data(),token.size());
        return Status::Ok;
    }catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(const std::length_error&){return Status::LimitExceeded;}
     catch(...){return Status::Error;}
}
template<class T>
Status append_diagnostic_scalar(T value,std::string& candidate,std::size_t max_chars,
                                OperationBudget& budget) noexcept {
    char chars[32];
    std::string_view token;
    const auto st=scalar_token_view(value,chars,token);
    return st==Status::Ok?append_diagnostic_text(candidate,token,max_chars,budget,1):st;
}
// 외부 문자열은 완성된 후보만 발행한다. 기존 scalar 진단도 같은 formatter를 사용한다.
template<class T>
Status print_scalar_token(T value,std::size_t max_chars,OperationBudget& budget,std::string& out) noexcept {
    std::string candidate;
    const auto st=append_diagnostic_scalar(value,candidate,max_chars,budget);
    if(st==Status::Ok)out.swap(candidate);
    return st;
}
}
