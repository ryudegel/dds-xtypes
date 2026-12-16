#include <dds/xtypes/detail/IdlTypeParser.hpp>
#include <dds/xtypes/detail/ExternalTypeSource.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
namespace {
void check(bool condition) {if(!condition)std::abort();}
struct Resolver final : TypeSourceResolver {
    Status resolve(const ParserSourceRequest& request,OperationBudget&,
                   ParserSourceText& out) noexcept override {
        if(request.kind!=SourceRequestKind::RootUri || request.reference!="model.idl" ||
           request.max_bytes<sizeof("typedef long Number;")-1)
            return Status::InvalidArgument;
        try {
            ParserSourceText next{"local:model.idl","typedef long Number;"};
            out=std::move(next);return Status::Ok;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }
};
struct OversizedResolver final : TypeSourceResolver {
    Status resolve(const ParserSourceRequest&,OperationBudget& budget,ParserSourceText& out) noexcept override {
        const auto status=budget.charge(1,0,0);
        if(status!=Status::Ok)return status;
        try {out={"local:oversized","123456789"};return Status::Ok;}
        catch(const std::bad_alloc&) {return Status::NoMemory;}
        catch(...) {return Status::Error;}
    }
};
struct LegacyProvider final : ExternalTypeSource {
    std::vector<TypeRef> roots;
    std::vector<TypeRef> load_uri(std::string_view,const std::vector<std::string>&,
            const ExternalTypeLimits&) const override {return roots;}
    std::vector<TypeRef> load_document(std::string_view,const std::vector<std::string>&,
            const ExternalTypeLimits&) const override {return roots;}
};
struct Backend final : TypeParserBackend {
    std::vector<TypeRef> roots;
    Status parse(const ParserSourceText&,const TypeParseOptions&,TypeSourceResolver&,
                 OperationBudget&,ParsedTypeDocument& out) const noexcept override {
        try {auto next=roots;out.roots.swap(next);return Status::Ok;}
        catch(const std::bad_alloc&) {return Status::NoMemory;}
        catch(...) {return Status::Error;}
    }
};
}
int main() {
    {
        OperationBudget work({2,2,8,2*sizeof(TypeRef)});
        check(charge_parser_root_storage(2,work)==Status::Ok);
        check(work.remaining().steps==0 && work.remaining().items==0 && work.remaining().bytes==0);
        check(charge_parser_root_storage(1,work)==Status::BudgetExceeded);
        check(charge_parser_root_storage((std::numeric_limits<std::size_t>::max)(),work)==Status::LimitExceeded);
    }
    {
        OperationBudget work({2,2,8,2*sizeof(TypeRef)-1});
        check(charge_parser_root_storage(2,work)==Status::BudgetExceeded);
        check(work.remaining().steps==2 && work.remaining().items==2 &&
              work.remaining().bytes==2*sizeof(TypeRef)-1);
    }
    {
        OversizedResolver oversized;
        OperationBudget work({5,5,8,128});
        const std::vector<std::string> paths;
        ParserSourceText saved{"old","old text"};
        check(resolve_parser_source(oversized,{SourceRequestKind::RootUri,{},"input",paths,8},
            32,128,work,saved)==Status::LimitExceeded);
        check(saved.uri=="old" && saved.text=="old text" && work.remaining().steps==4);
        check(resolve_parser_source(oversized,{SourceRequestKind::IdlQuotedInclude,"parent","input",paths,9},
            32,10,work,saved)==Status::LimitExceeded);
        check(saved.uri=="old" && work.remaining().steps==3);
        check(resolve_parser_source(oversized,{SourceRequestKind::XmlInclude,"parent","input",paths,9},
            32,128,work,saved)==Status::Ok && saved.text=="123456789");
    }
    auto resolver=std::make_shared<Resolver>();
    TypeParseOptions options{TypeSyntax::Idl,{}, {128,64,0,2,0,256}};
    options.memory=ParserMemoryPolicy::SourceBoundedDom;
    OperationBudget budget({100000,100000,64,1024*1024});
    TypeParser idl(resolver,std::make_shared<IdlTypeParser>(),{});
    ParsedTypeDocument output;
    check(idl.load_uri("model.idl",options,budget,output)==Status::Ok);
    check(output.roots.size()==1 && std::get<AliasSpec>(output.roots[0].spec()).name=="Number");
    const auto previous=output.roots.front();
    check(idl.load_document({"local:model.idl","typedef long A; typedef A B;"},options,budget,output)==Status::Ok);
    check(output.roots.size()==2 && output.roots[0].arena()==output.roots[1].arena());
    const auto a=output.roots[0],b=output.roots[1];
    auto backend=std::make_shared<Backend>();
    TypeParser parser(resolver,backend,{});
    const ParserSourceText source{"local:model.idl","typedef long Number;"};
    backend->roots={a,previous};
    check(parser.load_document(source,options,budget,output)==Status::Malformed);
    check(output.roots.size()==2 && output.roots[0].same_snapshot(a) && output.roots[1].same_snapshot(b));
    backend->roots={a,{}};
    check(parser.load_document(source,options,budget,output)==Status::Malformed);
    check(output.roots.size()==2 && output.roots[0].same_snapshot(a));
    backend->roots={b,a};
    check(parser.load_document(source,options,budget,output)==Status::Ok);
    check(output.roots.size()==2 && output.roots[0].same_snapshot(b) && output.roots[1].same_snapshot(a));
    // A failure records the COMMON bounded diagnostic without replacing output.
    {
        ErrorContext error{};error.code=Status::Ok;
        OperationBudget diagnostic({100000,100000,64,1024*1024},{&error});
        backend->roots={a,previous};
        check(parser.load_document(source,options,diagnostic,output)==Status::Malformed);
        check(error.code==Status::Malformed && error.stage==ErrorStage::Publication);
        check(!error.offset && error.path_size==0 && !error.path_truncated);
        check(output.roots.size()==2 && output.roots[0].same_snapshot(b));
        check(parser.load_uri("missing.idl",options,diagnostic,output)==Status::InvalidArgument);
        check(error.code==Status::Malformed && error.stage==ErrorStage::Publication);
    }
    {
        ErrorContext error{};error.code=Status::Ok;
        OperationBudget diagnostic({100000,100000,64,1024*1024},{&error});
        backend->roots={b,a};
        check(parser.load_document(source,options,diagnostic,output)==Status::Ok);
        check(error.code==Status::Ok);
        auto unsupported=options;unsupported.syntax=TypeSyntax::Json;
        check(parser.load_document(source,unsupported,diagnostic,output)==Status::Unsupported);
        check(error.code==Status::Unsupported && error.stage==ErrorStage::Validation);
    }
    // Legacy selection remains a separate compatibility policy, not a
    // fallback from the explicitly injected parser to a global provider.
    backend->roots={a,b};
    check(ExternalTypeLoading::named(backend->roots,"::B").same_snapshot(b));
    auto provider=std::make_shared<LegacyProvider>();
    provider->roots={a,previous}; // legacy provider may own separate snapshots
    const auto saved=ExternalTypeLoading::exchange_source({});
    check(ExternalTypeLoading::load_uri_from(provider,"model.idl").at(1).same_snapshot(previous));
    check(ExternalTypeLoading::load_document_from(provider,"document").at(0).same_snapshot(a));
    check(ExternalTypeLoading::take_first(ExternalTypeLoading::load_uri_from(provider,"model.idl")).same_snapshot(a));
    const auto rejects_invalid=[&] {
        try {(void)ExternalTypeLoading::load_uri_from(provider,"model.idl");}
        catch(const std::invalid_argument&) {return true;}
        return false;
    };
    provider->roots={a,a};check(rejects_invalid());
    provider->roots={a,{}};check(rejects_invalid());
    provider->roots={a,previous};
    bool unavailable=false;
    try {(void)ExternalTypeLoading::load_uri("model.idl");}
    catch(const ExternalTypeSourceUnavailable&) {unavailable=true;}
    check(unavailable);
    (void)ExternalTypeLoading::exchange_source(saved);
}
