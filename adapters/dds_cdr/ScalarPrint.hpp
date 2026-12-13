#pragma once
#include <dds/xtypes/detail/OperationBudget.hpp>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <new>
#include <string>
#include <string_view>
#include <type_traits>

namespace dds::xtypes::detail {
// Locale에 독립적인 기본 scalar token. 한도 확인 후 완성된 문자열만 발행한다.
template<class T>
Status print_scalar_token(T value,std::size_t max_chars,OperationBudget& budget,std::string& out) noexcept {
    static_assert(std::is_integral_v<T> && sizeof(T)<=sizeof(std::uint64_t));
    char chars[32];
    std::string_view token;
    if constexpr(std::is_same_v<T,bool>)token=value?"true":"false";
    else{
        const auto result=std::to_chars(chars,chars+sizeof(chars),value);
        if(result.ec!=std::errc{})return Status::Error;
        token={chars,static_cast<std::size_t>(result.ptr-chars)};
    }
    if(token.size()>max_chars)return Status::LimitExceeded;
    const auto st=budget.charge(token.size(),1,token.size());
    if(st!=Status::Ok)return st;
    try{
        std::string candidate(token);out.swap(candidate);return Status::Ok;
    }catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(...){return Status::Error;}
}
}
