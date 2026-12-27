#include "../tools/codegen/PrimitiveCodecGenerator.hpp"
#include <fstream>

int main(int argc,char** argv) {
    using namespace dds::xtypes::detail;
    namespace gen=dds::xtypes::codegen;
    if(argc!=4)return 1;
    TypeArenaBuilder model({{5,16},4000});
    for(NodeId i=0;i<5;++i)model.reserve_node();
    model.define_node(0,PrimitiveSpec{Kind::Int32});
    model.define_node(1,StructSpec{"Leaf",AggregateExt::Final,std::nullopt,{{1,"value",0}}});
    model.define_node(2,StructSpec{"Inner",AggregateExt::Final,std::nullopt,{{1,"leaf",1}}});
    model.define_node(3,StructSpec{"Packet",AggregateExt::Final,std::nullopt,{{1,"inner",2}}});
    model.define_node(4,UnionSpec{"Choice",AggregateExt::Final,0,{
        {7,"record",3,{{std::int64_t{-1}},false}},
        {9,"number",0,{{},true}}}});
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
    const char* expected[]={"Type_Classic.hpp","Type_Modern.hpp","Type_Choice.hpp"};
    for(std::size_t i=0;i<files.size();++i){
        if(files[i].kind!=gen::GeneratedFileKind::Codec || files[i].relative_path!=expected[i])return 3;
        std::ofstream output(argv[i+1],std::ios::binary|std::ios::trunc);
        output<<files[i].text;
        output.close();
        if(!output)return 4;
    }
    return 0;
}
