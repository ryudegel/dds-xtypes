#pragma once

#include "StaticScalarCodec.hpp"
#include "ScalarPrint.hpp"
#include <dds/xtypes/detail/NameValidation.hpp>
#include <string>
#include <type_traits>

namespace dds::xtypes::detail {

template<class Char>
class StaticTextCodec final {
    static_assert(std::is_same_v<Char,char> || std::is_same_v<Char,char16_t>);
    using Text=std::basic_string<Char>;
    static constexpr bool wide=std::is_same_v<Char,char16_t>;

public:
    // max_units는 이미 결정된 한 개의 호출 한도다. 0이면 빈 문자열만 허용한다.
    // narrow는 UTF-8 octet(종결 NUL 제외), wide는 UTF-16 code unit으로 센다.
    static Status size(const Text& value,std::size_t max_units,StaticScalarProfile profile,
                       OperationBudget& budget,std::size_t& out) noexcept {
        if(!valid(profile))return Status::InvalidArgument;
        if(value.size()>max_units)return Status::LimitExceeded;
        auto st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
        cdr::CdrSizeCalculator size(profile.version,profile.max_bytes);
        if(!(wide?size.wstring(value.size()):size.string(value.size())))return Status::LimitExceeded;
        out=size.size();return Status::Ok;
    }

    // native text와 진단 출력이 같은 UTF/NUL 도메인을 사용한다.
    static Status validate_text(const Text& value,OperationBudget& budget) noexcept {
        const auto work=budget.charge(value.size(),0,0);
        if(work!=Status::Ok)return work;
        if constexpr(wide)return valid_utf16_no_nul(value)?Status::Ok:Status::InvalidArgument;
        else return valid_utf8_no_nul(value)?Status::Ok:Status::InvalidArgument;
    }

    // 진단 바이트 한도를 적용한다. 좁은 UTF-8은 보존하고 wide 비ASCII unit은
    // 균일한 \uXXXX token으로 표시한다. 후보가 완성되기 전에는 기존 출력에 손대지 않는다.
    static Status print_data(const Text& value,std::size_t max_chars,OperationBudget& budget,
                             std::string& out) noexcept {
        if(max_chars<2 || value.size()>max_chars-2)return Status::LimitExceeded;
        auto status=validate_text(value,budget);
        if(status!=Status::Ok)return status;
        std::string candidate;
        status=append_diagnostic_text(candidate,"\"",max_chars,budget);
        if(status!=Status::Ok)return status;
        constexpr char hex[]="0123456789abcdef";
        for(const Char code:value){
            const auto unit=static_cast<std::make_unsigned_t<Char>>(code);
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
        status=append_diagnostic_text(candidate,"\"",max_chars,budget);
        if(status==Status::Ok)out.swap(candidate);
        return status;
    }

    static Status encode_atomic(const Text& value,std::size_t max_units,StaticScalarProfile profile,
                                OperationBudget& budget,std::vector<std::uint8_t>& out) noexcept {
        std::size_t measured=0;
        auto st=size(value,max_units,profile,budget,measured);if(st!=Status::Ok)return st;
        st=budget.charge(value.size(),value.size(),measured);if(st!=Status::Ok)return st;
        try {
            cdr::CdrBuffer buffer(profile.version,profile.endian,profile.max_bytes);
            if(!buffer.set_string_validation(cdr::StringValidation::Strict) ||
               !buffer.reserve_output(measured))return Status::Error;
            bool ok;
            if constexpr(wide)ok=cdr::ValueCodec::write_wstring(buffer,value,max_units);
            else ok=cdr::ValueCodec::write_string(buffer,value,max_units);
            if(!ok)return Status::InvalidArgument;
            if(buffer.input_size()!=measured)return Status::Error;
            std::vector<std::uint8_t> candidate;
            if(!buffer.exchange_output(candidate))return Status::Error;
            out.swap(candidate);return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }

    static Status decode_bare_exact(ByteView input,std::size_t max_units,StaticScalarProfile profile,
                                    Text& target,OperationBudget& budget) noexcept {
        if(!valid(profile))return Status::InvalidArgument;
        if(input.size>profile.max_bytes)return Status::LimitExceeded;
        if(!input.data || input.size<4)return Status::Malformed;
        if(target.capacity()>=(std::numeric_limits<std::size_t>::max)()/sizeof(Char))
            return Status::LimitExceeded;
        if(overlaps(&target,sizeof(target),input.data,input.size) ||
           overlaps(target.data(),(target.capacity()+1)*sizeof(Char),input.data,input.size) ||
           overlaps(&target,sizeof(target),&budget,sizeof(budget)))return Status::InvalidArgument;

        const auto payload=input.size-4;
        // Core의 bulk bytes와 별도로 UTF 전체 검사 work를 차감한다.
        auto st=budget.charge(payload,0,0);if(st!=Status::Ok)return st;
        st=reserve_core_decode(budget,{0,payload,8},input.size);if(st!=Status::Ok)return st;
        try {
            cdr::CdrBuffer buffer(profile.version,profile.endian,profile.max_bytes);
            if(!buffer.set_string_validation(cdr::StringValidation::Strict) ||
               !buffer.configure_decode_budgets(0,payload,8) ||
               !buffer.borrow_input(input.data,input.size))return Status::Error;
            // std::allocator 지원 값만 독립 후보에 읽고 exact 성공 후 swap한다.
            Text candidate;
            bool ok;
            if constexpr(wide)ok=cdr::ValueCodec::read_wstring(buffer,candidate,max_units);
            else ok=cdr::ValueCodec::read_string(buffer,candidate,max_units);
            if(!ok || buffer.remaining())return Status::Malformed;
            static_assert(noexcept(target.swap(candidate)));
            target.swap(candidate);return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }

private:
    static bool valid(StaticScalarProfile p) noexcept {
        return p.max_bytes && (p.version==cdr::CdrVersion::XCDR1 || p.version==cdr::CdrVersion::XCDR2) &&
            (p.endian==cdr::Endianness::LITTLE || p.endian==cdr::Endianness::BIG);
    }

    static bool overlaps(const void* a,std::size_t n,const void* b,std::size_t m) noexcept {
        const auto x=reinterpret_cast<std::uintptr_t>(a),y=reinterpret_cast<std::uintptr_t>(b);
        return n && m && (x>=y?x-y<m:y-x<n);
    }
};

} // namespace dds::xtypes::detail
