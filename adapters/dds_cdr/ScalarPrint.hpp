// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <dds/xtypes/detail/OperationBudget.hpp>
#include <dds/xtypes/detail/NameValidation.hpp>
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
    static_assert((std::is_integral_v<T> && sizeof(T)<=sizeof(std::uint64_t)) ||
                  std::is_same_v<T,float> || std::is_same_v<T,double> || std::is_enum_v<T>);
    if constexpr(std::is_enum_v<T>)return scalar_token_view(static_cast<std::underlying_type_t<T>>(value),chars,token);
    else{
        if constexpr(std::is_same_v<T,bool>)token=value?"true":"false";
        else{
            const auto result=std::to_chars(chars,chars+sizeof(chars),value);
            if(result.ec!=std::errc{})return Status::Error;
            token={chars,static_cast<std::size_t>(result.ptr-chars)};
        }
        return Status::Ok;
    }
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
// field 이름 reflection 없이 선언 MemberId를 공통 진단 label로 사용한다.
inline Status append_member_label(std::string& candidate,std::uint32_t id,bool first,std::size_t max_chars,
                                  OperationBudget& budget) noexcept {
    if(!first){
        const auto st=append_diagnostic_text(candidate,", ",max_chars,budget);
        if(st!=Status::Ok)return st;
    }
    const auto st=append_diagnostic_scalar(id,candidate,max_chars,budget);
    return st==Status::Ok?append_diagnostic_text(candidate,": ",max_chars,budget):st;
}
// 정적 값 또는 bound DAT 원소를 기존 후보의 일부로 출력한다.
template<class Append>
Status append_list_tokens(std::size_t count,std::size_t max_chars,OperationBudget& budget,
                          std::string& candidate,Append append,bool depth_entered=false) noexcept {
    auto st=budget.admit_print_list(count,depth_entered);
    if(st!=Status::Ok)return st;
    st=append_diagnostic_text(candidate,"[",max_chars,budget);
    if(st!=Status::Ok)return st;
    for(std::size_t i=0;i<count;++i){
        if(i){
            st=append_diagnostic_text(candidate,", ",max_chars,budget);
            if(st!=Status::Ok)return st;
        }
        st=append(i,candidate);
        if(st!=Status::Ok)return st;
    }
    return append_diagnostic_text(candidate,"]",max_chars,budget);
}

template<class Append>
Status print_list_tokens(std::size_t count,std::size_t max_chars,OperationBudget& budget,
                         std::string& out,Append append) noexcept {
    std::string candidate;
    const auto st=append_list_tokens(count,max_chars,budget,candidate,append);
    if(st==Status::Ok)out.swap(candidate);
    return st;
}
// 외부 문자열은 완성된 후보만 발행한다. 기존 scalar 진단도 같은 formatter를 사용한다.
template<class T>
Status print_scalar_token(T value,std::size_t max_chars,OperationBudget& budget,std::string& out) noexcept {
    std::string candidate;
    const auto st=append_diagnostic_scalar(value,candidate,max_chars,budget);
    if(st==Status::Ok)out.swap(candidate);
    return st;
}

// native text와 진단 출력이 같은 UTF/NUL 도메인을 사용한다.
template<class Char>
Status validate_text_units(const std::basic_string<Char>& value,OperationBudget& budget) noexcept {
    static_assert(std::is_same_v<Char,char> || std::is_same_v<Char,char16_t>);
    const auto work=budget.charge(value.size(),0,0);
    if(work!=Status::Ok)return work;
    if constexpr(std::is_same_v<Char,char16_t>)return valid_utf16_no_nul(value)?Status::Ok:Status::InvalidArgument;
    else return valid_utf8_no_nul(value)?Status::Ok:Status::InvalidArgument;
}

// 진단 바이트 한도를 적용한다. 좁은 UTF-8은 보존하고 wide 비ASCII unit은
// 균일한 \uXXXX token으로 표시한다. caller의 바깥 후보 안에서만 결과를 조립한다.
template<class Char>
Status append_text_token(const std::basic_string<Char>& value,std::string& candidate,std::size_t max_chars,
                         OperationBudget& budget) noexcept {
    constexpr bool wide=std::is_same_v<Char,char16_t>;
    if(candidate.size()>max_chars || max_chars-candidate.size()<2 ||
       value.size()>max_chars-candidate.size()-2)return Status::LimitExceeded;
    auto status=validate_text_units(value,budget);
    if(status!=Status::Ok)return status;
    status=append_diagnostic_text(candidate,"\"",max_chars,budget);
    if(status!=Status::Ok)return status;
    constexpr char hex[]="0123456789abcdef";
    for(const Char code:value){
        const auto unit=static_cast<std::uint32_t>(static_cast<std::make_unsigned_t<Char>>(code));
        if(unit=='"' || unit=='\\'){
            const char escaped[]={'\\',static_cast<char>(unit)};
            status=append_diagnostic_text(candidate,{escaped,sizeof(escaped)},max_chars,budget,1);
        }else if(unit<0x20 || unit==0x7f || (wide && unit>0x7f)){
            const char escaped[]={'\\','u',hex[(unit>>12)&15],hex[(unit>>8)&15],
                hex[(unit>>4)&15],hex[unit&15]};
            status=append_diagnostic_text(candidate,{escaped,sizeof(escaped)},max_chars,budget,1);
        }else{
            char byte;
            if constexpr(wide)byte=static_cast<char>(unit);
            else byte=code;
            status=append_diagnostic_text(candidate,{&byte,1},max_chars,budget,1);
        }
        if(status!=Status::Ok)return status;
    }
    return append_diagnostic_text(candidate,"\"",max_chars,budget);
}

// root 값 진단은 완성된 문자열만 외부 caller에 발행한다.
template<class Char>
Status print_text_token(const std::basic_string<Char>& value,std::size_t max_chars,OperationBudget& budget,
                        std::string& out) noexcept {
    std::string candidate;
    const auto status=append_text_token(value,candidate,max_chars,budget);
    if(status==Status::Ok)out.swap(candidate);
    return status;
}
}
