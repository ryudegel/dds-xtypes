// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/ScopedAggregateResolver.hpp>
#include <dds/xtypes/detail/ScopedTypeUsage.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
static void check(bool ok) { if (!ok) std::abort(); }
template<class E,class F> static void fails(F f) {
    try { f(); } catch (const E&) { return; }
    std::abort();
}
int main() {
    using K = ScopeSymbolKind;
    const ArenaLimits al{{32,64},2000};
    const ScopeLimits sl{64,4096,512,64};
    ScopeArenaBuilder b(al,sl,8,1000000,{}, {3,16});
    auto p=b.reserve_node(); b.define_node(p,PrimitiveSpec{Kind::Int32});
    const auto pid=b.local_id(p);
    SourceDefinitionOptions opt; opt.usage={TopicAnnotation{"Telemetry","DDS"},5u};
    auto mod=b.enter_module("M",{{},AnnotationSetting<bool>::bare(),4u});
    auto s=b.reserve_node(); auto ss=b.begin_aggregate("S",K::Structure,s);
    AggregateAnnotations ann; ann.nested=AnnotationSetting<bool>::explicit_value(true);
    StructMemberDeclaration member{}; member.name="value"; member.type=pid;
    auto bad=opt; bad.usage.topic->platform="dds";
    fails<std::invalid_argument>([&]{define_scoped_struct(b,s,{}, {member},{p},ann,AggregateExt::Final,1000,bad);});
    // Arena failure after staged usage insertion: duplicate member IDs.
    const StructSpec broken{"M::S",AggregateExt::Final,{},{{0,"a",pid},{0,"b",pid}}};
    fails<std::invalid_argument>([&]{b.define_node(s,broken,{p,p},opt);});
    define_scoped_struct(b,s,{}, {member},{p},ann,AggregateExt::Final,1000,opt); b.leave(ss);
    auto n=b.reserve_node(); auto ns=b.begin_aggregate("NestedType",K::Structure,n);
    define_scoped_struct(b,n,{}, {member},{p}); b.leave(ns);
    auto u=b.reserve_node(); auto us=b.begin_aggregate("U",K::Union,u);
    SourceDefinitionOptions bare; bare.usage.topic=TopicAnnotation{};
    define_scoped_union(b,u,UnionIdPolicy::ReserveZero,p,{},{{"v",pid,{{std::int64_t{0}}}}},{p},{},{},AggregateExt::Final,1000,bare); b.leave(us);
    auto e=b.reserve_node();
    fails<std::invalid_argument>([&]{b.define_enumeration("E",e,{"M::E",32,Extensibility::Final,{{"A",0}}},{"A"},{TopicAnnotation{},0u});});
    fails<std::invalid_argument>([&]{b.define_enumeration("E",e,{"M::E",32,Extensibility::Final,{{"A",0},{"B",0}}},{"A","B"},{{},0u});});
    b.define_enumeration("E",e,{"M::E",32,Extensibility::Final,{{"A",0}}},{"A"},{{},0u});
    auto alias=b.reserve_node(); b.declare_type("AliasType",K::Alias,alias);
    fails<std::length_error>([&]{b.define_node(alias,AliasSpec{"M::AliasType",pid},{p},{{},{},{{},4u}});});
    b.define_node(alias,AliasSpec{"M::AliasType",pid},{p}); b.leave(mod);
    auto plain=b.reserve_node(); auto ps=b.begin_aggregate("Plain",K::Structure,plain);
    define_scoped_struct(b,plain,{}, {member},{p}); b.leave(ps);
    auto anon=b.reserve_node();
    fails<std::invalid_argument>([&]{b.define_node(anon,PrimitiveSpec{Kind::Int32},{},{{},{},{{},0u}});});
    b.define_node(anon,PrimitiveSpec{Kind::Int32});
    auto model=b.freeze(); auto usage=build_scoped_type_usage(*model);
    check(usage->arena().get()==model->arena_ref().get());
    const auto sid=model->local_id(s), nid=model->local_id(n), uid=model->local_id(u);
    check(usage->can_be_topic(sid) && usage->can_be_topic(uid) && !usage->can_be_topic(nid));
    check(usage->at(sid).topic->name=="Telemetry" && usage->at(sid).representations.effective()==4u);
    check(usage->at(sid).representations.declared==5u);
    check(usage->at(nid).representations.effective()==4u && !usage->at(nid).representations.declared);
    check(usage->at(uid).topic->name.empty() && usage->at(uid).topic->platform=="*");
    check(usage->at(model->local_id(e)).representations.effective()==0u);
    check(usage->at(model->local_id(alias)).representations.effective()==4u);
    check(usage->at(model->local_id(plain)).representations.effective()==all_representations);
    check(!model->named_type_at(pid) && !model->declared_usage(n).topic);
    fails<std::invalid_argument>([&]{model->declared_usage(p);});
    fails<std::length_error>([&]{build_scoped_type_usage(*model,{4,100});});
    fails<std::length_error>([&]{build_scoped_type_usage(*model,{},1);});
    ScopeArenaBuilder other(al,sl,4); auto foreign=other.reserve_node();
    fails<std::invalid_argument>([&]{model->declared_usage(foreign);});
    auto later=b.reserve_node(); b.define_node(later,PrimitiveSpec{Kind::Int32});
    fails<std::invalid_argument>([&]{model->declared_usage(later);});
    check(build_scoped_type_usage(*model)->at(nid).representations.effective()==4u);
    validate_scoped_type_usage(*model, usage);
    fails<std::invalid_argument>([&]{validate_scoped_type_usage(*model, {});});
    fails<std::length_error>([&]{validate_scoped_type_usage(*model, usage, 1);});
    fails<std::length_error>([&]{validate_scoped_type_usage(*model, usage, model->arena().size());});
    validate_scoped_type_usage(*model, usage, model->arena().size()+6);
    fails<std::invalid_argument>([&]{validate_scoped_type_usage(*model, build_scoped_type_usage(*b.freeze()));});
    // Preserve all other records to isolate a single inconsistent entry.
    const auto changed = [&](NodeId target, const TypeUsageMetadata& value, bool omit = false) {
        TypeUsageBuilder candidate(model->arena_ref());
        for (std::size_t i = 0; i < model->arena().size(); ++i) {
            const auto id = static_cast<NodeId>(i);
            if (id == target) { if (!omit) candidate.add(id, value); }
            else if (!same_scoped_usage(usage->at(id), {})) candidate.add(id, usage->at(id));
        }
        return candidate.freeze();
    };
    fails<std::invalid_argument>([&]{validate_scoped_type_usage(*model, changed(nid, {}, true));});
    auto wrong = usage->at(sid);
    wrong.representations.declared = 4u; // same effective result, wrong provenance
    fails<std::invalid_argument>([&]{validate_scoped_type_usage(*model, changed(sid, wrong));});
    wrong = usage->at(sid); wrong.representations.enclosing = 0x80000004u;
    fails<std::invalid_argument>([&]{validate_scoped_type_usage(*model, changed(sid, wrong));});
    wrong = usage->at(sid); wrong.topic->name = "Other";
    fails<std::invalid_argument>([&]{validate_scoped_type_usage(*model, changed(sid, wrong));});
    wrong = usage->at(sid); wrong.topic->platform = "*";
    fails<std::invalid_argument>([&]{validate_scoped_type_usage(*model, changed(sid, wrong));});
    wrong = usage->at(sid); wrong.topic.reset();
    fails<std::invalid_argument>([&]{validate_scoped_type_usage(*model, changed(sid, wrong));});
    fails<std::invalid_argument>([&]{validate_scoped_type_usage(*model, changed(pid, {{}, {4u,{}}}));});
    fails<std::invalid_argument>([&]{validate_scoped_type_usage(*model, changed(model->local_id(plain), {TopicAnnotation{}, {}}));});
    validate_scoped_type_usage(*model, changed(pid, {})); // explicit default is equivalent
    ScopeArenaBuilder unrestricted(al,sl,4);
    auto primitive=unrestricted.reserve_node(); unrestricted.define_node(primitive,PrimitiveSpec{Kind::Int32});
    validate_scoped_type_usage(*unrestricted.freeze(), {});
    // Cross-module alias keeps declaration mask separate from use diagnostic.
    ScopeArenaBuilder cross(al,sl,8);
    auto cp=cross.reserve_node(); cross.define_node(cp,PrimitiveSpec{Kind::Int32});
    auto ma=cross.enter_module("A",{{},{},5u});
    auto cs=cross.reserve_node(); auto css=cross.begin_aggregate("S",K::Structure,cs);
    StructMemberDeclaration cm{}; cm.name="x"; cm.type=cross.local_id(cp);
    define_scoped_struct(cross,cs,{}, {cm},{cp}); cross.leave(css); cross.leave(ma);
    auto mb=cross.enter_module("B",{{},{},6u});
    auto ca=cross.reserve_node(); cross.declare_type("AliasType",K::Alias,ca);
    cross.define_node(ca,AliasSpec{"B::AliasType",cross.local_id(cs)},{cs}); cross.leave(mb);
    auto cross_model=cross.freeze(); auto cross_usage=build_scoped_type_usage(*cross_model);
    const auto aid=cross_model->local_id(ca), bid=cross_model->local_id(cs);
    check(cross_usage->at(aid).representations.effective()==6u);
    check(cross_usage->at(bid).representations.effective()==5u);
    const auto combined=cross_usage->resolve_alias_usage(aid,2);
    check(combined.base==bid && combined.base_can_be_topic && combined.conservative_allowed==4u);
    check(combined.available(5u)==4u && !cross_usage->at(aid).topic);
    validate_scoped_type_usage(*cross_model,cross_usage);

    // Charge each scanned node and each lexical ancestor visited, not just
    // arena size. A failed scan must not modify the immutable model.
    ScopeArenaBuilder deep(al,sl,8);
    auto dm=deep.enter_module("Deep",{{},{},4u});
    auto dp=deep.reserve_node(); deep.define_node(dp,PrimitiveSpec{Kind::Int32});
    auto outer=deep.reserve_node(); auto os=deep.begin_aggregate("Outer",K::Structure,outer);
    auto inner=deep.reserve_node(); auto ins=deep.begin_aggregate("Inner",K::Structure,inner);
    deep.define_node(inner,StructSpec{"Deep::Outer::Inner",AggregateExt::Final,{}, {}});
    deep.leave(ins);
    deep.define_node(outer,StructSpec{"Deep::Outer",AggregateExt::Final,{}, {}});
    deep.leave(os); deep.leave(dm);
    auto deep_model=deep.freeze();
    fails<std::length_error>([&]{build_scoped_type_usage(*deep_model,{},5);});
    auto du=build_scoped_type_usage(*deep_model,{},6);
    check(du->at(deep_model->local_id(inner)).representations.effective()==4u);
    check(du->at(deep_model->local_id(outer)).representations.effective()==4u);
    fails<std::length_error>([&]{validate_scoped_type_usage(*deep_model,du,5);});
    validate_scoped_type_usage(*deep_model,du,6);

}
