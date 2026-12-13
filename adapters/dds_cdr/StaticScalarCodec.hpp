#pragma once
#include <dds/cdr/CdrSizeCalculator.h>
#include <dds/cdr/ValueCodec.h>
#include <dds/xtypes/detail/ByteView.hpp>
#include <dds/xtypes/detail/OperationBudget.hpp>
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
template<class T> struct ReviewedStaticScalar {
    static constexpr bool supported=false;
};
template<> struct ReviewedStaticScalar<bool> {
    static constexpr bool supported=true;
    static constexpr std::size_t width=1;
    static bool write(cdr::CdrBuffer& b,bool v){return cdr::ValueCodec::write_bool(b,v);}
    static bool read(cdr::CdrBuffer& b,bool& v){return cdr::ValueCodec::read_bool(b,v);}
};
template<> struct ReviewedStaticScalar<std::int32_t> {
    static constexpr bool supported=true;
    static constexpr std::size_t width=4;
    static bool write(cdr::CdrBuffer& b,std::int32_t v){return b.write_scalar(&v,4);}
    static bool read(cdr::CdrBuffer& b,std::int32_t& v){return b.read_scalar(&v,4);}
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
