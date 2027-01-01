// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
// External consumer: link installed libraries only, without a native parser or handle.
#include <dds/xtypes/traditional/DynamicData.hpp>
#include <dds/core/xtypes/DynamicData.hpp>
#include <dds/core/xtypes/TypeProvider.hpp>
#include <dds/xtypes/frontend/LocalXmlImport.hpp>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <set>

namespace t=dds::xtypes::traditional;
namespace m=dds::core::xtypes;
namespace f=dds::xtypes::frontend;
namespace fs=std::filesystem;
using Factory=t::DynamicTypeBuilderFactory;
static void check(bool ok,const std::string& message){
    if(!ok)throw std::runtime_error(message);
}

static void test_builder(const t::DynamicTypeBuilderRef& builder,const std::string& name){
    check(bool(builder),"nil builder");
    auto type=builder->build();
    check(type && type->get_name()==name,"build/name");
    auto data=t::DynamicDataFactory::get_instance()->create_data(type);
    check(data && data->get_type() && data->get_type()->get_name()==name,"Traditional data");
}

static std::set<std::string> exercise(const std::string& format,const fs::path& base,std::ostream& report){
    std::ifstream input("_a09/"+format+".txt");
    std::set<std::string> names;
    std::string line,path,name;
    int failures=0;
    while(std::getline(input,line)){
        std::istringstream row(line);
        std::getline(row,path,'\t');
        const auto file=base/path;
        while(std::getline(row,name,'\t')){
            check(names.insert(name).second,"duplicate topic");
            const auto uri=f::file_url(file);
            std::ifstream in(file,std::ios::binary);
            check(in.good() && fs::file_size(file)<=8u*1024*1024,"source");
            const std::string doc{std::istreambuf_iterator<char>(in),{}};
            check(!in.bad() && !doc.empty(),"document");
            auto run=[&](const char* api,auto fn){
                report<<format<<','<<name<<','<<api<<',';
                try{fn();report<<"PASS\n";}
                catch(const std::exception& e){
                    report<<"FAIL\n";
                    if(++failures<=10)std::cerr<<format<<" "<<name<<" "<<api<<" "<<e.what()<<"\n";
                }
            };
            run("traditional-uri",[&]{
                test_builder(Factory::create_type_w_uri(uri,name,{f::file_url(base)}),name);
            });
            run("traditional-document",[&]{
                test_builder(Factory::create_type_w_document(doc,name,{f::file_url(file.parent_path()),f::file_url(base)}),name);
            });
            run("modern-uri",[&]{
                auto type=m::TypeProvider::load_type(uri,name);
                check(!type.is_nil() && type.name()==name,"Modern type");
                m::DynamicData data(type);
                check(!data.is_nil() && data.type().name()==name,"Modern data");
            });
            if(names.size()==1){
                check(!Factory::create_type_w_uri(uri,"Missing::NoType",{}),"unknown name");
                check(!Factory::create_type_w_document(doc,"",{}),"empty name");
                check(!Factory::create_type_w_document("malformed!",name,{}),"malformed");
                check(!Factory::create_type_w_uri("https://invalid.example/x",name,{}),"remote URI");
            }
        }
    }
    report.flush();
    std::cout<<format<<" topics="<<names.size()<<" failures="<<failures<<std::endl;
    check(names.size()==397 && failures==0,format+" public import");
    return names;
}

int main() try {
    std::ofstream out("_a09/public.csv");
    out<<"format,name,api,status\n";
    std::set<std::string> idl,xml;
    {
        f::ScopedIdlImport source("_umaa");
        try{idl=exercise("idl","_umaa",out);}catch(const std::exception& e){std::cerr<<e.what()<<'\n';}
    }
    {
        const fs::path root="_rti/datamodel/umaa/xml_flat";
        f::ScopedXmlImport source(root,f::XmlProfile::Rti);
        xml=exercise("xml",root,out);
    }
    check(idl==xml && out.good(),"same topic set and complete report");
    check(!Factory::create_type_w_document("struct T { long x; };","T",{}),"provider leaked");
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
