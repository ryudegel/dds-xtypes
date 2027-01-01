// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/FullBindingContext.hpp>
#include <dds/xtypes/detail/IdlTypeParser.hpp>
#include "allocation_failure_fixture.hpp"
#include <type_traits>

using namespace dds::xtypes::detail;
namespace {
struct Resolver final : TypeSourceResolver {
    unsigned calls=0;
    Status resolve(const ParserSourceRequest& request,OperationBudget& budget,ParserSourceText& out) noexcept override {
        ++calls;
        const std::string_view uri="local:root",text="typedef long Number;";
        if(request.kind!=SourceRequestKind::RootUri || request.reference!="root.idl")return Status::NotFound;
        if(text.size()>request.max_bytes)return Status::LimitExceeded;
        const auto status=budget.charge(text.size(),1,uri.size()+text.size());
        if(status!=Status::Ok)return status;
        try{ParserSourceText next{std::string(uri),std::string(text)};out=std::move(next);return Status::Ok;}
        catch(const std::bad_alloc&){return Status::NoMemory;}catch(...){return Status::Error;}
    }
};
}
int main(){
    static_assert(!std::is_same_v<TraditionalFullContext,ModernFullContext>);
    const BindingContext config{{100000,100000,64,1024*1024},{32,64,4,65536}};
    OperationBudget work({1000000,1000000,64,8*1024*1024});
    std::shared_ptr<FactoryContext> factory;
    check(FactoryContext::create(config,work,factory)==Status::Ok && factory);
    const auto epoch=factory->epoch();
    check(epoch.context && epoch.generation==1 && factory->state()==FactoryState::Active);
    BindingContext admitted{};
    check(factory->admit(epoch,admitted)==Status::Ok && admitted.data_limits.max_live_loans==4);
    std::shared_ptr<FactoryContext> other;
    check(FactoryContext::create(config,work,other)==Status::Ok && other->epoch().context!=epoch.context);
    check(other->admit(epoch,admitted)==Status::Precondition && admitted.data_limits.max_live_loans==4);
    OperationBudget none({0,0,0,0});
    const auto retained=factory;
    check(FactoryContext::create(config,none,factory)==Status::BudgetExceeded && factory==retained);
    {
        FailAllocation fail(0);
        check(FactoryContext::create(config,work,factory)==Status::NoMemory && factory==retained);
    }

    auto resolver=std::make_shared<Resolver>();
    auto parser=std::make_shared<TypeParser>(resolver,std::make_shared<IdlTypeParser>(),nullptr);
    std::weak_ptr<TypeSourceResolver> resolver_lifetime=resolver;
    TypeParseOptions options{TypeSyntax::Idl,{}, {256,64,1,4,1,512}};
    options.memory=ParserMemoryPolicy::SourceBoundedDom;
    TraditionalFullContext traditional;ModernFullContext modern;
    check(TraditionalFullContext::create(factory,parser,options,work,traditional)==Status::Ok);
    check(ModernFullContext::create(factory,parser,options,work,modern)==Status::Ok);
    check(resolver->calls==0);
    {
        TypeRef selected;
        ParseFailure failure{};
        const ParserSourceText document{"local:named","typedef long First; typedef long Second;"};
        check(parser->load_named_document(document,"Second",options,work,selected,&failure)==Status::Ok);
        const auto saved=selected;
        check(parser->load_named_document(document,"Missing",options,work,selected,&failure)==Status::NotFound);
        check(failure.status==Status::NotFound && selected.same_snapshot(saved));
    }
    auto strict=options;strict.memory=ParserMemoryPolicy::AccountedPeakRequired;
    ParsedTypeDocument strict_output;
    check(parser->load_uri("root.idl",strict,work,strict_output)==Status::Unsupported);
    check(TraditionalFullContext::create(factory,parser,strict,work,traditional)==Status::Unsupported);
    check(resolver->calls==0 && strict_output.roots.empty());
    const auto bad=options;
    options.limits.type_count=0;
    check(ModernFullContext::create(factory,parser,options,work,modern)==Status::InvalidArgument);
    options=bad;
    auto invalid=options;invalid.memory=static_cast<ParserMemoryPolicy>(255);
    check(ModernFullContext::create(factory,parser,invalid,work,modern)==Status::InvalidArgument);
    check(ModernFullContext::create(factory,parser,options,none,modern)==Status::BudgetExceeded);
    // Factory caps restrict this call without resetting/refunding the caller.
    auto constrained=config;constrained.limits.steps=1;
    std::shared_ptr<FactoryContext> capped_factory;
    check(FactoryContext::create(constrained,work,capped_factory)==Status::Ok);
    ModernFullContext capped;
    check(ModernFullContext::create(capped_factory,parser,options,work,capped)==Status::Ok);
    {
        ErrorContext error{};
        OperationBudget available({1000,1000,64,1024*1024},{&error});
        const auto calls=resolver->calls;
        ParsedTypeDocument empty_output;
        ParseFailure failure{};
        check(capped.load_uri("root.idl",available,empty_output,&failure)==Status::BudgetExceeded);
        check(resolver->calls==calls && empty_output.roots.empty());
        check(available.remaining().steps==999 && available.remaining().items==999);
        check(available.remaining().depth==64 && available.remaining().bytes==1024*1024);
        check(error.code==Status::BudgetExceeded && failure.status==Status::BudgetExceeded);
        check(capped.load_uri("root.idl",available,empty_output)==Status::BudgetExceeded);
        check(available.remaining().steps==998 && available.remaining().items==998);
    }
    auto no_storage=config;no_storage.data_limits.max_storage_bytes=0;
    std::shared_ptr<FactoryContext> storage_factory;
    check(FactoryContext::create(no_storage,work,storage_factory)==Status::Ok);
    TraditionalFullContext storage_denied;
    check(TraditionalFullContext::create(storage_factory,parser,options,work,storage_denied)==Status::Ok);
    resolver.reset();parser.reset();check(!resolver_lifetime.expired());
    ParsedTypeDocument output;
    check(traditional.load_uri("root.idl",work,output)==Status::Ok && output.roots.size()==1);
    const auto previous=output.roots.front();
    check(binding_name(previous.spec())=="Number");
    const auto scalar=previous.related(std::get<AliasSpec>(previous.spec()).base);
    BindingDataReference sample;
    check(traditional.create_data(scalar,work,sample)==Status::Ok && sample);
    check(binding_write(sample,BindingDataReference::self_id,std::int32_t{37},work)==Status::Ok);
    check(storage_denied.create_data(scalar,work,sample)!=Status::Ok);
    std::int32_t value=0;
    check(binding_read(sample,BindingDataReference::self_id,value,work)==Status::Ok && value==37);
    check(modern.load_document({"local:doc","typedef long Other;"},work,output)==Status::Ok);
    const auto published=output.roots.front();
    check(binding_name(published.spec())=="Other");
    check(modern.load_uri("missing.idl",work,output)==Status::NotFound && output.roots.front().same_snapshot(published));
    check(factory->retire()==Status::Ok && factory->retire()==Status::Ok);
    check(factory->epoch().generation==2 && factory->state()==FactoryState::Retired);
    check(factory->admit(epoch,admitted)==Status::Precondition);
    check(modern.create_data(scalar,work,sample)==Status::Precondition);
    check(binding_read(sample,BindingDataReference::self_id,value,work)==Status::Ok && value==37);
    ParseFailure failure{};
    check(traditional.load_uri("root.idl",work,output,&failure)==Status::Precondition);
    check(failure.status==Status::Precondition && output.roots.front().same_snapshot(published));
    check(modern.load_document({"local:doc","typedef long Next;"},work,output)==Status::Precondition);
    check(binding_name(previous.spec())=="Number" && binding_name(published.spec())=="Other");
    TraditionalFullContext empty;
    check(empty.load_uri("root.idl",work,output)==Status::Precondition);
}
