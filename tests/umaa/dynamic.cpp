// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include "TraditionalDynamicCodec.hpp"
#include <dds/xtypes/frontend/LocalTypeImport.hpp>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>

namespace n=dds::xtypes::detail;
namespace t=dds::xtypes::traditional;
using Codec=t::preview_detail::DataCodecAccess;
using Data=t::DynamicDataRef;
using Type=t::DynamicTypeRef;
using Bytes=std::vector<std::uint8_t>;
constexpr n::Limits work{500000000,50000000,128,512u*1024*1024};

static void require(bool ok,const std::string& what){
    if(!ok)throw std::runtime_error(what);
}
static void check(n::Status s,const char* what){
    if(s!=n::Status::Ok)throw std::runtime_error(std::string(what)+" status "+std::to_string(int(s)));
}
static Type load(const std::string& root,const std::string& path,const std::string& name){
    namespace f=dds::xtypes::frontend;
    f::ScopedIdlImport source(root);
    auto builder=t::DynamicTypeBuilderFactory::create_type_w_uri(
        f::file_url(std::filesystem::path(root)/path),name,{f::file_url(root)});
    require(bool(builder),"public IDL import "+path+" "+name);
    auto result=builder->build();
    require(result && result->get_name()==name,"type name");
    return result;
}
static Data create(const Type& type){
    auto d=t::DynamicDataFactory::create_data(type);
    require(bool(d),"create_data");
    return d;
}
struct Coverage { unsigned keys=0,present=0,absent=0,unions=0,branches=0; };

static t::MemberDescriptor member_at(const Type& type,std::uint32_t i){
    t::DynamicTypeMemberRef member;
    t::MemberDescriptor m;
    require(type->get_member_by_index(member,i)==t::RETCODE_OK && member &&
            member->get_descriptor(m)==t::RETCODE_OK,"member descriptor "+std::to_string(i));
    return m;
}
static bool present(const Data& data,t::MemberId id){
    const auto count=data->get_item_count();
    for(std::uint32_t i=0;i<count;++i)if(data->get_member_id_at_index(i)==id)return true;
    return false;
}

