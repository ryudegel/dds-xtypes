#pragma once
#include "benchmark_idl.hpp"
#include <dds/xtypes/detail/IdlTypeParser.hpp>
#include <memory>
#include <iostream>
#include <stdexcept>

// Resolve declarations once before timing. No file search or include fallback.
namespace bench_schema {
using namespace dds::xtypes::detail;
struct ClosedSource final : TypeSourceResolver {
    Status resolve(const ParserSourceRequest&,OperationBudget&,ParserSourceText&) noexcept override {
        return Status::Unsupported;
    }
};

inline TypeRef type(const std::string& local){
    static const auto document=[]{
        TypeParser parser(std::make_shared<ClosedSource>(),std::make_shared<IdlTypeParser>(),{});
        TypeParseOptions opts{TypeSyntax::Idl,{}, {65536,256,0,64,0,64*1024*1024}};
        opts.memory=ParserMemoryPolicy::SourceBoundedDom;
        OperationBudget setup({100000000,10000000,128,256*1024*1024});
        ParsedTypeDocument result;
        ParseFailure failure{};
        std::cerr<<"Telemetry.idl SHA256 "<<benchmark_idl_sha256<<'\n';
        auto st=parser.load_document({"local:Telemetry.idl",benchmark_idl},opts,setup,result,&failure);
        if(st!=Status::Ok)throw std::runtime_error("Telemetry.idl line "+std::to_string(failure.line)+
            " status "+std::to_string(static_cast<int>(st)));
        return result;
    }();
    for(const auto& root:document.roots){
        const auto* spec=std::get_if<StructSpec>(&root.spec());
        if(spec && spec->name=="Bench::"+local && spec->ext==AggregateExt::Final)return root;
    }
    throw std::runtime_error("Missing FINAL declaration Bench::"+local);
}
}
