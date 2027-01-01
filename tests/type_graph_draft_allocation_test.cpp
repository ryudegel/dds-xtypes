// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/TypeBuilderCore.hpp>
#include "allocation_failure_fixture.hpp"
using namespace dds::xtypes::detail;
int main() {
    const ArenaLimits limits{{8,16},1000};
    TypeArenaBuilder arena(limits);auto p=arena.reserve_node(),s=arena.reserve_node();
    arena.define_node(p,PrimitiveSpec{Kind::Int32});
    arena.define_node(s,StructSpec{"Sample",AggregateExt::Final,{},{{1,"value",p}}});
    auto a=arena.freeze();MemberDefaultBuilder defaults(a);defaults.add({s,0},std::int64_t{42});
    auto m=std::make_shared<const DeclarationMetadata>(a,DeclarationMetadataParts{{},defaults.freeze(),{},{}});
    const TypeRef source(a,s,m);
    const auto imports=sweep([&](std::size_t n){
        TypeGraphDraft graph(limits);auto keep=graph.reserve_type();graph.define_type(keep,PrimitiveSpec{Kind::Boolean});
        TypeGraphDraft::Id imported;
        const bool failed=fail_at(n,[&]{imported=graph.import_type(source);});
        if (failed) {check(graph.size()==1);imported=graph.import_type(source);}
        check(graph.size()==3 && graph.build(imported).metadata()->parts().defaults!=nullptr);
        check(graph.local_id(keep)==0);return failed;
    });
    const auto builds=sweep([&](std::size_t n){
        TypeGraphDraft graph(limits);auto imported=graph.import_type(source);TypeRef output;
        const bool failed=fail_at(n,[&]{output=graph.build(imported);});
        if (failed) {check(!output);output=graph.build(imported);}
        check(graph.size()==2 && std::get<std::int64_t>(*output.metadata()->parts().defaults->lookup({output.node(),0}).value)==42);
        return failed;
    });
    // 다중 root 경로에서 어떤 배치 할당이 실패해도 기존 출력과 draft를 보존한다.
    const auto root_batches=sweep([&](std::size_t n) {
        TypeGraphDraft graph(limits);
        const auto imported=graph.import_type(source);
        const auto primitive=graph.import_type(source.related(p));
        const std::vector<TypeGraphDraft::Id> roots{primitive,imported,primitive};
        std::vector<TypeRef> output{source};
        const bool failed=fail_at(n,[&] {graph.build_many(roots,output);});
        check(graph.size()==2);
        if (failed) {
            check(output.size()==1 && output[0].same_snapshot(source));
            graph.build_many(roots,output);
        }
        check(output.size()==3 && output[0].same_snapshot(output[2]));
        check(TypeView(output[1]).get_member(1)->get_type().same_snapshot(output[0]));
        check(std::get<std::int64_t>(*output[1].metadata()->parts().defaults->lookup({output[1].node(),0}).value)==42);
        return failed;
    });
    // COMMON publication shares the root union, never publishes partial
    // output and reports terminal failures without allocating diagnostics.
    {
        TypeGraphDraft graph(limits),foreign(limits);
        const auto imported=graph.import_type(source);
        const auto primitive=graph.import_type(source.related(p));
        const auto unresolved=graph.reserve_type();
        const auto other=foreign.reserve_type();
        foreign.define_type(other,PrimitiveSpec{Kind::Int32});
        const std::vector<TypeGraphDraft::Id> roots{primitive,imported,primitive};
        std::vector<TypeRef> output{source};
        const auto denied=[&](Limits allowance) {
            ErrorContext error{};
            OperationBudget budget(allowance,{&error});
            check(publish_draft(graph,roots,budget,output)==Status::BudgetExceeded);
            check(output.size()==1 && output[0].same_snapshot(source));
            check(error.code==Status::BudgetExceeded && error.stage==ErrorStage::Publication);
        };
        denied({0,1000,8,65536});
        denied({1000,0,8,65536});
        denied({1000,1000,8,0});
        // Root charge succeeds; a later closure charge fails. No refund.
        ErrorContext late_error{};
        OperationBudget late({1000,roots.size(),8,65536},{&late_error});
        check(publish_draft(graph,roots,late,output)==Status::BudgetExceeded);
        check(late.remaining().items==0 && late.remaining().steps<1000);
        check(output.size()==1 && output[0].same_snapshot(source));
        check(late_error.code==Status::BudgetExceeded);
        OperationBudget work({1000,1000,8,65536});
        check(publish_draft(graph,{},work,output)==Status::InvalidArgument);
        check(publish_draft(graph,{other},work,output)==Status::InvalidArgument);
        check(publish_draft(graph,{unresolved},work,output)==Status::Precondition);
        check(output.size()==1 && output[0].same_snapshot(source));
        check(publish_draft(graph,roots,work,output)==Status::Ok);
        check(output.size()==3 && output[0].same_snapshot(output[2]));
        check(TypeView(output[1]).get_member(1)->get_type().same_snapshot(output[0]));
        check(std::get<std::int64_t>(*output[1].metadata()->parts().defaults->lookup({output[1].node(),0}).value)==42);
        const auto remaining=work.remaining();
        check(remaining.steps<1000 && remaining.items<1000 && remaining.bytes<65536 && remaining.depth==8);
        check(graph.size()==3);
    }
    // Every shared step failure, including freeze/metadata validation, has
    // caller-budget status when the caller is the limiting counter.
    {
        TypeGraphDraft graph(limits);
        const auto root=graph.import_type(source);
        const std::vector<TypeGraphDraft::Id> roots{root};
        OperationBudget ample({1000,1000,8,65536});
        std::vector<TypeRef> output;
        check(publish_draft(graph,roots,ample,output)==Status::Ok);
        const auto needed=1000-ample.remaining().steps;
        check(needed>0 && needed<1000);
        for (std::size_t n=0;n<needed;++n) {
            std::vector<TypeRef> candidate{source};
            ErrorContext error{};
            OperationBudget short_work({n,1000,8,65536},{&error});
            check(publish_draft(graph,roots,short_work,candidate)==Status::BudgetExceeded);
            check(error.code==Status::BudgetExceeded && error.stage==ErrorStage::Publication);
            check(candidate.size()==1 && candidate[0].same_snapshot(source));
        }
        auto tight=limits;tight.validation_steps=1;
        TypeGraphDraft bounded(tight);
        const auto scalar=bounded.reserve_type();
        bounded.define_type(scalar,PrimitiveSpec{Kind::Int32});
        OperationBudget caller({1000,1000,8,65536});
        std::vector<TypeRef> candidate{source};
        check(publish_draft(bounded,{scalar},caller,candidate)==Status::LimitExceeded);
        check(candidate.size()==1 && candidate[0].same_snapshot(source));
        // Both counters insufficient: the stricter local cap wins; ties use caller.
        OperationBudget both({2,1000,8,65536});
        check(publish_draft(bounded,{scalar,scalar,scalar},both,candidate)==Status::LimitExceeded);
        OperationBudget tie({1,1000,8,65536});
        check(publish_draft(bounded,{scalar,scalar},tie,candidate)==Status::BudgetExceeded);
        check(candidate.size()==1 && candidate[0].same_snapshot(source));
    }
    // The exact successful logical item/byte admission threshold is
    // deterministic for a given ABI and draft; one less must not publish.
    {
        TypeGraphDraft graph(limits);
        const auto root=graph.import_type(source);
        const std::vector<TypeGraphDraft::Id> roots{root};
        std::vector<TypeRef> result;
        OperationBudget ample({1000,1000,8,65536});
        check(publish_draft(graph,roots,ample,result)==Status::Ok);
        const auto used_items=1000-ample.remaining().items;
        const auto used_bytes=65536-ample.remaining().bytes;
        check(used_items>0 && used_bytes>0);
        for (const auto allowance:{Limits{1000,used_items-1,8,65536},Limits{1000,1000,8,used_bytes-1}}) {
            std::vector<TypeRef> candidate{source};
            OperationBudget denied(allowance);
            check(publish_draft(graph,roots,denied,candidate)==Status::BudgetExceeded);
            check(candidate.size()==1 && candidate[0].same_snapshot(source));
        }
        OperationBudget exact({1000,used_items,8,used_bytes});
        check(publish_draft(graph,roots,exact,result)==Status::Ok);
        check(exact.remaining().items==0 && exact.remaining().bytes==0);
        check(std::get<std::int64_t>(*result[0].metadata()->parts().defaults->lookup({result[0].node(),0}).value)==42);
    }
    const auto common_publications=sweep([&](std::size_t n) {
        TypeGraphDraft graph(limits);
        const auto imported=graph.import_type(source);
        const auto primitive=graph.import_type(source.related(p));
        const std::vector<TypeGraphDraft::Id> roots{primitive,imported,primitive};
        std::vector<TypeRef> output{source};
        ErrorContext error{};
        OperationBudget work({1000,1000,8,65536},{&error});
        Status status=Status::Error;
        { FailAllocation failure(n);status=publish_draft(graph,roots,work,output); }
        check(status==Status::Ok || status==Status::NoMemory);
        check(graph.size()==2);
        if (status==Status::NoMemory) {
            check(error.code==Status::NoMemory && error.stage==ErrorStage::Publication);
            check(output.size()==1 && output[0].same_snapshot(source));
            OperationBudget retry({1000,1000,8,65536});
            check(publish_draft(graph,roots,retry,output)==Status::Ok);
        }
        check(output.size()==3 && output[0].same_snapshot(output[2]));
        check(TypeView(output[1]).get_member(1)->get_type().same_snapshot(output[0]));
        return status==Status::NoMemory;
    });
    std::cout<<"COMMON publication allocation positions: "<<common_publications<<'\n';
    // Allocation failures inside noexcept Status adapters must preserve the
    // previous draft policy and caller-owned view output.
    const std::optional<std::string> long_name=std::string(48,'N');
    using Requirement=CollectionIdentityRequirement;
    const auto identity_edits=sweep([&](std::size_t n) {
        TypeGraphDraft graph(limits);
        const auto scalar=graph.reserve_type(),seq=graph.reserve_type();
        graph.define_type(scalar,PrimitiveSpec{Kind::Int32});
        graph.define_type(seq,SequenceSpec{graph.local_id(scalar),4},{scalar});
        OperationBudget work({1000,1000,8,4096});
        check(set_collection_identity(graph,seq,std::nullopt,Requirement::RequireTypeObject,work)==Status::Ok);
        Status status=Status::Error;
        { FailAllocation failure(n);
          status=set_collection_identity(graph,seq,long_name,Requirement::RequireTypeObject,work); }
        check(status==Status::Ok || status==Status::NoMemory);
        const auto published=graph.build(seq);
        check(published.collection_identity_record().has_value());
        check(published.collection_name()==(status==Status::Ok?std::string_view(*long_name):std::string_view{}));
        if (status==Status::NoMemory)
            check(set_collection_identity(graph,seq,long_name,Requirement::RequireTypeObject,work)==Status::Ok);
        const auto edited=graph.build(seq);
        check(edited.collection_name()==*long_name);
        return status==Status::NoMemory;
    });
    check(identity_edits>0);
    const auto identity_views=sweep([&](std::size_t n) {
        TypeGraphDraft graph(limits);
        const auto scalar=graph.reserve_type(),seq=graph.reserve_type();
        graph.define_type(scalar,PrimitiveSpec{Kind::Int32});
        graph.define_type(seq,SequenceSpec{graph.local_id(scalar),4},{scalar});
        graph.set_collection_name(seq,long_name);
        const auto published=graph.build(seq);
        std::optional<CollectionIdentityEntry> out=CollectionIdentityEntry{
            published.node(),std::nullopt,Requirement::RequireTypeObject};
        OperationBudget work({1000,1000,8,4096});
        Status status=Status::Error;
        { FailAllocation failure(n);status=collection_identity(published,work,out); }
        check(status==Status::Ok || status==Status::NoMemory);
        check(out && out->node==published.node());
        if (status==Status::NoMemory) {
            check(!out->declared_name);
            check(collection_identity(published,work,out)==Status::Ok);
        }
        check(out->declared_name==long_name);
        return status==Status::NoMemory;
    });
    check(identity_views>0);
    TypeArenaBuilder text_arena(limits);auto text=text_arena.reserve_node();
    text_arena.define_node(text,StringSpec{Kind::String8,128});
    const auto declaration=std::make_shared<const AnnotationDeclaration>(text_arena.freeze(),"Tag",
        std::vector<AnnotationParameter>{{"text",text,AnnotationValue{std::string(40,'x')}}});
    const std::vector<AnnotationArgument> args{{0,std::string(48,'y')}};
    // Append-only import rollback also covers the legacy schema cache,
    // not just the ordinary source identity cache.
    AnnotationAttachmentBuilder attachments(a);
    attachments.add_custom({s,AnnotationSiteKind::Type,0},declaration,args);
    const auto attached_metadata=std::make_shared<const DeclarationMetadata>(a,
        DeclarationMetadataParts{attachments.freeze(),defaults.freeze(),{},{}});
    const TypeRef attached(a,s,attached_metadata);
    const auto annotated_imports=sweep([&](std::size_t n) {
        TypeGraphDraft graph(limits);
        const auto original=graph.import_type(source);
        const auto before=graph.descriptor(original);
        TypeGraphDraft::Id imported;
        const bool failed=fail_at(n,[&]{imported=graph.import_type(attached);});
        if (failed) {
            check(graph.size()==2 && graph.descriptor(original)==before);
            check(graph.local_id(graph.import_type(source))==graph.local_id(original));
            imported=graph.import_type(attached);
        }
        check(graph.size()==6 && graph.descriptor(original)==before);
        check(graph.local_id(graph.import_type(attached))==graph.local_id(imported));
        const auto value=graph.build(imported);
        const auto& applications=value.custom_annotations({value.node(),AnnotationSiteKind::Type});
        check(applications.size()==1 && applications[0].declaration->annotation_node());
        check(std::get<std::string>(applications[0].values[0])==std::string(48,'y'));
        OperationBudget budget({1000,10000,8,1024*1024});
        std::vector<TypeRef> published;
        check(publish_draft(graph,{imported},budget,published)==Status::Ok);
        check(published.size()==1 && same_resolved_declaration(value,published[0]));
        return failed;
    });
    {
        auto tight=limits;tight.graph.nodes=3;
        TypeGraphDraft graph(tight);
        const auto original=graph.import_type(source);
        const auto before=graph.descriptor(original);
        bool rejected=false;
        try { (void)graph.import_type(attached); }
        catch (const std::length_error&) { rejected=true; }
        check(rejected && graph.size()==2 && graph.descriptor(original)==before);
        check(graph.local_id(graph.import_type(source))==graph.local_id(original));
        const auto spare=graph.import_type(TypeRef(a,p));
        check(graph.size()==3 && graph.local_id(spare)==2);
    }
    std::cout<<"annotated import allocation positions: "<<annotated_imports<<'\n';
    const auto applies=sweep([&](std::size_t n){
        TypeGraphDraft graph(limits);auto imported=graph.import_type(source);
        const bool failed=fail_at(n,[&]{graph.apply_custom(imported,AnnotationSiteKind::Type,0,declaration,args);});
        if (failed) {
            check(graph.size()==2 && !graph.build(imported).metadata()->parts().custom);
            graph.apply_custom(imported,AnnotationSiteKind::Type,0,declaration,args);
        }
        auto result=graph.build(imported);
        const auto& applications=result.custom_annotations({result.node(),AnnotationSiteKind::Type});
        check(graph.size()==4 && applications.size()==1 && applications[0].declaration->annotation_node() && std::get<std::string>(applications[0].values[0])==std::string(48,'y'));
        return failed;
    });
    const auto edits=sweep([&](std::size_t n){
        TypeGraphDraft graph(limits);auto imported=graph.import_type(source);
        graph.set_member_default(imported,0,std::int64_t{43});
        const bool failed=fail_at(n,[&]{graph.set_member_default(imported,0,std::int64_t{44});});
        const auto first=graph.build(imported);
        check(std::get<std::int64_t>(*first.metadata()->parts().defaults->lookup({first.node(),0}).value)==(failed?43:44));
        if (failed) graph.set_member_default(imported,0,std::int64_t{44});
        const auto second=graph.build(imported);
        check(std::get<std::int64_t>(*second.metadata()->parts().defaults->lookup({second.node(),0}).value)==44);
        return failed;
    });
    // Single-slot annotation edits must preserve the exact descriptor and
    // unrelated imported metadata even when publication allocation fails.
    const auto annotation_slot_edits=[&](bool assign_ids) {
        return sweep([&](std::size_t n) {
            TypeGraphDraft graph(limits);
            const auto imported=graph.import_type(source);
            const auto scalar=graph.import_type(source.related(p));
            const auto tag=graph.reserve_type();
            const auto local=graph.local_id(scalar);
            graph.define_type(tag,AnnotationSpec{"Tag",{{"first",local,AnnotationValue{std::int64_t{5}}},
                {"second",local,{},20u}}},{scalar,scalar});
            const auto before=graph.descriptor(tag);
            const auto other=graph.descriptor(imported);
            const auto snapshot=graph.build(tag);
            const auto edit=[&] {
                if (assign_ids) graph.assign_missing_annotation_member_ids(tag);
                else graph.set_annotation_member_default(tag,0,AnnotationValue{std::int64_t{9}});
            };
            const bool failed=fail_at(n,edit);
            check(graph.size()==3 && graph.descriptor(imported)==other);
            if (failed) {
                check(graph.descriptor(tag)==before);
                edit();
            }
            const auto after=graph.descriptor(tag);
            const auto& params=std::get<AnnotationSpec>(*after).parameters;
            check(params[1].member_id==20u);
            check(params[0].member_id==(assign_ids?std::optional<std::uint32_t>{21u}:std::nullopt));
            check(std::get<std::int64_t>(*params[0].default_value)==(assign_ids?5:9));
            const auto& original=std::get<AnnotationSpec>(snapshot.spec()).parameters;
            check(!original[0].member_id && std::get<std::int64_t>(*original[0].default_value)==5);
            const auto retained=graph.build(imported);
            check(std::get<std::int64_t>(*retained.metadata()->parts().defaults->lookup({retained.node(),0}).value)==42);
            return failed;
        });
    };
    const auto annotation_defaults=annotation_slot_edits(false);
    const auto annotation_ids=annotation_slot_edits(true);
    // A post-stage semantic failure (unresolved dependency) also restores
    // the exact descriptor, rather than merely an equivalent replacement.
    {
        TypeGraphDraft graph(limits);
        const auto unresolved=graph.reserve_type(),tag=graph.reserve_type();
        graph.define_type(tag,AnnotationSpec{"Pending",{{"value",graph.local_id(unresolved),{}}}},{unresolved});
        const auto before=graph.descriptor(tag);
        bool rejected=false;
        try { graph.assign_missing_annotation_member_ids(tag); }
        catch (const std::logic_error&) { rejected=true; }
        check(rejected && graph.descriptor(tag)==before && graph.size()==2);
        graph.define_type(unresolved,PrimitiveSpec{Kind::Int32});
        graph.assign_missing_annotation_member_ids(tag);
        const auto ready=graph.descriptor(tag);
        check(std::get<AnnotationSpec>(*ready).parameters[0].member_id==0u);
    }
    std::cout<<"annotation slot default positions: "<<annotation_defaults<<"; ID positions: "<<annotation_ids<<'\n';
    const auto undo=sweep([&](std::size_t n){
        TypeBuilderCore builder(limits);
        builder.define_type(EnumSpec{"Mode",32,Extensibility::Final,{{"Off",0}}});
        builder.add_member(EnumLiteral{"On",1});
        auto handle=builder.effective_member_by_index(1);
        check(handle && handle->valid());
        const bool failed=fail_at(n,[&]{builder.remove_last_member();});
        if (failed) {
            check(handle->valid() && handle->name()=="On" && builder.effective_member_count()==2);
            builder.remove_last_member();
        }
        check(!handle->valid() && builder.effective_member_count()==1);
        return failed;
    });
    const auto topic_edits=sweep([&](std::size_t n){
        TypeBuilderCore builder(limits);
        auto member_type=builder.import_type(TypeRef(a,p));
        builder.define_type(StructSpec{"Nested",AggregateExt::Final,{},{{1,"measurement",builder.local_id(member_type)}},true},{member_type});
        const TypeUsageMetadata usage{TopicAnnotation{std::string(48,'x'),"DDS"},{all_representations,5u}};
        const auto live=builder.effective_member_by_index(0).value();
        const bool failed=fail_at(n,[&]{builder.set_usage(usage);});
        if (failed) {
            check(!builder.usage().topic && std::get<StructSpec>(*builder.descriptor()).nested && live.valid());
            builder.set_usage(usage);
        }
        check(live.valid() && !std::get<StructSpec>(*builder.descriptor()).nested);
        check(builder.build().get_descriptor().usage().topic->name==usage.topic->name);
        return failed;
    });
    const auto removals=sweep([&](std::size_t n){
        TypeRef output=source;
        const bool failed=fail_at(n,[&]{output=TypeGraphDraft::without_aggregate_member(source,0,limits);});
        if (failed) {
            check(output.same_snapshot(source) && TypeView(source).get_member_count()==1);
            output=TypeGraphDraft::without_aggregate_member(source,0,limits);
        }
        check(TypeView(output).get_member_count()==0 && TypeView(source).get_member_count()==1);
        return failed;
    });
    auto annotation_builder=TypeBuilderFactoryCore::create_type_copy(source,limits);
    annotation_builder->apply_builtin_occurrence(AnnotationSiteKind::Type,0,
        std::make_shared<const BuiltinOccurrence>("final",AnnotationLexicalValues{}),[]{});
    const auto annotated=annotation_builder->build().model_type();
    const auto annotation_removals=sweep([&](std::size_t n){
        TypeRef output=annotated;
        const bool failed=fail_at(n,[&]{output=TypeGraphDraft::without_aggregate_annotation(annotated,"final",limits);});
        if (failed) {
            check(output.same_snapshot(annotated));
            output=TypeGraphDraft::without_aggregate_annotation(annotated,"final",limits);
        }
        check(std::get<StructSpec>(output.spec()).ext==AggregateExt::Appendable);
        check(std::get<StructSpec>(annotated.spec()).ext==AggregateExt::Final);
        check(output.builtin_occurrences({output.node(),AnnotationSiteKind::Type,0}).empty() && annotated.builtin_occurrences({annotated.node(),AnnotationSiteKind::Type,0}).size()==1);
        check(std::get<std::int64_t>(*TypeView(output).get_member(1)->default_selection().value)==42);
        return failed;
    });
    std::cout<<"annotation removal allocation positions: "<<annotation_removals<<'\n';
    std::cout<<"functional removal allocation positions: "<<removals<<'\n';
    std::cout<<"draft import allocation positions: "<<imports<<"; build positions: "<<builds
        <<"; multi-root positions: "<<root_batches
        <<"; apply positions: "<<applies<<"; edit positions: "<<edits<<"; undo positions: "<<undo<<"; topic positions: "<<topic_edits<<'\n';
}
