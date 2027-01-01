// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "StaticScalarCodec.hpp"
#include <cstddef>

#include <dds/cdr/CdrSizeCalculator.h>
#include <dds/cdr/ValueCodec.h>
#include <dds/xtypes/detail/CanonicalBoolean.hpp>
#include <dds/xtypes/detail/ByteView.hpp>
#include <dds/xtypes/detail/OperationBudget.hpp>
#include <new>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {

// XCDR1/2 bare primitive sequence는 동일 pinned Core count/array 경로를 사용한다.
// Xcdr2Only는 기존 XCDR2 전용 호출의 representation 계약을 유지한다.
template<class Element,bool Xcdr2Only=false>
class PrimitiveSequenceCodec final {
    static_assert((ReviewedStaticScalar<Element>::supported && !std::is_same_v<Element,bool> && !std::is_enum_v<Element>) ||
                  std::is_same_v<Element,std::byte>,
                  "Use uint8_t for canonical Boolean and std::byte for unrestricted octets.");
public:
    PrimitiveSequenceCodec(cdr::Endianness endian,std::size_t max_elements,std::size_t max_bytes,
                           cdr::CdrVersion version=cdr::CdrVersion::XCDR2)
        : endian_(endian),max_elements_(max_elements),max_bytes_(max_bytes),version_(version) {
        if ((endian!=cdr::Endianness::BIG && endian!=cdr::Endianness::LITTLE) ||
            (version!=cdr::CdrVersion::XCDR1 && version!=cdr::CdrVersion::XCDR2) ||
            (Xcdr2Only && version!=cdr::CdrVersion::XCDR2))
            throw std::invalid_argument("primitive sequence representation");
    }

    std::size_t encoded_size(std::size_t count) const {
        if (count>max_elements_ || count>(std::numeric_limits<std::uint32_t>::max)())
            throw std::length_error("primitive sequence XCDR2 element limit");
        cdr::CdrSizeCalculator size(version_,max_bytes_);
        if (!size.sequence(count,sizeof(Element)))
            throw std::length_error("primitive sequence XCDR2 byte limit");
        return size.size();
    }

    std::vector<std::uint8_t> encode(const Element* input,std::size_t count) const {
        if (count && !input) throw std::invalid_argument("primitive sequence XCDR2 input");
        const auto size=encoded_size(count);
        if constexpr (std::is_same_v<Element,std::uint8_t>) require_boolean_octets(input,count);
        cdr::CdrBuffer buffer(version_,endian_,max_bytes_);
        if (!buffer.reserve_output(size) ||
                !cdr::ValueCodec::write_primitive_sequence(buffer,input,count,sizeof(*input),max_elements_))
            throw std::length_error("primitive sequence XCDR2 write");
        if (buffer.input_size()!=size) throw std::logic_error("primitive sequence XCDR2 size mismatch");
        std::vector<std::uint8_t> output;
        if (!buffer.exchange_output(output)) throw std::logic_error("primitive sequence XCDR2 output state");
        return output;
    }

    // 정적 TypeSupport의 size/encode는 기존 payload codec의 범위/크기 계산을 재사용한다.
    Status size_checked(std::size_t count,OperationBudget& budget,std::size_t& out) const noexcept {
        const auto st=budget.charge(1,0,0);
        if(st!=Status::Ok)return st;
        try {const auto size=encoded_size(count);out=size;return Status::Ok;}
        catch(const std::length_error&){return Status::LimitExceeded;}
        catch(const std::bad_alloc&){return Status::NoMemory;}
        catch(...){return Status::Error;}
    }
    Status encode_atomic(const std::vector<Element>& value,OperationBudget& budget,
                         std::vector<std::uint8_t>& out) const noexcept {
        std::size_t size=0;
        auto st=size_checked(value.size(),budget,size);
        if(st!=Status::Ok)return st;
        st=budget.charge(value.size(),value.size(),size);
        if(st!=Status::Ok)return st;
        if constexpr(std::is_same_v<Element,std::uint8_t>){
            st=budget.charge(value.size(),0,0);if(st!=Status::Ok)return st;
        }
        try {
            auto candidate=encode(value.data(),value.size());
            out.swap(candidate);return Status::Ok;
        }catch(const std::length_error&){return Status::LimitExceeded;}
         catch(const std::invalid_argument&){return Status::InvalidArgument;}
         catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(...){return Status::Error;}
    }

