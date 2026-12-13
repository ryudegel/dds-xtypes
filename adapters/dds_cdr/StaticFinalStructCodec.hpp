#pragma once

#include "StaticScalarCodec.hpp"

#include <utility>

namespace dds::xtypes::detail {

// 선언 순서와 member ID는 사용자가 검토한 구체 타입의 descriptor에서 공급한다.
template<std::uint32_t MemberId, auto Pointer>
struct StaticField {
    static_assert(std::is_member_object_pointer_v<decltype(Pointer)>);
    static constexpr auto id=MemberId;
    static constexpr auto pointer=Pointer;
};

template<class T,class... Fields>
class StaticFinalStructCodec final {
    template<class F>
    using Field=std::remove_reference_t<decltype(std::declval<T&>().*F::pointer)>;
    static constexpr bool supported=sizeof...(Fields)>0 && std::is_aggregate_v<T> &&
        std::is_trivially_copyable_v<T> && std::is_nothrow_default_constructible_v<T> &&
        std::is_nothrow_copy_assignable_v<T> && (ReviewedStaticScalar<Field<Fields>>::supported && ...);

public:
    static Status size(const T&,StaticScalarProfile p,OperationBudget& budget,std::size_t& out) noexcept {
        if constexpr(!supported)return Status::Unsupported;
        else{
            if(!valid(p))return Status::InvalidArgument;
            const auto st=budget.charge(sizeof...(Fields),sizeof...(Fields),0);
            if(st!=Status::Ok)return st;
            cdr::CdrSizeCalculator s(p.version,p.max_bytes);
            // 필드별 독립 크기를 더하지 않고 단일 CDR 정렬 원점을 이어간다.
            if(!(s.scalar(ReviewedStaticScalar<Field<Fields>>::width) && ...))return Status::LimitExceeded;
            out=s.size();return Status::Ok;
        }
    }

    static Status encode_atomic(const T& sample,StaticScalarProfile p,OperationBudget& budget,
                                std::vector<std::uint8_t>& out) noexcept {
        if constexpr(!supported)return Status::Unsupported;
        else{
            std::size_t measured=0;auto st=size(sample,p,budget,measured);if(st!=Status::Ok)return st;
            st=budget.charge(sizeof...(Fields),0,measured);if(st!=Status::Ok)return st;
            try{
                cdr::CdrBuffer b(p.version,p.endian,p.max_bytes);
                if(!b.reserve_output(measured) ||
                   !(ReviewedStaticScalar<Field<Fields>>::write(b,sample.*Fields::pointer) && ...) ||
                   b.input_size()!=measured)return Status::Error;
                std::vector<std::uint8_t> next;if(!b.exchange_output(next))return Status::Error;
                out.swap(next);return Status::Ok;
            }catch(const std::bad_alloc&){return Status::NoMemory;}
             catch(...){return Status::Error;}
        }
    }

    static Status decode_bare_exact(ByteView input,StaticScalarProfile p,T& target,
                                    OperationBudget& budget) noexcept {
        if constexpr(!supported)return Status::Unsupported;
        else{
            if(!valid(p))return Status::InvalidArgument;
            if(input.size>p.max_bytes)return Status::LimitExceeded;
            if(!input.data)return Status::Malformed;
            if(overlaps(&target,sizeof(T),input.data,input.size) ||
               overlaps(&target,sizeof(T),&budget,sizeof(budget)))return Status::InvalidArgument;
            std::size_t measured=0;auto st=size(target,p,budget,measured);if(st!=Status::Ok)return st;
            if(input.size!=measured)return Status::Malformed;
            st=reserve_core_decode(budget,{0,measured,8},measured);if(st!=Status::Ok)return st;
            try{
                cdr::CdrBuffer b(p.version,p.endian,p.max_bytes);
                if(!b.configure_decode_budgets(0,measured,8) ||
                   !b.borrow_input(input.data,input.size))return Status::Error;
                // 기존 대상의 비직렬화 상태를 보존하며 독립 typed 후보에만 읽는다.
                T candidate=target;
                if(!(ReviewedStaticScalar<Field<Fields>>::read(b,candidate.*Fields::pointer) && ...) ||
                   b.remaining())return Status::Malformed;
                target=candidate;return Status::Ok;
            }catch(const std::bad_alloc&){return Status::NoMemory;}
             catch(...){return Status::Error;}
        }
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
