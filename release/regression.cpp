// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/frontend/LocalTypeImport.hpp>
#include <dds/xtypes/traditional/DynamicData.hpp>
#include <dds/xtypes/wire/DynamicCodec.hpp>
#include <cstdlib>
#include <cstdio>
namespace t=dds::xtypes::traditional;
static bool dense_roundtrip(unsigned fields) {
    std::string idl="module Check { @final struct Dense { ";
    for(unsigned i=0;i<fields;++i)idl+="long f"+std::to_string(i)+"; ";
    idl+="}; };";
    auto b=t::DynamicTypeBuilderFactory::create_type_w_document(idl,"Check::Dense",{});
    if(!b)return false;
    auto data=t::DynamicDataFactory::create_data(b->build());
    if(!data)return false;
    for(unsigned i=0;i<fields;++i){
        auto id=data->get_member_id_by_name("f"+std::to_string(i));
        if(data->set_int32_value(id,-2-static_cast<std::int32_t>(i)))return false;
    }
    for(bool xcdr1:{false,true})for(bool little:{false,true}){
        dds::xtypes::wire::DynamicCodec codec;
        t::DynamicDataRef copy;
        std::vector<std::uint8_t> bytes;
        if(codec.bind(data,little,little,65536,1024,{},xcdr1) ||
           codec.create_sample(copy) || codec.serialize(data,bytes) ||
           bytes.size()!=fields*4)return false;
        for(unsigned i=0;i<fields;++i){
            const auto word=static_cast<std::uint32_t>(-2-static_cast<std::int32_t>(i));
            for(unsigned j=0;j<4;++j)
                if(bytes[i*4+j]!=static_cast<std::uint8_t>(word>>(8*(little?j:3-j))))return false;
        }
        if(codec.deserialize(copy,bytes,little) || !copy->equals(data))return false;
        bytes.front()^=1;
        bytes.push_back(0);
        if(!codec.deserialize(copy,bytes,little) || !copy->equals(data))return false;
        bytes.resize(fields*4-1);
        if(!codec.deserialize(copy,bytes,little) || !copy->equals(data))return false;
    }
    return true;
}
int main(){
    dds::xtypes::frontend::ScopedIdlImport source(".");
    for(unsigned n:{1u,8u,9u,128u,129u})if(!dense_roundtrip(n))return 11;
    auto b=t::DynamicTypeBuilderFactory::create_type_w_document(
        "module Check { struct S { long n; double d; }; };","Check::S",{});
    if(!b)return 1;
    auto type=b->build();
    auto data=t::DynamicDataFactory::create_data(type);
    if(!data)return 2;
    auto id=data->get_member_id_by_name("n");
    if(data->set_int32_value(id,123))return 3;
    std::string other="unchanged";
    if(!data->get_string_value(other,id)||other!="unchanged")return 4;
    std::int32_t value=42;
    if(!data->get_int32_value(value,1000)||value!=42)return 5;
    for(bool xcdr1:{false,true})for(bool little:{false,true}){
        dds::xtypes::wire::DynamicCodec codec;
        if(codec.bind(data,little,little,65536,1024,{},xcdr1))return 6;
        t::DynamicDataRef copy;
        std::vector<std::uint8_t> bytes;
        if(codec.create_sample(copy)||codec.serialize(data,bytes)||codec.deserialize(copy,bytes,little))return 7;
        if(copy->get_int32_value(value,id)||value!=123||!copy->equals(data))return 8;
        if(!codec.deserialize(copy,bytes,!little))return 9;
        if(copy->get_int32_value(value,id)||value!=123)return 10;
    }
    std::puts("exact and mismatch reads; both byte orders; XCDR1/2 OK");
}
