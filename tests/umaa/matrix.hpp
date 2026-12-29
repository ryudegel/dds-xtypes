#pragma once
#include <dds/xtypes/frontend/XmlTypeSource.hpp>
#include "OrdinaryTypeInformation.hpp"
#include <dds/xtypes/detail/TypeLookupStore.hpp>

#include <filesystem>
namespace fs=std::filesystem;
struct XmlFiles final:n::TypeSourceResolver {
    fs::path root;
    explicit XmlFiles(const fs::path& base):root(fs::canonical(base)){}
    n::Status resolve(const n::ParserSourceRequest& req,n::OperationBudget& budget,
                      n::ParserSourceText& out) noexcept override {
        try{
            const fs::path ref(req.reference);
            if(req.kind!=n::SourceRequestKind::XmlInclude || ref.is_absolute() ||
               ref.extension()!=".xml")return n::Status::Unsupported;
            const auto file=fs::canonical(fs::path(req.referring_uri).parent_path()/ref);
            const auto rel=file.lexically_relative(root);
            if(rel.empty() || *rel.begin()==".." || !fs::is_regular_file(file))return n::Status::Malformed;
            const auto size=fs::file_size(file);
            if(size>req.max_bytes)return n::Status::LimitExceeded;
            const auto status=budget.charge(size,1,size);
            if(status!=n::Status::Ok)return status;
            std::ifstream input(file,std::ios::binary);
            out.uri=file.string();
            out.text.resize(size);
            if(!input.read(out.text.data(),size) || input.peek()!=std::char_traits<char>::eof())
                return n::Status::Malformed;
            return n::Status::Ok;
        }catch(...){return n::Status::Error;}
    }
};
static Type load_xml(const fs::path& file,const std::string& name,bool tree,bool rti){
    using namespace dds::xtypes::frontend;
    const auto path=fs::canonical(file);
    require(fs::file_size(path)<=(8u<<20),"XML size");
    std::ifstream in(path,std::ios::binary);
    require(in.good(),"open XML");
    std::string xml{std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>()};
    require(!in.bad() && !xml.empty(),"read XML");
    n::TypeParser parser(std::make_shared<XmlFiles>(path.parent_path()),{},
                         std::make_shared<XmlParserBackend>(rti?XmlProfile::Rti:XmlProfile::Omg));
    n::TypeParseOptions opts{n::TypeSyntax::Xml,{}, {8u<<20,1024,tree?4096u:0u,16384,tree?64u:0u,256u<<20,128,1000000}};
    opts.memory=n::ParserMemoryPolicy::SourceBoundedDom;
    n::OperationBudget budget(work);
    n::ParseFailure failure{};
    auto builder=t::DynamicTypeBuilderFactory::create_type_w_document_from(
        parser,{path.string(),xml},name,opts,budget,&failure);
    require(bool(builder),"XML status "+std::to_string(int(failure.status))+
                          " file "+fs::path(failure.uri.data()).filename().string()+" line "+std::to_string(failure.line));
    auto result=builder->build();
    require(result && result->get_name()==name,"XML type name");
    return result;
}

static void descriptors(const Type& a,const Type& b,unsigned depth=0){
    require(depth<64 && a && b && a->get_kind()==b->get_kind(),"type kind/depth");
    const auto k=a->get_kind();
    if(k==t::TK_ENUM){
        require(a->get_name()==b->get_name() && a->get_member_count()==b->get_member_count(),"enum");
        for(std::uint32_t i=0;i<a->get_member_count();++i){
            t::DynamicTypeMemberRef l,r;
            std::int32_t x{},y{};
            require(a->get_member_by_index(l,i)==t::RETCODE_OK && b->get_member_by_index(r,i)==t::RETCODE_OK &&
                l && r && l->get_name()==r->get_name() && l->get_enum_literal_value(x)==t::RETCODE_OK &&
                r->get_enum_literal_value(y)==t::RETCODE_OK && x==y,"enum literal "+a->get_name());
        }
        return;
    }
    if(k!=t::TK_STRUCTURE && k!=t::TK_UNION && k!=t::TK_ALIAS && k!=t::TK_SEQUENCE &&
       k!=t::TK_ARRAY && k!=t::TK_STRING8 && k!=t::TK_STRING16)return;
    t::TypeDescriptor x,y;
    require(a->get_descriptor(x)==t::RETCODE_OK && b->get_descriptor(y)==t::RETCODE_OK &&
            x.bound==y.bound,"descriptor or bounds");
    if(k==t::TK_SEQUENCE || k==t::TK_ARRAY)return descriptors(x.element_type,y.element_type,depth+1);
    if(k==t::TK_STRING8 || k==t::TK_STRING16)return;
    require(x.name==y.name,"name "+x.name);
    if(k==t::TK_ALIAS)return descriptors(x.base_type,y.base_type,depth+1);
    require(x.extensibility_kind==y.extensibility_kind && x.is_nested==y.is_nested &&
            a->get_member_count()==b->get_member_count(),"aggregate "+x.name);
    if(k==t::TK_UNION)descriptors(x.discriminator_type,y.discriminator_type,depth+1);
    for(std::uint32_t i=0;i<a->get_member_count();++i){
        auto l=member_at(a,i),r=member_at(b,i);
        require(l.id==r.id && l.name==r.name && l.index==r.index && l.is_key==r.is_key &&
                l.is_optional==r.is_optional && l.is_must_understand==r.is_must_understand &&
                l.is_default_label==r.is_default_label && l.label==r.label &&
                l.try_construct_kind==r.try_construct_kind && l.is_shared==r.is_shared,x.name+"."+l.name);
        descriptors(l.type,r.type,depth+1);
    }
}

