// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/frontend/LocalXmlImport.hpp>
#include <dds/xtypes/frontend/IdlTypeIndex.hpp>
#include <dds/xtypes/traditional/DynamicData.hpp>
#include <iostream>
#include <chrono>
#include <fstream>
#include <cstdint>
namespace t = dds::xtypes::traditional;
namespace f = dds::xtypes::frontend;

// Same public parse, build and ownership path for both library versions.
static int benchmark() {
    for(unsigned fields:{1u,16u,128u,512u}){
        std::string xml="<types><module name='Demo'><struct name='Reading'>";
        for(unsigned i=0;i<fields;++i)
            xml+="<member name='f"+std::to_string(i)+"' type='int32'/>";
        xml+="</struct></module></types>";
        const unsigned count=10000/(fields+10);
        // Keep the existing scoped metric and time the one-shot API separately.
        for(bool direct:{false,true}){
            const auto run=[&]{
                t::DynamicTypeRef type;
                if(direct)type=f::load_xml_document(xml,"Demo::Reading");
                else {
                    auto b=t::DynamicTypeBuilderFactory::create_type_w_document(xml,"Demo::Reading",{});
                    if(!b)return false;
                    type=b->build();
                }
                return type && type->get_member_count()==fields;
            };
            for(unsigned i=0;i<5;++i)if(!run())return 10;
            const auto start=std::chrono::steady_clock::now();
            for(unsigned i=0;i<count;++i)if(!run())return 11;
            const auto ns=std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start);
            std::cout<<(direct?"xml.document.":"xml.parse_build.")<<fields<<","<<ns.count()/count<<'\n';
        }
    }
    return 0;
}

int main(int argc,char** argv) {
    try {
        f::ScopedXmlImport source(".");
        if(argc==2 && std::string(argv[1])=="--benchmark")return benchmark();
        const std::string xml =
            "<types><module name='Demo'><struct name='Reading'><member name='rpm' type='int32'/></struct></module></types>";
        auto simple=f::load_xml_document(xml,"Demo::Reading");
        if(!simple || simple->get_member_count()!=1 || f::load_xml_document(xml,"Missing"))return 12;
        if(f::load_xml_document("<types><struct name='A' name='B'/></types>","A"))return 13;
        if(!f::load_xml_document("<dds>"+xml+"</dds>","Demo::Reading",f::XmlProfile::Rti))return 14;
        const auto dir=std::filesystem::absolute(std::filesystem::temp_directory_path())/
            ("xtypes xml "+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        if(!std::filesystem::create_directory(dir))return 15;
        struct Cleanup {
            std::filesystem::path path;
            ~Cleanup(){std::error_code ec;std::filesystem::remove_all(path,ec);}
        } cleanup{dir};
        std::ofstream(dir/"item.xml")<<xml;
        std::ofstream(dir/"root.xml")<<"<types><include file='item.xml'/></types>";
        auto file=f::load_xml_file(dir/"root.xml","Demo::Reading");
        if(!file || !file->equals(simple))return 16;
        if(f::load_xml_file(dir/"absent.xml","Demo::Reading"))return 17;
        for(const auto* root:{"upper.XML","mixed.XmL","extensionless"}){
            std::ofstream(dir/root)<<xml;
            auto imported=f::load_xml_file(dir/root,"Demo::Reading");
            if(!imported||!imported->equals(simple))return 18;
        }
        std::ofstream(dir/"wrong.idl")<<xml;
        if(f::load_xml_file(dir/"wrong.idl","Demo::Reading"))return 19;
        std::ofstream(dir/"badinclude.xml")<<"<types><include file='extensionless'/></types>";
        if(f::load_xml_file(dir/"badinclude.xml","Demo::Reading"))return 20;
        if(f::load_xml_document("<types><include file='item.xml'/></types>","Demo::Reading"))return 21;
#if defined(__linux__)
        // A document-only reader must not resolve "." or consult the filesystem.
        const auto parent=std::filesystem::current_path();
        const auto temporary=dir/"removed";
        if(!std::filesystem::create_directory(temporary))return 23;
        std::filesystem::current_path(temporary);
        const auto removed=std::filesystem::remove(temporary);
        auto detached=f::load_xml_document(xml,"Demo::Reading");
        std::filesystem::current_path(parent);
        if(!removed||!detached||!detached->equals(simple))return 22;
#endif
        // The nested helpers must restore the pre-existing XML scope.
        auto b = t::DynamicTypeBuilderFactory::create_type_w_document(
            xml, "Demo::Reading", {});
        if (!b) return 1;
        auto type = b->build();
        if (!type) return 2;
        t::DynamicDataRef sample;
        if (t::DynamicData::create(type, sample) != t::RETCODE_OK) return 3;
        auto id = sample->get_member_id_by_name("rpm");
        if (id == t::MEMBER_ID_INVALID) return 4;
        if (sample->set_int32_value(id, 1500) != t::RETCODE_OK) return 5;
        std::int32_t rpm = 0;
        if (sample->get_int32_value(rpm, id) != t::RETCODE_OK) return 6;
        std::cout << type->get_name() << " rpm=" << rpm << '\n';
        return rpm == 1500 ? 0 : 7;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 8;
    }
}
