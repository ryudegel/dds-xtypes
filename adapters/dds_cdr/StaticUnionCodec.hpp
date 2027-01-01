// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "StaticFinalStructCodec.hpp"

namespace dds::xtypes::detail {
// Generated selector maps a discriminator to the effective branch id, or
// nullopt for no active member. Storage consists of live typed subobjects.
template<class T,auto Discriminator,class Selector,class... Branches>
class StaticUnionCodec final {
    using Pack=StaticFinalStructCodec<T,Branches...>;
    using D=std::remove_reference_t<decltype(std::declval<T&>().*Discriminator)>;
    using Disc=ReviewedStaticScalar<D>;
    using Ext=cdr::Extensibility;
    template<class F> static constexpr bool independent() {
        if constexpr(std::is_same_v<decltype(Discriminator),std::remove_cv_t<decltype(F::pointer)>>)
            return Discriminator!=F::pointer;
        return true;
    }
    static_assert(Pack::reviewed && !Pack::has_optional_fields && (!StaticFieldIsKey<Branches>::value && ...));
    static_assert(Pack::direct_member(Discriminator) && (independent<Branches>() && ...));
    static_assert(Disc::supported && (std::is_integral_v<D> || std::is_enum_v<D>));
    static_assert(noexcept(Selector::select(std::declval<D>())));
    struct Context {
        const T* source;
        T* target;
        OperationBudget& budget;
        std::optional<std::uint32_t> active;
        Status status=Status::Ok;
    };
    static bool valid(StaticScalarProfile p,Ext ext){
        return Pack::valid(p) && (ext==Ext::FINAL || ext==Ext::APPENDABLE ||
            (ext==Ext::MUTABLE && ((Branches::id!=0) && ...)));
    }
    static bool discriminator(cdr::CdrBuffer& b,void* opaque){
        auto& c=*static_cast<Context*>(opaque);
        if(c.source)return Disc::write(b,c.source->*Discriminator);
        auto& d=c.target->*Discriminator;
        if(!Disc::read(b,d))return false;
        c.active=Selector::select(d);
        return !c.active || ((*c.active==Branches::id) || ...);
    }
    static bool branch(cdr::CdrBuffer& b,void* opaque){
        auto& c=*static_cast<Context*>(opaque);
        if(!c.active)return true;
        return (((*c.active==Branches::id && (c.status=c.source?
            Pack::template write_member<Branches>(b,*c.source,c.budget):
            Pack::template read_member<Branches>(b,*c.target,c.budget),true)) || ...)) &&
            c.status==Status::Ok;
    }
    static bool select(void* opaque,std::uint32_t& id,cdr::BodyCodec& body){
        const auto& c=*static_cast<Context*>(opaque);
        id=c.active.value_or(0);body=c.active?branch:nullptr;return true;
    }
    static bool plain(cdr::CdrBuffer& b,void* opaque){
        return discriminator(b,opaque) && branch(b,opaque) &&
            (static_cast<Context*>(opaque)->source || !b.remaining());
    }
public:
    // StaticKeyRecord may select a union as a nested key. In this context
    // an unkeyed union retains its selected payload. Only branches with a
    // discriminator witness may contribute to the declared maximum.
    static constexpr bool primitive=false,unbounded=false;
    static Status measure(cdr::CdrSizeCalculator& cursor,const T* value,OperationBudget& budget){
        auto st=budget.charge(sizeof...(Branches)+1,1,0);if(st!=Status::Ok)return st;
        if(!cursor.scalar(Disc::width))return Status::LimitExceeded;
        if constexpr(!Selector::discriminator_key){
            if(value){
                const auto active=Selector::select(value->*Discriminator);
                if(!active)return Status::Ok;
                if(!(((*active==Branches::id) && (st=Pack::template key_layout_member<Branches>(cursor,budget),true)) || ...))
                    return Status::InvalidArgument;
            }else{
                auto largest=cursor;
                const auto consider=[&](auto field){
                    using F=decltype(field);
                    if(st!=Status::Ok || !Selector::reachable(F::id))return;
                    auto candidate=cursor;
                    st=Pack::template key_layout_member<F>(candidate,budget);
                    if(st==Status::Ok && candidate.size()>largest.size())largest=candidate;
                };
                (consider(Branches{}),...);
                if(st==Status::Ok)cursor=largest;
            }
        }
        return st;
    }
    static Status write(cdr::CdrBuffer& b,const T& value,OperationBudget& budget){
        auto st=budget.charge(sizeof...(Branches)+1,1,0);if(st!=Status::Ok)return st;
        if(!Disc::write(b,value.*Discriminator))return Status::InvalidArgument;
        if constexpr(!Selector::discriminator_key){
            const auto active=Selector::select(value.*Discriminator);
            if(active && !(((*active==Branches::id) &&
                (st=Pack::template key_write_member<Branches>(b,value,budget),true)) || ...))
                return Status::InvalidArgument;
        }
        return st;
    }
    static Status calculate_key_hash(const T& value,std::size_t limit,OperationBudget& budget,KeyHash& out) noexcept {
        if constexpr(!Selector::discriminator_key)return Status::Precondition;
        else return StaticFinalStructCodec<T,StaticKeyField<0,Discriminator>>::calculate_key_hash(value,limit,budget,out);
    }
    static Status size(const T& value,StaticScalarProfile p,OperationBudget& budget,
                       std::size_t& out,Ext ext) noexcept {
        if(!valid(p,ext))return Status::InvalidArgument;
        auto st=budget.charge(sizeof...(Branches)+1,2,0);if(st!=Status::Ok)return st;
        cdr::CdrSizeCalculator cursor(p.version,p.max_bytes);
        AggregateFrame frame(p.version,ext);
        if(!frame.begin(cursor))return Status::LimitExceeded;
        st=size_parameter(cursor,p.version,frame.mut,0,Disc::width,MutableForm::Compact,
            [](auto& s){return s.scalar(Disc::width)?Status::Ok:Status::LimitExceeded;});
        if(st!=Status::Ok)return st;
        const auto active=Selector::select(value.*Discriminator);
        if(active && !(((*active==Branches::id) && (st=size_parameter(cursor,p.version,frame.mut,
            Branches::id,0,MutableForm::Sized,[&](auto& s){
                return Pack::template size_member<Branches>(s,value,budget);
            }),true)) || ...))return Status::InvalidArgument;
        if(st==Status::Ok)st=frame.finish(cursor);
        if(st==Status::Ok)out=cursor.size();
        return st;
    }
    static Status encode_atomic(const T& value,StaticScalarProfile p,OperationBudget& budget,
                                std::vector<std::uint8_t>& out,Ext ext) noexcept {
        std::size_t n=0;auto st=size(value,p,budget,n,ext);if(st!=Status::Ok)return st;
        st=budget.charge(sizeof...(Branches)+1,2,n);if(st!=Status::Ok)return st;
        try{
            cdr::CdrBuffer b(p.version,p.endian,p.max_bytes);
            if(!b.reserve_output(n))return Status::LimitExceeded;
            Context c{&value,nullptr,budget,Selector::select(value.*Discriminator)};
            const bool mu=c.active && (((*c.active==Branches::id) && Branches::must_understand) || ...);
            const bool ok=ext==Ext::MUTABLE?
                cdr::AggregateCodec::write_mutable_union_sized(b,discriminator,
                    static_cast<std::uint32_t>(Disc::width),select,&c,mu):
                cdr::AggregateCodec::write(b,ext,plain,&c);
            if(c.status!=Status::Ok)return c.status;
            if(!ok || b.input_size()!=n)return Status::Error;
            std::vector<std::uint8_t> next;
            if(!b.exchange_output(next))return Status::Error;
            out.swap(next);return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(...){return Status::Error;}
    }
    static Status decode_exact(ByteView input,StaticScalarProfile p,T& target,
                               OperationBudget& budget,Ext ext) noexcept {
        if(!valid(p,ext))return Status::InvalidArgument;
        if(input.size>p.max_bytes)return Status::LimitExceeded;
        if(!input.data || !input.size)return Status::Malformed;
        if(byte_ranges_overlap(&target,sizeof(T),input.data,input.size) ||
           byte_ranges_overlap(&target,sizeof(T),&budget,sizeof(budget)) ||
           byte_ranges_overlap(&budget,sizeof(budget),input.data,input.size))return Status::InvalidArgument;
        const auto callbacks=input.size/4+2;
        auto st=reserve_core_decode(budget,{callbacks,input.size,8},input.size);
        if(st!=Status::Ok)return st;
        st=budget.charge(sizeof...(Branches)+1,2,2*sizeof(T));if(st!=Status::Ok)return st;
        try{
            cdr::CdrBuffer b(p.version,p.endian,p.max_bytes);
            if(!b.configure_decode_budgets(callbacks,input.size,8) ||
               !b.borrow_input(input.data,input.size))return Status::Error;
            return with_static_candidate(target,[&](T& next){
                Context c{nullptr,&next,budget,std::nullopt};
                const bool ok=ext==Ext::MUTABLE?
                    cdr::AggregateCodec::read_mutable_union(b,discriminator,select,&c):
                    cdr::AggregateCodec::read(b,ext,plain,&c);
                if(c.status!=Status::Ok)return c.status;
                if(!ok || b.remaining())return Status::Malformed;
                target=next;return Status::Ok;
            });
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(...){return Status::Error;}
    }
};
} // namespace dds::xtypes::detail
