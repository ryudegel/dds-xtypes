// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/ScopedAggregateResolver.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
static void check(bool ok) { if (!ok) std::abort(); }
template<class E, class F> static void fails(F f) {
    try { f(); } catch (const E&) { return; }
    std::abort();
}
int main() {
    using K = ScopeSymbolKind;
    using A = AnnotationSetting<AutoId>;
    using B = AnnotationSetting<bool>;
    using U = UnionIdPolicy;
    const ArenaLimits al{{64,128},10000};
    const ScopeLimits sl{128,8192,512,128};
    ScopeArenaBuilder b(al,sl,8), foreign(al,sl,8);
    auto p=b.reserve_node(), f=foreign.reserve_node();
    b.define_node(p,PrimitiveSpec{Kind::Int32});
    foreign.define_node(f,PrimitiveSpec{Kind::Int32});
    auto str=b.reserve_node();
    b.define_node(str,StringSpec{Kind::String8,32});
    StructMemberDeclaration m{}; m.name="id";m.type=b.local_id(p);m.id=7;
    auto color=m; color.name="color";color.id.reset();
    auto module=b.enter_module("M",{A::bare(),B::bare()});
    auto base=b.reserve_node();auto bs=b.begin_aggregate("Base",K::Structure,base);
    AggregateAnnotations seq{AggregateExt::Final,A::explicit_value(AutoId::Sequential),B::explicit_value(false)};
    fails<std::invalid_argument>([&]{define_scoped_struct(b,base,{}, {m},{f},seq);});
    fails<std::invalid_argument>([&]{define_scoped_struct(b,base,{}, {m},{str},seq);});
    fails<std::invalid_argument>([&]{define_scoped_struct(b,base,{}, {m},{},seq);});
    fails<std::invalid_argument>([&]{define_scoped_struct(b,base,{}, {m},{p,str},seq);});
    fails<std::length_error>([&]{define_scoped_struct(b,base,{}, {m},{p},seq,AggregateExt::Appendable,0);});
    define_scoped_struct(b,base,{}, {m},{p},seq);
    fails<std::invalid_argument>([&]{define_scoped_struct(b,base,{}, {m},{p},seq);});
    b.leave(bs);
    auto alias=b.reserve_node();b.declare_type("BaseAlias",K::Alias,alias);
    b.define_node(alias,AliasSpec{"M::BaseAlias",b.local_id(base)},{base});
    auto derived=b.reserve_node();auto ds=b.begin_aggregate("Derived",K::Structure,derived);
    AggregateAnnotations seq_only{{},A::explicit_value(AutoId::Sequential),{}};
    auto duplicate=color;duplicate.id=7;
    fails<std::invalid_argument>([&]{define_scoped_struct(b,derived,alias,{duplicate},{p},seq_only);});
    fails<std::invalid_argument>([&]{define_scoped_struct(b,derived,f,{color},{p},seq_only);});
    fails<std::invalid_argument>([&]{define_scoped_struct(b,derived,p,{color},{p},seq_only);});
    fails<std::invalid_argument>([&]{define_scoped_struct(b,derived,alias,{color},{p},{AggregateExt::Mutable,{},{}});});
    fails<std::length_error>([&]{define_scoped_struct(b,derived,alias,{color},{p},seq_only,AggregateExt::Appendable,2);});
    define_scoped_struct(b,derived,alias,{color},{p},seq_only);b.leave(ds);
    auto h=b.reserve_node();auto hs=b.begin_aggregate("Hashed",K::Structure,h);
    define_scoped_struct(b,h,base,{color},{p});b.leave(hs);
    auto nested=b.enter_module("N",{A::explicit_value(AutoId::Sequential),B::explicit_value(false)});
    auto s=b.reserve_node();auto ss=b.begin_aggregate("_struct",K::Structure,s);
    auto opt=color;opt.optional=B::bare();opt.external=B::bare();
    opt.try_construct=AnnotationSetting<TryConstruct>::bare();
    auto absent=b.reserve_node();
    auto missing=opt;missing.type=b.local_id(absent);
    fails<std::invalid_argument>([&]{define_scoped_struct(b,s,{}, {missing},{absent});});
    b.define_node(absent,PrimitiveSpec{Kind::UInt32});
    define_scoped_struct(b,s,{}, {opt},{p});b.leave(ss);
    auto u=b.reserve_node();auto us=b.begin_aggregate("U",K::Union,u);
    UnionBranchDeclaration br{"x",b.local_id(p),{{std::int64_t{0}}}};
    DiscriminatorAnnotations disc{B::bare(),AnnotationSetting<TryConstruct>::bare()};
    fails<std::invalid_argument>([&]{define_scoped_struct(b,u,{}, {color},{p});});
    fails<std::invalid_argument>([&]{define_scoped_union(b,u,U::ReserveZero,f,{}, {br},{p});});
    fails<std::invalid_argument>([&]{define_scoped_union(b,u,U::ReserveZero,p,{}, {br},{f});});
    fails<std::length_error>([&]{define_scoped_union(b,u,U::ReserveZero,p,{}, {br},{p},{},{},AggregateExt::Appendable,1);});
    define_scoped_union(b,u,U::ReserveZero,p,{}, {br},{p},{AggregateExt::Mutable,{},{}},disc);b.leave(us);
    auto du=b.reserve_node();auto dus=b.begin_aggregate("DU",K::Union,du);
    auto br2=br;br2.name="y";br2.cases.labels={std::int64_t{1}};
    fails<std::invalid_argument>([&]{define_scoped_union(b,du,U::SeparateDiscriminator,p,u,{br2},{p});});
    fails<std::invalid_argument>([&]{define_scoped_union(b,du,U::ReserveZero,p,u,{br2},{p},{},disc);});
    define_scoped_union(b,du,U::ReserveZero,p,u,{br2},{p});b.leave(dus);
    b.leave(nested);b.leave(module);
    auto snap=b.freeze();
    const auto& bv=std::get<StructSpec>(snap->at(base));
    const auto& dv=std::get<StructSpec>(snap->at(derived));
    const auto& hv=std::get<StructSpec>(snap->at(h));
    const auto& sv=std::get<StructSpec>(snap->at(s));
    check(bv.members[0].id==7 && !bv.nested && bv.autoid==AutoId::Sequential);
    check(dv.base==b.local_id(alias) && dv.ext==AggregateExt::Final && dv.members[0].id==8 && dv.nested);
    check(hv.ext==AggregateExt::Final && hv.autoid==AutoId::Hash && hv.nested && hv.members[0].id==0x0fa5dd70u);
    check(sv.name=="M::N::struct" && !sv.nested && sv.members[0].id==0 && sv.members[0].optional && sv.members[0].external);
    check(sv.members[0].try_construct==TryConstruct::UseDefault);
    const auto& uv=std::get<UnionSpec>(snap->at(u));
    const auto& duv=std::get<UnionSpec>(snap->at(du));
    check(uv.ext==AggregateExt::Mutable && uv.branches[0].id==1 && uv.discriminator_key && !uv.nested);
    check(uv.discriminator_try_construct==TryConstruct::UseDefault);
    check(duv.ext==AggregateExt::Mutable && duv.branches[0].id==2 && !duv.discriminator_key);
    const auto uid=snap->local_id(du);
    check(snap->arena().union_discriminator_is_key(uid) && snap->arena().union_branch_count(uid)==2);
    check(snap->arena().select_union_branch(uid,std::int64_t{0})==0 && snap->arena().select_union_branch(uid,std::int64_t{1})==1);
    check(b.enter_module("M")==module);
    auto later=b.reserve_node();auto ls=b.begin_aggregate("Later",K::Union,later);
    br.name="color";
    define_scoped_union(b,later,U::SeparateDiscriminator,p,{}, {br},{p});b.leave(ls);b.leave(module);
    auto after=b.freeze(); const auto& lv=std::get<UnionSpec>(after->at(later));
    check(lv.autoid==AutoId::Hash && lv.nested && lv.branches[0].id==0x0fa5dd70u);
    fails<std::invalid_argument>([&]{snap->at(later);});
    auto full=al;full.member_id_range=MemberIdRange::Full28Bit;
    ScopeArenaBuilder configured(full,sl,4,1000000,{AutoId::Hash,true});
    auto cp=configured.reserve_node(), ct=configured.reserve_node();
    configured.define_node(cp,PrimitiveSpec{Kind::Int32});
    auto cs=configured.begin_aggregate("Config",K::Structure,ct);
    color.name="m63227"; color.type=configured.local_id(cp);
    define_scoped_struct(configured,ct,{}, {color},{cp});configured.leave(cs);
    auto config=configured.freeze(); const auto& cv=std::get<StructSpec>(config->at(ct));
    check(cv.members[0].id==0x0fffd2a8u && cv.nested);
}
