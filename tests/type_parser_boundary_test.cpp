// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include "test_check.hpp"
#include <dds/xtypes/detail/IdlTypeParser.hpp>
#include <dds/xtypes/detail/ExternalTypeSource.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
namespace {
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
    std::size_t calls=0,last_cap=0;
    Status resolve(const ParserSourceRequest& request,OperationBudget& budget,ParserSourceText& out) noexcept override {
        ++calls;last_cap=request.max_bytes;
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
    std::vector<ParserDiagnostic> diagnostics;
    Status parse(const ParserSourceText&,const TypeParseOptions&,TypeSourceResolver&,
                 OperationBudget&,ParsedTypeDocument& out) const noexcept override {
        // Deliberately ignores caps: the facade must recheck untrusted output.
        try {ParsedTypeDocument next{roots,diagnostics};out.swap(next);return Status::Ok;}
        catch(const std::bad_alloc&) {return Status::NoMemory;}
        catch(...) {return Status::Error;}
    }
};
}
int main() {
    {
        OperationBudget work({10,4,2,16});
        ParserSemanticWork first(work);
        debit_validation_steps(first.remaining(),3);
        {
            ParserSemanticWork nested(work);
            check(nested.remaining()==7);
            check(work.charge(4,1,1)==Status::Ok);
            debit_validation_steps(nested.remaining(),2);
        }
        check(first.remaining()==1 && work.remaining().steps==1);
        bool denied=false;
        try {debit_validation_steps(first.remaining(),2);}
        catch(const ValidationStepsExceeded&) {denied=true;}
        check(denied && work.remaining().steps==1);
    }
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
        check(oversized.calls==3 && oversized.last_cap==9);
        OperationBudget no_bytes({5,5,8,0});
        check(resolve_parser_source(oversized,{SourceRequestKind::RootUri,{},"input",paths,128},
            32,128,no_bytes,saved)==Status::BudgetExceeded);
        check(oversized.calls==3 && no_bytes.remaining().steps==5 && saved.text=="123456789");
        OperationBudget small({5,5,8,8});
        check(resolve_parser_source(oversized,{SourceRequestKind::RootUri,{},"input",paths,128},
            32,128,small,saved)==Status::BudgetExceeded);
        check(oversized.calls==4 && oversized.last_cap==8 && small.remaining().steps==4);
        check(saved.uri=="local:oversized" && saved.text=="123456789");
        // A provider may charge the entire materialization before returning.
        // Admission must use the initial allowance, not require a second debit.
        struct Exact final : TypeSourceResolver {
            Status resolve(const ParserSourceRequest& req,OperationBudget& work,ParserSourceText& out) noexcept override {
                if(req.max_bytes<3)return Status::LimitExceeded;
                const auto st=work.charge(1,1,4);if(st!=Status::Ok)return st;
                try{out={"u","abc"};return Status::Ok;}
                catch(const std::bad_alloc&){return Status::NoMemory;}
                catch(...){return Status::Error;}
            }
        } exact;
        OperationBudget paid({2,2,8,4});
        check(resolve_parser_source(exact,{SourceRequestKind::RootUri,{},"input",paths,128},
            32,128,paid,saved)==Status::Ok);
        check(paid.remaining().bytes==0 && saved.uri=="u" && saved.text=="abc");
    }
    auto resolver=std::make_shared<Resolver>();
    TypeParseOptions options{TypeSyntax::Idl,{}, {128,64,0,2,0,256}};
    options.memory=ParserMemoryPolicy::SourceBoundedDom;
    OperationBudget budget({100000,100000,64,1024*1024});
    TypeParser idl(resolver,std::make_shared<IdlTypeParser>(),{});
    {
        // IDL 4.2 §7.4.13.4.4–5. Both spellings must resolve to the same
        // primitive in a single parse session, with signedness preserved.
        struct IntegerCase {const char* text;Kind expected;};
        constexpr IntegerCase cases[]={
            {"typedef int8 A; typedef int8 B;",Kind::Int8},
            {"typedef uint8 A; typedef uint8 B;",Kind::UInt8},
            {"typedef int16 A; typedef short B;",Kind::Int16},
            {"typedef uint16 A; typedef unsigned short B;",Kind::UInt16},
            {"typedef int32 A; typedef long B;",Kind::Int32},
            {"typedef uint32 A; typedef unsigned long B;",Kind::UInt32},
            {"typedef int64 A; typedef long long B;",Kind::Int64},
            {"typedef uint64 A; typedef unsigned long long B;",Kind::UInt64}
        };
        for(const auto& item:cases){
            OperationBudget work({100000,100000,64,1024*1024});
            ParsedTypeDocument doc;
            check(idl.load_document({"local:integer.idl",item.text},options,work,doc)==Status::Ok);
            check(doc.roots.size()==2);
            const auto base=std::get<AliasSpec>(doc.roots[0].spec()).base;
            check(base==std::get<AliasSpec>(doc.roots[1].spec()).base);
            check(std::get<PrimitiveSpec>(doc.roots[0].spec_at(base)).kind==item.expected);
        }
        OperationBudget work({100000,100000,64,1024*1024});
        ParsedTypeDocument doc;
        check(idl.load_document({"local:integer.idl","struct Sample { int32 x; uint64 y; };"},options,work,doc)==Status::Ok);
        check(doc.roots.size()==1);
        const auto root=doc.roots.front();
        const auto& fields=std::get<StructSpec>(root.spec()).members;
        check(fields.size()==2);
        check(std::get<PrimitiveSpec>(root.spec_at(fields[0].type)).kind==Kind::Int32);
        check(std::get<PrimitiveSpec>(root.spec_at(fields[1].type)).kind==Kind::UInt64);
        check(idl.load_document({"local:integer.idl","typedef int128 Bad;"},options,work,doc)!=Status::Ok);
        check(doc.roots.size()==1 && doc.roots.front().same_snapshot(root));
    }
    {
        const auto unit_at=[](const TypeRef& owner,AnnotationSiteKind kind,std::size_t index,
                              const char* spelling,const char* decoded){
            const AnnotationSite site{owner.node(),kind,index};
            const auto& applications=owner.builtin_occurrences(site);
            check(applications.size()==1 && applications.front()->name=="unit");
            const auto& args=applications.front()->lexical;
            check(args && args->at("value")==spelling);
            const auto* text=owner.metadata()->parts().builtin->text_at(site);
            check(text && text->unit() && *text->unit()==decoded);
        };
        ParsedTypeDocument doc;
        const auto parse=[&](const char* source){
            OperationBudget work({100000,100000,64,1024*1024});
            return idl.load_document({"local:units.idl",source},options,work,doc);
        };
        check(parse("@unit(value=\"m/s\") typedef double Speed,Rate;")==Status::Ok);
        check(doc.roots.size()==2);
        for(const auto& root:doc.roots)unit_at(root,AnnotationSiteKind::Type,0,"m/s","m/s");
        const auto saved=doc.roots.front();
        check(parse("struct Measure { @unit(\"m\\tsec\") long x,y; };")==Status::Ok);
        for(std::size_t i=0;i<2;++i)unit_at(doc.roots.at(0),AnnotationSiteKind::StructMember,i,"m\\tsec","m\tsec");
        check(parse("union Reading switch(long) { case 0: @unit(\"kg\") double mass; };")==Status::Ok);
        const auto last=doc.roots.at(0);
        unit_at(last,AnnotationSiteKind::UnionBranch,0,"kg","kg");
        for(const auto* invalid:{"struct S { @unit(\"a\") @unit(\"b\") long x; };",
                                 "@unit(\"m\") struct S { long x; };",
                                 "@unit(\"m\") typedef long ArrayType[2];",
                                 "struct S { @unit(42) long x; };",
                                 "struct S { @unit sequence<long> xs; };",
                                 "struct S { @unit(\"m\") sequence<long> xs; };",
                                 "union U switch(@unit(\"m\") long) { case 0: long x; };"}){
            check(parse(invalid)!=Status::Ok);
            check(doc.roots.size()==1 && doc.roots.front().same_snapshot(last));
        }
        unit_at(saved,AnnotationSiteKind::Type,0,"m/s","m/s");
    }
    {
        ParsedTypeDocument doc;
        const auto parse=[&](const char* source){
            OperationBudget work({100000,100000,64,1024*1024});
            return idl.load_document({"local:limits.idl",source},options,work,doc);
        };
        check(parse("@range(max=20,min=-10) typedef int16 Level; "
                    "struct Meter { @unit(\"dB\") @min(value=0) @max(30) @default(12) Level reading; };")==Status::Ok);
        check(doc.roots.size()==2);
        const auto alias=doc.roots[0],meter=doc.roots[1];
        const auto& occurrences=alias.builtin_occurrences({alias.node(),AnnotationSiteKind::Type,0});
        check(occurrences.size()==1 && occurrences[0]->lexical &&
              occurrences[0]->lexical->at("min")=="-10" && occurrences[0]->lexical->at("max")=="20");
        const auto& metadata=meter.metadata()->parts();
        check(metadata.ranges && metadata.defaults && metadata.builtin);
        const MemberDefaultSite site{meter.node(),0};
        const auto* unit=metadata.builtin->text_at({meter.node(),AnnotationSiteKind::StructMember,0});
        check(unit && unit->unit() && *unit->unit()=="dB");
        const auto bounds=metadata.ranges->effective(site);
        check(bounds.min && bounds.max && std::get<std::int64_t>(*bounds.min)==0 &&
              std::get<std::int64_t>(*bounds.max)==20);
        const auto* value=metadata.defaults->explicit_at(site);
        check(value && std::get<std::int64_t>(*value)==12);
        for(const auto* invalid:{"@range(min=8,max=1) typedef long Bad;",
                                 "@max(8) typedef long Limit; struct S { @default(9) Limit x; };",
                                 "struct S { @default(256) uint8 x; };",
                                 "struct S { @optional @default(1) long x; };",
                                 "struct S { @min(1) @range(min=1,max=2) long x; };",
                                 "struct S { @max(1) @max(2) long x; };",
                                 "struct S { @range(min=1,min=2) long x; };",
                                 "struct S { @default(1) @default(2) long x; };",
                                 "struct S { @min(1) string x; };",
                                 "struct S { @default(2/0) long x; };"}){
            check(parse(invalid)!=Status::Ok);
            check(doc.roots.size()==2 && doc.roots[0].same_snapshot(alias) && doc.roots[1].same_snapshot(meter));
        }
        check(parse("@default(value=2) typedef uint16 Count;")==Status::Ok);
        const auto& root=doc.roots.at(0);
        const auto* initial=root.metadata()->parts().defaults->explicit_alias(root.node());
        check(initial && std::get<std::uint64_t>(*initial)==2);
        check(parse("union U switch(long) { case 1: @range(min=-1,max=4) @default(0) long n; };")==Status::Ok);
        const auto& branch=doc.roots.at(0);
        const auto& parts=branch.metadata()->parts();
        check(parts.ranges && parts.defaults &&
              parts.ranges->assess_default({branch.node(),0},parts.defaults.get()).status==DefaultRangeStatus::WithinRange);
    }
    {
        ParsedTypeDocument doc;
        auto cfg=options;
        cfg.limits.source_bytes=1024;
        cfg.limits.max_session_bytes=4096;
        cfg.limits.type_count=8;
        const auto parse=[&](const char* source){
            OperationBudget work({200000,100000,64,1024*1024});
            return idl.load_document({"local:usage.idl",source},cfg,work,doc);
        };
        check(parse("@data_representation(XCDR1 | XCDR2) module M { "
                    "@nested @topic(name=\"Readings\",platform=\"DDS\") "
                    "@data_representation(allowed_kinds=XCDR2) struct Sample { "
                    "@unit(\"m\") @verbatim(text=\"first\") "
                    "@verbatim(language=\"C++\",placement=END_DECLARATION,text=\"second\") long distance; }; "
                    "typedef long Level; };")==Status::Ok);
        check(doc.roots.size()==2);
        const auto sample=doc.roots[0],level=doc.roots[1];
        const auto& parts=sample.metadata()->parts();
        check(parts.usage && parts.builtin && !std::get<StructSpec>(sample.spec()).nested);
        const auto& stored=parts.usage->at(sample.node());
        check(stored.topic && stored.topic->name=="Readings" && stored.topic->platform=="DDS");
        check(stored.representations.enclosing==5 && stored.representations.effective()==4);
        check(parts.usage->at(level.node()).representations.effective()==5);
        const auto* text=parts.builtin->text_at({sample.node(),AnnotationSiteKind::StructMember,0});
        check(text && text->unit() && *text->unit()=="m" && text->verbatim().size()==2);
        check(text->verbatim()[0].text=="first" && text->verbatim()[0].language=="*");
        check(text->verbatim()[1].text=="second" && text->verbatim()[1].placement==VerbatimPlacement::EndDeclaration);
        check(parse("const long BaseLimit=4; struct Limited { @range(min=-BaseLimit,max=BaseLimit << 1) "
                    "@default(2+3) long x; };")==Status::Ok);
        const auto limited=doc.roots.at(0);
        const auto& lm=limited.metadata()->parts();
        const auto range=lm.ranges->effective({limited.node(),0});
        check(std::get<std::int64_t>(*range.min)==-4 && std::get<std::int64_t>(*range.max)==8);
        check(std::get<std::int64_t>(*lm.defaults->explicit_at({limited.node(),0}))==5);
        check(parse("@topic union Result switch(long) { case 0: long n; };")==Status::Ok);
        const auto result=doc.roots.at(0);
        const auto& topic=result.metadata()->parts().usage->at(result.node()).topic;
        check(topic && topic->name.empty() && topic->platform=="*");
        check(parse("enum Shade { RED, BLUE }; struct Options { @default(TRUE) boolean enabled; "
                    "@default(\"ab\") string<2> label; @default('A') char tag; @default(BLUE) Shade selected; };")==Status::Ok);
        const auto saved=doc.roots.at(1);
        const auto& defaults=saved.metadata()->parts().defaults;
        const auto value=[&](std::size_t i)->const AnnotationValue& {
            const auto* v=defaults->explicit_at({saved.node(),i});check(v!=nullptr);return *v;
        };
        check(std::get<bool>(value(0)) && std::get<std::string>(value(1))=="ab");
        check(std::get<std::uint64_t>(value(2))==65 && std::get<std::int64_t>(value(3))==1);
        // The introduced type name and the local member share a folded scope key.
        for(const auto* bad:{"enum Shade { RED, BLUE }; struct Options { @default(BLUE) Shade shade; };",
                             "@topic typedef long Bad;","@topic @topic struct S { long x; };",
                             "@topic(platform=\"unknown\") struct S { long x; };",
                             "@data_representation(XCDR2 | ) struct S { long x; };",
                             "@data_representation(0x100000000) typedef long Bad;",
                             "@verbatim(language=\"C++\") struct S { long x; };",
                             "struct S { @default(\"abc\") string<2> x; };",
                             "struct S { @default(\"TRUE\") boolean x; };"}){
            check(parse(bad)!=Status::Ok);
            check(doc.roots.size()==2 && doc.roots[1].same_snapshot(saved));
        }
    }
    {
        // 같은 이름과 수치의 열거값도 적용 스코프에서 다른 enum이면 거부한다.
        ParsedTypeDocument scoped;
        auto scoped_options=options;
        scoped_options.limits.type_count=3; // A::E, B::E and B::S
        const auto parse=[&](const char* source){
            return idl.load_document({"local:model.idl",source},scoped_options,budget,scoped);
        };
        check(parse("module A { enum E { VALUE }; }; "
                    "module B { enum E { VALUE }; struct S { @default(::A::VALUE) ::A::E x; }; };")==Status::Ok);
        const auto saved=scoped.roots.back();
        const auto* value=saved.metadata()->parts().defaults->explicit_at({saved.node(),0});
        check(value && std::get<std::int64_t>(*value)==0);
        check(parse("module A { enum E { VALUE }; }; "
                    "module B { enum E { VALUE }; struct S { @default(VALUE) ::A::E x; }; };")==Status::Malformed);
        check(scoped.roots.back().same_snapshot(saved));
    }
    ParsedTypeDocument output;
    check(idl.load_uri("model.idl",options,budget,output)==Status::Ok);
    check(output.roots.size()==1 && std::get<AliasSpec>(output.roots[0].spec()).name=="Number");
    const auto previous=output.roots.front();
    check(idl.load_document({"local:model.idl","typedef long A; typedef A B;"},options,budget,output)==Status::Ok);
    check(output.roots.size()==2 && output.roots[0].arena()==output.roots[1].arena());
    const auto a=output.roots[0],b=output.roots[1];
    check(a.same_model(b) && !a.same_node(b) && !a.same_snapshot(b));
    check(!a.same_model(previous) && !a.same_model(TypeRef{}));
    check(&a.spec_at(b.node())==&b.spec());
    // Bounded source failure belongs to the actual failing input and does not
    // replace the previously published roots. A later success leaves it alone.
    {
        ParseFailure failure{};
        OperationBudget work({100000,100000,64,1024*1024});
        check(idl.load_document({"local:broken","\ntypedef long ;"},options,work,output,&failure)==Status::Malformed);
        check(failure.status==Status::Malformed && std::string_view(failure.uri.data())=="local:broken");
        check(failure.line==2 && failure.column==14 && !failure.uri_truncated);
        check(output.roots[0].same_snapshot(a) && output.roots[1].same_snapshot(b));
        ParsedTypeDocument next;
        check(idl.load_uri("model.idl",options,work,next,&failure)==Status::Ok);
        check(failure.status==Status::Malformed && std::string_view(failure.uri.data())=="local:broken");
        ParseFailure long_uri{};
        record_parse_failure(long_uri,Status::Malformed,std::string(300,'x'),2,3);
        check(long_uri.uri_truncated && long_uri.uri.back()=='\0' && long_uri.line==2 && long_uri.column==3);
        record_parse_failure(long_uri,Status::Error,"other");
        check(long_uri.status==Status::Malformed);
        auto strict=options;strict.memory=ParserMemoryPolicy::AccountedPeakRequired;
        ParseFailure unsupported{};
        check(idl.load_document({"local:strict","typedef long A;"},strict,work,next,&unsupported)==Status::Unsupported);
        check(unsupported.status==Status::Unsupported && next.roots.size()==1);
    }
    {
        struct BadIncludeResolver final : TypeSourceResolver {
            Status resolve(const ParserSourceRequest& req,OperationBudget&,ParserSourceText& out) noexcept override {
                if(req.kind!=SourceRequestKind::IdlQuotedInclude || req.reference!="bad.idl")
                    return Status::NotFound;
                try{out={"local:child","\ntypedef long ;"};return Status::Ok;}
                catch(const std::bad_alloc&){return Status::NoMemory;}
                catch(...){return Status::Error;}
            }
        };
        TypeParser includes(std::make_shared<BadIncludeResolver>(),std::make_shared<IdlTypeParser>(),{});
        auto enabled=options;enabled.idl_input=IdlInputForm::RestrictedIncludes;
        enabled.limits.include_count=1;enabled.limits.include_depth=1;
        OperationBudget work({100000,100000,64,1024*1024});
        ParseFailure failure{};
        check(includes.load_document({"local:parent","#include \"bad.idl\"\ntypedef long A;"},
            enabled,work,output,&failure)==Status::Malformed);
        check(std::string_view(failure.uri.data())=="local:child" && failure.line==2 && failure.column==14);
        check(output.roots[0].same_snapshot(a) && output.roots[1].same_snapshot(b));
    }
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
    {
        auto admitted=options;
        admitted.limits.diagnostics=2;
        admitted.limits.max_diagnostic_bytes=8;
        backend->roots={a};
        backend->diagnostics={{Status::Ok,"u","abc",1,2},{Status::Ok,"v","def",3,4}};
        OperationBudget work({100000,100000,64,1024*1024});
        check(parser.load_document(source,admitted,work,output)==Status::Ok);
        check(output.roots.size()==1 && output.roots.front().same_snapshot(a));
        check(output.diagnostics.size()==2 && output.diagnostics[1].message=="def");
        backend->diagnostics[1].message="changed";
        check(output.diagnostics[1].message=="def");
        backend->roots={b};
        check(parser.load_document(source,admitted,work,output)==Status::LimitExceeded);
        check(output.roots.front().same_snapshot(a) && output.diagnostics[1].message=="def");
        backend->diagnostics[1].message="def";
        admitted.limits.diagnostics=1;
        check(parser.load_document(source,admitted,work,output)==Status::LimitExceeded);
        admitted.limits.diagnostics=2;admitted.limits.max_diagnostic_bytes=7;
        check(parser.load_document(source,admitted,work,output)==Status::LimitExceeded);
        admitted.limits.max_diagnostic_bytes=8;
        backend->diagnostics[1].message=std::string("x\0y",3);
        check(parser.load_document(source,admitted,work,output)==Status::Malformed);
        check(output.roots.front().same_snapshot(a) && output.diagnostics[1].message=="def");
        backend->diagnostics[1].message="def";
        OperationBudget insufficient({source.uri.size()+source.text.size()+1,100,64,1024*1024});
        check(parser.load_document(source,admitted,insufficient,output)==Status::BudgetExceeded);
        check(output.roots.front().same_snapshot(a) && output.diagnostics.size()==2);
        backend->diagnostics.clear();
        check(parser.load_document(source,admitted,work,output)==Status::Ok);
        check(output.roots.front().same_snapshot(b) && output.diagnostics.empty());
        output.diagnostics.push_back({Status::Ok,"old","stale",0,0});
        check(idl.load_uri("model.idl",options,work,output)==Status::Ok && output.diagnostics.empty());
    }
    {
        std::vector<TypeRef> roots{a,b};
        TypeRef selected=previous;
        ErrorContext error{};error.code=Status::Ok;
        OperationBudget denied({0,10,1,0},{&error});
        check(ExternalTypeLoading::take_named(std::move(roots),"::B",denied,selected)==Status::BudgetExceeded);
        check(roots[0].same_snapshot(a) && roots[1].same_snapshot(b) && selected.same_snapshot(previous));
        check(error.code==Status::BudgetExceeded && error.stage==ErrorStage::Binding);
        OperationBudget work({100,100,1,0});
        check(ExternalTypeLoading::take_named(std::move(roots),"missing",work,selected)==Status::NotFound);
        check(roots[1].same_snapshot(b) && selected.same_snapshot(previous));
        check(ExternalTypeLoading::take_named(std::move(roots),"::B",work,selected)==Status::Ok);
        check(selected.same_snapshot(b) && !roots[1] && roots[0].same_snapshot(a));
        check(work.remaining().steps<100 && work.remaining().items<100);
    }
    // 인자 없는 확장성 marker의 빈 괄호도 실제 enum 정책에 연결한다.
    {
        ParsedTypeDocument document;
        const auto parse=[&](const char* enumSource){
            OperationBudget work({100000,100000,64,1024*1024});
            return idl.load_document({"local:enum-marker.idl",enumSource},options,work,document);
        };
        check(parse("@final() enum E { A, B };")==Status::Ok);
        const auto final=document.roots.front();
        check(std::get<EnumSpec>(final.spec()).ext==Extensibility::Final);
        const auto& occurrences=final.builtin_occurrences({final.node(),AnnotationSiteKind::Type,0});
        check(occurrences.size()==1 && occurrences.front()->name=="final" &&
              occurrences.front()->lexical && occurrences.front()->lexical->empty());
        check(parse("@appendable() enum E { A, B };")==Status::Ok);
        const auto saved=document.roots.front();
        check(std::get<EnumSpec>(saved.spec()).ext==Extensibility::Appendable);
        check(parse("@final(TRUE) enum E { A, B };")==Status::Malformed);
        check(document.roots.front().same_snapshot(saved));
        check(parse("@mutable() enum E { A, B };")==Status::Malformed);
        check(document.roots.front().same_snapshot(saved));
    }
    // Arithmetic and lexical lookup share one cumulative step counter.
    // Parenthesized expressions also acquire/release caller depth.
    {
        const ParserSourceText arithmetic{"local:arithmetic","const long N = 2; @bit_bound((N + 2)) enum E { A, B };"};
        auto expanded=options;expanded.limits.type_count=4;
        OperationBudget no_depth({100000,100000,0,1024*1024});
        const auto before=output.roots.front();
        check(idl.load_document(arithmetic,expanded,no_depth,output)==Status::BudgetExceeded);
        check(no_depth.remaining().depth==0 && output.roots.front().same_snapshot(before));
        OperationBudget work({100000,100000,64,1024*1024});
        check(idl.load_document(arithmetic,expanded,work,output)==Status::Ok);
        check(work.remaining().depth==64);
        const auto used=100000-work.remaining().steps;
        check(used>0);
        OperationBudget denied({used-1,100000,64,1024*1024});
        const auto saved=output.roots.front();
        check(idl.load_document(arithmetic,expanded,denied,output)!=Status::Ok);
        check(output.roots.front().same_snapshot(saved));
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
