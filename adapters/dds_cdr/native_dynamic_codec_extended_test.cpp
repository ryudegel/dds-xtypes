#include "DynamicCodec.hpp"
#include <dds/xtypes/detail/NativeSchema.hpp>
#include "../../tools/codegen/PrimitiveCodecGenerator.hpp"
#include "../../tests/allocation_failure_fixture.hpp"
#include <array>
#include <cstdlib>
#include <limits>

using namespace dds::xtypes::detail;
namespace {
 OperationBudget enough(){return OperationBudget({200000,200000,64,16*1024*1024});}
constexpr DataAccessLimits cap{1,0,0,1024*1024};
bool equal(const ScalarValue& a,const ScalarValue& b){
    if(a.index()!=b.index()) return false;
    return std::visit([&](const auto& x){
        using T=std::decay_t<decltype(x)>;
        if constexpr(std::is_same_v<T,Binary128>) return x.bits==std::get<T>(b).bits;
        else return x==std::get<T>(b);
    },a);
}
}
int main(){
    // Schema-only leaf compile은 가능하지만 native 주소 권한을 부여하지 않는다.
    {
        auto work=enough();
        TypeArenaBuilder b({{1,1},1000});
        const auto node=b.reserve_node();
        b.define_node(node,PrimitiveSpec{Kind::Int32});
        ValueLayout layout;
        check(ValueLayout::compile(TypeRef(b.freeze(),node),work,layout)==Status::Ok);
        const BarePrimitiveProfile p{dds::cdr::Endianness::BIG,64,16,dds::cdr::CdrVersion::XCDR2};
        WirePlan plan;
        check(WirePlan::compile(layout,p,dds::cdr::Xcdr2MapProfile::XTYPES_1_3_PRINTED,work,plan)==Status::Ok);
        const auto before=plan.ir();
        PrimitiveWirePlan narrow;
        check(PrimitiveWirePlan::compile(layout,p,work,narrow)==Status::Ok);
        auto moved=std::move(narrow);
        check(moved && !narrow);
        std::vector<WireSchemaNode> nodes(1);nodes[0].kind=Kind::Int32;
        WireSchema schema;
        check(WireSchema::validate_graph(nodes,0,work,schema)==Status::Ok);
        SerializationIR wire;
        check(SerializationIR::lower_full_sample(schema,work,wire)==Status::Ok);
        WirePlan semantic;
        check(WirePlan::compile(wire,p,dds::cdr::Xcdr2MapProfile::XTYPES_1_3_PRINTED,work,semantic)==Status::Ok);
        check(!semantic.layout() && semantic.entry(semantic.root()).leaf.width()==4);
        check(semantic.admit_execution(work)==Status::Unsupported);
        check(semantic.entry(semantic.root()).leaf && !semantic.entry(semantic.root()).leaf.layout());
        DynamicEncoder encoder;
        check(DynamicEncoder::bind(semantic,layout,work,encoder)==Status::InvalidArgument);
        check(DynamicEncoder::bind(plan,layout,work,encoder)==Status::Ok);
        OperationBudget denied({0,0,0,0});
        check(WirePlan::compile(wire,p,dds::cdr::Xcdr2MapProfile::XTYPES_1_3_PRINTED,denied,plan)==Status::BudgetExceeded);
        check(plan.ir().same_snapshot(before) && plan.layout().identity()==layout.identity());
    }
    // SIZE는 native layout 없이도 선언 최대를 증명한다. 실행 cap=2와 bound=5는 다르다.
    {
        auto work=enough();
        std::vector<WireSchemaNode> nodes(2);
        nodes[0].kind=Kind::Sequence;nodes[0].element=1;nodes[0].bound=5;
        nodes[0].element_flags={false,TryConstruct::Discard};
        nodes[1].kind=Kind::Int32;
        WireSchema schema;SerializationIR ir;WirePlan plan;
        check(WireSchema::validate_graph(nodes,0,work,schema)==Status::Ok);
        check(SerializationIR::lower_full_sample(schema,work,ir)==Status::Ok);
        const BarePrimitiveProfile p{dds::cdr::Endianness::BIG,64,2,dds::cdr::CdrVersion::XCDR2};
        const auto map=dds::cdr::Xcdr2MapProfile::XTYPES_1_3_PRINTED;
        check(WirePlan::compile(ir,p,map,work,plan)==Status::Ok && !plan.layout());
        check(plan.entry(plan.root()).limit==2 && plan.declared_bound(plan.root())==5);
        const auto generated=dds::xtypes::codegen::PrimitiveCodecGenerator::generate(ir,"Seq",2);
        TypeArenaBuilder gen_builder({{2,2},1000});
        for(NodeId i=0;i<2;++i)gen_builder.reserve_node();
        gen_builder.define_node(0,PrimitiveSpec{Kind::Int32});
        gen_builder.define_node(1,SequenceSpec{0,5});
        const TypeRef gen_root(gen_builder.freeze(),1);
        const auto legacy=dds::xtypes::codegen::PrimitiveCodecGenerator::generate(gen_root,"Seq",2);
        check(generated.relative_path==legacy.relative_path && generated.text==legacy.text);
        {
            using HostPlan=dds::xtypes::codegen::PrimitiveGenerationPlan;
            {
                using Mapping=dds::xtypes::codegen::CppMapping;
                TypeArenaBuilder model_builder({{9,32},2000});
                for(NodeId i=0;i<9;++i)model_builder.reserve_node();
                model_builder.define_node(0,PrimitiveSpec{Kind::Boolean});
                model_builder.define_node(1,PrimitiveSpec{Kind::Int32});
                model_builder.define_node(2,StructSpec{"Event",AggregateExt::Final,std::nullopt,
                    {{7,"flag",0,false,false},{2,"value",1,false,true}}});
                model_builder.define_node(3,ArraySpec{1,{2}});
                model_builder.define_node(4,StructSpec{"Envelope",AggregateExt::Final,std::nullopt,
                    {{1,"event",2},{2,"ids",3}}});
                model_builder.define_node(5,StructSpec{"Telemetry::Events::Extended",AggregateExt::Final,2,{{1,"stamp",1}}});
                model_builder.define_node(6,UnionSpec{"Telemetry::Choice",AggregateExt::Final,1,{
                    {7,"flag",0,{{std::int64_t{-1},std::int64_t{2}},false}},
                    {9,"value",1,{{},true}}}});
                UnionSpec derived{"ExtendedChoice",AggregateExt::Final,1,{
                    {11,"record",2,{{std::int64_t{4}},false}},
                    {12,"ids",3,{{std::int64_t{5}},false}}}};
                // The standalone choice retains its default. An ancestor may not own one.
                model_builder.define_node(8,UnionSpec{"ChoiceBase",AggregateExt::Final,1,{
                    {7,"flag",0,{{std::int64_t{-1},std::int64_t{2}},false}}}});
                derived.branches.push_back({9,"value",1,{{},true}});
                derived.base=8;
                model_builder.define_node(7,std::move(derived));
                const auto graph=model_builder.freeze();
                const TypeRef event_root(graph,2),envelope(graph,4);
                HostPlan frozen_model;
                std::vector<dds::xtypes::codegen::GeneratedPrimitiveHeader> model_files;
                const HostPlan::Limits model_caps{2,2,4096,64,64};
                check(HostPlan::compile({event_root,gen_root},{{"Event",2,64,Mapping::Modern},{"Ids",2,64}},
                      model_caps,work,frozen_model)==Status::Ok);
                check(HostPlan::compile({event_root},{{"Event",1,64}},model_caps,work,frozen_model)
                      ==Status::LimitExceeded);
                check(frozen_model.emit(work,model_files)==Status::Ok && model_files.size()==2);
                const auto& code=model_files.front().text;
                check(code.find("StaticField<7,&Type_Event::field_flag>")!=std::string::npos &&
                      code.find("std::optional<std::int32_t> field_value")!=std::string::npos &&
                      code.find("get_flag()")!=std::string::npos && code.find("NativeData")==std::string::npos);
                check(HostPlan::generate_type(event_root,{"Event",2,64},model_caps,work,model_files)==Status::Ok &&
                      model_files.size()==1 && model_files[0].text.find("get_flag()")==std::string::npos);
                check(HostPlan::generate_type(envelope,{"Envelope",4,64},model_caps,work,model_files)==Status::Ok);
                const auto saved=model_files.at(0).text;
                check(saved.find("StaticStructField<1,&Type_Envelope::field_event,")!=std::string::npos &&
                      saved.find("&Type_Envelope::Child_1::field_flag")!=std::string::npos &&
                      saved.find("StaticArrayField<2,&Type_Envelope::field_ids>")!=std::string::npos);
                {
                    TypeArenaBuilder repeated({{4,8},2000});
                    for(NodeId i=0;i<4;++i)repeated.reserve_node();
                    repeated.define_node(0,PrimitiveSpec{Kind::Int32});
                    repeated.define_node(1,StructSpec{"Leaf",AggregateExt::Final,std::nullopt,{{1,"n",0}}});
                    repeated.define_node(2,StructSpec{"Middle",AggregateExt::Final,std::nullopt,{{1,"leaf",1}}});
                    repeated.define_node(3,StructSpec{"Outer",AggregateExt::Final,std::nullopt,{{1,"middle",2}}});
                    const TypeRef outer(repeated.freeze(),3);
                    auto caps3=model_caps;
                    caps3.types=3;
                    std::vector<dds::xtypes::codegen::GeneratedFile> nested;
                    check(HostPlan::generate_type(outer,{"Outer",2,64},caps3,work,nested)==Status::Ok &&
                          nested.size()==1 && nested.front().text.find(
                              "&Type_Outer::Child_1::Child_1_1::field_n")!=std::string::npos);
                    const auto prior=nested.front().text;
                    OperationBudget shallow({100000,10000,2,1024*1024});
                    check(HostPlan::generate_type(outer,{"Outer",2,64},caps3,shallow,nested)==Status::BudgetExceeded &&
                          nested.size()==1 && nested.front().text==prior);
                }
                auto tight=model_caps;
                tight.types=1;
                check(HostPlan::generate_type(envelope,{"Envelope",4,64},tight,work,model_files)==Status::LimitExceeded &&
                      model_files.at(0).text==saved);
                const TypeRef extended(graph,5);
                check(HostPlan::generate_type(extended,{"Extended",3,64,Mapping::Modern},model_caps,work,model_files)
                      ==Status::Ok);
                const auto inherited=model_files.at(0).text;
                const auto first=inherited.find("&Type_Extended::field_flag");
                const auto second=inherited.find("&Type_Extended::field_value");
                const auto last=inherited.find("&Type_Extended::field_stamp");
                check(first<second && second<last && last!=std::string::npos &&
                      inherited.find("std::array<Member,3>")!=std::string::npos);
                check(HostPlan::generate_type(extended,{"Extended",2,64},model_caps,work,model_files)
                      ==Status::LimitExceeded && model_files.at(0).text==inherited);
                const HostPlan::RootOptions declared{"Extended",3,64,Mapping::Modern,"fleet",true};
                check(HostPlan::generate_type(extended,declared,model_caps,work,model_files)==Status::Ok &&
                      model_files.at(0).text.find("namespace fleet::Telemetry::Events::modern {")!=std::string::npos &&
                      model_files.at(0).relative_path=="Type_Extended.hpp");
                const TypeRef choice(graph,6);
                check(HostPlan::generate_type(choice,{"Choice",2,64,Mapping::Traditional,"fleet",true},
                      model_caps,work,model_files)==Status::Ok);
                const auto generated_choice=model_files.at(0).text;
                check(generated_choice.find("namespace fleet::Telemetry::traditional")!=std::string::npos &&
                      generated_choice.find("case 18446744073709551615ull: return 7u;")!=std::string::npos &&
                      generated_choice.find("case 2ull: return 7u;")!=std::string::npos &&
                      generated_choice.find("default: return 9u;")!=std::string::npos &&
                      generated_choice.find("StaticUnionCodec<Type_Choice,&Type_Choice::discriminator,Selector")
                          !=std::string::npos);
                const TypeRef derived_choice(graph,7);
                check(HostPlan::generate_type(derived_choice,{"ExtendedChoice",4,64},model_caps,work,model_files)
                      ==Status::Ok);
                const auto& inherited_union=model_files.at(0).text;
                check(inherited_union.find("StaticStructField<11u,&Type_ExtendedChoice::field_record,")!=std::string::npos &&
                      inherited_union.find("StaticArrayField<12u,&Type_ExtendedChoice::field_ids>")!=std::string::npos &&
                      inherited_union.find("case 4ull: return 11u;")!=std::string::npos &&
                      inherited_union.find("default: return 9u;")!=std::string::npos);
                auto inheritance=model_caps;
                inheritance.public_inheritance=true;
                check(HostPlan::generate_type(extended,{"Extended",3,64},inheritance,work,model_files)
                      ==Status::Precondition);
                check(HostPlan::generate({extended,event_root},{{"Extended",3,64},{"Event",2,64}},
                      inheritance,work,model_files)==Status::Ok);
                check(model_files.at(0).text.find("#include \"Type_Event.hpp\"")!=std::string::npos &&
                      model_files[0].text.find("public ::dds::xtypes::generated::traditional::Type_Event")!=std::string::npos &&
                      model_files[0].text.find("bool field_flag{}")==std::string::npos &&
                      model_files[1].text.find("struct Type_Event {")!=std::string::npos);
                auto scoped_caps=model_caps;
                check(HostPlan::generate({extended,gen_root},
                    {{"Extended",3,64,Mapping::Modern,"fleet::v1"},{"Ids",2,64,Mapping::Traditional,"fleet::v1"}},
                    scoped_caps,work,model_files)==Status::Ok && model_files.size()==2);
                check(model_files.at(0).text.find("namespace fleet::v1::modern {")!=std::string::npos &&
                      model_files.at(1).text.find("namespace fleet::v1 {")!=std::string::npos);
                for(const auto* bad:{"fleet::","fleet::class","a;","std::v1","a::::b","a__b"}){
                    check(HostPlan::generate_type(event_root,{"Event",2,64,Mapping::Modern,bad},
                        scoped_caps,work,model_files)==Status::InvalidArgument && model_files.size()==2);
                }
                auto bundle=model_caps;
                bundle.emit_manifest=true;
                check(HostPlan::generate_type(envelope,{"Envelope",4,64},bundle,work,model_files)==Status::Ok &&
                      model_files.size()==2 && model_files[1].relative_path=="manifest.tsv" &&
                      model_files[1].text=="path\tbytes\nType_Envelope.hpp\t"+std::to_string(saved.size())+"\n");
                bundle.output_bytes=saved.size()+model_files.at(1).text.size()-1;
                check(HostPlan::generate_type(envelope,{"Envelope",4,64},bundle,work,model_files)
                      ==Status::LimitExceeded && model_files.size()==2 && model_files[0].text==saved);
            }
            HostPlan host;
            std::vector<dds::xtypes::codegen::GeneratedPrimitiveHeader> files;
            check(host.emit(work,files)==Status::Precondition);
            const HostPlan::Limits caps{2,2,generated.text.size(),8,12};
            check(HostPlan::generate_type(gen_root,{"Seq",2,64},caps,work,files)==Status::Ok &&
                  files.size()==1 && files.front().text==legacy.text);
            check(HostPlan::compile({{ir,"Seq",2}},caps,work,host)==Status::Ok);
            auto small=caps;
            --small.output_bytes;
            check(HostPlan::compile({{ir,"Seq",2}},small,work,host)==Status::LimitExceeded);
            auto batch=caps;
            batch.output_bytes*=2;
            check(HostPlan::compile({{ir,"Seq",2},{ir,"seq",2}},batch,work,host)==Status::InvalidArgument);
            check(host.emit(work,files)==Status::Ok && files.size()==1 && files.front().text==generated.text);
            OperationBudget exhausted({0,0,0,0});
            check(host.emit(exhausted,files)==Status::BudgetExceeded && files.front().text==generated.text);
            auto octets=nodes;
            octets[1].kind=Kind::Byte;
            WireSchema byte_schema;
            SerializationIR byte_ir;
            check(WireSchema::validate_graph(octets,0,work,byte_schema)==Status::Ok);
            check(SerializationIR::lower_full_sample(byte_schema,work,byte_ir)==Status::Ok);
            check(HostPlan::compile({{byte_ir,"Raw",2}},batch,work,host)==Status::Ok);
            check(host.emit(work,files)==Status::Ok && files.size()==1 &&
                  files.front().text.find("PrimitiveSequenceXcdr2<std::byte>")!=std::string::npos);
        }
        check(generated.text.find("PrimitiveSequenceXcdr2<std::int32_t>")!=std::string::npos &&
              generated.text.find("SerializationIR")==std::string::npos &&
              generated.text.find("NativeData")==std::string::npos);
        GraphSizeBound proof;
        check(GraphMaximum::prove(plan,work,proof)==Status::Ok &&
              proof.knowledge==GraphSizeBound::Knowledge::Exact && proof.bytes==24);
        nodes[0].bound=0;
        check(WireSchema::validate_graph(nodes,0,work,schema)==Status::Ok);
        check(SerializationIR::lower_full_sample(schema,work,ir)==Status::Ok);
        check(WirePlan::compile(ir,p,map,work,plan)==Status::Ok);
        check(GraphMaximum::prove(plan,work,proof)==Status::Ok &&
              proof.knowledge==GraphSizeBound::Knowledge::Unknown);
        const auto saved=plan.ir();
        nodes[0].bound.reset();
        check(WireSchema::validate_graph(nodes,0,work,schema)==Status::Ok);
        check(SerializationIR::lower_full_sample(schema,work,ir)==Status::Ok);
        check(WirePlan::compile(ir,p,map,work,plan)==Status::InsufficientInformation && plan.ir().same_snapshot(saved));
        // Graph shape만 통과한 재귀 schema는 native constructibility 증거가 아니다.
        nodes.resize(1);nodes[0].element=0;nodes[0].bound=1;
        check(WireSchema::validate_graph(nodes,0,work,schema)==Status::Ok);
        check(SerializationIR::lower_full_sample(schema,work,ir)==Status::Ok);
        auto x1=p;x1.version=dds::cdr::CdrVersion::XCDR1;
        check(WirePlan::compile(ir,x1,map,work,plan)==Status::Ok);
        check(GraphMaximum::prove(plan,work,proof)==Status::Ok &&
              proof.knowledge==GraphSizeBound::Knowledge::Unknown);
    }
    // 동일 FINAL 구조체의 native/schema 계획은 wire 의미와 선언 최대를 공유한다.
    // non_serialized gap을 보존하되 schema-only plan에는 실제 slot 주소를 넣지 않는다.
    {
        auto work=enough();
        TypeArenaBuilder b({{3,8},1000});
        for(NodeId i=0;i<3;++i)b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});
        StructMember local_only{2,"local_only",0};local_only.non_serialized=true;
        b.define_node(1,StructSpec{"Base",AggregateExt::Final,{},{{7,"base",0},local_only}});
        b.define_node(2,StructSpec{"Derived",AggregateExt::Final,1,{{4,"local",0}}});
        ValueLayout layout;
        check(ValueLayout::compile(TypeRef(b.freeze(),2),work,layout)==Status::Ok);
        WireSchema schema;SerializationIR ir;
        check(NativeSchema::from_layout(layout,work,schema)==Status::Ok);
        check(SerializationIR::lower_full_sample(schema,work,ir)==Status::Ok);
        for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2}){
            const BarePrimitiveProfile profile{dds::cdr::Endianness::BIG,64,4,version};
            const auto map=dds::cdr::Xcdr2MapProfile::XTYPES_1_3_PRINTED;
            WirePlan native,semantic;
            check(WirePlan::compile(layout,profile,map,work,native)==Status::Ok);
            check(WirePlan::compile(ir,profile,map,work,semantic)==Status::Ok);
            const auto& n=native.entry(native.root()).members;
            const auto& w=semantic.entry(semantic.root()).members;
            check(n.size()==2 && w.size()==2 && n[1].address.slot==2);
            for(std::size_t j=0;j<n.size();++j)
                check(n[j].id==w[j].id && n[j].child==w[j].child &&
                      n[j].address.layout_id==layout.identity() && w[j].address.layout_id==0);
            GraphSizeBound native_size,semantic_size;
            check(GraphMaximum::prove(native,work,native_size)==Status::Ok &&
                  GraphMaximum::prove(semantic,work,semantic_size)==Status::Ok);
            check(native_size.knowledge==GraphSizeBound::Knowledge::Exact &&
                  semantic_size.knowledge==GraphSizeBound::Knowledge::Exact &&
                  native_size.bytes==8 && semantic_size.bytes==native_size.bytes);
            DynamicEncoder encoder;DynamicDecoder decoder;
            check(semantic.admit_execution(work)==Status::Unsupported);
            check(DynamicEncoder::bind(semantic,layout,work,encoder)==Status::InvalidArgument);
            check(PrimitiveDynamicSupport::bind_decoder(semantic,layout,profile,map,work,decoder)==Status::InvalidArgument);
            check(DynamicEncoder::bind(native,layout,work,encoder)==Status::Ok);
            const auto saved=semantic.ir();
            OperationBudget denied({0,0,0,0});
            check(WirePlan::compile(ir,profile,map,denied,semantic)==Status::BudgetExceeded &&
                  semantic.ir().same_snapshot(saved));
        }
    }
    // Array extent and wire plan are independent of known storage flags.
    for(bool external:{false,true}){
        auto work=enough();
        std::vector<WireSchemaNode> nodes(2);
        nodes[0].kind=Kind::Array;nodes[0].element=1;nodes[0].dimensions={2,3};
        nodes[0].element_flags={external,TryConstruct::Discard};nodes[1].kind=Kind::Int32;
        WireSchema schema;SerializationIR ir;WirePlan semantic;
        check(WireSchema::validate_graph(nodes,0,work,schema)==Status::Ok);
        check(SerializationIR::lower_full_sample(schema,work,ir)==Status::Ok);
        const BarePrimitiveProfile profile{dds::cdr::Endianness::BIG,64,6,dds::cdr::CdrVersion::XCDR2};
        check(WirePlan::compile(ir,profile,dds::cdr::Xcdr2MapProfile::XTYPES_1_3_PRINTED,work,semantic)==Status::Ok);
        check(semantic.declared_bound(semantic.root())==6 &&
              !semantic.declared_bound(*semantic.entry(semantic.root()).element));
    }
    const std::array<Kind,15> kinds{Kind::Boolean,Kind::Byte,Kind::Int8,Kind::UInt8,Kind::Int16,
        Kind::UInt16,Kind::Int32,Kind::UInt32,Kind::Int64,Kind::UInt64,Kind::Float32,
        Kind::Float64,Kind::Float128,Kind::Char8,Kind::Char16};
    const Binary128 wide{{0x3f,0xff,0,0,0,0,0,0,0,0,0,0,0,0,0,1}};
    const std::array<ScalarValue,15> values{true,std::uint64_t{255},std::int64_t{-128},std::uint64_t{255},
        std::int64_t{-32768},std::uint64_t{65535},std::int64_t{-123456},std::uint64_t{4294967295ULL},
        (std::numeric_limits<std::int64_t>::min)(),(std::numeric_limits<std::uint64_t>::max)(),
        1.25f,-2.5,wide,std::uint64_t{255},std::uint64_t{0xac00}};
    TypeArenaBuilder builder({{32,40},10000});
    for(unsigned i=0;i<32;++i) builder.reserve_node();
    for(NodeId i=0;i<15;++i){builder.define_node(i,PrimitiveSpec{kinds[i]});builder.define_node(i+15,SequenceSpec{i,3});}
    builder.define_node(30,EnumSpec{"E",8,Extensibility::Final,{{"A",-3},{"B",7}}});
    builder.define_node(31,BitmaskSpec{"Mask",9,Extensibility::Final,{{"X",8}}});
    const auto arena=builder.freeze();
    auto budget=enough();
    for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2})
    for(auto endian:{dds::cdr::Endianness::BIG,dds::cdr::Endianness::LITTLE}){
        const BarePrimitiveProfile p{endian,1024*1024,100,version};
        for(NodeId i=0;i<15;++i){
            if(!FixedScalarStorage::width(arena->at(i))) continue;
            for(bool sequence:{false,true}){
                ValueLayout layout;
                check(ValueLayout::compile(TypeRef(arena,sequence?i+15:i),budget,layout)==Status::Ok);
                PrimitiveWirePlan plan;DynamicEncoder encoder;DynamicDecoder decoder;
                check(PrimitiveWirePlan::compile(layout,p,budget,plan)==Status::Ok);
                check(DynamicEncoder::bind(plan,layout,budget,encoder)==Status::Ok);
                auto wrong=p;wrong.version=version==dds::cdr::CdrVersion::XCDR1?dds::cdr::CdrVersion::XCDR2:dds::cdr::CdrVersion::XCDR1;
                check(PrimitiveDynamicSupport::bind_decoder(plan,layout,wrong,budget,decoder)==Status::Unsupported);
                check(PrimitiveDynamicSupport::bind_decoder(plan,layout,p,budget,decoder)==Status::Ok);
                NativeData src,dst;
                check(NativeData::create(layout,{},cap,budget,src)==Status::Ok);
                check(NativeData::create(layout,{},cap,budget,dst)==Status::Ok);
                ValueSelector selector;
                if(sequence){
                    check(src.resize({},2,budget)==Status::Ok);
                    selector.path.emplace_back(IndexSelector{1});
                }
                check(src.write(selector,{kinds[i],values[i]},budget)==Status::Ok);
                std::vector<std::uint8_t> wire;
                check(encoder.encode_atomic(src,budget,wire)==Status::Ok);
                std::size_t size=0;check(encoder.size(src,budget,size)==Status::Ok && size==wire.size());
                check(decoder.decode_exact({wire.data(),wire.size()},dst,budget)==Status::Ok);
                ValueInput out{};check(dst.read(selector,out,budget)==Status::Ok && equal(out.scalar,values[i]));
                // XCDR1의 8/16-byte sequence는 count 뒤 4 byte alignment gap,
                // XCDR2는 최대 정렬 4로 gap 없음. Core size 결과를 독립 기대치와 비교.
                if(sequence && plan.width()>=8)
                    check(wire.size()==2*plan.width()+(version==dds::cdr::CdrVersion::XCDR1?8:4));
            }
        }
        // XTypes 1.3 Tables 32–33: 양쪽 encoding version의 enum/bitmask scalar.
        for(NodeId i=30;i<32;++i){
            ValueLayout layout;check(ValueLayout::compile(TypeRef(arena,i),budget,layout)==Status::Ok);
            PrimitiveWirePlan plan;
            check(PrimitiveWirePlan::compile(layout,p,budget,plan)==Status::Ok);
            DynamicEncoder enc;DynamicDecoder dec;
            check(DynamicEncoder::bind(plan,layout,budget,enc)==Status::Ok);
            check(PrimitiveDynamicSupport::bind_decoder(plan,layout,p,budget,dec)==Status::Ok);
            NativeData src,dst;check(NativeData::create(layout,{},cap,budget,src)==Status::Ok);
            check(NativeData::create(layout,{},cap,budget,dst)==Status::Ok);
            const ValueInput v=i==30?ValueInput{Kind::Enum,std::int64_t{-3}}:ValueInput{Kind::Bitmask,std::uint64_t{256}};
            check(src.write({},v,budget)==Status::Ok);
            std::vector<std::uint8_t> wire;check(enc.encode_atomic(src,budget,wire)==Status::Ok);
            check(dec.decode_exact({wire.data(),wire.size()},dst,budget)==Status::Ok);
            ValueInput out{};check(dst.read({},out,budget)==Status::Ok && equal(out.scalar,v.scalar));
            if(i==30){
                // native enum domain(99는 선언되지 않음) 실패 시 이전 값/장부/revision 보존.
                ConstBoundAccess stable;check(dst.bind_read(layout,stable)==Status::Ok);
                DataStorageUsage before{},after{};check(dst.storage_usage(before)==Status::Ok);
                wire[0]=99;
                check(dec.decode_exact({wire.data(),wire.size()},dst,budget)==Status::Malformed);
                check(dst.storage_usage(after)==Status::Ok && before.charged_bytes==after.charged_bytes);
                check(stable.read_root_value(out,budget)==Status::Ok && equal(out.scalar,v.scalar));
                // 유효한 새 enum에 대해 전체 allocation 실패 지점을 반복한다.
                wire[0]=7;
                auto failures=sweep([&](std::size_t n){
                    auto attempt=enough();Status status;
                    {FailAllocation fail(n);status=dec.decode_exact({wire.data(),wire.size()},dst,attempt);}
                    if(status==Status::Ok)return false;
                    check(status==Status::NoMemory || status==Status::Error || status==Status::Malformed ||
                          status==Status::LimitExceeded);
                    check(dst.storage_usage(after)==Status::Ok && before.charged_bytes==after.charged_bytes);
                    check(stable.read_root_value(out,budget)==Status::Ok && equal(out.scalar,v.scalar));
                    return true;
                });
                check(failures>0);
                check(stable.read_root_value(out,budget)==Status::Precondition);
                check(dst.read({},out,budget)==Status::Ok && std::get<std::int64_t>(out.scalar)==7);
            } else {
                wire=endian==dds::cdr::Endianness::BIG?std::vector<std::uint8_t>{0xff,0}:std::vector<std::uint8_t>{0,0xff};
                check(dec.decode_exact({wire.data(),wire.size()},dst,budget)==Status::Ok);
                check(dst.read({},out,budget)==Status::Ok && std::get<std::uint64_t>(out.scalar)==256);
            }
        }
    }
}
