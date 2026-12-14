#pragma once

#include "StaticScalarCodec.hpp"

#include <optional>
#include <memory>
#include <utility>

namespace dds::xtypes::detail {

// 선언 순서와 member ID는 사용자가 검토한 구체 타입의 descriptor에서 공급한다.
template<std::uint32_t MemberId, auto Pointer>
struct StaticField {
    static_assert(std::is_member_object_pointer_v<decltype(Pointer)>);
    static constexpr auto id=MemberId;
    static constexpr auto pointer=Pointer;
};

template<class T> struct StaticFinalFieldTraits {
    using Value=T;
    static constexpr bool optional=false;
};
template<class T> struct StaticFinalFieldTraits<std::optional<T>> {
    using Value=T;
    static constexpr bool optional=true;
};

template<class T,class... Fields>
class StaticFinalStructCodec final {
    template<class F>
    using Field=std::remove_reference_t<decltype(std::declval<T&>().*F::pointer)>;
    template<class V> using Traits=ReviewedStaticScalar<typename StaticFinalFieldTraits<V>::Value>;
    static constexpr bool optional=(StaticFinalFieldTraits<Field<Fields>>::optional || ...);
    static constexpr bool supported=sizeof...(Fields)>0 && std::is_aggregate_v<T> &&
        std::is_nothrow_copy_constructible_v<T> && std::is_trivially_destructible_v<T> &&
        std::is_nothrow_copy_assignable_v<T> && (Traits<Field<Fields>>::supported && ...);

public:
    // 내부 TypeSupport는 이미 검토된 field pack의 codec 조건만 재사용한다.
    static constexpr bool reviewed=supported;
    static Status size(const T& sample,StaticScalarProfile p,OperationBudget& budget,std::size_t& out) noexcept {
        if constexpr(!supported)return Status::Unsupported;
        else{
            if(!valid(p))return Status::InvalidArgument;
            if(optional && p.version!=cdr::CdrVersion::XCDR2)return Status::Unsupported;
            const auto st=budget.charge(sizeof...(Fields),sizeof...(Fields),0);
            if(st!=Status::Ok)return st;
            cdr::CdrSizeCalculator s(p.version,p.max_bytes);
            // 필드별 독립 크기를 더하지 않고 단일 CDR 정렬 원점을 이어간다.
            if(!(size_field(s,sample.*Fields::pointer) && ...))return Status::LimitExceeded;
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
                   !(write_field(b,sample.*Fields::pointer) && ...) ||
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
            if(optional && p.version!=cdr::CdrVersion::XCDR2)return Status::Unsupported;
            if(input.size>p.max_bytes)return Status::LimitExceeded;
            if(!input.data)return Status::Malformed;
            // budget 차감 자체도 입력을 손상시킬 수 있으므로 세 범위의 비중첩을 확인한다.
            if(overlaps(&target,sizeof(T),input.data,input.size) ||
               overlaps(&target,sizeof(T),&budget,sizeof(budget)) ||
               overlaps(input.data,input.size,&budget,sizeof(budget)))return Status::InvalidArgument;
            Status st=Status::Ok;
            if constexpr(optional){
                st=budget.charge(sizeof...(Fields),sizeof...(Fields),0);
                if(st!=Status::Ok)return st;
                // 모든 optional이 absent인 경우가 최소 크기다. 그보다 짧은 frame은
                // Core 후보 할당 이전에 거부하고 현재 target의 presence에 의존하지 않는다.
                cdr::CdrSizeCalculator minimum(p.version,p.max_bytes);
                if(!(size_minimum_field<Field<Fields>>(minimum) && ...))return Status::LimitExceeded;
                if(input.size<minimum.size())return Status::Malformed;
            }else{
                std::size_t measured=0;st=size(target,p,budget,measured);if(st!=Status::Ok)return st;
                if(input.size!=measured)return Status::Malformed;
            }
            st=reserve_core_decode(budget,{0,input.size,8},input.size);if(st!=Status::Ok)return st;
            // 후보 생성/최종 복사 비용을 선예약하고 큰 aggregate의 stack 후보를 피한다.
            st=budget.charge(sizeof...(Fields),sizeof...(Fields),sizeof(T));if(st!=Status::Ok)return st;
            st=budget.charge(sizeof...(Fields),sizeof...(Fields),sizeof(T));if(st!=Status::Ok)return st;
            try{
                cdr::CdrBuffer b(p.version,p.endian,p.max_bytes);
                if(!b.configure_decode_budgets(0,input.size,8) ||
                   !b.borrow_input(input.data,input.size))return Status::Error;
                // 기존 대상의 비직렬화 상태를 보존하며 독립 typed 후보에만 읽는다.
                auto candidate=std::make_unique<T>(target);
                if(!(read_field(b,(*candidate).*Fields::pointer) && ...) ||
                   b.remaining())return Status::Malformed;
                target=*candidate;return Status::Ok;
            }catch(const std::bad_alloc&){return Status::NoMemory;}
             catch(...){return Status::Error;}
        }
    }

private:
    template<class V>
    static bool size_minimum_field(cdr::CdrSizeCalculator& size) {
        if constexpr(StaticFinalFieldTraits<V>::optional)return size.optional_xcdr2();
        else return size.scalar(Traits<V>::width);
    }

    template<class V>
    static bool size_field(cdr::CdrSizeCalculator& size,const V& field) {
        if constexpr(StaticFinalFieldTraits<V>::optional)
            return size.optional_xcdr2() && (!field || size.scalar(Traits<V>::width));
        else return size.scalar(Traits<V>::width);
    }

    template<class V>
    static bool write_field(cdr::CdrBuffer& buffer,const V& field) {
        // XCDR2 PLAIN optional은 동일 Core Boolean presence 뒤에 field를 이어간다.
        if constexpr(StaticFinalFieldTraits<V>::optional)
            return cdr::ValueCodec::write_bool(buffer,field.has_value()) &&
                (!field || Traits<V>::write(buffer,*field));
        else return Traits<V>::write(buffer,field);
    }

    template<class V>
    static bool read_field(cdr::CdrBuffer& buffer,V& field) {
        if constexpr(StaticFinalFieldTraits<V>::optional){
            bool present=false;
            if(!cdr::ValueCodec::read_bool(buffer,present))return false;
            if(!present){field.reset();return true;}
            typename StaticFinalFieldTraits<V>::Value value{};
            if(!Traits<V>::read(buffer,value))return false;
            field=value;return true;
        }else return Traits<V>::read(buffer,field);
    }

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
