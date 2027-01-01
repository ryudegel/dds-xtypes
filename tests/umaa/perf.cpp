// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
// Test-only import benchmark. A process owns one complete topic registry.
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#endif
#include <dds/xtypes/detail/IdlTypeParser.hpp>
#include <dds/xtypes/frontend/XmlTypeSource.hpp>
#include "../../frontend/idl/IdlFileSource.hpp"
#include <chrono>
#include <iostream>
#include <map>
#include <sstream>

namespace n=dds::xtypes::detail;
namespace f=dds::xtypes::frontend;
namespace fs=std::filesystem;
using Clock=std::chrono::steady_clock;
using Names=std::vector<std::string>;
using S=n::Status;

static size_t rss(bool peak){
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS c{};
    if(GetProcessMemoryInfo(GetCurrentProcess(),&c,sizeof(c)))
        return (peak?c.PeakWorkingSetSize:c.WorkingSetSize)/1024;
#else
    std::ifstream file("/proc/self/status");
    std::string key;
    while(file>>key){
        if(key==(peak?"VmHWM:":"VmRSS:")){size_t k=0;if(file>>k)return k;break;}
        std::getline(file,key);
    }
#endif
    throw std::runtime_error("RSS unavailable");
}

struct Stats {
    size_t reads=0,bytes=0,includes=0,types=0;
    std::set<std::string> files,dependencies,names;
    std::map<std::string,size_t> frequency;
};

struct Source final:n::TypeSourceResolver {
    f::IdlFileSource file;
    fs::path root;
    Stats* stats;
    Source(const std::string& base,Stats* s):file(base),root(base),stats(s){}
    S resolve(const n::ParserSourceRequest& r,n::OperationBudget& b,n::ParserSourceText& out) noexcept override {
        try{
            using K=n::SourceRequestKind;
            if(fs::path(std::string(r.reference)).extension()==".xml"){
                // RTI flat inventory permits local filenames for roots and includes.
                fs::path p{std::string(r.reference)};
                if(p.parent_path()==".")p=p.filename();
                if((r.kind!=K::RootUri && r.kind!=K::XmlInclude) || p.has_root_path() || p.has_parent_path() ||
                   fs::is_symlink(root/p))return S::InvalidArgument;
                auto len=fs::file_size(root/p);
                if(r.reference.size()>r.max_bytes || len>r.max_bytes-r.reference.size())return S::LimitExceeded;
                auto st=b.charge(1,1,r.reference.size()+len);
                if(st!=S::Ok)return st;
                std::ifstream in(root/p,std::ios::binary);
                out={p.generic_string(),std::string(len,'\0')};
                if(!in.read(out.text.data(),static_cast<std::streamsize>(len)))return S::Error;
            }else{
                auto st=file.resolve(r,b,out);
                if(st!=S::Ok)return st;
            }
            if(stats){
                ++stats->reads;
                stats->bytes+=out.text.size();
                stats->files.insert(out.uri);
                ++stats->frequency[out.uri];
                if(r.kind!=K::RootUri && r.referring_uri!="__a09.idl" && r.referring_uri!="__a09.xml"){
                    ++stats->includes;
                    stats->dependencies.insert(out.uri);
                }
            }
            return S::Ok;
        }catch(...){return S::Error;}
    }
};

int main(int argc,char** argv) try {
    if(argc!=5)return 2;
    std::string fmt=argv[1],mode=argv[2],base=argv[3];
    bool idl=fmt=="idl",batch=mode=="batch",trace=std::string(argv[4])=="0";
    std::ifstream input("_a09/"+fmt+".txt");
    std::map<std::string,Names> files;
    std::map<std::string,std::string> topics;
    std::string line,umbrella;
    while(std::getline(input,line)){
        std::istringstream row(line);
        std::string path,name;
        std::getline(row,path,'\t');
        auto& list=files[path];
        while(std::getline(row,name,'\t')){
            list.push_back(name);
            topics.emplace(name,path);
        }
        if(!idl && batch){
            if(path.find_first_of("\"<&")!=std::string::npos)return 3;
            umbrella+="<include file=\""+path+"\"/>";
        }
        if(idl && batch)umbrella+="#include \""+path+"\"\n";
    }
    if(!idl && batch)umbrella="<types>"+umbrella+"</types>";
    if(topics.size()!=397)return 3;
    Stats stats;
    std::map<std::string,n::TypeRef> registry;
    double parse=0;
    auto start=rss(false);
    auto begin=Clock::now();
    auto load=[&](const std::string& path,const Names& names){
        auto src=std::make_shared<Source>(base,trace?&stats:nullptr);
        n::TypeParser parser(src,idl?std::make_shared<n::IdlTypeParser>():nullptr,
                            idl?nullptr:std::make_shared<f::XmlParserBackend>(f::XmlProfile::Rti));
        n::TypeParseOptions opt{idl?n::TypeSyntax::Idl:n::TypeSyntax::Xml,{base},
                                {8u<<20,512,32768,16384,64,256u<<20,128,8000000}};
        if(idl)opt.idl_input=n::IdlInputForm::RestrictedIncludes;
        opt.memory=n::ParserMemoryPolicy::SourceBoundedDom;
        n::OperationBudget work({500000000,50000000,128,512u*1024*1024});
        n::ParsedTypeDocument doc;
        n::ParseFailure error{};
        auto t=Clock::now();
        auto st=path.empty()?parser.load_document({idl?"__a09.idl":"__a09.xml",umbrella},opt,work,doc,&error):
                             parser.load_uri(path,opt,work,doc,&error);
        parse+=std::chrono::duration<double,std::milli>(Clock::now()-t).count();
        if(st!=S::Ok){
            std::cerr<<path<<" status "<<int(st)<<" "<<error.uri.data()<<" "<<error.line<<" "<<error.column<<" reads "<<stats.reads<<"\n";
            throw std::runtime_error("load failed");
        }
        if(trace)for(auto& type:doc.roots){
            stats.names.emplace(n::binding_name(type.spec()));
            ++stats.types;
        }
        for(const auto& name:names){
            auto type=n::ExternalTypeLoading::named(doc.roots,name);
            if(!registry.emplace(name,std::move(type)).second)throw std::runtime_error(name);
        }
    };
    if(!batch){
        for(auto& item:topics)load(item.second,{item.first});
    }else{
        Names all;
        for(auto& item:topics)all.push_back(item.first);
        load("",all);

    }
    auto elapsed=std::chrono::duration<double,std::milli>(Clock::now()-begin).count();
    auto resident=rss(false);
    auto peak=rss(true);
    if(registry.size()!=topics.size() || (trace && batch && stats.files.size()!=files.size()))return 4;
    std::cout<<registry.size()<<" "<<elapsed<<" "<<parse<<" "<<peak<<" "<<start<<" "<<resident;
    if(trace){
        std::cout<<" "<<stats.reads<<" "<<stats.files.size()<<" "<<stats.bytes<<" "<<stats.includes
                 <<" "<<stats.dependencies.size()<<" "<<stats.includes-stats.dependencies.size()
                 <<" "<<stats.types<<" "<<stats.names.size();
        std::ofstream out("_a09/"+fmt+"-"+mode+".csv");
        out<<"path,reads\n";
        for(auto& item:stats.frequency)out<<item.first<<","<<item.second<<"\n";
    }
    std::cout<<"\n";
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
