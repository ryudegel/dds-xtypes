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
}
