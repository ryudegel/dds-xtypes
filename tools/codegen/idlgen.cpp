#include "PrimitiveCodecGenerator.hpp"
#include "StructureHeader.hpp"
#include <dds/xtypes/detail/IdlTypeParser.hpp>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>

namespace {
namespace n=dds::xtypes::detail;
namespace gen=dds::xtypes::codegen;
namespace fs=std::filesystem;
struct SingleFile final : n::TypeSourceResolver {
    n::Status resolve(const n::ParserSourceRequest&,n::OperationBudget&,n::ParserSourceText&) noexcept override {
        return n::Status::Unsupported;
    }
};
std::string generate(int argc,char** argv){
    const std::string mode=argv[1];
    if((mode!="--traditional" && mode!="--modern") ||
       (argc!=4 && !(argc==6 && std::string(argv[4])=="--support")))
        throw std::invalid_argument("invalid mode or argument count");
    if(fs::exists(argv[3]) && fs::equivalent(argv[2],argv[3]))throw std::invalid_argument("output aliases IDL input");
    const auto size=fs::file_size(argv[2]);
    if(size>1024*1024)throw std::length_error("IDL file exceeds 1 MiB");
    std::ifstream in(argv[2],std::ios::binary);
    std::string source(static_cast<std::size_t>(size),'\0');
    if(!in.read(source.data(),static_cast<std::streamsize>(size)) || in.peek()!=std::char_traits<char>::eof())
        throw std::runtime_error("cannot read stable IDL input");
    n::TypeParser parser(std::make_shared<SingleFile>(),std::make_shared<n::IdlTypeParser>(),{});
    n::TypeParseOptions opts{n::TypeSyntax::Idl,{}, {1048576,256,0,64,0,64*1024*1024}};
    opts.memory=n::ParserMemoryPolicy::SourceBoundedDom;
    n::OperationBudget work({100000000,10000000,128,256*1024*1024});
    n::ParsedTypeDocument doc;
    n::ParseFailure failure{};
    auto status=parser.load_document({"local:input.idl",std::move(source)},opts,work,doc,&failure);
    if(status!=n::Status::Ok)throw std::runtime_error("IDL parse line "+std::to_string(failure.line)+
        " status "+std::to_string(static_cast<int>(status)));
    const auto mapping=mode=="--modern"?gen::CppMapping::Modern:gen::CppMapping::Traditional;
    if(argc==4)return gen::StructureHeader(mapping).render(doc);
    for(const auto& root:doc.roots){
        const auto* record=std::get_if<n::StructSpec>(&root.spec());
        if(!record || record->name!=argv[5])continue;
        const auto sep=record->name.rfind("::");
        const auto stem=record->name.substr(sep==std::string::npos?0:sep+2);
        gen::GeneratorOptions options{{{stem,1048576,4096,mapping,"generated",true}},
                                      {4096,1,4*1024*1024,128,256}};
        std::vector<gen::GeneratedFile> files;
        status=gen::generate_type(root,options,work,files);
        if(status!=n::Status::Ok || files.size()!=1)
            throw std::runtime_error("cannot generate static support for "+record->name+
                                     " status "+std::to_string(static_cast<int>(status)));
        return files.front().text;
    }
    throw std::invalid_argument(std::string("unknown structure: ")+argv[5]);
}
}
int main(int argc,char** argv){
    if(argc<4){
        std::cerr<<"usage: xtypes_idlgen (--traditional|--modern) input.idl output.hpp [--support module::Type]\n";
        return 2;
    }
    try{
        const auto header=generate(argc,argv);
        std::ofstream out(argv[3],std::ios::binary|std::ios::trunc);
        out<<header;
        out.close();
        if(!out)throw std::runtime_error("cannot write header");
        return 0;
    }catch(const std::exception& ex){
        std::cerr<<"xtypes_idlgen: "<<ex.what()<<'\n';
        return 1;
    }
}
