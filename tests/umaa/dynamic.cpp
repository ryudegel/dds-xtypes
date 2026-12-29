#include "TraditionalDynamicCodec.hpp"
#include <dds/xtypes/detail/IdlTypeParser.hpp>
#include <dds/xtypes/frontend/XmlTypeSource.hpp>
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
struct Closed final:n::TypeSourceResolver {
    n::Status resolve(const n::ParserSourceRequest&,n::OperationBudget&,n::ParserSourceText&) noexcept override {
        return n::Status::Unsupported;
    }
};
static Type load(std::string path,const std::string& name,bool xml){
    std::ifstream in(path);
    require(in.good(),"missing source");
    n::ParserSourceText doc{xml?"local:model.xml":"local:model.idl",
        std::string(std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>())};
    n::TypeParser parser(std::make_shared<Closed>(),std::make_shared<n::IdlTypeParser>(),
                         std::make_shared<dds::xtypes::frontend::XmlParserBackend>());
    n::TypeParseOptions opts{xml?n::TypeSyntax::Xml:n::TypeSyntax::Idl,{},
                             {8u<<20,512,0,16384,0,256u<<20,128,1000000}};
    opts.memory=n::ParserMemoryPolicy::SourceBoundedDom;
    n::OperationBudget budget(work);
    n::ParseFailure f{};
    auto builder=t::DynamicTypeBuilderFactory::create_type_w_document_from(parser,doc,name,opts,budget,&f);
    if(!builder){
        auto rc=f.status;
        throw std::runtime_error("builder failed, parser status "+std::to_string(int(rc))+
                                 " line "+std::to_string(f.line));
    }
    auto result=builder->build();
    require(result && result->get_name()==name,"type name");
    return result;
}
static Data create(const Type& type){
    Data d;
    require(t::DynamicDataFactory::create_data_into(type,d)==t::RETCODE_OK && d,"create_data");
    return d;
}
static void fill(const Data&,const Type&,bool,unsigned);
static void put(const Data& data,t::MemberId id,Type type,bool full,unsigned depth){
    require(type && depth<64,"recursive member");
    t::TypeDescriptor desc;
    auto kind=type->get_kind();
    switch(kind){
#define SCALAR(K,fn,v) case t::TK_##K: require(data->set_##fn##_value(id,v)==t::RETCODE_OK,#fn);return
    SCALAR(BOOLEAN,boolean,true);
    SCALAR(BYTE,byte,37);
    SCALAR(INT8,int8,7);
    SCALAR(UINT8,uint8,8);
    SCALAR(INT16,int16,9);
    SCALAR(UINT16,uint16,10);
    SCALAR(INT32,int32,11);
    SCALAR(UINT32,uint32,12);
    SCALAR(INT64,int64,13);
    SCALAR(UINT64,uint64,14);
    SCALAR(FLOAT32,float32,1.25f);
    SCALAR(FLOAT64,float64,2.5);
    SCALAR(CHAR8,char8,'A');
    SCALAR(CHAR16,char16,u'B');
    SCALAR(STRING16,wstring,u"W");
#undef SCALAR
    case t::TK_STRING8:{
        require(type->get_descriptor(desc)==t::RETCODE_OK,"string descriptor");
        const auto limit=desc.bound.empty()?0u:desc.bound.front();
        const auto size=full && limit && limit<=65536?limit:1u;
        const std::string value(size,'U');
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
        require(type->get_member_by_index(literal,0)==t::RETCODE_OK && literal &&
                literal->get_enum_literal_value(value)==t::RETCODE_OK,"enum literal");
        require(data->set_int32_value(id,value)==t::RETCODE_OK,"enum input");
        return;
    }
    case t::TK_ALIAS:
        require(type->get_descriptor(desc)==t::RETCODE_OK,"alias descriptor");
        return put(data,id,desc.base_type,full,depth+1);
    case t::TK_STRUCTURE:case t::TK_SEQUENCE:case t::TK_ARRAY:{
        auto child=create(type);
        fill(child,type,full,depth+1);
        require(data->set_complex_value(id,child)==t::RETCODE_OK,"complex input");
        return;
    }
    default:throw std::runtime_error("unhandled member kind "+std::to_string(int(kind)));
    }
}
static void fill(const Data& data,const Type& type,bool full,unsigned depth){
    require(type->get_kind()!=t::TK_UNION,"union discriminator input unsupported");
    if(type->get_kind()!=t::TK_STRUCTURE){
        t::TypeDescriptor desc;
        require(type->get_descriptor(desc)==t::RETCODE_OK && desc.element_type,"collection descriptor");
        if(type->get_kind()==t::TK_SEQUENCE){
            if(!full)return;
            require(data->resize(1)==t::RETCODE_OK,"sequence extent");
        }
        for(std::uint32_t i=0;i<data->get_item_count();++i)put(data,i,desc.element_type,full,depth);
        return;
    }
    for(std::uint32_t i=0;i<type->get_member_count();++i){
        t::DynamicTypeMemberRef member;
        t::MemberDescriptor m;
        require(type->get_member_by_index(member,i)==t::RETCODE_OK && member &&
                member->get_descriptor(m)==t::RETCODE_OK,"member descriptor");
        require(!(m.is_optional && m.is_key),"optional key");
        if(!full && m.is_optional)continue;
        try{
            put(data,m.id,m.type,full,depth);
            if(m.is_optional){
                auto absent=data->clone();
                require(absent && absent->erase_optional(m.id)==t::RETCODE_OK &&
                        !absent->equals(data),"optional presence");
            }
            if(m.is_key){
                auto keys=data->clone();
                require(keys && keys->clear_nonkey_values()==t::RETCODE_OK,"clear nonkeys");
                auto before=keys->clone();
                put(keys,m.id,m.type,full,depth);
                require(before && keys->equals(before),"key not retained");
            }
        }
        catch(const std::exception& e){throw std::runtime_error(m.name+"."+e.what());}
    }
}
static void exercise(const Type& type,const std::string& prefix,bool full){
    auto sample=create(type);
    fill(sample,type,full,0);
    using V=dds::cdr::CdrVersion;
    using E=dds::cdr::Endianness;
    int i=0;
    for(auto v:{V::XCDR1,V::XCDR2})for(auto e:{E::LITTLE,E::BIG}){
        n::OperationBudget budget(work);
        n::BarePrimitiveProfile profile{e,16u<<20,1048576,v};
        n::DynamicSupportOptions opts{profile,profile,{2000000,2000000,64,128u<<20},true};
        n::DynamicTypeSupport support;
        check(Codec::bind(sample,opts,budget,support),"bind");
        Bytes bytes,again;
        check(Codec::serialize(support,sample,budget,bytes),"encode");
        n::BindingDataReference received;
        check(support.create_sample(budget,received),"receive sample");
        Data out;
        check(Codec::project_traditional_data(received,budget,out),"projection");
        check(Codec::deserialize(support,{bytes.data(),bytes.size()},profile,out,budget),"decode");
        require(sample->equals(out),"value equality");
        check(Codec::serialize(support,out,budget,again),"re-encode");
        require(bytes==again,"wire mismatch");
        std::ofstream file(prefix+std::to_string(i++),std::ios::binary);
        file.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());
        file.close();
        require(bool(file),"save wire");
    }
}
int main(int argc,char** argv){
    if(argc!=5)return 2;
    Type types[2];
    bool failed=false;
    auto run=[&](const std::string& label,auto action){
        try{action();std::cout<<label<<"\tPASS\n";}
        catch(const std::exception& e){failed=true;std::cout<<label<<"\tFAIL "<<e.what()<<'\n';}
        catch(...){failed=true;std::cout<<label<<"\tFAIL exception\n";}
    };
    for(int i=0;i<2;++i){
        std::string mode=i?"xml":"idl";
        run(mode,[&]{types[i]=load(argv[i+2],argv[1],i!=0);});
        if(types[i])for(bool full:{false,true}){
            auto label=mode+(full?"-full":"-minimal");
            run(label,[&]{exercise(types[i],std::string(argv[4])+label,full);});
        }
    }
    for(int i=0;i<2;++i)if(types[i]){
        run(i?"xml-annotations":"idl-annotations",[&]{
            std::ifstream expected(std::string(argv[3])+".annotations");
            require(expected.good(),"missing XML member manifest");
            std::string name;
            int key,optional;
            while(expected>>name>>key>>optional){
                t::DynamicTypeMemberRef member;
                t::MemberDescriptor desc;
                require(types[i]->get_member_by_name(member,name)==t::RETCODE_OK && member &&
                        member->get_descriptor(desc)==t::RETCODE_OK && desc.is_key==bool(key) &&
                        desc.is_optional==bool(optional),"member flags "+name);
            }
        });
    }
    run("equivalence",[&]{
        require(types[0] && types[1] && types[0]->equals(types[1]),"IDL/XML type mismatch or missing");
    });
    return failed?1:0;
}
