// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/frontend/ParserContext.hpp>
#include <dds/core/xtypes/TypeProvider.hpp>
#include <chrono>
#include <cstdio>
#include <future>
#include <fstream>

namespace f=dds::xtypes::frontend;
namespace fs=std::filesystem;
using M=dds::core::xtypes::TypeProvider;
using T=dds::xtypes::traditional::DynamicTypeBuilderFactory;

static int check_keys(){
    namespace t=dds::xtypes::traditional;
    f::ParserContext context(f::Syntax::Idl);
    f::ParseFailure failure{};
    auto parse=[&](const char* text){
        failure={};
        return T::create_type_w_document_from(context.parser(),{"keys.idl",text},"Keys",
            context.options(),context.budget(),&failure);
    };
    if(parse("struct Keys { @key @optional long id; };"))return 43;
    if(parse("struct Keys { @key @must_understand(FALSE) long id; };"))return 44;
    auto builder=parse("struct Keys { @key long id; @key(TRUE) long part;"
                       " @key(FALSE) @optional long payload; long other; };");
    if(!builder)return 45;
    auto type=builder->build();
    if(!type || type->get_member_count()!=4)return 46;
    auto flags=[&](const char* name,bool key,bool optional){
        t::DynamicTypeMemberRef member;
        t::MemberDescriptor d;
        return type->get_member_by_name(member,name)==t::RETCODE_OK && member &&
            member->get_descriptor(d)==t::RETCODE_OK && d.is_key==key &&
            d.is_must_understand==key && d.is_optional==optional;
    };
    if(!flags("id",true,false) || !flags("part",true,false) ||
       !flags("payload",false,true) || !flags("other",false,false))return 47;
    return 0;
}

static int check(f::Syntax syntax,const fs::path& root){
    const bool xml=syntax==f::Syntax::Xml;
    const f::SourceText doc{xml?"reader.xml":"reader.idl",xml?
        "<types><module name='Demo'><struct name='Reading'><member name='rpm' type='int32'/></struct></module></types>":
        "module Demo { struct Reading { long rpm; }; };"};
    constexpr auto name="Demo::Reading";
    f::ParseFailure failure{};
    f::ParserContext mem(syntax);
    auto initial=mem.remaining();
    auto m=M::load_type_from_document(mem.parser(),doc,name,mem.options(),mem.budget(),&failure);
    if(m.is_nil()||mem.remaining().steps>=initial.steps)return 1;
    auto all=M::load_types_from_document(mem.parser(),doc,mem.options(),mem.budget(),&failure);
    if(all.size()!=1||all.front().name()!=name||all.front().kind()!=m.kind())return 2;
    auto b=T::create_type_w_document_from(mem.parser(),doc,name,mem.options(),mem.budget(),&failure);
    if(!b||!b->build())return 3;
    {
        std::ofstream out(root/doc.uri);
        if(!xml)out<<"#ifndef READER_IDL\n#define READER_IDL\n";
        out<<doc.text<<"\n";
        if(!xml)out<<"#endif\n";
        if(!out)return 4;
    }
    f::ParserContext files(syntax,root);
    auto from_file=M::load_type_from(files.parser(),doc.uri,name,files.options(),files.budget(),&failure);
    if(from_file.name()!=name||from_file.kind()!=m.kind())return 5;
    auto types=M::load_types_from(files.parser(),doc.uri,files.options(),files.budget(),&failure);
    if(types.size()!=1||types.front().name()!=name||types.front().kind()!=m.kind())return 6;
    auto file=T::create_type_w_uri_from(files.parser(),doc.uri,name,files.options(),files.budget(),&failure);
    if(!file||!file->build())return 7;
    if(T::create_type_w_uri_from(mem.parser(),doc.uri,name,mem.options(),mem.budget(),&failure))return 8;
    if(T::create_type_w_uri_from(files.parser(),"../"+doc.uri,name,files.options(),files.budget(),&failure))return 9;
    f::ParserContext tiny(syntax,{},f::XmlProfile::Omg,{0,0,0,0});
    if(T::create_type_w_document_from(tiny.parser(),doc,name,tiny.options(),tiny.budget(),&failure))return 10;
    if(xml){
        f::SourceText bad{"bad.xml","<types>\n<struct></types>"};
        failure={};
        if(T::create_type_w_document_from(mem.parser(),bad,name,mem.options(),mem.budget(),&failure))return 11;
        if(failure.status==f::ParseStatus::Ok||!failure.line||!failure.uri[0])return 12;
    }else{
        // Reuse even a cached parser reference. Guard names must not leak
        // across a file request, a memory request, or a failed parse.
        const auto& parser=files.parser();
        f::SourceText input{"input.idl","#include \"reader.idl\"\n#include \"reader.idl\"\nstruct Pair { Demo::Reading value; };\n"};
        for(int i=0;i<2;++i){
            if(T::create_type_w_document_from(parser,{input.uri,input.text+"struct Broken {"},
                    "Pair",files.options(),files.budget(),&failure))return 15;
            auto wrapper=T::create_type_w_document_from(parser,input,"Pair",files.options(),files.budget(),&failure);
            if(!wrapper||!wrapper->build())return 16;
        }
    }
    return 0;
}

int main(){
    if(dds_xtypes_abi_version()!=DDS_XTYPES_SDK_ABI)return 13;
    try{
        auto root=fs::temp_directory_path()/("xtypes-context-"+std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count()));
        if(!fs::create_directory(root))return 14;
        struct Cleanup {
            fs::path root;
            ~Cleanup(){std::error_code ec;fs::remove_all(root,ec);}
        } cleanup{root};
        if(auto rc=check(f::Syntax::Xml,root))return rc;
        if(auto rc=check(f::Syntax::Idl,root))return 20+rc;
        if(auto rc=check_keys())return rc;
        std::ofstream(root/"nested.xml")<<"<types><include file='reader.xml'/></types>";
        f::ParserContext context(f::Syntax::Xml,root);
        if(!T::create_type_w_document_from(context.parser(),
            {"test.xml","<types><include file='nested.xml'/></types>"},"Demo::Reading",context.options(),context.budget()))return 42;
        std::vector<std::future<bool>> jobs;
        for(int i=0;i<4;++i)jobs.emplace_back(std::async(std::launch::async,[&,i]{
            for(int j=0;j<32;++j){
                f::ParserContext context(f::Syntax::Xml,root);
                auto opts=context.options();
                opts.limits.include_depth=1;
                const bool nested=(i+j)%2==0;
                const f::SourceText doc{"test.xml",nested?
                    "<types><include file='nested.xml'/></types>":
                    "<types><include file='reader.xml'/></types>"};
                auto b=T::create_type_w_document_from(context.parser(),doc,"Demo::Reading",opts,context.budget());
                if(nested?bool(b):(!b||!b->build()))return false;
            }
            return true;
        }));
        for(auto& job:jobs)if(!job.get())return 41;
    }catch(const std::exception& e){
        std::fprintf(stderr,"%s\n",e.what());
        return 40;
    }
    return 0;
}
