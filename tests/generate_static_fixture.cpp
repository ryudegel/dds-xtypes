#include "../tools/codegen/PrimitiveCodecGenerator.hpp"
#include "DynamicTypeSupport.hpp"
#include <fstream>

int main(int argc,char** argv) {
    using namespace dds::xtypes::detail;
    namespace gen=dds::xtypes::codegen;
    if(argc!=8)return 1;
    TypeArenaBuilder model({{8,16},4000});
    for(NodeId i=0;i<8;++i)model.reserve_node();
    model.define_node(0,PrimitiveSpec{Kind::Int32});
    model.define_node(1,StructSpec{"Leaf",AggregateExt::Final,std::nullopt,{{1,"value",0}}});
    model.define_node(2,StructSpec{"Inner",AggregateExt::Final,std::nullopt,{{1,"leaf",1}}});
    model.define_node(3,StructSpec{"Packet",AggregateExt::Final,std::nullopt,{{1,"inner",2}}});
    model.define_node(4,UnionSpec{"Choice",AggregateExt::Final,0,{
        {7,"record",3,{{std::int64_t{-1}},false}},
        {9,"number",0,{{},true}}}});
    model.define_node(5,ArraySpec{0,{2}});
    model.define_node(6,PrimitiveSpec{Kind::Byte});
    model.define_node(7,SequenceSpec{6,8});
    const auto arena=model.freeze();
    const TypeRef packet(arena,3);
    ParsedTypeDocument document{{packet,packet,TypeRef(arena,4)},{}};
    gen::GeneratorOptions options{{{"Classic",8,64,gen::CppMapping::Traditional,"fixture"},
                                   {"Modern",8,64,gen::CppMapping::Modern,"fixture"},
                                   {"Choice",8,64,gen::CppMapping::Modern,"fixture"}},
                                  {16,3,32768,64,64}};
    OperationBudget budget({200000,200000,64,16*1024*1024});
    std::vector<gen::GeneratedFile> files;
    if(gen::generate(document,options,budget,files)!=Status::Ok || files.size()!=3)return 2;
    ParsedTypeDocument restricted{{packet,TypeRef(arena,4),TypeRef(arena,5),TypeRef(arena,7)},{}};
    options.roots[0].stem="Bound";
    options.roots[1].stem="BoundChoice";
    options.roots[2].stem="BoundArray";
    options.roots.push_back({"BoundOctets",8,64,gen::CppMapping::Modern,"fixture"});
    options.limits.files=4;
    std::vector<SampleProfile> requests;
    std::vector<ValidatedProfile> bindings;
    for(std::size_t i=0;i<restricted.roots.size();++i){
        const BarePrimitiveProfile body{dds::cdr::Endianness::LITTLE,64,8};
        std::shared_ptr<const DynamicTypeSupport> dyn;
        if(DynamicTypeSupport::create(options.roots[i].stem,restricted.roots[i],
            {body,body,{8,16,0,16384},i<2},budget,dyn)!=Status::Ok)return 5;
        ValidatedProfile binding;
        if(dyn->get_profile(binding)!=Status::Ok)return 6;
        requests.push_back(binding.value());
        bindings.push_back(binding);
    }
    std::vector<gen::GeneratedFile> guarded;
    if(gen::generate(restricted,options,requests,bindings,budget,guarded)!=Status::Ok || guarded.size()!=4)return 7;
    for(auto& file:guarded)files.push_back(std::move(file));
    const char* expected[]={"Type_Classic.hpp","Type_Modern.hpp","Type_Choice.hpp",
                            "Type_Bound.hpp","Type_BoundChoice.hpp","Type_BoundArray.hpp","Type_BoundOctets.hpp"};
    for(std::size_t i=0;i<files.size();++i){
        if(files[i].kind!=gen::GeneratedFileKind::Codec || files[i].relative_path!=expected[i])return 3;
        std::ofstream output(argv[i+1],std::ios::binary|std::ios::trunc);
        output<<files[i].text;
        output.close();
        if(!output)return 4;
    }
    return 0;
}
