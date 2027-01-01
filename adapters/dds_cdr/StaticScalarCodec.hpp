// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "ScalarPrint.hpp"
#include <dds/cdr/CdrSizeCalculator.h>
#include <dds/cdr/ValueCodec.h>
#include <dds/xtypes/detail/ByteView.hpp>
#include <dds/xtypes/detail/OperationBudget.hpp>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <vector>
#include <new>

namespace dds::xtypes::detail {
// 검토된 독립 scalar publication만 허용한다. 임의 T의 swap/생성,
// allocator domain, indirect alias를 안전하다고 추측하지 않는다.
struct StaticScalarProfile {
    cdr::CdrVersion version;
    cdr::Endianness endian;
    std::size_t max_bytes;
};
// Generated enum bindings specialize StaticEnumTraits<E> by deriving from
// StaticEnumValues<E,bit_bound,...>. Native enum size is never a wire width.
template<class E> struct StaticEnumTraits {static constexpr bool enabled=false;};
template<class E,unsigned Bits,E... Values>
struct StaticEnumValues {
    static_assert(std::is_enum_v<E> && Bits && Bits<=32 && sizeof...(Values)>0);
    static_assert(sizeof(std::underlying_type_t<E>)<=4);
    static constexpr std::int64_t high=Bits<=8?127:Bits<=16?32767:2147483647;
    static_assert(((static_cast<std::int64_t>(Values)>=-high-1 &&
                    static_cast<std::int64_t>(Values)<=high) && ...),
                  "enumerator exceeds the signed Core storage width");
    static constexpr bool enabled=true;
    static constexpr unsigned bound=Bits;
    static constexpr bool accepts(E value) noexcept {return ((value==Values) || ...);}
};
template<class T,class Enable=void> struct ReviewedStaticScalar {
    // 고정 폭 정수와 IEEE binary32/64만 direct Core scalar로 처리한다.
    // char/wchar, long double, 임의 enum·객체를 native 크기만으로 허용하지 않는다.
    static constexpr bool supported=
        std::is_same_v<T,std::int8_t> || std::is_same_v<T,std::uint8_t> ||
        std::is_same_v<T,std::int16_t> || std::is_same_v<T,std::uint16_t> ||
        std::is_same_v<T,std::int32_t> || std::is_same_v<T,std::uint32_t> ||
        std::is_same_v<T,std::int64_t> || std::is_same_v<T,std::uint64_t> ||
        (std::is_same_v<T,float> && sizeof(float)==4 && std::numeric_limits<float>::is_iec559) ||
        (std::is_same_v<T,double> && sizeof(double)==8 && std::numeric_limits<double>::is_iec559);
    static constexpr std::size_t width=sizeof(T);
    static bool write(cdr::CdrBuffer& buffer,const T& value){return buffer.write_scalar(&value,width);}
    static bool read(cdr::CdrBuffer& buffer,T& value){return buffer.read_scalar(&value,width);}
};
template<class E> struct ReviewedStaticScalar<E,std::enable_if_t<StaticEnumTraits<E>::enabled>> {
    using Domain=StaticEnumTraits<E>;
    static constexpr bool supported=true;
    static constexpr std::size_t width=Domain::bound<=8?1:Domain::bound<=16?2:4;
    static bool write(cdr::CdrBuffer& b,E value){
        return Domain::accepts(value) && cdr::ValueCodec::write_enum(b,static_cast<std::int32_t>(value),Domain::bound);
    }
    static bool read(cdr::CdrBuffer& b,E& value){
        std::int32_t raw=0;
        if(!cdr::ValueCodec::read_enum(b,raw,Domain::bound))return false;
        const auto next=static_cast<E>(raw);
        if(static_cast<std::int32_t>(next)!=raw || !Domain::accepts(next))return false;
        value=next;return true;
    }
};
template<> struct ReviewedStaticScalar<bool> {
    static constexpr bool supported=true;
    static constexpr std::size_t width=1;
    static bool write(cdr::CdrBuffer& b,bool v){return cdr::ValueCodec::write_bool(b,v);}
    static bool read(cdr::CdrBuffer& b,bool& v){return cdr::ValueCodec::read_bool(b,v);}
};
// DynamicData/TypeArena와 독립적인 정적 실행 경로. Core의 동일 wire 규칙을
// 사용하며 명시 검토된 scalar만 지원한다.
template<class T> class StaticScalarCodec final {
    using Traits=ReviewedStaticScalar<T>;
    static bool valid(StaticScalarProfile p)noexcept {
        return p.max_bytes && (p.version==cdr::CdrVersion::XCDR1 || p.version==cdr::CdrVersion::XCDR2) &&
            (p.endian==cdr::Endianness::BIG || p.endian==cdr::Endianness::LITTLE);
    }
public:
    static Status size(const T&,StaticScalarProfile p,OperationBudget& budget,std::size_t& out)noexcept{
        if constexpr(!Traits::supported)return Status::Unsupported;
        else{
            if(!valid(p))return Status::InvalidArgument;
            auto st=budget.charge(1,1,0);if(st!=Status::Ok)return st;
            try{cdr::CdrSizeCalculator s(p.version,p.max_bytes);
                if(!s.scalar(Traits::width))return Status::LimitExceeded;
                out=s.size();return Status::Ok;
            }catch(const std::bad_alloc&){return Status::NoMemory;}catch(...){return Status::Error;}
        }
    }
    static Status encode_atomic(const T& value,StaticScalarProfile p,OperationBudget& budget,
                                std::vector<std::uint8_t>& out)noexcept{
        if constexpr(!Traits::supported)return Status::Unsupported;
        else{
            std::size_t n=0;auto st=size(value,p,budget,n);if(st!=Status::Ok)return st;
            st=budget.charge(1,1,n);if(st!=Status::Ok)return st;
            try{cdr::CdrBuffer b(p.version,p.endian,p.max_bytes);
                if(!b.reserve_output(n) || !Traits::write(b,value) || b.input_size()!=n)return Status::Error;
                std::vector<std::uint8_t> next;if(!b.exchange_output(next))return Status::Error;
                out.swap(next);return Status::Ok;
            }catch(const std::bad_alloc&){return Status::NoMemory;}catch(...){return Status::Error;}
        }
    }
    static Status print_data(const T& value,std::size_t max_chars,OperationBudget& budget,
                             std::string& out) noexcept {
        if constexpr(StaticEnumTraits<T>::enabled)
            return print_scalar_token(static_cast<std::int32_t>(value),max_chars,budget,out);
        else if constexpr(Traits::supported)
            return print_scalar_token(value,max_chars,budget,out);
        else return Status::Unsupported;
    }
    static Status decode_bare_exact(ByteView bytes,StaticScalarProfile p,T& target,OperationBudget& budget)noexcept{
        return decode(bytes,p,target,budget,nullptr);
    }
    static Status decode_bare_prefix(ByteView bytes,StaticScalarProfile p,T& target,OperationBudget& budget,
                                     std::size_t& consumed)noexcept{
        return decode(bytes,p,target,budget,&consumed);
    }
private:
    static Status decode(ByteView bytes,StaticScalarProfile p,T& target,OperationBudget& budget,
                         std::size_t* consumed)noexcept{
        if constexpr(!Traits::supported)return Status::Unsupported;
        else{
            if(!valid(p))return Status::InvalidArgument;
            if(bytes.size>p.max_bytes)return Status::LimitExceeded;
            if(!bytes.data || bytes.size<Traits::width || (!consumed && bytes.size!=Traits::width))return Status::Malformed;
            // publication output은 실제 input/budget과 비중첩이어야 한다.
            const auto overlaps=[](const void* a,std::size_t n,const void* b,std::size_t m)noexcept {
                const auto x=reinterpret_cast<std::uintptr_t>(a),y=reinterpret_cast<std::uintptr_t>(b);
                return n && m && (x>=y?x-y<m:y-x<n);
            };
            if(overlaps(&target,sizeof(T),bytes.data,bytes.size) || overlaps(&target,sizeof(T),&budget,sizeof(budget)) ||
               (consumed && (overlaps(consumed,sizeof(*consumed),bytes.data,bytes.size) ||
                 overlaps(consumed,sizeof(*consumed),&budget,sizeof(budget)) || overlaps(consumed,sizeof(*consumed),&target,sizeof(T)))))
                return Status::InvalidArgument;
            auto st=reserve_core_decode(budget,{0,Traits::width,8},Traits::width);
            if(st!=Status::Ok)return st;
            try{
                cdr::CdrBuffer b(p.version,p.endian,p.max_bytes);
                if(!b.configure_decode_budgets(0,Traits::width,8) || !b.borrow_input(bytes.data,Traits::width))return Status::Error;
                T candidate{};
                if(!Traits::read(b,candidate) || b.remaining()!=0)return Status::Malformed;
                static_assert(std::is_nothrow_copy_assignable_v<T> && std::is_trivially_destructible_v<T>);
                target=candidate;if(consumed)*consumed=Traits::width;return Status::Ok;
            }catch(const std::bad_alloc&){return Status::NoMemory;}catch(...){return Status::Error;}
        }
    }
};
}