template<class Run>
static void identity(const Type& idl,const Type& xml,const std::string& dir,Run& run);

template<class Run>
static void matrix(const std::string& name,const std::string& root,const std::string& path,
                   const std::string& dir,Run& run,const char* file,bool rti){
    Type idl,xml;
    run("matrix-idl",[&]{idl=load(root,path,name);});
    run("xml-create",[&]{xml=load_xml(file?std::string(file):dir+"model.xml",name,file!=nullptr,rti);});
    if(!xml)return;
    if(idl)run("xml-descriptors",[&]{descriptors(idl,xml);});
    auto test=[&](const Type& receiver,const std::string& sender,const std::string& prefix){
        auto report=[&](const std::string& stage,auto action){return run(prefix+stage,action);};
        for(bool full:{false,true})exercise(receiver,dir,full,report,sender,".xml");
    };
    test(xml,"","xml-self-");
    for(const auto* source:{"idl","traditional","modern"})
        test(xml,source,std::string(source)+"-to-xml-");
    if(idl){
        test(idl,"xml","xml-to-idl-");
        identity(idl,xml,dir,run);
    }
}

namespace obj=dds::xtypes::type_object_preview;
struct Publication {
    n::TypeLookupStore store{16384,128u<<20,16384};
    obj::NativePublication pub;
    void project(const Type& type){
        n::OperationBudget budget(work);
        // Only the pinned generator subset: inline, unannotated collections.
        auto ref=t::preview_detail::Access::get(type)->model_type();
        check(obj::project_generated_objects(ref,store,dds::cdr::Endianness::LITTLE,
                                             {},262144,262144,budget,pub),"project metadata");
        require(pub.information.has_value(),"no TypeInformation");
    }
};
template<class Root,class Dependencies>
static void objects(const Publication& a,const Publication& b,const Root& root,
                    const Dependencies& deps,const Dependencies& other){
    require(deps.size()==other.size(),"dependency count");
    n::TypeObjectQuery query;
    query.roots.push_back(n::TypeIdentifier{root.id});
    for(const auto& dep:deps)query.roots.push_back(n::TypeIdentifier{dep.id});
    n::OperationBudget budget(work);
    n::TypeObjectReply left,right;
    check(a.store.get_types(query,budget,left),"IDL TypeObject");
    check(b.store.get_types(query,budget,right),"XML TypeObject");
    require(left.objects.size()==query.roots.size() && right.objects.size()==query.roots.size(),"closure");
    for(std::size_t i=0;i<query.roots.size();++i){
        const auto& body=left.objects[i].body;
        require(!body.empty() && body==right.objects[i].body &&
                body.size()==(i?deps[i-1].serialized_body_size:root.serialized_body_size),
                "TypeObject "+std::to_string(i));
    }
}
static n::KeyHash sample_key(const Type& type,bool full){
    auto data=create(type);
    Sample input{full,true};
    input.visit(data,type);
    n::OperationBudget budget(work);
    n::BarePrimitiveProfile profile{dds::cdr::Endianness::BIG,16u<<20,1048576,dds::cdr::CdrVersion::XCDR2};
    n::DynamicSupportOptions opts{profile,profile,{2000000,2000000,64,128u<<20},true};
    std::shared_ptr<const n::DynamicTypeSupport> support;
    n::OwnedSample owner;
    check(Codec::bind_execution(type->get_name(),data,opts,budget,support,owner),"key bind");
    n::ConstSampleRef ref;
    check(support->borrow_data(owner,ref),"key sample");
    n::KeyHash key{};
    check(support->get_key_hash(ref,budget,key),"dynamic key");
    return key;
}
template<class Run>
static void identity(const Type& idl,const Type& xml,const std::string& dir,Run& run){
    for(bool full:{false,true}){
        const std::string label=full?"idl-full":"idl-minimal";
        run(label+"-key",[&]{
            const auto key=sample_key(idl,full);
            require(key==sample_key(xml,full),"XML key");
            for(const auto* mode:{"traditional","modern"}){
                std::ifstream in(dir+label+"."+mode+".key",std::ios::binary);
                n::KeyHash actual{};
                in.read(reinterpret_cast<char*>(actual.data()),actual.size());
                require(in && in.peek()==std::char_traits<char>::eof() && actual==key,
                        std::string(mode)+" key");
            }
        });
    }
    Publication a,b;
    const bool first=run("metadata-idl",[&]{a.project(idl);});
    const bool second=run("metadata-xml",[&]{b.project(xml);});
    if(!first || !second)return;
    const auto& x=*a.pub.information;
    const auto& y=*b.pub.information;
    if(run("minimal-id",[&]{require(x.minimal().id.bytes==y.minimal().id.bytes,"Minimal ID");}))
        run("minimal-objects",[&]{objects(a,b,x.minimal(),x.minimal_dependencies(),y.minimal_dependencies());});
    if(run("complete-id",[&]{require(x.complete().id.bytes==y.complete().id.bytes,"Complete ID");}))
        run("complete-objects",[&]{objects(a,b,x.complete(),x.complete_dependencies(),y.complete_dependencies());});
}
