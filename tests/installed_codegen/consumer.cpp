// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include "Sample.hpp"
#include <cstdint>
#ifdef CHECK_XML
#include <dds/xtypes/frontend/XmlTypeSource.hpp>
#include <exception>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#endif
#ifdef CHECK_MODERN
#include <dds/core/xtypes/DynamicData.hpp>
#include <dds/core/xtypes/PrimitiveTypes.hpp>
#define FIELD(obj, name) ((obj).name())
#else
#include <dds/xtypes/traditional/DynamicData.hpp>
#define FIELD(obj, name) ((obj).name)
#endif

int main(){
    PackageCheck::Sample sample{};
    FIELD(sample,number)=-37;
    FIELD(sample,label)="install";

    // Exercise the archive behind the imported preview target in both layouts.
#ifdef CHECK_MODERN
    using namespace dds::core::xtypes;
    DynamicData data(PrimitiveType<std::int32_t>());
    data.value<std::int32_t>(DynamicData::collection_self_id,FIELD(sample,number));
    if(data.value<std::int32_t>(DynamicData::collection_self_id)!=-37)return 1;
#else
    using namespace dds::xtypes::traditional;
    DynamicDataRef data;
    const auto factory=DynamicTypeBuilderFactory::get_instance();
    if(DynamicData::create(factory->get_primitive_type(TK_INT32),data)!=RETCODE_OK)return 1;
    if(data->set_int32_value(MEMBER_ID_INVALID,FIELD(sample,number))!=RETCODE_OK)return 2;
    std::int32_t number=0;
    if(data->get_int32_value(number,MEMBER_ID_INVALID)!=RETCODE_OK || number!=-37)return 3;
#endif

#ifdef CHECK_PRODUCT
    using namespace xtypes_gen;
    using Support=PackageCheck::Sample::TypeSupport;
    for(auto version:{Version::XCDR1,Version::XCDR2}){
        for(auto endian:{Endian::LITTLE,Endian::BIG}){
            Bytes bytes;
            PackageCheck::Sample decoded{};
            if(!Support::serialize(sample,version,endian,bytes) ||
               !Support::deserialize(bytes,version,endian,decoded) ||
               FIELD(decoded,number)!=-37 || FIELD(decoded,label)!="install")return 4;
        }
    }
    native::TypeLookupStore store(128,32*1024*1024,128);
    native::OperationBudget budget({500000000,100000000,128,512u*1024*1024});
    object::NativePublication result;
    if(publish_metadata<PackageCheck::Sample>(store,budget,result)!=native::Status::Ok ||
       !result.information || result.body.empty())return 5;
#endif
#ifdef CHECK_XML
    try{
        std::ifstream input(CHECK_XML,std::ios::binary);
        if(!input){
            std::cerr<<"Cannot open generated XML: "<<CHECK_XML<<'\n';
            return 6;
        }
        const std::string document{std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>()};
        const dds::xtypes::frontend::XmlTypeSource reader;
        const auto roots=reader.load_document(document,{},{});
        if(roots.size()!=1 || !roots.front()){
            std::cerr<<"Expected one valid type from "<<CHECK_XML<<", found "<<roots.size()<<'\n';
            return 7;
        }
    }catch(const std::exception& failure){
        std::cerr<<"Cannot parse generated XML "<<CHECK_XML<<": "<<failure.what()<<'\n';
        return 8;
    }
#endif
    return 0;
}
