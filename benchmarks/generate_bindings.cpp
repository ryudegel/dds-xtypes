#include "../tools/codegen/PrimitiveCodecGenerator.hpp"
#include "schema.hpp"
#include <fstream>

// Use the product generator for the data types. Only the application statements
// that assign/read each named field are emitted by this benchmark.
int main(int argc,char** argv){
    using namespace dds::xtypes::detail;
    namespace gen=dds::xtypes::codegen;
    if(argc<2)return 1;
    std::ofstream out("binding_calls.cpp");
    out<<"#include \"binding_samples.hpp\"\n";
    ParsedTypeDocument doc{};
    gen::GeneratorOptions options{{},{4096,64,4*1024*1024,128,256}};
    for(int i=1;i<argc;++i){
        doc.roots.push_back(bench_schema::type(argv[i]));
        options.roots.push_back({argv[i],256,4096,gen::CppMapping::Traditional,"app"});
    }
    OperationBudget work({100000000,10000000,128,256*1024*1024});
    std::vector<gen::GeneratedFile> files;
    if(gen::generate(doc,options,work,files)!=Status::Ok || files.size()!=doc.roots.size())return 2;
    for(const auto& f:files){
        std::ofstream header(f.relative_path);
        header<<f.text;
        header.close();
        if(!header)return 3;
        out<<"#include \""<<f.relative_path<<"\"\n";
    }
    out<<"#ifdef XTYPES_VENDOR_RUN\n#include \"Telemetry.h\"\n#endif\n"
          "void access_bench::generated_access(){\n";
    for(std::size_t i=0;i<doc.roots.size();++i){
        const auto& name=options.roots[i].stem;
        const auto& fields=std::get<StructSpec>(doc.roots[i].spec()).members;
        for(bool vendor:{false,true}){
            if(vendor)out<<"#ifdef XTYPES_VENDOR_RUN\n";
            out<<"{ "<<(vendor?"Bench_":"app::traditional::Type_")<<name<<" data{};\n"
               <<"record(\""<<name<<"\",\""<<(vendor?"cyclone_idlc":"xtypes_generated")
               <<"\",data,"<<fields.size()<<",\n";
            for(bool read:{false,true}){
                out<<(read?"[](const auto& s,Row& r){\n":"[](auto& s,const Row& r){\n");
                for(std::size_t j=0;j<fields.size();++j){
                    const auto field=std::string(vendor?"s.":"s.field_")+fields[j].name;
                    const auto value="r["+std::to_string(j)+"]";
                    out<<(read?value:field)<<"="<<(read?field:value)<<";\n";
                }
                out<<(read?"}); }\n":"},\n");
            }
            if(vendor)out<<"#endif\n";
        }
    }
    out<<"}\n";
    out.close();
    return out?0:4;
}
