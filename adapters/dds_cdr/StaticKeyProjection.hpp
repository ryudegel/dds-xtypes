// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "StaticFinalStructCodec.hpp"
#include <dds/cdr/CollectionCodec.h>

namespace dds::xtypes::detail {
// Generated KeyHolder descriptors. A null sample requests declared maximum.
// All descendants operate on one caller-owned CDR origin.
template<class T> struct StaticKeyScalar {
    using Scalar=ReviewedStaticScalar<T>;
    static_assert(Scalar::supported);
    static constexpr bool primitive=!std::is_enum_v<T>,unbounded=false;
    static Status measure(cdr::CdrSizeCalculator& size,const T*,OperationBudget&){
        return size.scalar(Scalar::width)?Status::Ok:Status::LimitExceeded;
    }
    static Status write(cdr::CdrBuffer& b,const T& v,OperationBudget&){
        return Scalar::write(b,v)?Status::Ok:Status::InvalidArgument;
    }
};

template<class T,std::uint32_t Bound=0> struct StaticKeyText {
    static constexpr bool wide=std::is_same_v<T,std::u16string>;
    static_assert(wide || std::is_same_v<T,std::string>);
    static constexpr bool primitive=false,unbounded=!Bound;
    static constexpr std::size_t wire=(std::numeric_limits<std::uint32_t>::max)();
    static constexpr std::size_t limit=Bound?Bound:(wide?wire/2:wire-1);
    static_assert(limit<=(wide?wire/2:wire-1));
    static Status measure(cdr::CdrSizeCalculator& size,const T* value,OperationBudget&){
        const auto n=value?value->size():limit;
        return n<=limit && (wide?size.wstring(n):size.string(n))?Status::Ok:Status::LimitExceeded;
    }
    static Status write(cdr::CdrBuffer& b,const T& v,OperationBudget& budget){
        auto st=budget.charge(v.size(),0,0);if(st!=Status::Ok)return st;
        if constexpr(wide)return cdr::ValueCodec::write_wstring(b,v,limit)?Status::Ok:Status::InvalidArgument;
        else return cdr::ValueCodec::write_string(b,v,limit)?Status::Ok:Status::InvalidArgument;
    }
};

template<class Container,class Element,std::uint32_t Bound=0> struct StaticKeyCollection {
    using E=typename Container::value_type;
    static constexpr bool sequence=std::is_same_v<Container,std::vector<E>>;
    static constexpr bool primitive=false,unbounded=(sequence && !Bound) || Element::unbounded;
    static constexpr std::size_t limit=[](){
        if constexpr(sequence)return Bound?Bound:(std::numeric_limits<std::uint32_t>::max)();
        else return std::tuple_size<Container>::value;
    }();
    static_assert(sequence || (std::is_same_v<Container,std::array<E,limit>> && !Bound && limit>0));
    static_assert(limit<=(std::numeric_limits<std::uint32_t>::max)());
    static Status measure(cdr::CdrSizeCalculator& size,const Container* v,OperationBudget& budget){
        DepthGuard depth(budget);if(depth.status()!=Status::Ok)return depth.status();
        const auto n=v?v->size():limit;
        if(n>limit)return Status::LimitExceeded;
        if constexpr(Element::primitive){
            const auto width=Element::Scalar::width;
            return (sequence?size.sequence(n,width):size.array(n,width))?Status::Ok:Status::LimitExceeded;
        }else{
            if(!size.dheader())return Status::LimitExceeded;
            const auto start=size.size();
            if(sequence && !size.scalar(4))return Status::LimitExceeded;
            auto st=budget.charge(n,n,0);if(st!=Status::Ok)return st;
            for(std::size_t i=0;i<n;++i){
                st=Element::measure(size,v?&(*v)[i]:nullptr,budget);if(st!=Status::Ok)return st;
            }
            return check_extent(size,start,true);
        }
    }
    struct Context {const Container& v;OperationBudget& budget;Status status=Status::Ok;};
    static bool item(cdr::CdrBuffer& b,std::size_t i,void* opaque){
        auto& c=*static_cast<Context*>(opaque);
        c.status=Element::write(b,c.v[i],c.budget);
        return c.status==Status::Ok;
    }
    static Status write(cdr::CdrBuffer& b,const Container& v,OperationBudget& budget){
        DepthGuard depth(budget);if(depth.status()!=Status::Ok)return depth.status();
        auto st=budget.charge(v.size(),v.size(),0);if(st!=Status::Ok)return st;
        Context c{v,budget};
        const auto kind=sequence?cdr::CollectionKind::SEQUENCE:cdr::CollectionKind::ARRAY;
        if(cdr::CollectionCodec::write(b,kind,Element::primitive,v.size(),limit,item,&c))return Status::Ok;
        return c.status==Status::Ok?Status::Error:c.status;
    }
};

template<std::uint32_t Id,auto Pointer,class Policy> struct StaticKeyPart : StaticField<Id,Pointer> {
    using Codec=Policy;
};

// Members are the effective keys selected by the generator. Reuse the field
// pack's duplicate checks and constexpr MemberId order without copying T.
template<class T,class... Parts> struct StaticKeyRecord {
    using Pack=StaticFinalStructCodec<T,Parts...>;
    static_assert(Pack::valid_fields());
    static constexpr bool primitive=false,unbounded=(Parts::Codec::unbounded || ...);
    template<class Visit> static Status each(OperationBudget& budget,Visit visit){
        DepthGuard depth(budget);if(depth.status()!=Status::Ok)return depth.status();
        constexpr auto entries=Pack::template key_entries<true>();
        for(const auto& entry:entries){
            auto st=budget.charge(sizeof...(Parts),1,0);if(st!=Status::Ok)return st;
            if(!((entry.id==Parts::id && (st=visit(Parts{}),true)) || ...))return Status::Error;
            if(st!=Status::Ok)return st;
        }
        return Status::Ok;
    }
    static Status measure(cdr::CdrSizeCalculator& size,const T* value,OperationBudget& budget){
        return each(budget,[&](auto field){
            using F=decltype(field);
            return F::Codec::measure(size,value?&(value->*F::pointer):nullptr,budget);
        });
    }
    static Status write(cdr::CdrBuffer& b,const T& value,OperationBudget& budget){
        return each(budget,[&](auto field){
            using F=decltype(field);
            return F::Codec::write(b,value.*F::pointer,budget);
        });
    }
    static Status calculate_key_hash(const T& value,std::size_t limit,OperationBudget& budget,KeyHash& out) noexcept {
        if(!limit)return Status::InvalidArgument;
        try{
            constexpr auto version=cdr::CdrVersion::XCDR2;
            std::optional<std::size_t> maximum;
            if constexpr(!unbounded){
                cdr::CdrSizeCalculator proof(version,(std::numeric_limits<std::size_t>::max)());
                const auto rc=measure(proof,nullptr,budget);if(rc!=Status::Ok)return rc;
                maximum=proof.size();
            }
            cdr::CdrSizeCalculator actual(version,limit);
            auto st=measure(actual,&value,budget);if(st!=Status::Ok)return st;
            st=budget.charge(1,0,actual.size());if(st!=Status::Ok)return st;
            cdr::CdrBuffer b(version,cdr::Endianness::BIG,actual.size());
            if(!b.reserve_output(actual.size()))return Status::LimitExceeded;
            st=write(b,value,budget);if(st!=Status::Ok)return st;
            if(b.input_size()!=actual.size())return Status::Error;
            st=budget.charge(1,0,actual.size());if(st!=Status::Ok)return st;
            out=finish_key_hash({reinterpret_cast<const char*>(b.input_data()),actual.size()},maximum,limit);
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }
};
} // namespace dds::xtypes::detail
