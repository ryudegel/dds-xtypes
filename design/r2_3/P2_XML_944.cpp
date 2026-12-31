#include <dds/xtypes/frontend/XmlTypeSource.hpp>
#include "test_check.hpp"
using namespace dds::xtypes::detail;
using namespace dds::xtypes::frontend;
struct NoIncludes final:TypeSourceResolver{
    Status resolve(const ParserSourceRequest&,OperationBudget&,ParserSourceText&) noexcept override{return Status::NotFound;}
};
int main(){
    for(auto profile:{XmlProfile::Omg,XmlProfile::Rti}){
        TypeParser parser(std::make_shared<NoIncludes>(),{},std::make_shared<XmlParserBackend>(profile));
        TypeParseOptions options{TypeSyntax::Xml,{}, {4096,256,0,16,0,65536}};
        options.memory=ParserMemoryPolicy::SourceBoundedDom;
        OperationBudget budget({1000000,100000,64,64*1024*1024});
        ParsedTypeDocument out;
        ParseFailure error;
        const auto load=[&](std::string xml){
            return parser.load_document({"local:test.xml",std::move(xml)},options,budget,out,&error);
        };
        check(load("<types><struct name='S'><member name='x' type='int32'/></struct></types>")==Status::Ok);
        check(out.roots.size()==1);
        const auto saved=out.roots.front();
        check(load("<types>\n<module name='M'>\n<bitset name='Bits'/>\n</module></types>")==Status::Unsupported);
        check(error.status==Status::Unsupported && error.line==3 && std::string(error.uri.data())=="local:test.xml");
        check(out.roots.size()==1 && out.roots.front().same_snapshot(saved));
    }
}
