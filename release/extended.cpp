// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <string>
#include <dds/xtypes/frontend/IdlTypeIndex.hpp>
#include <dds/xtypes/traditional/DynamicData.hpp>
#include <dds/core/xtypes/DynamicData.hpp>
#include <dds/core/xtypes/PrimitiveTypes.hpp>
#include <dds/core/xtypes/CollectionTypes.hpp>
#include <dds/xtypes/extensions/BindingInterop.hpp>
#include <chrono>
#include <iostream>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#ifdef PRODUCT
#include <dds/xtypes/wire/DynamicCodec.hpp>
#else
#include "TraditionalDynamicCodec.hpp"
#endif
namespace t=dds::xtypes::traditional;
namespace m=dds::core::xtypes;
namespace f=dds::xtypes::frontend;
namespace n=dds::xtypes::detail;
using Clock=std::chrono::steady_clock;
void ensure(bool x){if(!x)std::abort();}
template<class F> void time_case(std::string label,int count,F fn){
    for(int i=0;i<count/10;++i)fn(i);
    auto start=Clock::now();
    for(int i=0;i<count;++i)fn(i);
    double elapsed=std::chrono::duration<double,std::nano>(Clock::now()-start).count();
    std::printf("%s,%.4f\n",label.c_str(),elapsed/count);
}
int main(int argc,char** argv){
 const bool wire_only=argc==2 && std::string(argv[1])=="--wire";
 if(argc!=1 && !wire_only)return 2;
 f::ScopedIdlImport scope(".");
 for(int fields:{1,8,128}){
    std::string idl="module Demo { @final struct Reading { ";
    for(int i=0;i<fields;++i)idl+="long rpm"+std::to_string(i)+"; ";
    idl+="}; };";
    auto parse=[&]{
        auto b=t::DynamicTypeBuilderFactory::create_type_w_document(idl,"Demo::Reading",{});
        if(!b)std::abort();
        auto type=b->build(); if(!type)std::abort();return type;};
    auto type=parse();
    auto make=[&]{auto data=t::DynamicDataFactory::create_data(type);if(!data)std::abort();return data;};
    auto d=make(); auto key=std::to_string(fields);
    auto mt=dds::xtypes::extensions::to_modern(type);
    auto md=m::DynamicData(mt);
    auto id=d->get_member_id_by_name("rpm0");
    if(wire_only){
      ensure(!d->set_int32_value(id,0x01020304));
    }else{
      auto count=100000;
      time_case("traditional.set_get."+key,count,[&](int i){std::int32_t v=0;ensure(!d->set_int32_value(id,i)&&!d->get_int32_value(v,id)&&v==i);});
      time_case("modern.set_get."+key,count,[&](int i){md.value<std::int32_t>(id,i);ensure(md.value<std::int32_t>(id)==i);});
      time_case("traditional.create."+key,3000,[&](int){make();});
      time_case("modern.create."+key,3000,[&](int){m::DynamicData instance(mt);ensure(!instance.is_nil());});
      time_case("idl.parse_build."+key,120,[&](int){parse();});
    }
    n::DataBindingOptions options{};
    std::vector<std::uint8_t> bytes;
    t::DynamicDataRef out;
    const auto reps=wire_only?(fields==128?50000:500000):(fields==128?900:4500);
    for(bool x1:{false,true}){
      auto suffix=(x1?".xcdr1.":".xcdr2.")+key;
#ifdef PRODUCT
      dds::xtypes::wire::DynamicCodec codec;
      ensure(!codec.bind(d,true,true,65536,1024,options,x1)&&!codec.create_sample(out));
      auto tx=[&](int){ensure(!codec.serialize(d,bytes));};
      auto rx=[&](int){ensure(!codec.deserialize(out,bytes,true));};
#else
      using A=t::preview_detail::DataCodecAccess;
      n::DynamicTypeSupport codec;
      n::BarePrimitiveProfile profile{dds::cdr::Endianness::LITTLE,65536,1024,x1?dds::cdr::CdrVersion::XCDR1:dds::cdr::CdrVersion::XCDR2};
      n::DynamicSupportOptions opts{profile,profile,options.storage,true};
      n::OperationBudget setup(options.work);n::BindingDataReference sample;
      ensure(A::bind(d,opts,setup,codec)==n::Status::Ok && codec.create_sample(setup,sample)==n::Status::Ok && A::project_traditional_data(sample,setup,out)==n::Status::Ok);
      auto tx=[&](int){n::OperationBudget b(options.work);ensure(A::serialize(codec,d,b,bytes)==n::Status::Ok);};
      auto rx=[&](int){n::OperationBudget b(options.work);ensure(A::deserialize(codec,{bytes.data(),bytes.size()},profile,out,b)==n::Status::Ok);};
#endif
      time_case("tx"+suffix,reps,tx);
      if(wire_only){
        // Bare final structure, little-endian int32 fields. Check outside the timer.
        std::vector<std::uint8_t> expected{4,3,2,1};
        expected.resize(static_cast<std::size_t>(fields)*4);
        ensure(bytes==expected);
      }
      time_case("rx"+suffix,reps,rx);
      ensure(out->equals(d));
    }
 }
}
