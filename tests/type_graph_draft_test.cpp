// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include "test_check.hpp"
#include <dds/xtypes/detail/Binary128Literal.hpp>
#include <dds/xtypes/detail/TypeBuilderCore.hpp>
#include <dds/xtypes/detail/TypeParser.hpp>
#include <dds/xtypes/detail/IdlLexer.hpp>
#include <dds/xtypes/detail/IdlTypeParser.hpp>
#include <dds/xtypes/detail/NativeSchema.hpp>
#include <dds/xtypes/detail/WireAssignability.hpp>
#include <cmath>
#include <cstdlib>
using namespace dds::xtypes::detail;
namespace {
using xtypes_test::rejects;
}
int main() {
    // 주석과 CRLF를 건너뛰며 literal/범위 token과 위치를 유지한다.
    {
        OperationBudget budget({10000,10000,64,1024*1024});
        IdlLexer lexer("/*head*/\r\nM::T L\"a\\\"b\" 0x10",6);
        IdlToken token;
        check(lexer.next(budget,token)==Status::Ok && token.lexeme=="M" && token.line==2 && token.column==1);
        check(lexer.next(budget,token)==Status::Ok && token.lexeme=="::" && token.column==2);
        check(lexer.next(budget,token)==Status::Ok && token.lexeme=="T");
        check(lexer.next(budget,token)==Status::Ok && token.kind==IdlTokenKind::StringLiteral);
        check(lexer.next(budget,token)==Status::Ok && token.kind==IdlTokenKind::Number && token.lexeme=="0x10");
        check(lexer.next(budget,token)==Status::Ok && token.kind==IdlTokenKind::End);
        IdlLexer bad("/* not closed",8);
        check(bad.next(budget,token)==Status::Malformed && token.kind==IdlTokenKind::End);
        IdlLexer capped("a b",1);
        check(capped.next(budget,token)==Status::Ok && token.lexeme=="a");
        check(capped.next(budget,token)==Status::LimitExceeded && token.lexeme=="a");
    }
    const ArenaLimits limits{{32,128},10000};
    constexpr auto ext=AggregateExt::Final;
    TypeGraphDraft graph(limits),foreign(limits);
    auto p=graph.reserve_type(),root=graph.reserve_type(),seq=graph.reserve_type();
    const auto unresolved=graph.reserve_type();
    graph.define_type(p,PrimitiveSpec{Kind::Int32});
    rejects<std::invalid_argument>([&]{graph.define_type(seq,SequenceSpec{graph.local_id(root),0},{foreign.reserve_type()});});
    graph.define_type(seq,SequenceSpec{graph.local_id(root),0},{root});
    graph.define_type(root,StructSpec{"Node",ext,{},{} });
    graph.add_member(root,StructMember{1,"value",graph.local_id(p)},p);
    graph.add_member(root,StructMember{2,"children",graph.local_id(seq)},seq);
    const auto first=graph.build(root);
    check(first.arena()->size()==3);
    {
        TypeGraphDraft named(limits);
        const auto element=named.reserve_type(), collection=named.reserve_type();
        named.define_type(element,PrimitiveSpec{Kind::Int32});
        named.define_type(collection,SequenceSpec{named.local_id(element),4},{element});
        rejects<std::invalid_argument>([&]{named.set_collection_name(element,std::string("Wrong"));});
        rejects<std::invalid_argument>([&]{named.set_collection_name(collection,std::string{});});
        named.set_collection_name(collection,std::string("M::Numbers"));
        check(named.collection_name(collection)=="M::Numbers");
        const auto source=named.build(collection);
        check(source.collection_name()=="M::Numbers");
        TypeGraphDraft copy(limits);
        const auto imported=copy.import_type(source);
        check(copy.collection_name(imported)=="M::Numbers");
        copy.set_collection_name(imported,std::string("M::Renamed"));
        const auto renamed=copy.build(imported);
        check(renamed.collection_name()=="M::Renamed");
        check(!same_resolved_declaration(source,renamed));
        copy.set_collection_name(imported,std::nullopt);
        const auto cleared=copy.build(imported);
        check(cleared.collection_name().empty() && source.collection_name()=="M::Numbers");
        check(renamed.collection_name()=="M::Renamed");
        using R=CollectionIdentityRequirement;
        OperationBudget work({1000,1000,8,4096});
        std::optional<CollectionIdentityEntry> entry;
        check(collection_identity(source,work,entry)==Status::Ok && entry &&
            entry->node==source.node() && entry->declared_name==std::string("M::Numbers") &&
            entry->requirement==R::RequireTypeObject);
        check(collection_identity(cleared,work,entry)==Status::Ok && !entry);
        check(set_collection_identity(copy,imported,std::nullopt,R::RequireTypeObject,work)==Status::Ok);
        const auto anonymous=copy.build(imported);
        check(anonymous.collection_name().empty() && anonymous.collection_identity_record().has_value());
        check(!same_resolved_declaration(anonymous,cleared) && !same_resolved_declaration(anonymous,source));
        check(collection_identity(anonymous,work,entry)==Status::Ok && entry &&
            !entry->declared_name && entry->requirement==R::RequireTypeObject);
        TypeGraphDraft remap(limits);
        const auto remapped=remap.import_type(anonymous);
        const auto anonymous_copy=remap.build(remapped);
        check(!anonymous.same_snapshot(anonymous_copy) && same_resolved_declaration(anonymous,anonymous_copy));
        check(anonymous_copy.collection_identity_record().has_value());
        OperationBudget denied({0,0,0,0});
        check(collection_identity(source,denied,entry)==Status::BudgetExceeded && entry && !entry->declared_name);
        check(set_collection_identity(copy,imported,std::nullopt,R::InferFromSemantics,denied)==Status::BudgetExceeded);
        check(set_collection_identity(copy,imported,std::string("Invalid"),R::InferFromSemantics,work)==Status::InvalidArgument);
        check(set_collection_identity(copy,collection,std::nullopt,R::RequireTypeObject,work)==Status::InvalidArgument);
        check(set_collection_identity(copy,imported,std::string{},R::RequireTypeObject,work)==Status::InvalidArgument);
        check(same_resolved_declaration(copy.build(imported),anonymous));
        check(set_collection_identity(copy,imported,std::nullopt,R::InferFromSemantics,work)==Status::Ok);
        const auto inferred=copy.build(imported);
        check(!inferred.collection_identity_record() && same_resolved_declaration(inferred,cleared));
        rejects<std::logic_error>([&]{named.replace_type(collection,PrimitiveSpec{Kind::Int32});});
        check(same_resolved_declaration(named.build(collection),source));
    }
    {
        std::vector<TypeRef> published{first};
        std::size_t steps=2;
        rejects<std::length_error>([&]{graph.build_many_with_budget({p},published,steps);});
        check(steps==0 && published[0].same_snapshot(first));
        steps=100;
        graph.build_many_with_budget({p,p},published,steps);
        check(steps<100 && published.size()==2 && published[0].same_snapshot(published[1]));
    }
    // 주입된 resolver의 상한과 parser의 result 발행 경계를 확인한다.
    {
        struct Resolver final : TypeSourceResolver {
            Status resolve(const ParserSourceRequest& request,OperationBudget&,ParserSourceText& out) noexcept override {
                if(request.kind!=SourceRequestKind::RootUri || request.reference!="model.idl" || request.max_bytes!=64)
                    return Status::InvalidArgument;
                try{out={"local:model.idl","typedef long Number;"};return Status::Ok;}
                catch(...){return Status::NoMemory;}
            }
        };
        struct Backend final : TypeParserBackend {
            explicit Backend(TypeRef value):root(std::move(value)){}
            Status parse(const ParserSourceText& input,const TypeParseOptions&,TypeSourceResolver&,
                         OperationBudget&,ParsedTypeDocument& out) const noexcept override {
                if(input.uri!="local:model.idl")return Status::Malformed;
                try{out.roots.push_back(root);return Status::Ok;}
                catch(...){return Status::NoMemory;}
            }
            TypeRef root;
        };
        TypeParser parser(std::make_shared<Resolver>(),std::make_shared<Backend>(first),{});
        // Shared by the full sequence of independent IDL documents below.
        auto budget=OperationBudget({100000,100000,64,4*1024*1024});
        TypeParseOptions options{TypeSyntax::Idl,{}, {64,32,0,1,0,128}};
        ParsedTypeDocument output;
        check(parser.validate_configuration(options,budget)==Status::Unsupported);
        options.memory=ParserMemoryPolicy::SourceBoundedDom;
        check(parser.load_uri("model.idl",options,budget,output)==Status::Ok &&
              output.roots.size()==1 && output.roots.front().same_snapshot(first));
        check(parser.load_document({"unexpected","long"},options,budget,output)==Status::Malformed &&
              output.roots.size()==1 && output.roots.front().same_snapshot(first));
        options.syntax=TypeSyntax::Json;
        check(parser.load_uri("model.idl",options,budget,output)==Status::Unsupported);
        TypeParser idl(std::make_shared<Resolver>(),std::make_shared<IdlTypeParser>(),{});
        options.syntax=TypeSyntax::Idl;options.memory=ParserMemoryPolicy::SourceBoundedDom;
        options.limits.type_count=2;
        check(idl.load_document({"local:model.idl","typedef long Number; typedef Number Other;"},
            options,budget,output)==Status::Ok && output.roots.size()==2);
        check(output.roots[0].arena()==output.roots[1].arena() &&
            std::get<AliasSpec>(output.roots[0].spec()).name=="Number" &&
            std::get<AliasSpec>(output.roots[1].spec()).base==output.roots[0].node());
        check(idl.load_document({"local:model.idl","typedef long Plain, Matrix[2][3];"},
            options,budget,output)==Status::Ok && output.roots.size()==2);
        const auto& plain_alias=std::get<AliasSpec>(output.roots[0].spec());
        const auto& matrix_alias=std::get<AliasSpec>(output.roots[1].spec());
        const auto& matrix=std::get<ArraySpec>(output.roots[1].arena()->at(matrix_alias.base));
        check(matrix.element==plain_alias.base && matrix.dimensions==std::vector<std::uint32_t>({2,3}));
        const auto saved_alias=output.roots[0];
        check(idl.load_document({"local:model.idl","typedef long A, B, C;"},
            options,budget,output)==Status::LimitExceeded && output.roots[0].same_snapshot(saved_alias));
        check(idl.load_document({"local:model.idl","typedef long A, A;"},
            options,budget,output)==Status::Malformed && output.roots[0].same_snapshot(saved_alias));
        options.limits.source_bytes=128;options.limits.max_session_bytes=256;
        check(idl.load_document({"local:model.idl",
            "typedef sequence<string<8>,4> Names; typedef map<long,Names,2> Table[2][3];"},
            options,budget,output)==Status::Ok && output.roots.size()==2);
        const auto a=output.roots[1].arena();
        const auto& alias=std::get<AliasSpec>(output.roots[1].spec());
        const auto& array=std::get<ArraySpec>(a->at(alias.base));
        const auto& map=std::get<MapSpec>(a->at(array.element));
        check(array.dimensions==std::vector<std::uint32_t>({2,3}) && map.bound==2 &&
            map.element==output.roots[0].node());
        options.default_ext=AggregateExt::Final;
        check(idl.load_document({"local:model.idl",
            "struct Base { long x; }; struct Derived : Base { boolean flag; long values[2]; };"},
            options,budget,output)==Status::Ok && output.roots.size()==2);
        const auto& structure=std::get<StructSpec>(output.roots[1].spec());
        check(structure.ext==AggregateExt::Final && structure.base==output.roots[0].node() &&
            structure.members.size()==2 && structure.members[0].id==1 && structure.members[1].id==2);
        check(idl.load_document({"local:model.idl",
            "union Choice switch (short) { case -1: case 2: long number; default: boolean other; };"},
            options,budget,output)==Status::Ok && output.roots.size()==1);
        const auto choice=output.roots[0];
        check(choice.arena()->select_union_branch(choice.node(),std::int64_t{-1})==0 &&
            choice.arena()->select_union_branch(choice.node(),std::int64_t{2})==0 &&
            choice.arena()->select_union_branch(choice.node(),std::int64_t{0})==1);
        check(idl.load_document({"local:model.idl",
            "union Bad switch (boolean) { case TRUE: case FALSE: long x; default: short y; };"},
            options,budget,output)==Status::Malformed && output.roots[0].same_snapshot(choice));
        options.limits.type_count=4;options.limits.source_bytes=256;
        options.limits.max_session_bytes=384;
        check(idl.load_document({"local:model.idl","enum Step { @value(-3) Low, Mid, @default_literal @value(5) High };"},
            options,budget,output)==Status::Ok && output.roots.size()==1);
        const auto& step=std::get<EnumSpec>(output.roots[0].spec());
        check(step.literals[0].value==-3 && step.literals[1].value==-2 &&
            step.literals[2].value==5 && step.literals[2].is_default);
        check(idl.load_document({"local:model.idl",
            "const long Start=2; enum Steps { @value(-(Start+1)) Low, Mid, @value(Start<<2) High };"},
            options,budget,output)==Status::Ok && output.roots.size()==1);
        const auto& calculated=std::get<EnumSpec>(output.roots[0].spec());
        check(calculated.literals[0].value==-3 && calculated.literals[1].value==-2 && calculated.literals[2].value==8);
        check(idl.load_document({"local:model.idl",
            "const long value=2; enum Named { @value(value=value+1) A, @value(value+4) B };"},
            options,budget,output)==Status::Ok && output.roots.size()==1);
        const auto& named=std::get<EnumSpec>(output.roots[0].spec());
        check(named.literals[0].value==3 && named.literals[1].value==6);
        check(idl.load_document({"local:model.idl",
            "module Metadata { @annotation Rule { long priority default -7; boolean enabled default TRUE; unsigned short mask; }; };"},
            options,budget,output)==Status::Ok && output.roots.size()==1);
        const auto& rule=std::get<AnnotationSpec>(output.roots[0].spec());
        check(rule.name=="Metadata::Rule" && rule.parameters.size()==3 &&
            std::get<std::int64_t>(*rule.parameters[0].default_value)==-7 &&
            std::get<bool>(*rule.parameters[1].default_value) && !rule.parameters[2].default_value);
        const auto saved_rule=output.roots[0];
        // 다른 모듈에서 해석한 선언과 적용은 동일 arena 및 metadata를 공유한다.
        {
            OperationBudget annotation_budget({100000,100000,64,1024*1024});
            ParsedTypeDocument applied;
            check(idl.load_document({"local:model.idl",
                "module Meta { @annotation Tag { long rank default 7; }; }; @::Meta::Tag struct Sample { long x; };"},
                options,annotation_budget,applied)==Status::Ok && applied.roots.size()==2);
            const auto target=applied.roots[1];
            const auto& records=target.custom_annotations({target.node(),AnnotationSiteKind::Type,0});
            check(applied.roots[0].metadata()==target.metadata() && records.size()==1 &&
                records[0].declaration->arena()==target.arena() &&
                records[0].declaration->annotation_node()==applied.roots[0].node() &&
                std::get<std::int64_t>(records[0].values[0])==7 &&
                records[0].lexical && records[0].lexical->empty() && records[0].order);
            check(idl.load_document({"local:model.idl",
                "@annotation Required { long rank; }; @Required struct Sample { long x; };"},
                options,annotation_budget,applied)==Status::Unsupported && applied.roots[1].same_snapshot(target));
            // 두 edition의 공통 spelling/생략 영역만 승인한다.
            check(idl.load_document({"local:model.idl",
                "@annotation Tag { long rank default 7; }; @tag struct Sample { long x; };"},
                options,annotation_budget,applied)==Status::Malformed && applied.roots[1].same_snapshot(target));
            check(idl.load_document({"local:model.idl",
                "@annotation Rule { long rank; boolean flag; }; @Rule(rank=2) struct Sample { long x; };"},
                options,annotation_budget,applied)==Status::Unsupported && applied.roots[1].same_snapshot(target));
            // 명시 인자는 실제 signed/Boolean 선언과 source scope에서 평가한다.
            check(idl.load_document({"local:model.idl",
                "const long Base=3; @annotation Rank { long value; }; @Rank(Base*2) struct Item { long x; };"},
                options,annotation_budget,applied)==Status::Ok);
            const auto positional=applied.roots[1];
            check(std::get<std::int64_t>(positional.custom_annotations(
                {positional.node(),AnnotationSiteKind::Type,0})[0].values[0])==6);
            check(idl.load_document({"local:model.idl",
                "@annotation Flag { boolean value; }; @Flag(FALSE) struct Item { long x; };"},
                options,annotation_budget,applied)==Status::Ok);
            const auto flag=applied.roots[1];
            check(!std::get<bool>(flag.custom_annotations({flag.node(),AnnotationSiteKind::Type,0})[0].values[0]));
            check(idl.load_document({"local:model.idl",
                "@annotation Rank { short value; }; @Rank(32768) struct Item { long x; };"},
                options,annotation_budget,applied)!=Status::Ok && applied.roots[1].same_snapshot(flag));
            check(idl.load_document({"local:model.idl",
                "@annotation Rule { long rank; boolean flag default TRUE; }; @Rule(rank=(2+3)*4) struct Item { long x; };"},
                options,annotation_budget,applied)==Status::Ok);
            const auto named_custom=applied.roots[1];
            const auto& values=named_custom.custom_annotations({named_custom.node(),AnnotationSiteKind::Type,0})[0].values;
            check(std::get<std::int64_t>(values[0])==20 && std::get<bool>(values[1]));
            check(idl.load_document({"local:model.idl",
                "@annotation Rule { long rank; boolean flag; }; @Rule(flag=FALSE,rank=9) struct Item { long x; };"},
                options,annotation_budget,applied)==Status::Ok);
            const auto reordered=applied.roots[1];
            const auto& reordered_values=reordered.custom_annotations({reordered.node(),AnnotationSiteKind::Type,0})[0].values;
            check(std::get<std::int64_t>(reordered_values[0])==9 && !std::get<bool>(reordered_values[1]));
            check(idl.load_document({"local:model.idl",
                "@annotation Rule { long rank; }; @Rule(rank=1,rank=2) struct Item { long x; };"},
                options,annotation_budget,applied)==Status::Malformed && applied.roots[1].same_snapshot(reordered));
            check(idl.load_document({"local:model.idl",
                "@annotation Rank { long value; }; struct Base { @Rank(2) long a,b; }; struct Derived : Base { @Rank(4) long c; };"},
                options,annotation_budget,applied)==Status::Ok && applied.roots.size()==3);
            const auto base=applied.roots[1],derived=applied.roots[2];
            for(std::size_t i=0;i<2;++i){
                const auto& baseRecords=base.custom_annotations({base.node(),AnnotationSiteKind::StructMember,i});
                check(baseRecords.size()==1 && std::get<std::int64_t>(baseRecords[0].values[0])==2);
            }
            check(std::get<std::int64_t>(derived.custom_annotations(
                {derived.node(),AnnotationSiteKind::StructMember,0})[0].values[0])==4);
            check(base.metadata()==derived.metadata() &&
                derived.custom_annotations({derived.node(),AnnotationSiteKind::Type,0}).empty());
            check(idl.load_document({"local:model.idl",
                "@annotation Rank { long value; }; @Rank(1) union Choice switch (long) { case 1: case 2: @Rank(8) long x; default: @Rank(9) long y; };"},
                options,annotation_budget,applied)==Status::Ok && applied.roots.size()==2);
            const auto appliedChoice=applied.roots[1];
            check(std::get<std::int64_t>(appliedChoice.custom_annotations({appliedChoice.node(),AnnotationSiteKind::Type,0})[0].values[0])==1);
            check(std::get<std::int64_t>(appliedChoice.custom_annotations({appliedChoice.node(),AnnotationSiteKind::UnionBranch,0})[0].values[0])==8);
            check(std::get<std::int64_t>(appliedChoice.custom_annotations({appliedChoice.node(),AnnotationSiteKind::UnionBranch,1})[0].values[0])==9);
            check(idl.load_document({"local:model.idl",
                "@annotation Rank { long value; }; @Rank(1) union Choice;"},
                options,annotation_budget,applied)==Status::Unsupported && applied.roots[1].same_snapshot(appliedChoice));
            check(idl.load_document({"local:model.idl",
                "@annotation Tag { long value; }; @Tag(3) @bit_bound(8) enum Code { @Tag(4) @value(5) A, @Tag(6) @default_literal B };"},
                options,annotation_budget,applied)==Status::Ok && applied.roots.size()==2);
            const auto code=applied.roots[1];
            const auto& enum_spec=std::get<EnumSpec>(code.spec());
            check(enum_spec.bound==8 && enum_spec.literals[0].value==5 && enum_spec.literals[1].is_default);
            check(std::get<std::int64_t>(code.custom_annotations({code.node(),AnnotationSiteKind::Type,0})[0].values[0])==3);
            check(std::get<std::int64_t>(code.custom_annotations({code.node(),AnnotationSiteKind::EnumLiteral,0})[0].values[0])==4);
            check(std::get<std::int64_t>(code.custom_annotations({code.node(),AnnotationSiteKind::EnumLiteral,1})[0].values[0])==6);
            check(idl.load_document({"local:model.idl",
                "@annotation Tag { long value; }; enum Bad { @Tag(1) @value(2) A, @Tag(3) @value(2) B };"},
                options,annotation_budget,applied)==Status::Malformed && applied.roots[1].same_snapshot(code));
            check(idl.load_document({"local:model.idl",
                "@annotation Tag { long value; }; @Tag(3) @bit_bound(8) bitmask Mask { @Tag(4) @position(5) A, @Tag(6) B };"},
                options,annotation_budget,applied)==Status::Ok && applied.roots.size()==2);
            const auto mask=applied.roots[1];
            const auto& mask_spec=std::get<BitmaskSpec>(mask.spec());
            check(mask_spec.bound==8 && mask_spec.flags[0].position==5 && mask_spec.flags[1].position==6);
            check(std::get<std::int64_t>(mask.custom_annotations({mask.node(),AnnotationSiteKind::Type,0})[0].values[0])==3);
            check(std::get<std::int64_t>(mask.custom_annotations({mask.node(),AnnotationSiteKind::BitFlag,0})[0].values[0])==4);
            check(std::get<std::int64_t>(mask.custom_annotations({mask.node(),AnnotationSiteKind::BitFlag,1})[0].values[0])==6);
            check(idl.load_document({"local:model.idl",
                "@annotation Tag { long value; }; bitmask Bad { @Tag(1) @position(2) @position(3) A };"},
                options,annotation_budget,applied)==Status::Malformed && applied.roots[1].same_snapshot(mask));
            check(idl.load_document({"local:model.idl",
                "@annotation Tag { long value; }; @Tag(3) typedef long Plain, Matrix[2][3];"},
                options,annotation_budget,applied)==Status::Ok && applied.roots.size()==3);
            for(std::size_t i=1;i<3;++i){
                const auto fieldAlias=applied.roots[i];
                const auto& aliasRecords=fieldAlias.custom_annotations({fieldAlias.node(),AnnotationSiteKind::Type,0});
                check(aliasRecords.size()==1 && std::get<std::int64_t>(aliasRecords[0].values[0])==3);
                const auto aliasBase=fieldAlias.related(std::get<AliasSpec>(fieldAlias.spec()).base);
                check(aliasBase.custom_annotations({aliasBase.node(),AnnotationSiteKind::Type,0}).empty());
            }
            check(idl.load_document({"local:model.idl",
                "@annotation Tag { long value default 1; }; @Tag @final @Tag(2) struct Sample { long x; };"},
                options,annotation_budget,applied)==Status::Ok);
            const auto ordered=applied.roots[1];
            const auto& occurrences=ordered.custom_annotations({ordered.node(),AnnotationSiteKind::Type,0});
            check(occurrences.size()==2 && occurrences[0].order && occurrences[1].order &&
                *occurrences[0].order<*occurrences[1].order && occurrences[0].lexical &&
                occurrences[0].lexical->empty() && occurrences[1].lexical &&
                occurrences[1].lexical->at("value")=="2");
            const auto& builtin=ordered.builtin_occurrences({ordered.node(),AnnotationSiteKind::Type,0});
            check(builtin.size()==1 && builtin[0]->name=="final" && builtin[0]->lexical &&
                builtin[0]->lexical->empty() && *occurrences[0].order<*builtin[0]->order &&
                *builtin[0]->order<*occurrences[1].order);
            // 검증한 builtin enum·Boolean token을 해당 site의 descriptor 인자로 보존한다.
            check(idl.load_document({"local:model.idl",
                "@extensibility(FINAL) @autoid(SEQUENTIAL) @nested(FALSE) struct Explicit { @key(TRUE) long id; };"},
                options,annotation_budget,applied)==Status::Ok);
            const auto explicit_root=applied.roots[0];
            const auto& type_builtin=explicit_root.builtin_occurrences({explicit_root.node(),AnnotationSiteKind::Type,0});
            check(type_builtin.size()==3 && type_builtin[0]->lexical && type_builtin[1]->lexical &&
                type_builtin[2]->lexical && type_builtin[0]->lexical->at("value")=="FINAL" &&
                type_builtin[1]->lexical->at("value")=="SEQUENTIAL" && type_builtin[2]->lexical->at("value")=="FALSE");
            const auto& member_builtin=explicit_root.builtin_occurrences({explicit_root.node(),AnnotationSiteKind::StructMember,0});
            check(member_builtin.size()==1 && member_builtin[0]->lexical && member_builtin[0]->lexical->at("value")=="TRUE");
            // builtin Boolean의 named spelling을 기존 lowering과 lexical descriptor에 연결한다.
            check(idl.load_document({"local:model.idl",
                "@default_nested(value=TRUE) module M { "
                "@nested(value=FALSE) struct Named { @key(value=TRUE) long id; }; "
                "struct Inherited { long id; }; };"},
                options,annotation_budget,applied)==Status::Ok && applied.roots.size()==2);
            const auto named_builtin=applied.roots[0];
            const auto& named_struct=std::get<StructSpec>(named_builtin.spec());
            const auto& named_sites=named_builtin.builtin_occurrences({named_builtin.node(),AnnotationSiteKind::Type,0});
            check(!named_struct.nested && named_struct.members[0].key &&
                std::get<StructSpec>(applied.roots[1].spec()).nested &&
                named_sites[0]->lexical && named_sites[0]->lexical->at("value")=="FALSE");
            check(idl.load_document({"local:model.idl",
                "@nested(flag=FALSE) struct Wrong { long id; };"},
                options,annotation_budget,applied)==Status::Malformed && applied.roots[0].same_snapshot(named_builtin));
            // enum builtin의 named 값은 positional과 동일한 resolved descriptor 값이 된다.
            check(idl.load_document({"local:model.idl",
                "@extensibility(value=MUTABLE) @autoid(value=SEQUENTIAL) struct Rules { "
                "@try_construct(value=TRIM) string<4> label; };"},
                options,annotation_budget,applied)==Status::Ok && applied.roots.size()==1);
            const auto named_rules=applied.roots[0];
            const auto& rules_spec=std::get<StructSpec>(named_rules.spec());
            const auto& rule_member=named_rules.builtin_occurrences({named_rules.node(),AnnotationSiteKind::StructMember,0});
            check(rules_spec.ext==AggregateExt::Mutable && rules_spec.members[0].id==0 &&
                rules_spec.members[0].try_construct==TryConstruct::Trim &&
                rule_member[0]->lexical && rule_member[0]->lexical->at("value")=="TRIM");
            check(idl.load_document({"local:model.idl","@autoid(value=INVALID) struct Wrong { long x; };"},
                options,annotation_budget,applied)==Status::Malformed && applied.roots[0].same_snapshot(named_rules));
            // 동일 scope registry로 Boolean 상수를 해소하되 정수 상수와 혼용하지 않는다.
            check(idl.load_document({"local:model.idl",
                "module M { const boolean Enabled=TRUE; @annotation Flag { boolean value default Enabled; }; }; @M::Flag(::M::Enabled) struct Item { long x; };"},
                options,annotation_budget,applied)==Status::Ok);
            const auto scoped_flag=applied.roots[1];
            check(std::get<bool>(scoped_flag.custom_annotations({scoped_flag.node(),AnnotationSiteKind::Type,0})[0].values[0]));
            check(idl.load_document({"local:model.idl",
                "const long N=1; @annotation Flag { boolean value; }; @Flag(N) struct Item { long x; };"},
                options,annotation_budget,applied)==Status::Malformed && applied.roots[1].same_snapshot(scoped_flag));
            // String/WString은 기존 escape decoder와 code-unit bound를 공유한다.
            check(idl.load_document({"local:model.idl",
                "@annotation Label { string<4> value default \"dds\"; }; @Label struct Item { long x; };"},
                options,annotation_budget,applied)==Status::Ok);
            const auto label=applied.roots[1];
            check(std::get<std::string>(label.custom_annotations({label.node(),AnnotationSiteKind::Type,0})[0].values[0])=="dds");
            check(idl.load_document({"local:model.idl",
                "@annotation Label { wstring<4> value; }; @Label(L\"DDS\") struct Item { long x; };"},
                options,annotation_budget,applied)==Status::Ok);
            const auto wide_label=applied.roots[1];
            check(std::get<std::u16string>(wide_label.custom_annotations({wide_label.node(),AnnotationSiteKind::Type,0})[0].values[0])==u"DDS");
            check(idl.load_document({"local:model.idl",
                "@annotation Label { string<2> value; }; @Label(\"too long\") struct Item { long x; };"},
                options,annotation_budget,applied)==Status::Malformed && applied.roots[1].same_snapshot(wide_label));
            // decimal/exponent Float32/64와 unary sign을 동일 annotation converter로 읽는다.
            check(idl.load_document({"local:model.idl",
                "@annotation Number { float small default -0.0; double large default 1e2; }; "
                "@Number(small=-.5,large=+2.5e1) struct Item { long x; };"},
                options,annotation_budget,applied)==Status::Ok && applied.roots.size()==2);
            const auto float_item=applied.roots[1];
            const auto& params=std::get<AnnotationSpec>(applied.roots[0].spec()).parameters;
            const auto& float_values=float_item.custom_annotations({float_item.node(),AnnotationSiteKind::Type,0})[0].values;
            check(std::signbit(std::get<float>(*params[0].default_value)) &&
                std::get<double>(*params[1].default_value)==100.0 &&
                std::get<float>(float_values[0])==-0.5f && std::get<double>(float_values[1])==25.0);
            check(idl.load_document({"local:model.idl",
                "@annotation Number { float value; }; @Number(1e999) struct Item { long x; };"},
                options,annotation_budget,applied)==Status::Malformed && applied.roots[1].same_snapshot(float_item));
            check(idl.load_document({"local:model.idl",
                "@annotation Number { double value default 1e; };"},
                options,annotation_budget,applied)==Status::Malformed && applied.roots[1].same_snapshot(float_item));
            // binary128은 host 부동소수 표현과 무관하게 canonical byte로 고정한다.
            check(idl.load_document({"local:model.idl",
                "@annotation Quad { long double value default -0.0; }; "
                "@Quad(1.5) struct One { long x; }; @Quad struct Zero { long x; }; "
                "@Quad(- /* typed only */ 1.5) struct SeparatedQuad { long x; };"},
                options,annotation_budget,applied)==Status::Ok && applied.roots.size()==4);
            const auto quad_one=applied.roots[1];
            const auto quad_zero=applied.roots[2];
            const auto& one_quad=quad_one.custom_annotations({quad_one.node(),AnnotationSiteKind::Type,0})[0];
            const auto& zero_quad=quad_zero.custom_annotations({quad_zero.node(),AnnotationSiteKind::Type,0})[0];
            check(std::get<Binary128Literal::Bits>(one_quad.values[0])==Binary128Literal::Bits{0x3f,0xff,0x80} &&
                one_quad.lexical && one_quad.lexical->at("value")=="1.5" &&
                std::get<Binary128Literal::Bits>(zero_quad.values[0])==Binary128Literal::Bits{0x80});
            const auto separated_quad=applied.roots[3];
            const auto& typed_quad=separated_quad.custom_annotations({separated_quad.node(),AnnotationSiteKind::Type,0})[0];
            check(!typed_quad.lexical &&
                std::get<Binary128Literal::Bits>(typed_quad.values[0])==Binary128Literal::Bits{0xbf,0xff,0x80});
            check(idl.load_document({"local:model.idl",
                "@annotation Quad { long double value default 1e5000; };"},
                options,annotation_budget,applied)==Status::Malformed && applied.roots[1].same_snapshot(quad_one));
            // Char8/16의 quote 종류, escape와 descriptor provenance를 검사한다.
            check(idl.load_document({"local:model.idl",
                "@annotation Letter { char narrow default 'A'; wchar wide default L'\\u03bb'; }; "
                "@Letter(narrow='\\n',wide=L'\\u03a9') struct Item { long x; };"},
                options,annotation_budget,applied)==Status::Ok && applied.roots.size()==2);
            const auto char_item=applied.roots[1];
            const auto& char_params=std::get<AnnotationSpec>(applied.roots[0].spec()).parameters;
            const auto& chars=char_item.custom_annotations({char_item.node(),AnnotationSiteKind::Type,0})[0];
            check(std::get<std::uint64_t>(*char_params[0].default_value)==65 &&
                std::get<std::uint64_t>(*char_params[1].default_value)==0x03bb &&
                std::get<std::uint64_t>(chars.values[0])==10 &&
                std::get<std::uint64_t>(chars.values[1])==0x03a9 && chars.lexical &&
                chars.lexical->at("wide")=="\\u03a9");
            check(idl.load_document({"local:model.idl",
                "@annotation Letter { wchar value default '\\n'; };"},
                options,annotation_budget,applied)==Status::Malformed && applied.roots[1].same_snapshot(char_item));
            check(idl.load_document({"local:model.idl",
                "@annotation Letter { wchar value; }; @Letter(L'\\ud800') struct Item { long x; };"},
                options,annotation_budget,applied)==Status::Malformed && applied.roots[1].same_snapshot(char_item));
            // enum parameter는 실제 lexical declaration identity를 검증한다.
            check(idl.load_document({"local:model.idl",
                "module M { enum Color { Red, Blue }; @annotation Tag { Color value default Red; }; }; @M::Tag(::M::Blue) struct Item { long x; };"},
                options,annotation_budget,applied)==Status::Ok && applied.roots.size()==3);
            const auto enum_tag=applied.roots[2];
            check(std::get<std::int64_t>(enum_tag.custom_annotations({enum_tag.node(),AnnotationSiteKind::Type,0})[0].values[0])==1);
            check(idl.load_document({"local:model.idl",
                "enum E { A }; enum F { B }; @annotation Tag { E value; }; @Tag(B) struct Item { long x; };"},
                options,annotation_budget,applied)==Status::Malformed && applied.roots[2].same_snapshot(enum_tag));
            check(idl.load_document({"local:model.idl",
                "@annotation Tag { long value; }; union U switch (@Tag(5) @key long) { case 0: long x; default: long y; };"},
                options,annotation_budget,applied)==Status::Ok);
            const auto disc=applied.roots[1];
            check(std::get<UnionSpec>(disc.spec()).discriminator_key &&
                std::get<std::int64_t>(disc.custom_annotations({disc.node(),AnnotationSiteKind::Discriminator,0})[0].values[0])==5);
            check(disc.custom_annotations({disc.node(),AnnotationSiteKind::UnionBranch,0}).empty());
            check(idl.load_document({"local:model.idl",
                "union Bad switch (@optional long) { case 0: long x; };"},
                options,annotation_budget,applied)==Status::Unsupported && applied.roots[1].same_snapshot(disc));
            check(idl.load_document({"local:model.idl",
                "@annotation Tag { long value; }; @Tag(0x10) struct Item { long x; };"},
                options,annotation_budget,applied)==Status::Ok);
            const auto literal=applied.roots[1];
            const auto& direct=literal.custom_annotations({literal.node(),AnnotationSiteKind::Type,0})[0];
            check(direct.lexical && direct.lexical->at("value")=="0x10" && std::get<std::int64_t>(direct.values[0])==16);
            check(idl.load_document({"local:model.idl",
                "@annotation Tag { long value; }; @Tag(2*8) struct Item { long x; };"},
                options,annotation_budget,applied)==Status::Ok);
            const auto expression=applied.roots[1];
            check(!expression.custom_annotations({expression.node(),AnnotationSiteKind::Type,0})[0].lexical);
            // contiguous 부호는 descriptor와 같은 값일 때만 lexical map에 남는다.
            check(idl.load_document({"local:model.idl",
                "@annotation Number { double value; }; @Number(-0.0) struct Signed { long x; }; "
                "@Number(- /*typed*/ 0.0) struct Separated { long x; };"},
                options,annotation_budget,applied)==Status::Ok && applied.roots.size()==3);
            const auto signed_item=applied.roots[1];
            const auto separated=applied.roots[2];
            const auto& signed_value=signed_item.custom_annotations({signed_item.node(),AnnotationSiteKind::Type,0})[0];
            const auto& separated_value=separated.custom_annotations({separated.node(),AnnotationSiteKind::Type,0})[0];
            check(signed_value.lexical && signed_value.lexical->at("value")=="-0.0" &&
                std::signbit(std::get<double>(signed_value.values[0])) && !separated_value.lexical &&
                std::signbit(std::get<double>(separated_value.values[0])));
            // 같은 scope의 재정의는 같은 resolved 타입/default를 요구하며 root는 하나다.
            check(idl.load_document({"local:model.idl",
                "@annotation Tag { long value default 2; }; @annotation Tag { long value default 1+1; }; @Tag struct Item { long x; };"},
                options,annotation_budget,applied)==Status::Ok && applied.roots.size()==2);
            const auto redefined=applied.roots[1];
            check(std::get<std::int64_t>(redefined.custom_annotations({redefined.node(),AnnotationSiteKind::Type,0})[0].values[0])==2);
            check(idl.load_document({"local:model.idl",
                "@annotation Tag { long value default 2; }; @annotation Tag { long value default 3; };"},
                options,annotation_budget,applied)==Status::Malformed && applied.roots[1].same_snapshot(redefined));
            check(idl.load_document({"local:model.idl",
                "@annotation Tag { long value; }; typedef @Tag(1) long A,B[2]; typedef sequence<@Tag(2) long,4> S;"},
                options,annotation_budget,applied)==Status::Ok && applied.roots.size()==4);
            const auto namedAlias=applied.roots[1],array_alias=applied.roots[2],seq_alias=applied.roots[3];
            check(namedAlias.custom_annotations({namedAlias.node(),AnnotationSiteKind::AliasBase,0}).size()==1);
            const auto arrayType=array_alias.related(std::get<AliasSpec>(array_alias.spec()).base);
            const auto sequenceType=seq_alias.related(std::get<AliasSpec>(seq_alias.spec()).base);
            check(arrayType.custom_annotations({arrayType.node(),AnnotationSiteKind::CollectionElement,0}).size()==1);
            check(std::get<std::int64_t>(sequenceType.custom_annotations({sequenceType.node(),AnnotationSiteKind::CollectionElement,0})[0].values[0])==2);
            check(idl.load_document({"local:model.idl",
                "@annotation Tag { long value; }; typedef map<@Tag(3) long,@Tag(4) long,2> M;"},
                options,annotation_budget,applied)==Status::Ok);
            const auto map_alias=applied.roots[1];
            const auto mapType=map_alias.related(std::get<AliasSpec>(map_alias.spec()).base);
            check(std::get<std::int64_t>(mapType.custom_annotations({mapType.node(),AnnotationSiteKind::MapKey,0})[0].values[0])==3);
            check(std::get<std::int64_t>(mapType.custom_annotations({mapType.node(),AnnotationSiteKind::CollectionElement,0})[0].values[0])==4);
            // annotation parameter 자체의 occurrence는 declaration type과 분리된 site다.
            check(idl.load_document({"local:model.idl",
                "@annotation Tag { long value; }; @annotation Rule { @Tag(5) long n default 3; boolean enabled default TRUE; };"},
                options,annotation_budget,applied)==Status::Ok && applied.roots.size()==2);
            const auto annotated_parameter=applied.roots[1];
            check(annotated_parameter.custom_annotations({annotated_parameter.node(),AnnotationSiteKind::Type,0}).empty());
            check(std::get<std::int64_t>(annotated_parameter.custom_annotations(
                {annotated_parameter.node(),AnnotationSiteKind::AnnotationParameter,0})[0].values[0])==5);
            check(annotated_parameter.custom_annotations({annotated_parameter.node(),AnnotationSiteKind::AnnotationParameter,1}).empty());
            check(idl.load_document({"local:model.idl",
                "@annotation Tag { long value; }; @annotation Rule { @Tag(5) long n; }; @annotation Rule { long n; };"},
                options,annotation_budget,applied)==Status::Unsupported && applied.roots[1].same_snapshot(annotated_parameter));
            const auto saved=applied.roots[1];
            check(idl.load_document({"local:model.idl",
                "@annotation Tag { long value; }; @Tag(3) typedef long A,A;"},
                options,annotation_budget,applied)==Status::Malformed && applied.roots[1].same_snapshot(saved));
        }
        check(idl.load_document({"local:model.idl","@annotation Bad { long rank; boolean rank; };"},
            options,budget,output)==Status::Malformed && output.roots[0].same_snapshot(saved_rule));
        check(idl.load_document({"local:model.idl","enum Steps { @value(3) Low, High };"},
            options,budget,output)==Status::Ok);
        const auto saved_valid_enum=output.roots[0];
        check(idl.load_document({"local:model.idl","enum Bad { @default_literal A, @default_literal B };"},
            options,budget,output)==Status::Malformed && output.roots[0].same_snapshot(saved_valid_enum));
        check(idl.load_document({"local:model.idl","enum Bad { @value(2147483648) A };"},
            options,budget,output)==Status::Malformed && output.roots[0].same_snapshot(saved_valid_enum));
        check(idl.load_document({"local:model.idl","bitmask Access { @position(3) Read, Write, @position(1) Admin };"},
            options,budget,output)==Status::Ok && output.roots.size()==1);
        const auto& access=std::get<BitmaskSpec>(output.roots[0].spec());
        check(access.flags[0].position==3 && access.flags[1].position==4 && access.flags[2].position==1);
        const auto saved_mask=output.roots[0];
        check(idl.load_document({"local:model.idl","bitmask Bad { @position(32) Outside };"},
            options,budget,output)==Status::Malformed && output.roots[0].same_snapshot(saved_mask));
        check(idl.load_document({"local:model.idl","@bit_bound(64) bitmask Wide { @position(63) Flag };"},
            options,budget,output)==Status::Ok && output.roots.size()==1);
        check(std::get<BitmaskSpec>(output.roots[0].spec()).bound==64);
        check(idl.load_document({"local:model.idl",
            "const unsigned short Bits=4; @bit_bound(value=Bits<<4) bitmask Sized { @position(value=(Bits<<4)-1) Last };"},
            options,budget,output)==Status::Ok && output.roots.size()==1);
        const auto& sized=std::get<BitmaskSpec>(output.roots[0].spec());
        check(sized.bound==64 && sized.flags.front().position==63);
        const auto saved_sized=output.roots[0];
        check(idl.load_document({"local:model.idl","bitmask Bad { @position(-1) Outside };"},
            options,budget,output)==Status::Malformed && output.roots[0].same_snapshot(saved_sized));
        check(idl.load_document({"local:model.idl","@bit_bound(8) enum ShortEnum { @value(-3) Low, High };"},
            options,budget,output)==Status::Ok && std::get<EnumSpec>(output.roots[0].spec()).bound==8);
        // enum/bitmask native descriptor에 extensibility와 bit_bound를 함께 전달한다.
        check(idl.load_document({"local:model.idl",
            "@extensibility(FINAL) @bit_bound(8) enum FixedWidth { A }; @appendable bitmask Flags { Ready };"},
            options,budget,output)==Status::Ok && output.roots.size()==2);
        const auto& fixed=std::get<EnumSpec>(output.roots[0].spec());
        const auto& flags=std::get<BitmaskSpec>(output.roots[1].spec());
        check(fixed.ext==Extensibility::Final && fixed.bound==8 && flags.ext==Extensibility::Appendable);
        const auto saved_ext=output.roots[0];
        // IDL keywords remain reserved regardless of case.
        check(idl.load_document({"local:model.idl","enum Fixed { A };"},
            options,budget,output)==Status::Malformed && output.roots[0].same_snapshot(saved_ext));
        check(idl.load_document({"local:model.idl","@mutable enum Bad { A };"},
            options,budget,output)==Status::Malformed && output.roots[0].same_snapshot(saved_ext));
        check(idl.load_document({"local:model.idl","@mutable bitmask Bad { A };"},
            options,budget,output)==Status::Malformed && output.roots[0].same_snapshot(saved_ext));
        // enum name 정책의 bare/explicit false/omission을 별도 semantic setting으로 읽는다.
        check(idl.load_document({"local:model.idl",
            "@ignore_literal_names enum Checked { A }; @ignore_literal_names(value=FALSE) enum Strict { B }; "
            "enum Omitted { C };"},
            options,budget,output)==Status::Ok && output.roots.size()==3);
        const auto saved_name_policy=output.roots[0];
        const auto& policies=saved_name_policy.metadata()->parts().builtin;
        const auto bare=policies->enum_setting(saved_name_policy.node());
        const auto strict=policies->enum_setting(output.roots[1].node());
        check(bare.present() && !bare.argument() && bare.resolve(false,true) &&
            strict.present() && strict.argument()==false && !policies->enum_setting(output.roots[2].node()).present());
        check(idl.load_document({"local:model.idl","@ignore_literal_names bitmask Wrong { A };"},
            options,budget,output)==Status::Unsupported && output.roots[0].same_snapshot(saved_name_policy));
        check(idl.load_document({"local:model.idl","@ignore_literal_names @ignore_literal_names(FALSE) enum Wrong { A };"},
            options,budget,output)==Status::Malformed && output.roots[0].same_snapshot(saved_name_policy));
        // 실제 IDL 결과의 두 native projection에서만 이름을 무시한다.
        check(idl.load_document({"local:model.idl",
            "@ignore_literal_names @final enum Left { L }; @ignore_literal_names(TRUE) @final enum Right { R }; "
            "@ignore_literal_names(FALSE) @final enum StrictSide { S }; "
            "@ignore_literal_names @final enum OtherValue { @value(1) V };"},
            options,budget,output)==Status::Ok && output.roots.size()==4);
        OperationBudget compare_budget({100000,100000,64,1024*1024});
        WireSchema left,right,strict_side,other_value;
        check(NativeSchema::from_type(output.roots[0],compare_budget,left)==Status::Ok &&
            NativeSchema::from_type(output.roots[1],compare_budget,right)==Status::Ok &&
            NativeSchema::from_type(output.roots[2],compare_budget,strict_side)==Status::Ok &&
            NativeSchema::from_type(output.roots[3],compare_budget,other_value)==Status::Ok);
        WireAssignment comparison;
        check(WireAssignability::compare(left,right,compare_budget,comparison)==Status::Ok &&
            comparison.verdict==WireAssignmentVerdict::Assignable);
        check(WireAssignability::compare(right,left,compare_budget,comparison)==Status::Ok &&
            comparison.verdict==WireAssignmentVerdict::Assignable);
        check(WireAssignability::compare(left,strict_side,compare_budget,comparison)==Status::Ok &&
            comparison.verdict==WireAssignmentVerdict::Indeterminate);
        check(WireAssignability::compare(left,other_value,compare_budget,comparison)==Status::Ok &&
            comparison.verdict==WireAssignmentVerdict::NotAssignable);
        WireSchema forged;
        check(WireSchema::validate_graph(*left.nodes(),left.root(),compare_budget,forged)==Status::Malformed && !forged);
        // direct numeric descriptor spelling은 named prefix에서 분리한다.
        check(idl.load_document({"local:model.idl",
            "@bit_bound(value=8) enum Lexical { @value(value=-0x3) Low, High }; "
            "@bit_bound(8) bitmask OtherLexical { @position(value=0x3) On, @position(2+2) More };"},
            options,budget,output)==Status::Ok && output.roots.size()==2);
        const auto lex_enum=output.roots[0],lex_mask=output.roots[1];
        const auto& bound_occ=lex_enum.builtin_occurrences({lex_enum.node(),AnnotationSiteKind::Type,0});
        const auto& literal_occ=lex_enum.builtin_occurrences({lex_enum.node(),AnnotationSiteKind::EnumLiteral,0});
        const auto& flag_occ=lex_mask.builtin_occurrences({lex_mask.node(),AnnotationSiteKind::BitFlag,0});
        const auto& computed_occ=lex_mask.builtin_occurrences({lex_mask.node(),AnnotationSiteKind::BitFlag,1});
        check(bound_occ[0]->lexical && bound_occ[0]->lexical->at("value")=="8" &&
            literal_occ[0]->lexical && literal_occ[0]->lexical->at("value")=="-0x3" &&
            flag_occ[0]->lexical && flag_occ[0]->lexical->at("value")=="0x3" && !computed_occ[0]->lexical);
        const auto bounded_enum=output.roots[0];
        check(idl.load_document({"local:model.idl","@bit_bound(33) enum Oversize { A };"},
            options,budget,output)==Status::Malformed && output.roots[0].same_snapshot(bounded_enum));
        check(idl.load_document({"local:model.idl","@bit_bound(8) struct Wrong { long value; };"},
            options,budget,output)==Status::Unsupported && output.roots[0].same_snapshot(bounded_enum));
        check(idl.load_document({"local:model.idl",
            "enum Level { Low, High }; bitmask Perm { Read, Write }; "
            "bitset Bits { bitfield<1> good; bitfield<2>; bitfield<4, short> count; }; "
            "union EnumChoice switch (Level) { case High: long value; };"},
            options,budget,output)==Status::Ok && output.roots.size()==4);
        const auto& enumeration=std::get<EnumSpec>(output.roots[0].spec());
        const auto& mask=std::get<BitmaskSpec>(output.roots[1].spec());
        const auto& bits=std::get<BitsetSpec>(output.roots[2].spec());
        check(enumeration.literals[1].value==1 && mask.flags[1].position==1 &&
            bits.local_extent==7 && bits.fields[0].holder==Kind::Boolean && bits.fields[1].position==3);
        check(output.roots[3].arena()->select_union_branch(output.roots[3].node(),std::int64_t{1})==0);
        check(idl.load_document({"local:model.idl",
            "@mutable @autoid(SEQUENTIAL) struct Record { @id(9) long a; @id(2) long b; "
            "@key long c; @optional @try_construct(TRIM) string<8> label; };"},
            options,budget,output)==Status::Ok && output.roots.size()==1);
        const auto& annotated=std::get<StructSpec>(output.roots[0].spec());
        check(annotated.ext==AggregateExt::Mutable && annotated.members[0].id==9 &&
            annotated.members[1].id==2 && annotated.members[2].id==3 && annotated.members[2].key &&
            annotated.members[3].id==4 && annotated.members[3].optional &&
            annotated.members[3].try_construct==TryConstruct::Trim);
        // @id는 lexical UInt32 식과 기존 SEQUENTIAL predecessor/중복 검사를 함께 사용한다.
        check(idl.load_document({"local:model.idl",
            "module Ids { const unsigned long Start=7; }; "
            "@mutable struct ExplicitIds { @id(value=::Ids::Start+2) long a; @id(0x2) long b; long c; };"},
            options,budget,output)==Status::Ok && output.roots.size()==1);
        const auto explicit_ids=output.roots[0];
        const auto& id_members=std::get<StructSpec>(explicit_ids.spec()).members;
        const auto& id_occurrences=explicit_ids.builtin_occurrences({explicit_ids.node(),AnnotationSiteKind::StructMember,1});
        check(id_members[0].id==9 && id_members[1].id==2 && id_members[2].id==3 &&
            id_occurrences[0]->lexical && id_occurrences[0]->lexical->at("value")=="0x2");
        check(idl.load_document({"local:model.idl","@mutable struct Wrong { @id(1+1) long a; @id(2) long b; };"},
            options,budget,output)==Status::Malformed && output.roots[0].same_snapshot(explicit_ids));
        check(idl.load_document({"local:model.idl","@mutable struct Wrong { @id(value=0x0fffffff) long a; };"},
            options,budget,output)==Status::Malformed && output.roots[0].same_snapshot(explicit_ids));
        // @hashid의 escape는 원문 표기와 hash seed를 분리한다. 빈 명시값과 bare도 구분한다.
        check(idl.load_document({"local:model.idl",
            "@mutable struct HashIds { @hashid(value=\"a\\x62\") long escaped; "
            "@hashid(\"\") long empty; @hashid long implicit; };"},
            options,budget,output)==Status::Ok && output.roots.size()==1);
        const auto hash_ids=output.roots[0];
        const auto& hashed=std::get<StructSpec>(hash_ids.spec()).members;
        const auto& escaped_hash=hash_ids.builtin_occurrences({hash_ids.node(),AnnotationSiteKind::StructMember,0});
        const auto& empty_hash=hash_ids.builtin_occurrences({hash_ids.node(),AnnotationSiteKind::StructMember,1});
        const auto& bare_hash=hash_ids.builtin_occurrences({hash_ids.node(),AnnotationSiteKind::StructMember,2});
        check(hashed[0].id==hash_member_id("ab") && hashed[1].id==hash_member_id("empty") &&
            hashed[2].id==hash_member_id("implicit") && escaped_hash[0]->lexical &&
            escaped_hash[0]->lexical->at("value")=="a\\x62" && empty_hash[0]->lexical &&
            empty_hash[0]->lexical->at("value").empty() && bare_hash[0]->lexical && bare_hash[0]->lexical->empty());
        check(idl.load_document({"local:model.idl","@mutable struct Wrong { @hashid(\"\\0\") long x; };"},
            options,budget,output)==Status::Malformed && output.roots[0].same_snapshot(hash_ids));
        check(idl.load_document({"local:model.idl","typedef long Local;"},
            options,budget,output)==Status::Malformed && output.roots[0].same_snapshot(hash_ids));
        check(idl.load_document({"local:model.idl",
            "module M { typedef long Number; }; module M { module Inner { typedef Number LocalNumber; }; "
            "struct Packet { ::M :: Inner :: LocalNumber value; }; };"},options,budget,output)==Status::Ok &&
            output.roots.size()==3);
        const auto& scoped_alias=std::get<AliasSpec>(output.roots[1].spec());
        const auto& scoped_struct=std::get<StructSpec>(output.roots[2].spec());
        check(scoped_alias.name=="M::Inner::LocalNumber" && scoped_alias.base==output.roots[0].node() &&
            scoped_struct.name=="M::Packet" && scoped_struct.members[0].type==output.roots[1].node() &&
            output.roots[0].arena()==output.roots[2].arena());
        // module 기본값 상속, bare/explicit false, 재개방과 잘못된 적용 site를 분리한다.
        check(idl.load_document({"local:model.idl",
            "@default_nested module M { module Inner { struct A { long value; }; }; "
            "@default_nested(FALSE) module Other { struct B { long value; }; }; }; "
            "module M { @nested(FALSE) struct C { long value; }; struct D { long value; }; };"},
            options,budget,output)==Status::Ok && output.roots.size()==4);
        check(std::get<StructSpec>(output.roots[0].spec()).nested &&
            !std::get<StructSpec>(output.roots[1].spec()).nested &&
            !std::get<StructSpec>(output.roots[2].spec()).nested &&
            std::get<StructSpec>(output.roots[3].spec()).nested);
        const auto saved_module_defaults=output.roots[0];
        check(idl.load_document({"local:model.idl",
            "@default_nested module M { struct A { long x; }; }; "
            "@default_nested(FALSE) module M { struct B { long x; }; };"},
            options,budget,output)==Status::Malformed && output.roots[0].same_snapshot(saved_module_defaults));
        check(idl.load_document({"local:model.idl","@default_nested struct Wrong { long x; };"},
            options,budget,output)==Status::Unsupported && output.roots[0].same_snapshot(saved_module_defaults));
        check(idl.load_document({"local:model.idl",
            "module M { const long A = 1 << 2; const long B = A + 2; typedef string<B> Label; }; "
            "typedef sequence<long, ::M :: A> Items;"},options,budget,output)==Status::Ok && output.roots.size()==2);
        const auto& label=std::get<AliasSpec>(output.roots[0].spec());
        const auto& items=std::get<AliasSpec>(output.roots[1].spec());
        check(std::get<StringSpec>(output.roots[0].arena()->at(label.base)).bound==6 &&
            std::get<SequenceSpec>(output.roots[1].arena()->at(items.base)).bound==4);
        check(idl.load_document({"local:bounds.idl",
            "const long N=2; typedef sequence<string<N+1>,(N<<1)> Rows[N*3];"},
            options,budget,output)==Status::Ok && output.roots.size()==1);
        check(idl.load_document({"local:labels.idl",
            "const long K=2; union U switch(short) { case K*2: long n; default: long v; };"},
            options,budget,output)==Status::Ok && output.roots.size()==1);
        const auto saved_rows=output.roots.front();
        check(idl.load_document({"local:labels.idl",
            "union U switch(short) { case 1+1: long n; case 2: long v; };"},
            options,budget,output)==Status::Malformed && output.roots.front().same_snapshot(saved_rows));
        check(idl.load_document({"local:bounds.idl","typedef long Bad[2-2];"},
            options,budget,output)==Status::Malformed && output.roots.front().same_snapshot(saved_rows));
        struct Includes final : TypeSourceResolver {
            unsigned calls=0;
            Status resolve(const ParserSourceRequest& request,OperationBudget&,ParserSourceText& out) noexcept override {
                ++calls;
                try{
                    if(request.kind==SourceRequestKind::IdlQuotedInclude && request.reference=="base.idl" &&
                       request.referring_uri=="local:model.idl" && request.max_bytes>=19){
                        out={"local:base.idl","typedef long Base;"};return Status::Ok;
                    }
                    if(request.kind==SourceRequestKind::IdlAngleInclude && request.reference=="cycle.idl"){
                        out={"local:model.idl","typedef long Other;"};return Status::Ok;
                    }
                    return Status::NotFound;
                }catch(...){return Status::NoMemory;}
            }
        };
        auto resolver=std::make_shared<Includes>();
        TypeParser included(resolver,std::make_shared<IdlTypeParser>(),{});
        options.idl_input=IdlInputForm::RestrictedIncludes;
        options.limits.include_count=2;options.limits.include_depth=1;
        check(included.load_document({"local:model.idl","  /* before */ #include \"base.idl\"\r\n typedef Base Name;"},
            options,budget,output)==Status::Ok && output.roots.size()==2 &&
            std::get<AliasSpec>(output.roots[1].spec()).base==output.roots[0].node());
        const auto included_base=output.roots[0];
        const auto calls=resolver->calls;
        check(included.load_document({"local:model.idl","typedef long Before; #include \"base.idl\"\n"},
            options,budget,output)==Status::Malformed && resolver->calls==calls &&
            output.roots[0].same_snapshot(included_base));
        check(included.load_document({"local:model.idl","#include <cycle.idl>\n"},
            options,budget,output)==Status::Malformed && output.roots[0].same_snapshot(included_base));
        options.idl_input=IdlInputForm::Preprocessed;
        check(idl.load_document({"local:model.idl",
            "module M { struct Node; typedef sequence<Node> Nodes; }; "
            "module M { struct Node { Nodes children; }; };"},options,budget,output)==Status::Ok &&
            output.roots.size()==2);
        const auto& alias_to_nodes=std::get<AliasSpec>(output.roots[0].spec());
        const auto& node=std::get<StructSpec>(output.roots[1].spec());
        check(std::get<SequenceSpec>(output.roots[0].arena()->at(alias_to_nodes.base)).element==output.roots[1].node() &&
             node.members[0].type==output.roots[0].node());
        const auto saved=output.roots[0];
        check(idl.load_document({"local:model.idl","struct Unresolved; typedef long Number;"},
            options,budget,output)==Status::Malformed && output.roots[0].same_snapshot(saved));
        check(idl.load_document({"local:model.idl","struct Cycle { Cycle value; };"},
            options,budget,output)==Status::Malformed && output.roots[0].same_snapshot(saved));
        check(idl.load_document({"local:model.idl","const short Bad = 32768; typedef long X;"},
            options,budget,output)==Status::Malformed && output.roots[0].same_snapshot(saved));
        check(idl.load_document({"local:model.idl","struct Bad { @id(1) @id(2) long x; };"},
            options,budget,output)==Status::Malformed && output.roots[0].same_snapshot(saved));
        check(idl.load_document({"local:model.idl","typedef sequence<long,0> Invalid;"},
            options,budget,output)==Status::Malformed && output.roots[0].same_snapshot(saved));
        check(idl.load_document({"local:model.idl","typedef long Broken"},options,budget,output)==Status::Malformed &&
            output.roots[0].same_snapshot(saved));
    }
    check(TypeDescriptorView(TypeView(first).get_member(2)->get_type()).element_type().same_node(first));
    // root 순서와 반복을 유지하면서 상호 참조하는 노드를 한 arena에 발행한다.
    std::vector<TypeRef> roots{first};
    graph.build_many({seq,root,seq,p},roots);
    check(roots.size()==4 && binding_kind(roots[0].spec())==Kind::Sequence);
    check(binding_kind(roots[1].spec())==Kind::Structure && binding_kind(roots[3].spec())==Kind::Int32);
    check(roots[0].arena()->size()==3 && roots[1].arena()==roots[3].arena());
    check(roots[0].same_snapshot(roots[2]));
    check(TypeDescriptorView(roots[0]).element_type().same_snapshot(roots[1]));
    check(TypeView(roots[1]).get_member(1)->get_type().same_snapshot(roots[3]));
    check(TypeView(roots[1]).get_member(2)->get_type().same_snapshot(roots[0]));

    // 빈 입력, 다른 owner 및 미정의 root는 기존 결과를 건드리지 않는다.
    const auto saved=roots;
    rejects<std::invalid_argument>([&] {graph.build_many({},roots);});
    rejects<std::invalid_argument>([&] {graph.build_many({root,foreign.reserve_type()},roots);});
    rejects<std::logic_error>([&] {graph.build_many({seq,unresolved},roots);});
    check(roots.size()==saved.size());
    for (std::size_t i=0;i<roots.size();++i) check(roots[i].same_snapshot(saved[i]));

    graph.add_member(root,StructMember{3,"extra",graph.local_id(p)},p);
    check(TypeView(first).get_member_count()==2 && TypeView(graph.build(root)).get_member_count()==3);
    TypeGraphDraft recursive_copy(limits);
    auto recursive=recursive_copy.import_type(first);
    const auto recursive_root=recursive_copy.build(recursive);
    check(recursive_root.arena()->size()==3);
    check(TypeDescriptorView(TypeView(recursive_root).get_member(2)->get_type()).element_type().same_node(recursive_root));
    TypeArenaBuilder src(limits);
    const auto prim=src.reserve_node(),alias=src.reserve_node(),sample=src.reserve_node(),param=src.reserve_node(),unused=src.reserve_node();
    src.define_node(prim,PrimitiveSpec{Kind::Int32});
    src.define_node(alias,AliasSpec{"Number",prim});
    src.define_node(sample,StructSpec{"Sample",ext,{},{{7,"value",alias}}});
    src.define_node(param,StringSpec{Kind::String8,128});
    src.define_node(unused,PrimitiveSpec{Kind::Boolean});
    auto a=src.freeze();
    auto decl=std::make_shared<const AnnotationDeclaration>(a,"Tag",std::vector<AnnotationParameter>{{"text",param,AnnotationValue{std::string("default text")}}});
    AnnotationAttachmentBuilder custom(a);
    custom.add_custom({sample,AnnotationSiteKind::Type},decl,{{0,AnnotationValue{std::string("overridden annotation text")}}});
    custom.add_custom({sample,AnnotationSiteKind::StructMember,0},decl);
    // Foreign declaration parameter NodeIds must never be interpreted in a.
    TypeArenaBuilder other(limits);auto boolean=other.reserve_node();
    other.define_node(boolean,PrimitiveSpec{Kind::Boolean});
    auto foreign_decl=std::make_shared<const AnnotationDeclaration>(other.freeze(),"Foreign",std::vector<AnnotationParameter>{{"flag",boolean,{}}});
    custom.add_custom({sample,AnnotationSiteKind::Type},foreign_decl,{{0,true}});
    MemberDefaultBuilder defaults(a);defaults.add_alias(alias,std::int64_t{8});defaults.add({sample,0},std::int64_t{9});
    NumericRangeBuilder ranges(a);ranges.add_alias(alias,{AnnotationValue{std::int64_t{0}},AnnotationValue{std::int64_t{20}}});
    ranges.add_member({sample,0},{AnnotationValue{std::int64_t{5}},AnnotationValue{std::int64_t{15}}});
    TypeUsageBuilder usage(a);usage.add(sample,{{},{all_representations,4u}});
    BuiltinTextBuilder text;text.set_unit("m");
    BuiltinSiteBuilder builtin(a);builtin.add_text({sample,AnnotationSiteKind::StructMember,0},text.freeze());
    const auto metadata=std::make_shared<const DeclarationMetadata>(a,DeclarationMetadataParts{custom.freeze(),defaults.freeze(),ranges.freeze(),usage.freeze(),builtin.freeze()});
    TypeRef original(a,sample,metadata);
    {
        TypeGraphDraft bounded(limits);
        std::size_t remaining=1;
        bool exhausted=false;
        try{(void)bounded.import_type_with_budget(original,remaining);}
        catch(const ValidationStepsExceeded&){exhausted=true;}
        check(exhausted && bounded.size()==0 && remaining==0);
        remaining=limits.validation_steps;
        const auto imported=bounded.import_type_with_budget(original,remaining);
        check(bounded.size()==7 && remaining<limits.validation_steps);
        check(same_resolved_declaration(original,bounded.build(imported)));
    }
    TypeGraphDraft copies(limits);
    auto imported=copies.import_type(original);
    check(copies.size()==7 && copies.local_id(copies.import_type(original))==copies.local_id(imported));
    const auto copied=copies.build(imported);
    check(copied.arena()->size()==7 && !copied.same_node(original));
    // 명시 root와 구조체가 참조하는 alias는 metadata remap도 공유한다.
    const auto imported_alias=copies.import_type(original.related(alias));
    copies.build_many({imported_alias,imported},roots);
    check(roots.size()==2 && roots[0].metadata() && roots[0].metadata()==roots[1].metadata());
    check(TypeView(roots[1]).get_member(7)->get_type().same_snapshot(roots[0]));
    const auto alias_default=roots[0].metadata()->parts().defaults->lookup_alias(roots[0].node());
    check(std::get<std::int64_t>(*alias_default.value)==8);
    auto view=TypeView(copied);auto member=view.get_member(7).value();
    const auto& applications=view.custom_annotations();
    const auto& member_apps=member.custom_annotations();
    check(applications.size()==2 && member_apps.size()==1);
    check(applications[0].declaration==member_apps[0].declaration);
    check(applications[0].declaration->arena()==copied.arena());
    check(applications[0].declaration->annotation_node() && applications[1].declaration->annotation_node());
    check(view.custom_annotation(0)->type_ref().same_node(member.custom_annotation(0)->type_ref()));
    check(TypeView(view.custom_annotation(1)->type_ref()).get_kind()==Kind::Annotation);
    const auto live=copies.custom_annotation_handles(imported,AnnotationSiteKind::Type,0);
    check(live.size()==2 && live[0].schema && live[1].schema);
    check(same_resolved_declaration(original,copied) && same_resolved_declaration(copied,original));
    check(std::get<std::string>(applications[0].values[0])=="overridden annotation text");
    check(std::get<std::string>(member_apps[0].values[0])=="default text");
    check(std::get<std::string>(*applications[0].declaration->parameters()[0].default_value)=="default text");
    const auto& foreign_param=copied.arena()->at(applications[1].declaration->parameters()[0].type);
    check(applications[1].declaration->arena()==copied.arena() && binding_kind(foreign_param)==Kind::Boolean);
    check(std::get<bool>(applications[1].values[0]));
    const auto sidecars=copied.metadata();
    check(sidecars && std::get<std::int64_t>(*member.default_selection().value)==9);
    check(std::get<std::int64_t>(*sidecars->parts().defaults->lookup_alias(member.get_type().node()).value)==8);
    check(sidecars->parts().ranges->contains({copied.node(),0},std::int64_t{10}));
    check(!sidecars->parts().ranges->contains({copied.node(),0},std::int64_t{19}));
    check(view.get_descriptor().usage().representations.effective()==4u);
    check(sidecars->parts().builtin->text_at({copied.node(),AnnotationSiteKind::StructMember,0})->unit()=="m");
    // Removing a root occurrence preserves unrelated metadata and the
    // original recursive root, not a detached copy of its member graph.
    auto annotated=TypeBuilderFactoryCore::create_type_copy(original,limits);
    annotated->apply_builtin_occurrence(AnnotationSiteKind::Type,0,
        std::make_shared<const BuiltinOccurrence>("final",AnnotationLexicalValues{}),[]{});
    const auto annotated_source=annotated->build().model_type();
    const auto unannotated=TypeGraphDraft::without_aggregate_annotation(annotated_source,"final",limits);
    check(std::get<StructSpec>(unannotated.spec()).ext==AggregateExt::Appendable);
    check(std::get<StructSpec>(annotated_source.spec()).ext==AggregateExt::Final);
    check(unannotated.builtin_occurrences({unannotated.node(),AnnotationSiteKind::Type,0}).empty() && annotated_source.builtin_occurrences({annotated_source.node(),AnnotationSiteKind::Type,0}).size()==1);
    const auto retained_member=TypeView(unannotated).get_member(7).value();
    check(retained_member.custom_annotations().size()==1 && unannotated.custom_annotations({unannotated.node(),AnnotationSiteKind::Type,0}).size()==2);
    check(std::get<std::int64_t>(*retained_member.default_selection().value)==9);
    check(unannotated.metadata()->parts().ranges->contains({unannotated.node(),0},std::int64_t{10}));
    check(retained_member.builtin_text()->unit()=="m" && TypeView(unannotated).get_descriptor().usage().representations.effective()==4u);
    rejects<std::invalid_argument>([&]{(void)TypeGraphDraft::without_aggregate_annotation(unannotated,"final",limits);});
    rejects<std::invalid_argument>([&]{(void)TypeGraphDraft::without_aggregate_annotation(annotated_source,"key",limits);});
    auto stale=TypeBuilderFactoryCore::create_type_copy(unannotated,limits);
    stale->apply_builtin_occurrence(AnnotationSiteKind::Type,0,
        std::make_shared<const BuiltinOccurrence>("final",AnnotationLexicalValues{}),[]{});
    const auto stale_root=stale->build().model_type();
    rejects<std::invalid_argument>([&]{(void)TypeGraphDraft::without_aggregate_annotation(stale_root,"final",limits);});
    auto recursive_annotated=TypeBuilderFactoryCore::create_type_copy(first,limits);
    recursive_annotated->apply_builtin_occurrence(AnnotationSiteKind::Type,0,
        std::make_shared<const BuiltinOccurrence>("final",AnnotationLexicalValues{}),[]{});
    const auto recursive_source=recursive_annotated->build().model_type();
    const auto recursive_unannotated=TypeGraphDraft::without_aggregate_annotation(recursive_source,"final",limits);
    check(TypeDescriptorView(TypeView(recursive_unannotated).get_member(2)->get_type()).element_type().same_node(recursive_unannotated));
    check(std::get<StructSpec>(recursive_unannotated.spec()).ext==AggregateExt::Appendable);
    auto b=TypeBuilderFactoryCore::create_type_copy(original,limits);
    auto t=b->import_type(original.related(prim));
    b->add_member(StructMember{8,"extra",b->local_id(t)},t);
    auto extended=b->build();check(extended.get_member_count()==2);
    b->add_member(StructMember{7,"duplicate",b->local_id(t)},t);
    rejects<std::invalid_argument>([&]{b->build();});
    b->remove_last_member();check(b->build().get_member_count()==2);
    b->remove_last_member();rejects<std::logic_error>([&]{b->remove_last_member();});
    check(b->build().get_member_count()==1);
    auto extended_member=extended.get_member(7).value();check(extended_member.custom_annotations().size()==1);
    // Functional removal must preserve every surviving source-site projection,
    // without importing a schema or dependency used solely by the removed member.
    auto removal=TypeBuilderFactoryCore::create_type_copy(original,limits);
    const auto extra_type=TypeBuilderFactoryCore::get_primitive_type(Kind::Int16,limits);
    removal->insert_aggregate_member(0,StructMember{21,"discarded",0},extra_type,std::int64_t{3});
    const auto removed_only=std::make_shared<const AnnotationDeclaration>(other.freeze(),"RemovedOnly",
        std::vector<AnnotationParameter>{{"flag",boolean,{}}});
    removal->apply_annotation_to_member(AnnotationSiteKind::StructMember,0,removed_only,{{0,true}});
    removal->set_member_range(0,NumericRange{std::int64_t{1},std::int64_t{4}});
    BuiltinTextBuilder erased_text;erased_text.set_unit("erased");
    removal->set_builtin_text(AnnotationSiteKind::StructMember,0,erased_text.freeze());
    const auto retained_occurrence=std::make_shared<const BuiltinOccurrence>("unit",AnnotationLexicalValues{{"value","m"}});
    removal->apply_builtin_occurrence(AnnotationSiteKind::StructMember,1,retained_occurrence,[]{});
    const auto erased_occurrence=std::make_shared<const BuiltinOccurrence>("unit",AnnotationLexicalValues{{"value","erased"}});
    removal->apply_builtin_occurrence(AnnotationSiteKind::StructMember,0,erased_occurrence,[]{});
    const auto with_removed=removal->build().model_type();
    // Replace the existing override without changing the published snapshot.
    removal->set_member_range(0,NumericRange{std::int64_t{2},std::int64_t{3}});
    const auto replaced_range=removal->build().model_type();
    check(replaced_range.metadata()->parts().ranges->contains({replaced_range.node(),0},std::int64_t{3}));
    check(!replaced_range.metadata()->parts().ranges->contains({replaced_range.node(),0},std::int64_t{1}));
    check(with_removed.metadata()->parts().ranges->contains({with_removed.node(),0},std::int64_t{1}));
    const auto filtered=TypeGraphDraft::without_aggregate_member(with_removed,0,limits);
    const auto retained=TypeView(filtered).get_member(7).value();
    check(retained.site().index==0 && retained.index()==0 && retained.get_name()=="value");
    check(retained.custom_annotations().size()==1 && retained.custom_annotations()[0].declaration->name()=="Tag");
    check(retained.builtin_occurrences().size()==1 && retained.builtin_occurrences()[0]->lexical->at("value")=="m");
    check(retained.builtin_text()->unit()=="m" && std::get<std::int64_t>(*retained.default_selection().value)==9);
    check(filtered.metadata()->parts().ranges->contains({filtered.node(),0},std::int64_t{10}));
    check(!filtered.metadata()->parts().ranges->contains({filtered.node(),0},std::int64_t{19}));
    check(filtered.arena()->size()==copied.arena()->size() && TypeView(filtered).get_member_count()==1);
    check(TypeView(with_removed).get_member_count()==2 && TypeView(with_removed).get_member(21)->get_name()=="discarded");
    const auto without_tail=TypeGraphDraft::without_aggregate_member(with_removed,1,limits);
    const auto only=TypeView(without_tail).get_member(21).value();
    check(only.custom_annotations().size()==1 && only.custom_annotations()[0].declaration->name()=="RemovedOnly");
    check(only.builtin_text()->unit()=="erased" && std::get<std::int64_t>(*only.default_selection().value)==3);
    check(only.builtin_occurrences().size()==1 && only.builtin_occurrences()[0]->lexical->at("value")=="erased");
    const auto empty_record=TypeGraphDraft::without_aggregate_member(filtered,0,limits);
    const TypeView empty_view(empty_record);
    check(empty_view.get_member_count()==0 && empty_view.custom_annotations().size()==2);
    rejects<std::out_of_range>([&]{(void)TypeGraphDraft::without_aggregate_member(filtered,1,limits);});
    rejects<std::invalid_argument>([&]{(void)TypeGraphDraft::without_aggregate_member(extra_type,0,limits);});
    rejects<std::length_error>([&]{(void)TypeGraphDraft::without_aggregate_member(with_removed,0,{{1,1},10000});});
    const auto recursive_removed=TypeGraphDraft::without_aggregate_member(first,0,limits);
    const auto recursive_child=TypeView(recursive_removed).get_member(2).value();
    check(TypeDescriptorView(recursive_child.get_type()).element_type().same_node(recursive_removed));
    check(TypeView(recursive_removed).get_member_count()==1 && TypeView(first).get_member_count()==2);
    TypeBuilderCore derived_builder(limits);
    const auto base_id=derived_builder.import_type(original),field_id=derived_builder.import_type(extra_type);
    derived_builder.define_type(StructSpec{"Derived",ext,derived_builder.local_id(base_id),
        {{21,"local",derived_builder.local_id(field_id)}}},{base_id,field_id});
    const auto derived_source=derived_builder.build().model_type();
    const auto derived_filtered=TypeGraphDraft::without_aggregate_member(derived_source,0,limits);
    const auto base_before=derived_source.related(*std::get<StructSpec>(derived_source.spec()).base);
    const auto base_after=derived_filtered.related(*std::get<StructSpec>(derived_filtered.spec()).base);
    check(same_resolved_declaration(base_before,base_after) && TypeView(derived_filtered).get_member_count()==1);
    check(TypeView(derived_source).get_member_count()==2);
    auto scalar=TypeBuilderFactoryCore::get_primitive_type(Kind::Int32,limits);
    auto seq_type=TypeBuilderFactoryCore::create_sequence_type(original,8,limits);
    check(TypeDescriptorView(seq_type).element_type().metadata()!=nullptr);
    auto native=TypeBuilderFactoryCore::create_type(limits);
    auto disc=native->import_type(scalar);
    native->define_type(UnionSpec{"Choice",ext,native->local_id(disc),{}},{disc});
    rejects<std::invalid_argument>([&]{native->build();});
    native->add_member(UnionBranch{1,"one",native->local_id(disc),{{std::int64_t{1}}}},disc);
    check(native->build().get_member(1).has_value());
    native->add_member(UnionBranch{2,"two",native->local_id(disc),{{std::int64_t{2}}}},disc);
    const auto union_source=native->build().model_type();
    const auto union_removed=TypeGraphDraft::without_aggregate_member(union_source,0,limits);
    check(std::get<UnionSpec>(union_removed.spec()).branches.size()==1);
    check(TypeView(union_removed).get_member(2)->get_name()=="two");
    rejects<std::invalid_argument>([&]{(void)TypeGraphDraft::without_aggregate_member(union_removed,0,limits);});
    check(std::get<UnionSpec>(union_source.spec()).branches.size()==2);
    auto map_type=TypeBuilderFactoryCore::create_map_type(scalar,scalar,3,limits);
    check(map_type.arena()->size()==2);
    check(TypeBuilderFactoryCore::create_array_type(scalar,{2,3},limits).arena()->size()==2);
    auto bits=TypeBuilderFactoryCore::create_bitmask_type("Flags",8,Extensibility::Final,{{"Flag",1}},limits);
    check(binding_kind(bits.spec())==Kind::Bitmask);
    auto wide=TypeBuilderFactoryCore::create_wstring_type(16,limits);check(binding_kind(wide.spec())==Kind::String16);
    TypeGraphDraft small({{2,8},10000});auto keep=small.reserve_type();small.define_type(keep,PrimitiveSpec{Kind::Boolean});
    rejects<std::length_error>([&]{small.import_type(original);});
    check(small.size()==1 && TypeView(small.build(keep)).get_kind()==Kind::Boolean);
    TypeGraphDraft bad(limits);auto x=bad.reserve_type(),y=bad.reserve_type();
    bad.define_type(x,AliasSpec{"X",bad.local_id(y)},{y});bad.define_type(y,AliasSpec{"Y",bad.local_id(x)},{x});
    rejects<std::invalid_argument>([&]{bad.build(x);});
    bad.replace_type(y,PrimitiveSpec{Kind::UInt32});
    check(TypeView(bad.build(x).resolve_alias()).get_kind()==Kind::UInt32);
    // Equal source NodeId in a different metadata snapshot is not identical.
    TypeGraphDraft snapshots(limits);
    auto with_metadata=snapshots.import_type(original.related(prim));
    auto without_metadata=snapshots.import_type(TypeRef(a,prim));
    check(snapshots.local_id(with_metadata)!=snapshots.local_id(without_metadata));
}