struct Sample {
    bool full;
    bool writing;
    Coverage coverage{};
    void visit(const Data&,const Type&,unsigned depth=0,unsigned seed=37);
    void field(const Data&,t::MemberId,Type,unsigned,unsigned);
    void choice(const Data&,const Type&,unsigned,unsigned);
};
void Sample::field(const Data& data,t::MemberId id,Type type,unsigned depth,unsigned seed){
    const Type declared=type;
    require(type && depth<64,"recursive member");
    while(type->get_kind()==t::TK_ALIAS){
        t::TypeDescriptor alias;
        require(++depth<64 && type->get_descriptor(alias)==t::RETCODE_OK && alias.base_type,"alias");
        type=alias.base_type;
    }
    t::TypeDescriptor desc;
    const auto kind=type->get_kind();
    seed=seed*31u+id;
#define SCALAR(K,fn,T,v) case t::TK_##K: { \
    const T expected=v; T actual{}; \
    if(writing)require(data->set_##fn##_value(id,expected)==t::RETCODE_OK,"set " #fn); \
    else require(data->get_##fn##_value(actual,id)==t::RETCODE_OK && actual==expected,"get " #fn); \
    return; }
    switch(kind){
    SCALAR(BOOLEAN,boolean,bool,true);
    SCALAR(BYTE,byte,std::uint8_t,static_cast<std::uint8_t>(seed%251+1));
    SCALAR(INT8,int8,std::int8_t,7);
    SCALAR(UINT8,uint8,std::uint8_t,8);
    SCALAR(INT16,int16,std::int16_t,9);
    SCALAR(UINT16,uint16,std::uint16_t,10);
    SCALAR(INT32,int32,std::int32_t,11);
    SCALAR(UINT32,uint32,std::uint32_t,12);
    SCALAR(INT64,int64,std::int64_t,13);
    SCALAR(UINT64,uint64,std::uint64_t,14);
    SCALAR(FLOAT32,float32,float,1.25f);
    SCALAR(FLOAT64,float64,double,2.5);
    SCALAR(CHAR8,char8,char,'A');
    SCALAR(CHAR16,char16,char16_t,u'B');
    SCALAR(STRING16,wstring,std::u16string,u"W");
#undef SCALAR
    case t::TK_STRING8:{
        require(type->get_descriptor(desc)==t::RETCODE_OK,"string descriptor");
        const auto limit=desc.bound.empty()?0u:desc.bound.front();
        const auto size=full && limit && limit<=65536?limit:1u;
        const std::string value(size,'U');
        if(!writing){
            std::string actual;
            require(data->get_string_value(actual,id)==t::RETCODE_OK && actual==value,"string read");
            return;
        }
        require(data->set_string_value(id,value)==t::RETCODE_OK,"string");
        if(full && limit && limit<=65536){
            require(data->set_string_value(id,value+"X")!=t::RETCODE_OK,"accepted overlong string");
            std::string retained;
            require(data->get_string_value(retained,id)==t::RETCODE_OK && retained==value,"string rollback");
        }
        return;
    }
    case t::TK_ENUM:{
        t::DynamicTypeMemberRef literal;
        std::int32_t value=0;
        require(type->get_member_by_index(literal,full?type->get_member_count()-1:0)==t::RETCODE_OK && literal &&
                literal->get_enum_literal_value(value)==t::RETCODE_OK,"enum literal");
        if(writing)require(data->set_int32_value(id,value)==t::RETCODE_OK,"enum input");
        else{
            std::int32_t actual{};
            require(data->get_int32_value(actual,id)==t::RETCODE_OK && actual==value,"enum read");
        }
        return;
    }
    case t::TK_STRUCTURE:case t::TK_SEQUENCE:case t::TK_ARRAY:case t::TK_UNION:{
        // Assignment checks identity of the declared node, including typedefs.
        Data child;
        if(writing)child=create(declared);
        else{
            const auto rc=data->get_complex_value(child,id);
            require(rc==t::RETCODE_OK && child,"get complex rc="+std::to_string(int(rc)));
        }
        visit(child,type,depth+1,seed);
        if(writing){
            const auto rc=data->set_complex_value(id,child);
            require(rc==t::RETCODE_OK,"set complex rc="+std::to_string(int(rc)));
        }
        return;
    }
    default:throw std::runtime_error("unhandled member kind "+std::to_string(int(kind)));
    }
}
void Sample::visit(const Data& data,const Type& type,unsigned depth,unsigned seed){
    if(type->get_kind()==t::TK_UNION)return choice(data,type,depth,seed);
    if(type->get_kind()!=t::TK_STRUCTURE){
        t::TypeDescriptor desc;
        require(type->get_descriptor(desc)==t::RETCODE_OK && desc.element_type,"collection descriptor");
        std::uint64_t size=1;
        if(type->get_kind()==t::TK_SEQUENCE){
            size=full?1:0;
            if(writing && full)require(data->resize(1)==t::RETCODE_OK,"sequence extent");
        }else{
            require(!desc.bound.empty(),"array bounds");
            for(auto n:desc.bound)size*=n;
        }
        require(data->get_item_count()==size,"collection extent");
        for(std::uint32_t i=0;i<size;++i)field(data,i,desc.element_type,depth,seed);
        return;
    }
    Data keys;
    const auto count=type->get_member_count();
    for(std::uint32_t i=0;i<count;++i){
        const auto m=member_at(type,i);
        try{
            require(!(m.is_optional && m.is_key),"optional key");
            if(m.is_optional){
                if(!writing){
                    require(present(data,m.id)==full,"optional presence");
                    if(full)++coverage.present;
                    else ++coverage.absent;
                }
                if(!full)continue;
            }
            field(data,m.id,m.type,depth,seed);
            if(!writing && m.is_optional){
                auto copy=data->clone();
                require(copy && copy->erase_optional(m.id)==t::RETCODE_OK &&
                        !present(copy,m.id) && !copy->equals(data),"optional erase");
            }
            if(!writing && m.is_key){
                if(!keys){
                    keys=data->clone();
                    require(keys && keys->clear_nonkey_values()==t::RETCODE_OK,"clear nonkeys");
                }
                Sample verify{full,false};
                verify.field(keys,m.id,m.type,depth,seed);
                ++coverage.keys;
            }
        }catch(const std::exception& e){throw std::runtime_error(m.name+"."+e.what());}
    }
}
void Sample::choice(const Data& data,const Type& type,unsigned depth,unsigned seed){
    const auto count=type->get_member_count();
    require(count>0,"empty union");
    const auto disc=data->get_member_id_at_index(0);
    require(disc==data->get_member_id_by_name("discriminator"),"discriminator id");
    // UMAA uses explicit enum labels. Visit each case on full input and
    // leave the last active. The minimal sample keeps the first case.
    const auto last=full?count-1:0u;
    for(auto i=writing?0u:last;i<=last;++i){
        const auto m=member_at(type,i);
        require(!m.is_default_label && m.label.size()==1,"expected a single UMAA label "+m.name);
        const auto label=m.label.front();
        if(writing)require(data->set_int32_value(disc,label)==t::RETCODE_OK,"select "+m.name);
        require(data->get_member_id_at_index(1)==m.id,"active case "+m.name);
        try{
            field(data,m.id,m.type,depth,seed);
            if(writing){
                Sample check_branch{full,false};
                check_branch.field(data,m.id,m.type,depth,seed);
            }
        }catch(const std::exception& e){throw std::runtime_error(m.name+"."+e.what());}
        std::int32_t actual{};
        require(data->get_int32_value(actual,disc)==t::RETCODE_OK && actual==label &&
                data->get_member_id_at_index(1)==m.id,"case mismatch "+m.name);
        if(count>1){
            const auto inactive=member_at(type,i?i-1:count-1);
            Data stale;
            require(data->get_complex_value(stale,inactive.id)!=t::RETCODE_OK,"inactive "+inactive.name);
        }
        ++coverage.branches;
    }
    ++coverage.unions;
}
static void record(const std::string& stage,const Coverage& c){
    std::cout<<"coverage:"<<stage<<'\t'<<c.keys<<','<<c.present<<','<<c.absent
             <<','<<c.unions<<','<<c.branches<<'\n';
}
template<class Run>
static void exercise(const Type& type,const std::string& dir,bool full,Run& run,const std::string& mapping,const std::string& suffix=""){
    const std::string label=full?"idl-full":"idl-minimal";
    Data sample;
    if(!mapping.empty()){
        if(!run(label+"-reference",[&]{
            sample=create(type);
            Sample input{full,true};
            input.visit(sample,type);
        }))return;
    }else if(!run(label+"-input",[&]{
        sample=create(type);
        Sample input{full,true};
        input.visit(sample,type);
        record(label+"-input",input.coverage);
    }))return;
    if(mapping.empty())run(label+"-check",[&]{
        Sample verify{full,false};
        verify.visit(sample,type);
        record(label+"-check",verify.coverage);
    });
    using V=dds::cdr::CdrVersion;
    using E=dds::cdr::Endianness;
    int index=0;
    for(auto v:{V::XCDR1,V::XCDR2})for(auto e:{E::LITTLE,E::BIG}){
        const auto path=dir+label+std::to_string(index++);
        const auto stage=label+(v==V::XCDR1?"-xcdr1":"-xcdr2")+(e==E::LITTLE?"-le":"-be");
        n::OperationBudget budget(work);
        n::BarePrimitiveProfile profile{e,16u<<20,1048576,v};
        n::DynamicSupportOptions opts{profile,profile,{2000000,2000000,64,128u<<20},true};
        n::DynamicTypeSupport support;
        Bytes bytes,again;
        if(!mapping.empty()){
            if(!run(stage+"-load",[&]{
                std::ifstream file(mapping=="idl"?path:path+"."+mapping,std::ios::binary);
                require(file.good(),"missing static output");
                bytes.assign(std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>());
                require(!file.bad() && !bytes.empty(),"read static output");
                check(Codec::bind(sample,opts,budget,support),"bind");
            }))continue;
        }else if(!run(stage+"-encode",[&]{
            check(Codec::bind(sample,opts,budget,support),"bind");
            check(Codec::serialize(support,sample,budget,bytes),"encode");
        }))continue;
        Data out;
        if(!run(stage+"-decode",[&]{
            n::BindingDataReference received;
            check(support.create_sample(budget,received),"receive sample");
            check(Codec::project_traditional_data(received,budget,out),"projection");
            check(Codec::deserialize(support,{bytes.data(),bytes.size()},profile,out,budget),"decode");
        }))continue;
        run(stage+"-verify",[&]{
            Sample verify{full,false};
            verify.visit(out,type);
            require(sample->equals(out),"value equality");
            check(Codec::serialize(support,out,budget,again),"re-encode");
            require(bytes==again,"wire mismatch");
            if(!mapping.empty())return;
            std::ofstream file(path+suffix,std::ios::binary);
            file.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());
            file.close();
            require(bool(file),"save wire");
            record(stage+"-verify",verify.coverage);
        });
    }
}
#ifdef UMAA_XML_MATRIX
#include "matrix.hpp"
#endif
int main(int argc,char** argv){
    if(argc!=5 && argc!=6 && argc!=8)return 2;
    const std::string mapping=argc>=6?argv[5]:"";
    if(argc==6 && mapping!="matrix" && mapping!="traditional" && mapping!="modern")return 2;
    if(argc==8 && ((mapping!="matrix" && mapping!="original") || (std::string(argv[7])!="omg" && std::string(argv[7])!="rti")))return 2;
    std::cout<<std::unitbuf;
    Type type;
    bool failed=false;
    auto run=[&](const std::string& label,auto action){
        try{action();std::cout<<label<<"\tPASS\n";return true;}
        catch(const std::exception& e){failed=true;std::cout<<label<<"\tFAIL "<<e.what()<<'\n';}
        catch(...){failed=true;std::cout<<label<<"\tFAIL exception\n";}
        return false;
    };
    // A dedicated dynamic-only pair. The complete matrix still requires both static peers.
    if(mapping=="original"){
#ifdef UMAA_XML_MATRIX
        if(argc!=8 || std::string(argv[7])!="rti")return 2;
        Type xml;
        run("matrix-idl",[&]{type=load(argv[2],argv[3],argv[1]);});
        run("xml-create",[&]{xml=load_xml(argv[6],argv[1],true,true);});
        if(!type || !xml)return 1;
        run("xml-descriptors",[&]{descriptors(type,xml);});
        auto edge=[&](const Type& receiver,const std::string& sender,const std::string& prefix){
            auto report=[&](const std::string& stage,auto action){return run(prefix+stage,action);};
            for(bool full:{false,true})exercise(receiver,argv[4],full,report,sender,".xml");
        };
        edge(xml,"","xml-self-");
        edge(xml,"idl","idl-to-xml-");
        edge(type,"xml","xml-to-idl-");
        for(bool full:{false,true})run(full?"full-key":"minimal-key",[&]{
            require(sample_key(type,full)==sample_key(xml,full),"original key mismatch");
        });
        return failed?1:0;
#else
        return 2;
#endif
    }
    if(mapping=="matrix"){
#ifdef UMAA_XML_MATRIX
        matrix(argv[1],argv[2],argv[3],argv[4],run,argc==8?argv[6]:nullptr,argc==8 && std::string(argv[7])=="rti");
        return failed?1:0;
#else
        return 2;
#endif
    }
    run("idl-create",[&]{type=load(argv[2],argv[3],argv[1]);});
    if(type){
        if(mapping.empty())run("idl-annotations",[&]{
            std::ifstream expected(std::string(argv[4])+"annotations");
            require(expected.good(),"missing IDL member manifest");
            std::string name;
            int key,optional;
            while(expected>>name>>key>>optional){
                t::DynamicTypeMemberRef member;
                t::MemberDescriptor desc;
                require(type->get_member_by_name(member,name)==t::RETCODE_OK && member &&
                        member->get_descriptor(desc)==t::RETCODE_OK && desc.is_key==bool(key) &&
                        desc.is_optional==bool(optional),"member flags "+name);
            }
        });
        for(bool full:{false,true})exercise(type,argv[4],full,run,mapping);
    }
    return failed?1:0;
}
