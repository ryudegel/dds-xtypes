// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/frontend/IdlTypeIndex.hpp>
#include <dds/xtypes/traditional/DynamicData.hpp>
#include <chrono>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
namespace t=dds::xtypes::traditional;
namespace f=dds::xtypes::frontend;
using Clock=std::chrono::steady_clock;
template<class F> void measure(const char* label,int count,F fn){
    for(int i=0;i<count/10;++i)fn(i);
    auto start=Clock::now();
    for(int i=0;i<count;++i)fn(i);
    const auto elapsed=std::chrono::duration<double,std::nano>(Clock::now()-start).count();
    std::printf("%s,%.4f\n",label,elapsed/count);
}
int main(){
    f::ScopedIdlImport source(".");
    auto parse=[]{
        auto b=t::DynamicTypeBuilderFactory::create_type_w_document(
            "module Demo { struct Reading { long rpm; }; };","Demo::Reading",{});
        if(!b)std::abort();
        auto type=b->build();
        if(!type)std::abort();
        return type;
    };
    auto type=parse();
    auto make=[&]{
        auto data=t::DynamicDataFactory::create_data(type);
        if(!data)std::abort();
        return data;
    };
    auto sample=make();
    auto id=sample->get_member_id_by_name("rpm");
    if(id==t::MEMBER_ID_INVALID)return 1;
    measure("set_get",500000,[&](int i){
        std::int32_t value=0;
        if(sample->set_int32_value(id,i)||sample->get_int32_value(value,id)||value!=i)std::abort();
    });
    measure("create_release",40000,[&](int){make();});
    measure("parse_build",1000,[&](int){parse();});
}