    // 정확한 frame, 상위 work와 Core split 예산을 확인한 뒤에만 후보를 생성한다.
    // 같은 std::allocator vector의 swap이 최종 발행이며 실패 시 대상은 그대로다.
    Status decode_exact_atomic(ByteView input,std::vector<Element>& target,OperationBudget& budget) const noexcept {
        if(input.size>max_bytes_)return Status::LimitExceeded;
        if(!input.data || input.size<sizeof(std::uint32_t))return Status::Malformed;
        constexpr auto max=(std::numeric_limits<std::size_t>::max)();
        if(target.capacity()>max/sizeof(Element))return Status::LimitExceeded;
        const auto overlaps=[](const void* a,std::size_t n,const void* b,std::size_t m)noexcept {
            const auto x=reinterpret_cast<std::uintptr_t>(a),y=reinterpret_cast<std::uintptr_t>(b);
            return n && m && (x>=y?x-y<m:y-x<n);
        };
        if(overlaps(input.data,input.size,&budget,sizeof(budget)) ||
           overlaps(input.data,input.size,&target,sizeof(target)) ||
           overlaps(input.data,input.size,target.data(),target.capacity()*sizeof(Element)))
            return Status::InvalidArgument;
        auto st=reserve_core_decode(budget,{0,input.size,8},input.size);
        if(st!=Status::Ok)return st;
        try {
            return decode_to_impl(input.data,input.size,[&](std::size_t count,const auto& read) {
                if(count>max/sizeof(Element))return Status::LimitExceeded;
                const auto work=budget.charge(count,count,count*sizeof(Element));
                if(work!=Status::Ok)return work;
                if constexpr(std::is_same_v<Element,std::uint8_t>){
                    const auto validate=budget.charge(count,0,0);
                    if(validate!=Status::Ok)return validate;
                }
                std::vector<Element> candidate(count);
                read(candidate.data());
                static_assert(noexcept(target.swap(candidate)));
                target.swap(candidate);return Status::Ok;
            },true);
        }catch(const std::length_error&){return Status::LimitExceeded;}
         catch(const std::invalid_argument&){return Status::Malformed;}
         catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(...){return Status::Error;}
    }

    // The owner stages a typed range, calls the reader within this call, and
    // only publishes after it returns. It must not retain the reader callback.
    template<class OutputOwner>
    auto decode_to(const std::uint8_t* input,std::size_t size,OutputOwner&& owner) const {
        return decode_to_impl(input,size,std::forward<OutputOwner>(owner),false);
    }

private:
    template<class OutputOwner>
    auto decode_to_impl(const std::uint8_t* input,std::size_t size,OutputOwner&& owner,bool bounded) const {
        if (size>max_bytes_) throw std::length_error("primitive sequence XCDR2 byte limit");
        if (!input || size<sizeof(std::uint32_t))
            throw std::invalid_argument("primitive sequence XCDR2 payload extent");
        cdr::CdrBuffer buffer(version_,endian_,max_bytes_);
        // 기존 legacy 호출은 유지하고, TypeSupport 호출에만 상위에서 예약한 split을 적용한다.
        if(bounded && !buffer.configure_decode_budgets(0,size,8))
            throw std::logic_error("primitive sequence XCDR2 decode budget");
        std::uint32_t count=0;
        if (!buffer.borrow_input(input,size) || !buffer.read_scalar(&count,sizeof(count)) ||
                encoded_size(count)!=size)
            throw std::invalid_argument("primitive sequence XCDR2 payload");
        return std::forward<OutputOwner>(owner)(static_cast<std::size_t>(count),[&](Element* out) {
            if (!cdr::ValueCodec::read_primitive_array(buffer,out,count,sizeof(Element)) ||
                    buffer.remaining()!=0)
                throw std::invalid_argument("primitive sequence XCDR2 values");
            if constexpr (std::is_same_v<Element,std::uint8_t>) require_boolean_octets(out,count);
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
    cdr::Endianness endian_;
    std::size_t max_elements_;
    std::size_t max_bytes_;
    cdr::CdrVersion version_;
};
template<class Element>
using PrimitiveSequenceXcdr2=PrimitiveSequenceCodec<Element,true>;

} // namespace dds::xtypes::detail

namespace dds::xtypes::detail {
// Boolean storage uses canonical octets, not the native bool representation.
using BooleanSequenceXcdr2=PrimitiveSequenceXcdr2<std::uint8_t>;
using Int32SequenceXcdr2=PrimitiveSequenceXcdr2<std::int32_t>;
} // namespace dds::xtypes::detail
