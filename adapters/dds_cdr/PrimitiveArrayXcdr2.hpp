// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "StaticScalarCodec.hpp"
#include <cstddef>

#include <dds/cdr/CdrSizeCalculator.h>
#include <dds/cdr/ValueCodec.h>
#include <dds/xtypes/detail/CanonicalBoolean.hpp>
#include <dds/xtypes/detail/OperationBudget.hpp>
#include <dds/xtypes/detail/ByteView.hpp>
#include <algorithm>
#include <array>
#include <cstring>
#include <limits>
#include <new>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {

// IDL flat order의 primitive 배열은 XCDR1/2 공용 Core 경로로 처리한다.
// 기존 XCDR2 전용 alias는 representation 변경을 허용하지 않는다.
template<class Element,bool Xcdr2Only=false>
class PrimitiveArrayCodec final {
    static_assert((ReviewedStaticScalar<Element>::supported && !std::is_same_v<Element,bool> && !std::is_enum_v<Element>) ||
                  std::is_same_v<Element,std::byte>,
                  "Use uint8_t for canonical Boolean and std::byte for unrestricted octets.");
public:
    PrimitiveArrayCodec(cdr::Endianness endian,std::size_t elements,std::size_t max_bytes,
                        cdr::CdrVersion version=cdr::CdrVersion::XCDR2)
        : endian_(endian),elements_(elements),size_(payload_size(endian,elements,max_bytes,version)),version_(version) {}

    std::size_t encoded_size() const noexcept { return size_; }

    // 고정 배열 크기는 객체 생성 시 검증된 extent를 사용한다.
    Status size_checked(OperationBudget& budget,std::size_t& out) const noexcept {
        const auto st=budget.charge(1,0,0);
        if(st==Status::Ok)out=size_;
        return st;
    }

