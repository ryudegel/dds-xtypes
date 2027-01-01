// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/ScopedDeclarationModel.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
static void check(bool ok) { if (!ok) std::abort(); }
template<class E, class F> static void fails(F f) {
    try { f(); } catch (const E&) { return; }
    std::abort();
}
int main() {
    using K = ScopeSymbolKind;
    using A = AnnotationSiteKind;
    const ArenaLimits al{{16,24},200};
    const ScopeLimits sl{32,1024,256,64};
    ScopedDeclarationModel::Ref model;
    std::optional<SourceTypeRef> saved;
    {
        ScopeArenaBuilder builder(al,sl,4), foreign(al,sl,4);
        auto p=builder.reserve_node(), t=builder.reserve_node();
        builder.define_node(p,PrimitiveSpec{Kind::Int32});
        auto module=builder.enter_module("M");
        auto scope=builder.begin_aggregate("T",K::Structure,t);
        builder.define_node(t,StructSpec{"M::T",AggregateExt::Final,{},{{0,"v",builder.local_id(p)}}},{p});
        builder.leave(scope);builder.leave(module);
        auto types=builder.freeze(), second=builder.freeze();
        auto foreign_ref=foreign.reserve_node();
        foreign.define_node(foreign_ref,PrimitiveSpec{Kind::Int32});
        check(types->arena_ref().get()==&types->arena());
        const auto id=types->local_id(t);
        MemberDefaultBuilder defaults(types->arena_ref());
        defaults.add({id,0},std::int64_t{5});
        NumericRangeBuilder ranges(types->arena_ref());
        ranges.add_member({id,0},{AnnotationValue{std::int64_t{1}},AnnotationValue{std::int64_t{10}}});
        BuiltinTextBuilder text; text.set_unit("m");
        BuiltinSiteBuilder builtin(types->arena_ref());
        builtin.add_text({id,A::StructMember,0},text.freeze());
        DeclarationMetadataParts parts{};
        parts.defaults=defaults.freeze();parts.ranges=ranges.freeze();parts.builtin=builtin.freeze();
        auto metadata=std::make_shared<const DeclarationMetadata>(types->arena_ref(),parts);
        model=std::make_shared<const ScopedDeclarationModel>(types,metadata);
        saved=model->types().lookup_type(0,"::M::T");
        auto site=model->member_site(*saved,0);
        check(std::get<std::int64_t>(*model->metadata().parts().defaults->lookup(site).value)==5);
        check(model->metadata().parts().ranges->contains(site,std::int64_t{5}));
        check(model->metadata().parts().builtin->text_at(model->annotation_site(*saved,A::StructMember))->unit()=="m");
        fails<std::invalid_argument>([&]{ScopedDeclarationModel bad(second,metadata);});
        fails<std::invalid_argument>([&]{ScopedDeclarationModel bad(nullptr,metadata);});
        fails<std::invalid_argument>([&]{ScopedDeclarationModel bad(types,nullptr);});
        fails<std::invalid_argument>([&]{model->annotation_site(foreign_ref,A::Type);});
        fails<std::invalid_argument>([&]{model->member_site(foreign_ref,0);});
        fails<std::invalid_argument>([&]{model->annotation_site(*saved,A::EnumLiteral);});
        fails<std::out_of_range>([&]{model->member_site(*saved,1);});
        auto later=builder.reserve_node();
        builder.define_node(later,PrimitiveSpec{Kind::Int32});
        fails<std::invalid_argument>([&]{model->annotation_site(later,A::Type);});
        fails<std::invalid_argument>([&]{ScopedDeclarationModel bad(builder.freeze(),metadata);});
    }
    check(model->types().arena().size()==2);
    check(model->metadata().parts().builtin->text_at(model->annotation_site(*saved,A::StructMember))->unit()=="m");
    // Automatic assembly and rejection of inconsistent externally supplied usage.
    ScopeArenaBuilder builder(al,sl,4);
    auto p=builder.reserve_node(); builder.define_node(p,PrimitiveSpec{Kind::Int32});
    auto module=builder.enter_module("Restricted",{{},{},4u});
    auto t=builder.reserve_node(); auto scope=builder.begin_aggregate("T",K::Structure,t);
    SourceDefinitionOptions options; options.usage={TopicAnnotation{"Telemetry","DDS"},5u};
    builder.define_node(t,StructSpec{"Restricted::T",AggregateExt::Final,{},{{0,"v",builder.local_id(p)}}},{p},options);
    builder.leave(scope);builder.leave(module);
    auto types=builder.freeze();
    const auto id=types->local_id(t);
    MemberDefaultBuilder defaults(types->arena_ref()); defaults.add({id,0},std::int64_t{5});
    NumericRangeBuilder ranges(types->arena_ref()); ranges.add_member({id,0},{AnnotationValue{std::int64_t{1}},AnnotationValue{std::int64_t{10}}});
    DeclarationMetadataParts parts{}; parts.defaults=defaults.freeze(); parts.ranges=ranges.freeze();
    const auto automatic=ScopedDeclarationModel::create(types,parts);
    const auto& usage=automatic->metadata().parts().usage;
    check(usage && usage->arena().get()==types->arena_ref().get());
    check(usage->at(id).representations.effective()==4u && usage->at(id).representations.declared==5u);
    check(usage->at(id).topic->name=="Telemetry" && usage->can_be_topic(id));
    check(automatic->metadata().parts().defaults==parts.defaults && automatic->metadata().parts().ranges==parts.ranges);
    auto missing=std::make_shared<const DeclarationMetadata>(types->arena_ref(),parts);
    fails<std::invalid_argument>([&]{ScopedDeclarationModel bad(types,missing);});
    fails<std::length_error>([&]{ScopedDeclarationModel::create(types,parts,{0,100});});
    fails<std::length_error>([&]{ScopedDeclarationModel::create(types,parts,{},1);});
    fails<std::length_error>([&]{ScopedDeclarationModel::create(types,parts,{},100,0);});
    fails<std::invalid_argument>([&]{ScopedDeclarationModel::create(nullptr);});
    TypeUsageBuilder wrong(types->arena_ref()); wrong.add(id,{TopicAnnotation{"Telemetry","DDS"},{4u,4u}});
    parts.usage=wrong.freeze();
    fails<std::invalid_argument>([&]{ScopedDeclarationModel::create(types,parts);});
    auto invalid=std::make_shared<const DeclarationMetadata>(types->arena_ref(),parts);
    fails<std::invalid_argument>([&]{ScopedDeclarationModel bad(types,invalid);});
    parts.usage=usage;
    check(ScopedDeclarationModel::create(types,parts)->metadata().parts().usage==usage);
    // No lexical annotation declarations: null and explicit empty catalogs
    // must enforce exactly the same source-binding invariant.
    check(types->scopes().annotation_count()==0);
    const auto empty_catalog=ScopedAnnotationDeclarationBuilder(types).freeze();
    AnnotationAttachmentBuilder custom(types->arena_ref());
    parts.custom=custom.freeze();
    check(ScopedDeclarationModel::create(types,parts)->metadata().parts().custom==parts.custom);
    check(ScopedDeclarationModel::create(types,parts,{},100,100,empty_catalog)->annotations()==empty_catalog);
    auto unbound=std::make_shared<const AnnotationDeclaration>(types->arena_ref(),"Unbound",
        std::vector<AnnotationParameter>{});
    custom.add_custom_bare({id,A::Type},unbound);
    parts.custom=custom.freeze();
    auto unbound_metadata=std::make_shared<const DeclarationMetadata>(types->arena_ref(),parts);
    fails<std::invalid_argument>([&]{ScopedDeclarationModel bad(types,unbound_metadata,100,empty_catalog);});
    fails<std::invalid_argument>([&]{ScopedDeclarationModel bad(types,unbound_metadata);});
    fails<std::invalid_argument>([&]{ScopedDeclarationModel::create(types,parts);});
    parts.custom.reset();
    parts.usage=build_scoped_type_usage(*builder.freeze());
    fails<std::invalid_argument>([&]{ScopedDeclarationModel::create(types,parts);});
}
