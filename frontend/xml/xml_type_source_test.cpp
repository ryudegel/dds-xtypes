// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/frontend/XmlTypeSource.hpp>
#include <dds/xtypes/detail/IdlTypeParser.hpp>
#include <dds/xtypes/detail/TypeEquality.hpp>
#include <dds/core/xtypes/TypeProvider.hpp>
#include <dds/xtypes/extensions/BindingInterop.hpp>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <future>
#include <iostream>
#include <stdexcept>

namespace model=dds::xtypes::detail;
namespace modern=dds::core::xtypes;
namespace classic=dds::xtypes::traditional;
namespace fs=std::filesystem;
using Loading=model::ExternalTypeLoading;
using Source=dds::xtypes::frontend::XmlTypeSource;
void check(bool value) {if(!value)throw std::runtime_error("XML check failed");}
template<class E,class F> void rejects(F&& f) {bool caught=false;try{f();}catch(const E&){caught=true;}check(caught);}
struct Temp {
    fs::path path;
    Temp() {
        const auto seed=std::chrono::steady_clock::now().time_since_epoch().count();
        for(unsigned i=0;i<100;++i){auto p=fs::temp_directory_path()/("dds-xml-test-"+std::to_string(seed)+"-"+std::to_string(i));
            if(fs::create_directory(p)){path=std::move(p);return;}}
        throw std::runtime_error("cannot create temp directory");
    }
    ~Temp(){std::error_code ec;fs::remove_all(path,ec);}
};
void write(const fs::path& path,std::string_view text) {std::ofstream out(path,std::ios::binary);out<<text;check(bool(out));}
std::string uri(const fs::path& p) {
    const auto s=p.generic_u8string();std::string result="file://";
#ifdef _WIN32
    result+='/';
#endif
    for(unsigned char c:s) {
        if(c==' '||c=='%'||c=='#'||c=='?'||c>=128){constexpr char hex[]="0123456789ABCDEF";result+='%';result+=hex[c>>4];result+=hex[c&15];}
        else result+=static_cast<char>(c);
    }
    return result;
}
struct Guard {
    std::shared_ptr<const model::ExternalTypeSource> old;
    explicit Guard(std::shared_ptr<const model::ExternalTypeSource> s):old(Loading::exchange_source(std::move(s))){}
    ~Guard(){(void)Loading::exchange_source(std::move(old));}
};
int main(){
    Source source;const model::ExternalTypeLimits limits;
    {
        struct Resolver final : model::TypeSourceResolver {
            model::Status resolve(const model::ParserSourceRequest& request,model::OperationBudget&,
                                  model::ParserSourceText& result) noexcept override {
                try{
                    if(request.kind==model::SourceRequestKind::RootUri && request.reference=="root.xml" &&
                       request.max_bytes>=80) {
                        result={"app:root",R"(<types><include file="model.xml"/></types>)"};
                    }else if(request.kind==model::SourceRequestKind::XmlInclude && request.referring_uri=="app:root" &&
                            request.max_bytes>=80 && request.reference=="model.xml"){
                        result={"app:model",R"(<types><typedef name="Number" type="int32"/></types>)"};
                    }else if(request.kind==model::SourceRequestKind::XmlInclude && request.referring_uri=="app:root" &&
                            request.max_bytes>=80 && request.reference=="bad.xml"){
                        result={"app:child","<types>\n<bogus/>\n</types>"};
                    }else return model::Status::NotFound;
                    return model::Status::Ok;}
                catch(...){return model::Status::NoMemory;}
            }
        };
        model::TypeParser parser(std::make_shared<Resolver>(),{},std::make_shared<dds::xtypes::frontend::XmlParserBackend>());
        model::TypeParseOptions options{model::TypeSyntax::Xml,{}, {256,32,2,4,1,512}};
        options.memory=model::ParserMemoryPolicy::SourceBoundedDom;
        model::OperationBudget work({10000,10000,64,65536});
        model::ParsedTypeDocument document;
        const model::ParserSourceText input{"app:root",R"(<types><include file="model.xml"/></types>)"};
        check(parser.load_document(input,options,work,document)==model::Status::Ok && document.roots.size()==1);
        const auto saved=document.roots.front();
        {
            model::OperationBudget isolated({10000,10000,64,65536});
            model::ParseFailure unsupported{};
            check(parser.load_document({"app:root","<types><module name='M'>\n<bitset name='B'/></module></types>"},
                options,isolated,document,&unsupported)==model::Status::Unsupported);
            check(unsupported.status==model::Status::Unsupported && unsupported.line==2 &&
                  document.roots.size()==1 && document.roots.front().same_snapshot(saved));
        }
        model::ParseFailure failure{};
        model::OperationBudget diagnostics({10000,10000,64,65536});
        check(parser.load_document({"app:root",R"(<types><include file="bad.xml"/></types>)"},options,
            diagnostics,document,&failure)==model::Status::Malformed);
        check(failure.status==model::Status::Malformed && std::string_view(failure.uri.data())=="app:child" &&
            failure.line==2 && failure.column==0);
        check(document.roots.front().same_snapshot(saved));
        model::OperationBudget bad_xml_work({10000,10000,64,65536});
        model::ParseFailure bad_xml{};
        check(parser.load_document({"app:root","<types>\r\n<struct name='Broken'/>\r\n</wrong>"},
            options,bad_xml_work,document,&bad_xml)==model::Status::Malformed);
        check(bad_xml.line==3 && document.roots.front().same_snapshot(saved));
        // Explicit composition uses the passed parser in both independent PSMs,
        // even with the legacy provider unset.
        {
            Guard no_global(std::shared_ptr<const model::ExternalTypeSource>{});
            model::OperationBudget modern_work({100000,100000,64,1024*1024});
            const auto loaded=modern::TypeProvider::load_types_from(parser,"root.xml",options,modern_work);
            check(loaded.size()==1 && loaded[0].name()=="Number");
            const auto from_doc=modern::TypeProvider::load_types_from_document(parser,input,options,modern_work);
            check(from_doc.size()==1 && from_doc[0].name()=="Number");
            // The final name materialization is no longer outside the caller's
            // byte budget; replay with the same deterministic input.
            model::OperationBudget measure({100000,100000,64,1024*1024});
            check(modern::TypeProvider::load_types_from_document(parser,input,options,measure).size()==1);
            const auto used=1024*1024-measure.remaining().bytes;
            check(used>sizeof(modern::DynamicType));
            model::ErrorContext projection_error{};projection_error.code=model::Status::Ok;
            model::OperationBudget denied({100000,100000,64,used-1},{&projection_error});
            rejects<model::binding_candidate::modern::OutOfResourcesError>([&]{
                (void)modern::TypeProvider::load_types_from_document(parser,input,options,denied);
            });
            check(projection_error.code==model::Status::BudgetExceeded &&
                  projection_error.stage==model::ErrorStage::Binding);
            model::OperationBudget classic_work({100000,100000,64,1024*1024});
            const auto built=classic::DynamicTypeBuilderFactory::create_type_w_uri_from(
                parser,"root.xml","Number",options,classic_work);
            check(built && built->build()->get_name()=="Number");
            const auto built_doc=classic::DynamicTypeBuilderFactory::create_type_w_document_from(
                parser,input,"Number",options,classic_work);
            check(built_doc && built_doc->build()->get_name()=="Number");
            check(!classic::DynamicTypeBuilderFactory::create_type_w_uri_from(
                parser,"missing.xml","Number",options,classic_work));
        }
        {
            model::OperationBudget no_depth({100000,100000,0,1024*1024});
            check(parser.load_document(input,options,no_depth,document)==model::Status::BudgetExceeded);
            check(document.roots.front().same_snapshot(saved) && no_depth.remaining().depth==0);
            const model::ParserSourceText nested{"app:nested",
                R"(<types><module name="M"><module name="N"><typedef name="T" type="int32"/></module></module></types>)"};
            model::OperationBudget one_depth({100000,100000,1,1024*1024});
            check(parser.load_document(nested,options,one_depth,document)==model::Status::BudgetExceeded);
            check(document.roots.front().same_snapshot(saved) && one_depth.remaining().depth==1);
            model::OperationBudget two_depth({100000,100000,2,1024*1024});
            model::ParsedTypeDocument accepted;
            check(parser.load_document(nested,options,two_depth,accepted)==model::Status::Ok);
            check(accepted.roots.size()==1 && two_depth.remaining().depth==2);
        }
        options.limits.include_depth=0;
        check(parser.load_document(input,options,work,document)==model::Status::LimitExceeded &&
            document.roots.front().same_snapshot(saved));
        // 작은 work로는 lexical 처리와 semantic freeze를 별개 allowance로 재시도할 수 없다.
        model::OperationBudget exhausted({64,10000,64,65536});
        check(parser.load_document({"app:root",R"(<types><typedef name="N" type="int32"/></types>)"},
            options,exhausted,document)==model::Status::BudgetExceeded &&
            document.roots.front().same_snapshot(saved));
    }
    {
        const auto types=source.load_document(
            R"(<types><module name="M" autoid="sequential"><struct name="S">)"
            R"(<member name="id" type="int32"><annotate name="id"><member name="value" value="9"/></annotate><annotate name="key"/></member>)"
            R"(<member name="label" type="string" stringMaxLength="8"><annotate name="optional"/></member>)"
            R"(</struct></module></types>)",{},limits);
        check(types.size()==1);
        const auto& structure=std::get<model::StructSpec>(types.front().spec());
        check(structure.name=="M::S" && structure.members[0].id==9 && structure.members[0].key &&
            structure.members[1].id==10 && structure.members[1].optional);
        rejects<std::invalid_argument>([&]{
            (void)source.load_document(
                R"(<types><struct name="S"><member name="key" type="int32" key="true"><annotate name="key"/></member></struct></types>)",
                {},limits);
        });
    }
    {
        const auto types=source.load_document(R"(<types><struct name="Record">
          <annotate name="final"/><annotate name="autoid"><member name="value" value="SEQUENTIAL"/></annotate>
          <member name="number" type="int32"/></struct></types>)",{},limits);
        check(types.size()==1 && std::get<model::StructSpec>(types.front().spec()).members.front().id==0);
        rejects<std::invalid_argument>([&]{
            (void)source.load_document(R"(<types><struct name="S" nested="true"><annotate name="nested"/>
              <member name="n" type="int32"/></struct></types>)",{},limits);
        });
    }
    {
        const auto types=source.load_document(R"(<types><module name="Meta">
            <annotation name="Rank"><member name="value" type="int32"/></annotation>
            <struct name="Row"><annotate name="Rank"><member name="value" value="7"/></annotate>
            <member name="n" type="int32"><annotate name="Rank"><member name="value" value="9"/></annotate></member>
            </struct></module></types>)",{},limits);
        check(types.size()==2 && types[0].arena()==types[1].arena() &&
              types[0].metadata() && types[0].metadata()==types[1].metadata());
        const auto& row=types[1];
        struct NoIncludes final : model::TypeSourceResolver {
            model::Status resolve(const model::ParserSourceRequest&,model::OperationBudget&,
                                  model::ParserSourceText&) noexcept override {return model::Status::NotFound;}
        };
        model::TypeParser idl(std::make_shared<NoIncludes>(),std::make_shared<model::IdlTypeParser>(),nullptr);
        model::TypeParseOptions options{model::TypeSyntax::Idl,{}, {4096,128,2,16,4,65536}};
        options.memory=model::ParserMemoryPolicy::SourceBoundedDom;
        model::OperationBudget work({1000000,1000000,64,8*1024*1024});
        model::TypeRef paired;
        check(idl.load_named_document({"app:meta",R"(module Meta {
            @annotation Rank { long value; };
            @Rank(value=7) struct Row { @Rank(value=9) long n; };
        };)"},"Meta::Row",options,work,paired)==model::Status::Ok);
        check(model::same_binding_schema(row,paired));
        model::TypeRef constants_type;
        check(idl.load_named_document({"app:constants",R"(module Test {
            const string Original = "Test::Record";
            const string TopicName = Original;
            const double Scale = 1.25;
            const double CopiedScale = Scale;
            const long Count = 2;
            enum State { READY, ACTIVE };
            typedef State States[Count];
            struct Record { States items; };
        };)"},"Test::Record",options,work,constants_type)==model::Status::Ok);
        check(std::get<model::StructSpec>(constants_type.spec()).members.size()==1);
        const auto& attrs=row.custom_annotations({row.node(),model::AnnotationSiteKind::Type,0});
        const auto& fields=row.custom_annotations({row.node(),model::AnnotationSiteKind::StructMember,0});
        check(attrs.size()==1 && fields.size()==1 && attrs.front().declaration==fields.front().declaration);
        check(std::get<std::int64_t>(attrs.front().values.at(0))==7 &&
              std::get<std::int64_t>(fields.front().values.at(0))==9);
        rejects<std::invalid_argument>([&]{
            (void)source.load_document(R"(<types><annotation name="A"><member name="value" type="int32"/></annotation>
                <struct name="S"><annotate name="A"><member name="value" value="2"/><member name="value" value="3"/></annotate>
                <member name="n" type="int32"/></struct></types>)",{},limits);
        });
    }
    // Borrowed attribute slices, namespace scopes and decoded references.
    check(source.load_document(u8"<\uAC00:types xmlns:\uAC00='http://www.omg.org/dds'/>",{},limits).empty());
    const auto decoded=source.load_document(
        "\xef\xbb\xbf<?xml version='1.0' encoding='UTF-8' standalone='yes'?>\r\n"
        "<d:types xmlns:d='http://www.omg.org/dds' xmlns:x='http://www.w3.org/2001/XMLSchema-instance' "
        "x:schemaLocation='http://example.invalid/schema'>"
        "<!-- ignored -->&#x20;<d:struct name='A&#66;&#x43;'><d:member type='int32' name='x'/></d:struct>"
        "<d:module name='N' xmlns='http://www.omg.org/dds'><struct name='T'/></d:module>"
        "<d:struct name='Last'/></d:types>",{},limits);
    check(decoded.size()==3 && model::binding_name(decoded[0].spec())=="ABC" &&
          model::binding_name(decoded[1].spec())=="N::T" && model::binding_name(decoded[2].spec())=="Last");
    for(const auto* bad:{"","<types/>junk","<types/><types/>","<p:types/>","<types>]]></types>",
        "<types><!--a--b--></types>","<types a='b'a='c'/>","<types><?x?></types>",
        "<types><struct name='A' name='B'/></types>","<types><struct name='A'></types>",
        "<types xmlns='x' xmlns=''/>","<types xmlns:ns=''/>","<types xmlns:xml='invalid'/>",
        "<types xmlns:a='http://www.w3.org/2001/XMLSchema-instance' xmlns:b='http://www.w3.org/2001/XMLSchema-instance' a:schemaLocation='a' b:schemaLocation='b'/>",
        "<types>&unknown;</types>","<types>&#x0;</types>","<types>&#xD800;</types>",
        "<types>&#1114112;</types>","<types>&#99999999999999999;</types>","<types>&#32</types>",
        "<types><!--\x01--></types>","<types><!--\xef\xbf\xbf--></types>",
        "<types><!--\xc0\x80--></types>","<?xml version='1.0' encoding='UTF-16'?><types/>",
        "<types><![CDATA[abc]]></types>","<!DOCTYPE types [<!ENTITY a 'b'>]><types/>"})
        rejects<std::invalid_argument>([&]{(void)source.load_document(bad,{},limits);});
    std::string deep="<types>";
    for(unsigned i=0;i<300;++i)deep+="<module name='Nested'>";
    rejects<std::length_error>([&]{(void)source.load_document(deep,{},limits);});
    // Sessions share no reader state.
    std::vector<std::future<void>> jobs;
    for (int worker=0;worker<4;++worker) jobs.push_back(std::async(std::launch::async,[&] {
        for (int iteration=0;iteration<20;++iteration) {
            const auto loaded=source.load_document("<types><struct name=\"Concurrent\"><member name=\"value\" type=\"int32\"/></struct></types>",{},limits);
            check(loaded.size()==1 && std::get<model::StructSpec>(loaded[0].spec()).name=="Concurrent");
        }
    }));
    for (auto& job:jobs) job.get();
    const std::string doc=R"xml(<types xmlns="http://www.omg.org/dds">
      <const name="RootSize" type="uint32" value="2 + 2"/>
      <module name="M" autoid="hash">
        <const name="Size" type="int32" value="(::RootSize * 4)"/>
        <enum name="Mode" bitBound="16"><enumerator name="First" value="15-Size"/><enumerator name="Second" defaultLiteral="true"/></enum>
        <bitmask name="Flags" bitBound="64"><flag name="High" position="63"/></bitmask>
        <typedef name="Matrix" type="string" stringMaxLength="Size * 2" sequenceMaxLength="-1" arrayDimensions="2, ::RootSize-1" mapKeyType="string" mapKeyStringMaxLength="::RootSize + 1" mapMaxLength="Size"/>
        <struct name="Base" extensibility="mutable"><member name="ident" type="uint64" key="true" id="7"/></struct>
        <struct name="Record" baseType="Base" nested="true"><const name="LocalLimit" type="uint32" value="Size + 1"/><member name="modeValue" type="nonBasic" nonBasicTypeName="Mode"/>
          <member name="matrixValue" type="nonBasic" nonBasicTypeName="::M::Matrix"/><member name="flagsValue" type="nonBasic" nonBasicTypeName="Flags" optional="true"/></struct>
      </module>
      <struct name="Tree"><const name="LocalLimit" type="uint32" value="::M::Record::LocalLimit - 16"/>
        <member name="children" type="nonBasic" nonBasicTypeName="Tree" sequenceMaxLength="LocalLimit"/></struct>
    </types>)xml";
    const auto types=source.load_document(doc,{},limits);check(types.size()==6);
    const auto mode=types[0],flags=types[1],matrix=types[2],base=types[3],record=types[4],tree=types[5];
    check(mode.arena()==tree.arena());const auto& e=std::get<model::EnumSpec>(mode.spec());
    check(e.name=="M::Mode"&&e.bound==16&&e.literals[0].value==-1&&e.literals[1].value==0&&e.literals[1].is_default);
    check(std::get<model::BitmaskSpec>(flags.spec()).flags[0].position==63);
    const auto map=matrix.resolve_alias();const auto& map_spec=std::get<model::MapSpec>(map.spec());
    const auto array=map.related(map_spec.element);const auto& arr=std::get<model::ArraySpec>(array.spec());
    const auto seq=array.related(arr.element);const auto& sequence=std::get<model::SequenceSpec>(seq.spec());
    const auto string=seq.related(sequence.element);
    check(map_spec.bound==16&&arr.dimensions==std::vector<std::uint32_t>({2,3})&&sequence.bound==0&&std::get<model::StringSpec>(string.spec()).bound==32);
    const auto map_key=map.related(map_spec.key);
    check(std::get<model::StringSpec>(map_key.spec()).bound==5);
    const auto& st=std::get<model::StructSpec>(record.spec());check(st.base==base.node()&&st.ext==model::AggregateExt::Mutable&&st.nested);
    check(st.members[0].id==model::hash_member_id("modeValue")&&st.members[2].optional&&model::TypeView(record).get_member_count()==4);
    const auto tree_seq=tree.related(std::get<model::StructSpec>(tree.spec()).members[0].type);
    const auto& children=std::get<model::SequenceSpec>(tree_seq.spec());
    check(children.bound==1&&tree_seq.related(children.element).same_node(tree));
    const auto unions=source.load_document(R"xml(<types>
      <module name="U">
        <enum name="Choice"><enumerator name="First"/><enumerator name="Second"/><enumerator name="Third"/></enum>
        <union name="Variant"><discriminator type="nonBasic" nonBasicTypeName="Choice"/>
          <case><caseDiscriminator value="First"/><caseDiscriminator value="::U::Second"/><member name="smallValue" type="int32"/></case>
          <case><caseDiscriminator value="default"/><member name="otherValue" type="string" stringMaxLength="4"/></case></union>
        <const name="WideMax" type="uint64" value="0xffffffffffffffff"/>
        <union name="Wide"><discriminator type="uint64"/><case><caseDiscriminator value="WideMax | 0"/><member name="largeValue" type="uint64"/></case></union>
      </module>
      <forward_dcl name="Other" kind="struct"/>
      <struct name="Peer"><member name="items" type="nonBasic" nonBasicTypeName="Other" sequenceMaxLength="4"/></struct>
      <struct name="Other"><member name="peers" type="nonBasic" nonBasicTypeName="Peer" sequenceMaxLength="-1"/></struct>
    </types>)xml",{},limits);
    check(unions.size()==5);const auto& variant=std::get<model::UnionSpec>(unions[1].spec());
    check(variant.branches.size()==2&&variant.branches[0].cases.labels.size()==2&&variant.branches[1].cases.is_default);
    const auto& wide=std::get<model::UnionSpec>(unions[2].spec());
    check(std::get<std::uint64_t>(wide.branches[0].cases.labels[0])==(std::numeric_limits<std::uint64_t>::max)());
    const auto peer=unions[3],other=unions[4];const auto peer_items=peer.related(std::get<model::StructSpec>(peer.spec()).members[0].type);
    check(peer_items.related(std::get<model::SequenceSpec>(peer_items.spec()).element).same_node(other));
    const auto aliased=source.load_document(R"xml(<types>
      <typedef name="Small" type="int8"/>
      <const name="SignedLabel" type="nonBasic" nonBasicTypeName="Small" value="-128"/>
      <union name="SignedChoice"><discriminator type="nonBasic" nonBasicTypeName="Small"/>
        <case><caseDiscriminator value="SignedLabel + 1"/><member name="entry" type="int16"/></case>
      </union>
    </types>)xml",{},limits);
    check(aliased.size()==2);
    const auto& signed_union=std::get<model::UnionSpec>(aliased[1].spec());
    check(std::get<std::int64_t>(signed_union.branches[0].cases.labels[0])==-127);
    check(source.load_document("<types><const name='Size' type='uint64' value='1'/></types>",{},limits).empty());
    check(source.load_document(R"(<types><const name="Scale" type="float32" value="-1.5e3"/>
        <const name="Scaled" type="float64" value="(Scale + 2) / 3"/>
        <const name="TopicName" type="string" value="&quot;UMAA::T&quot;"/></types>)",{},limits).empty());
    Source rti(dds::xtypes::frontend::XmlProfile::Rti);
    check(rti.load_document("<dds><types><directive kind='copyC'>ignored</directive><struct name='T'/></types></dds>",{},limits).size()==1);
    rejects<std::invalid_argument>([&]{(void)rti.load_document("<dds><types/><types/></dds>",{},limits);});
    check(rti.load_document("<dds><types><directive kind='copyC'><![CDATA[<T>&]]></directive>"
        "<struct name='R'/></types></dds>",{},limits).size()==1);
    Source final_default(model::AggregateExt::Final);const auto f=final_default.load_document("<types><struct name='Empty'/></types>",{},limits);
    check(std::get<model::StructSpec>(f[0].spec()).ext==model::AggregateExt::Final);
    for(const auto* bad:{"<types><struct name='Bad'><member name='x' type='int32' stringMaxLength='5'/></struct></types>",
        "<types><struct name='Bad'><member name='x' type='int32' sequenceMaxLength='2-3'/></struct></types>",
        "<types><struct name='Bad'><member name='x' type='int32' sequenceMaxLength='1-1'/></struct></types>",
        "<types><struct name='Bad'><member name='x' type='int32' arrayDimensions='1,-1'/></struct></types>",
        "<types><struct name='Bad'><member name='x' type='int32' mapKeyType='uint32' mapMaxLength='1&lt;&lt;32'/></struct></types>",
        "<types><const name='Size' type='int8' value='127+1'/></types>",
        "<types><const name='First' type='int32' value='Later'/><const name='Later' type='int32' value='1'/></types>",
        "<types><const name='Self' type='int32' value='Self+1'/></types>",
        "<types><const name='Size' type='int32' value='4'/><const name='Size' type='int32' value='3'/></types>",
        "<types><struct name='Bad'><const name='Item' type='int32' value='3'/><member name='Item' type='int32'/></struct></types>",
        "<types><const name='Size' type='float32' value='1.5e99'/></types>",
        "<types><const name='Bad' type='float64' value='NaN'/></types>",
        "<types><const name='Bad' type='float64' value='1/0'/></types>",
        "<types><const name='Bad' type='string' value='unquoted'/></types>",
        "<dds><types/></dds>", "<types><directive kind='copyC'/></types>",
        "<types><const name='Size' type='nonBasic' value='5'/></types>",
        "<types><struct name='Bad'><member name='x' type='nonBasic' nonBasicTypeName='Missing'/></struct></types>",
        "<types><struct name='Bad'><member name='x' type='nonBasic' nonBasicTypeName='Bad'/></struct></types>",
        "<types><struct name='Bad'><member name='x' type='int32' key='true' optional='true'/></struct></types>",
        "<types><struct name='Bad' bogus='true'/></types>","<types><struct name='A'/><struct name='A'/></types>",
        "<types><union name='U'/></types>",
        "<types><forward_dcl name='X' kind='struct'/></types>",
        "<types><forward_dcl name='X' kind='struct'/><union name='X'/></types>",
        "<types><union name='U'><discriminator type='uint8'/><case><caseDiscriminator value='256'/><member name='x' type='int32'/></case></union></types>",
        "<types><union name='U'><discriminator type='int32'/><case><caseDiscriminator value='1'/><member name='x' type='int32'/></case><case><caseDiscriminator value='1'/><member name='y' type='int32'/></case></union></types>","<types><struct name='Bad'><annotate name='X'/></struct></types>",
        "<types><bitset name='B'/></types>",
        "<types xmlns='http://example.invalid'/>","<types><struct xmlns='http://example.invalid' name='A'/></types>",
        "<types><struct name='A'>text</struct></types>","<types><struct name='A'","<!DOCTYPE types SYSTEM 'file:///etc/passwd'><types/>"}) {
        bool failed=false;try{(void)source.load_document(bad,{},limits);}catch(const std::exception&){failed=true;}check(failed);
    }
    rejects<std::length_error>([&]{(void)source.load_document(doc,{},model::ExternalTypeLimits{10,4096,256,4096});});
    rejects<std::length_error>([&]{(void)source.load_document(doc,{},model::ExternalTypeLimits{65536,4096,256,1});});
    Temp temp;const auto include=temp.path/"include";fs::create_directory(include);
    const auto path=temp.path/"root types.xml";
    const std::string included="<types><const name='ChunkSize' type='uint16' value='3'/><struct name='Item'><member name='value' type='int32'/></struct></types>";
    const std::string root="<types><include file='items.xml'/><include2 file='items.xml'/><struct name='Batch'><member name='items' type='nonBasic' nonBasicTypeName='Item' sequenceMaxLength='ChunkSize*4'/></struct></types>";
    write(temp.path/"items.xml",included);write(path,root);
    const auto from_file=source.load_uri(uri(path),{},limits);check(from_file.size()==2&&model::binding_name(from_file[1].spec())=="Batch");
    fs::rename(temp.path/"items.xml",include/"items.xml");
    Guard guard(std::make_shared<const Source>());
    const auto scoped=source.load_document(R"(<types>
        <module name="Left"><include file="items.xml"/><include file="items.xml"/></module>
        <module name="Right"><include file="items.xml"/></module>
        <union name="Letter"><discriminator type="char8"/><case><caseDiscriminator value="A"/>
        <member name="payload" type="int32"/></case></union></types>)",{uri(include)},limits);
    check(scoped.size()==3 && model::binding_name(scoped[0].spec())=="Left::Item" &&
        model::binding_name(scoped[1].spec())=="Right::Item");
    check(std::get<std::uint64_t>(std::get<model::UnionSpec>(scoped[2].spec()).branches[0].cases.labels[0])==65);
    const auto builder=classic::DynamicTypeBuilderFactory::create_type_w_uri(uri(path),"Batch",{uri(include)});
    check(builder&&builder->build()->get_name()=="Batch");
    check(!classic::DynamicTypeBuilderFactory::create_type_w_uri(uri(path),"Batch",{}));
    const auto by_document=classic::DynamicTypeBuilderFactory::create_type_w_document(root,"Item",{uri(include)});
    check(by_document&&by_document->build()->get_name()=="Item");
    // Modern TypeProvider uses the exact same configured XML source.
    write(temp.path/"items.xml",included);
    const auto all=modern::TypeProvider::load_types(uri(path));check(all.size()==2&&all[0].name()=="Item"&&all[1].name()=="Batch");
    check(modern::TypeProvider::load_type(uri(path),"Batch").name()=="Batch");
    const auto& batch_member=std::get<model::StructSpec>(from_file[1].spec()).members[0];
    const auto batch_sequence=from_file[1].related(batch_member.type);
    check(std::get<model::SequenceSpec>(batch_sequence.spec()).bound==12);
    const auto record_builder=classic::DynamicTypeBuilderFactory::create_type_w_document(doc,"::M::Record",{});
    check(record_builder&&record_builder->build()->get_member_count()==4);
    rejects<std::length_error>([&]{(void)source.load_uri(uri(path),{},model::ExternalTypeLimits{root.size()+included.size()-1,4096,256,4096});});
    rejects<std::length_error>([&]{(void)source.load_uri(uri(path),{},model::ExternalTypeLimits{65536,4096,1,4096});});
    write(temp.path/"items.xml","<types><include file='root types.xml'/></types>");
    rejects<std::invalid_argument>([&]{(void)source.load_uri(uri(path),{},limits);});
    check(!classic::DynamicTypeBuilderFactory::create_type_w_uri("https://example.invalid/types.xml","Batch",{}));
    rejects<std::invalid_argument>([&]{(void)source.load_uri("file://remote/types.xml",{},limits);});
    rejects<std::invalid_argument>([&]{(void)source.load_uri("file:///%00",{},limits);});
    check(all[1].name()=="Batch"&&builder->build()->get_member_count()==1);
    std::cout<<"XML frontend document and local URI integration passed\n";
}