    // 기존 Core 배열 인코더를 재사용하고 성공 후에만 출력 버퍼를 교체한다.
    Status encode_atomic(const Element* input,std::size_t count,OperationBudget& budget,
                         std::vector<std::uint8_t>& out) const noexcept {
        if(!input || count!=elements_)return Status::InvalidArgument;
        const auto st=budget.charge(count,count,size_);
        if(st!=Status::Ok)return st;
        if constexpr(std::is_same_v<Element,std::uint8_t>){
            const auto validate=budget.charge(count,0,0);
            if(validate!=Status::Ok)return validate;
        }
        try{
            auto candidate=encode(input,count);
            out.swap(candidate);
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(const std::invalid_argument&){return Status::InvalidArgument;}
         catch(...){return Status::Error;}
    }

    // 기존 논리 예산은 유지한다. 배열 전체 검사 후 대상에 한 번만 쓴다.
    // Core 실패 또는 budget 부족 시 기존 표본에는 쓰지 않는다.
    Status decode_exact_atomic(ByteView input,Element* target,std::size_t count,
                               OperationBudget& budget) const noexcept {
        if(!target || count!=elements_ || (!input.data && input.size))return Status::InvalidArgument;
        if(input.size!=size_)return Status::Malformed;
        if(count>(std::numeric_limits<std::size_t>::max)()/sizeof(Element))return Status::LimitExceeded;
        const auto bytes=count*sizeof(Element);
        const auto overlaps=[](const void* a,std::size_t an,const void* b,std::size_t bn) noexcept {
            if(!an || !bn)return false;
            const auto x=reinterpret_cast<std::uintptr_t>(a),y=reinterpret_cast<std::uintptr_t>(b);
            return x<=y?y-x<an:x-y<bn;
        };
        if(overlaps(input.data,input.size,target,bytes) ||
           overlaps(input.data,input.size,&budget,sizeof(budget)) ||
           overlaps(target,bytes,&budget,sizeof(budget)))return Status::InvalidArgument;
        auto st=reserve_core_decode(budget,{0,input.size,8},input.size);
        if(st!=Status::Ok)return st;
        st=budget.charge(count,count,bytes);
        if(st!=Status::Ok)return st;
        st=budget.charge(count,count,bytes);
        if(st!=Status::Ok)return st;
        if constexpr(std::is_same_v<Element,std::uint8_t>){
            st=budget.charge(count,0,0);if(st!=Status::Ok)return st;
        }
        // A bare fixed array starts at origin zero and has no length prefix.
        // Check the entire Boolean domain before publishing any element.
        if(input.size!=bytes)return Status::Malformed;
        if constexpr(std::is_same_v<Element,std::uint8_t>){
            if(!canonical_boolean_octets(input.data,count))return Status::Malformed;
        }
        if(direct_copy()){
            std::memcpy(target,input.data,bytes);
            return Status::Ok;
        }
        // Core validates the complete read before its nonthrowing endian copy.
        // The exact extent was checked above. No fallible post-copy operation.
        try{
            cdr::CdrBuffer buffer(version_,endian_,size_);
            if(!buffer.configure_decode_budgets(0,size_,8))return Status::Error;
            if(!buffer.borrow_input(input.data,input.size) ||
               !cdr::ValueCodec::read_primitive_array(buffer,target,count,sizeof(Element)))
                return Status::Malformed;
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }

    std::vector<std::uint8_t> encode(const Element* input,std::size_t count) const {
        if (!input || count!=elements_) throw std::invalid_argument("primitive array XCDR2 input extent");
        if constexpr (std::is_same_v<Element,std::uint8_t>) require_boolean_octets(input,count);
        // A byte array has no alignment gaps or endian conversion. Construct
        // the new output directly from the input range before publishing it.
        if constexpr(sizeof(Element)==1){
            const auto* first=reinterpret_cast<const std::uint8_t*>(input);
            return std::vector<std::uint8_t>(first,first+count);
        }
        cdr::CdrBuffer buffer(version_,endian_,size_);
        if (!buffer.reserve_output(size_) ||
                !cdr::ValueCodec::write_primitive_array(buffer,input,count,sizeof(Element)))
            throw std::length_error("primitive array XCDR2 write");
        if (buffer.input_size()!=size_) throw std::logic_error("primitive array XCDR2 size mismatch");
        std::vector<std::uint8_t> output;
        if (!buffer.exchange_output(output)) throw std::logic_error("primitive array XCDR2 output state");
        return output;
    }

    // The owner supplies a scoped output span with the fixed element extent.
    template<class OutputOwner>
    auto decode_to(const std::uint8_t* input,std::size_t size,OutputOwner&& owner) const {
        return decode_to_impl(input,size,std::forward<OutputOwner>(owner));
    }

private:
    template<class OutputOwner>
    auto decode_to_impl(const std::uint8_t* input,std::size_t size,OutputOwner&& owner) const {
        if (!input || size!=size_) throw std::invalid_argument("primitive array XCDR2 payload extent");
        cdr::CdrBuffer buffer(version_,endian_,size_);
        if (!buffer.borrow_input(input,size)) throw std::invalid_argument("primitive array XCDR2 input");
        return std::forward<OutputOwner>(owner)(elements_,[&](Element* out) {
            if (!cdr::ValueCodec::read_primitive_array(buffer,out,elements_,sizeof(Element)) ||
                    buffer.remaining()!=0)
                throw std::invalid_argument("primitive array XCDR2 payload");
            if constexpr (std::is_same_v<Element,std::uint8_t>) require_boolean_octets(out,elements_);
        });
    }

public:
    std::vector<Element> decode_exact(const std::uint8_t* input,std::size_t size) const {
        return decode_to(input,size,[](std::size_t count,const auto& read) {
            std::vector<Element> values(count);
            read(values.data());
            return values;
        });
    }

private:
    bool direct_copy() const noexcept {
        if constexpr(sizeof(Element)==1)return true;
        else return cdr::ValueCodec::native_order(endian_);
    }
    static std::size_t payload_size(cdr::Endianness endian,std::size_t elements,std::size_t max_bytes,
                                    cdr::CdrVersion version) {
        if ((endian!=cdr::Endianness::BIG && endian!=cdr::Endianness::LITTLE) || !elements ||
            (version!=cdr::CdrVersion::XCDR1 && version!=cdr::CdrVersion::XCDR2) ||
            (Xcdr2Only && version!=cdr::CdrVersion::XCDR2))
            throw std::invalid_argument("primitive array representation/schema");
        cdr::CdrSizeCalculator size(version,max_bytes);
        if (!size.array(elements,sizeof(Element))) throw std::length_error("primitive array XCDR2 byte limit");
        return size.size();
    }

    cdr::Endianness endian_;
    std::size_t elements_;
    std::size_t size_;
    cdr::CdrVersion version_;
};
template<class Element>
using PrimitiveArrayXcdr2=PrimitiveArrayCodec<Element,true>;

} // namespace dds::xtypes::detail

namespace dds::xtypes::detail {
// Boolean storage uses canonical octets, not the native bool representation.
using BooleanArrayXcdr2=PrimitiveArrayXcdr2<std::uint8_t>;
using Int32ArrayXcdr2=PrimitiveArrayXcdr2<std::int32_t>;
} // namespace dds::xtypes::detail
