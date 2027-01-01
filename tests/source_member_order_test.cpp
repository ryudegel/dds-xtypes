// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/ScopedAggregateResolver.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
static void check(bool ok) { if (!ok) std::abort(); }
template<class E,class F> static void fails(F f) {
    try { f(); } catch (const E&) { return; }
    std::abort();
}
int main() {
    using K=ScopeSymbolKind;
    constexpr auto ext=AggregateExt::Final;
    const ArenaLimits al{{32,64},1000};
    const ScopeLimits sl{64,4096,512,64};
    ScopeArenaBuilder b(al,sl,4), foreign(al,sl,4);
    auto p=b.reserve_node(), alias=b.reserve_node(), owner=b.reserve_node();
    auto f=foreign.reserve_node();
    b.define_node(p,PrimitiveSpec{Kind::Int32});
    const auto pid=b.local_id(p);
    b.declare_type("T",K::Alias,alias);
    b.define_node(alias,AliasSpec{"T",pid},{p});
    fails<std::invalid_argument>([&]{b.declare_member(p,"x");});
    auto s=b.begin_aggregate("S",K::Structure,owner);
    fails<std::invalid_argument>([&]{b.declare_member(f,"x");});
    fails<std::invalid_argument>([&]{b.declare_member(owner,"s");});
    fails<std::invalid_argument>([&]{b.declare_member(owner,"long");});
    fails<std::invalid_argument>([&]{b.declare_member(owner,std::string(257,'a'));});
    // Looking up a type absolutely does not introduce its unqualified name.
    check(b.local_id(b.resolve_type("::T"))==b.local_id(alias));
    const auto first=b.declare_member(owner,"T");
    // A local member shadows the outer type immediately, before freeze.
    fails<std::invalid_argument>([&]{b.resolve_type("T");});
    check(b.local_id(b.resolve_type("::T"))==b.local_id(alias));
    fails<std::invalid_argument>([&]{b.declare_member(owner,"t");});
    fails<std::invalid_argument>([&]{b.declare_other("T",K::Constant);});
    auto nested=b.reserve_node();auto ns=b.begin_aggregate("Inner",K::Structure,nested);
    fails<std::logic_error>([&]{b.declare_member(owner,"outside");});
    fails<std::invalid_argument>([&]{b.resolve_type("T");});
    b.declare_member(nested,"inside");
    b.define_node(nested,StructSpec{"S::Inner",ext,{},{{0,"inside",pid}}},{p});
    b.leave(ns);
    const auto second=b.declare_member(owner,"_struct");
    fails<std::logic_error>([&]{b.leave(s);});
    const StructSpec desc{"S",ext,{},{{0,"T",pid},{1,"struct",pid}}};
    fails<std::invalid_argument>([&]{b.define_node(owner,StructSpec{"S",ext,{},{}},{});});
    auto short_desc=desc;short_desc.members.pop_back();
    fails<std::invalid_argument>([&]{b.define_node(owner,short_desc,{p});});
    auto swapped=desc;std::swap(swapped.members[0],swapped.members[1]);
    fails<std::invalid_argument>([&]{b.define_node(owner,swapped,{p,p},{{},{"_struct","T"}});});
    auto wrong=desc;wrong.members[0].name="t";
    fails<std::invalid_argument>([&]{b.define_node(owner,wrong,{p,p},{{},{"t","_struct"}});});
    auto duplicate=desc;duplicate.members[1].id=0;
    fails<std::invalid_argument>([&]{b.define_node(owner,duplicate,{p,p},{{},{"T","_struct"}});});
    fails<std::invalid_argument>([&]{b.resolve_type("T");}); // prior registration survives
    b.define_node(owner,desc,{p,p},{{},{"T","_struct"}});
    fails<std::invalid_argument>([&]{b.declare_member(owner,"later");});
    b.leave(s);
    const auto snap=b.freeze();
    check(snap->scopes().lookup(0,"::S::T")==first);
    check(snap->scopes().lookup(0,"::S::_struct")==second);
    check(snap->scopes().at(s).member_count==2 && snap->scopes().at(s).members_bound);
    check(snap->scopes().at(first).member_index==0 && snap->scopes().at(second).member_index==1);
    // High-level scoped union lowering uses the same ordered binding path.
    auto u=b.reserve_node();auto us=b.begin_aggregate("U",K::Union,u);
    fails<std::invalid_argument>([&]{b.declare_member(u,"Discriminator");});
    fails<std::invalid_argument>([&]{b.declare_member(u,"_DISCRIMINATOR");});
    b.declare_member(u,"case_value");
    UnionBranchDeclaration branch{"case_value",pid,{{std::int64_t{0}}}};
    define_scoped_union(b,u,UnionIdPolicy::ReserveZero,p,{}, {branch},{p});
    b.leave(us);
    check(b.freeze()->scopes().at(us).member_count==1);
    // A previous unqualified use introduces T and forbids declaring T later.
    auto x=b.reserve_node();auto xs=b.begin_aggregate("X",K::Structure,x);
    auto ref=b.resolve_type("T");
    fails<std::invalid_argument>([&]{b.declare_member(x,"T");});
    b.declare_member(x,"v");
    b.define_node(x,StructSpec{"X",ext,{},{{0,"v",b.local_id(ref)}}},{ref});b.leave(xs);
    check(b.freeze()->scopes().at(xs).member_count==1);
    // Registry-level quota and failed finalizer retain earlier declarations,
    // while the batch-only path rolls back its own inserted names.
    ScopeRegistry r({3,3,32,32});auto rs=r.declare(0,"R",K::Structure,0);
    auto a=r.declare_member(rs,"a");
    fails<std::invalid_argument>([&]{r.declare_member(rs,"A");});
    fails<std::length_error>([&]{r.declare_member(rs,"longer");});
    auto c=r.declare_member(rs,"b");
    fails<std::length_error>([&]{r.declare_member(rs,"c");});
    fails<std::logic_error>([&]{r.finish(rs);});
    fails<std::runtime_error>([&]{r.declare_members(rs,{"a","b"},[]{throw std::runtime_error("retry");});});
    check(r.lookup(rs,"a")==a && r.lookup(rs,"b")==c && !r.at(rs).members_bound);
    r.declare_members(rs,{"a","b"},[]{});
    fails<std::logic_error>([&]{r.declare_members(rs,{"a","b"},[]{});});
    fails<std::logic_error>([&]{r.declare_member(rs,"c");});
    r.finish(rs);r.validate_complete();
    ScopeRegistry empty({2,4,32,32});auto es=empty.declare(0,"E",K::Structure,0);
    empty.declare_members(es,{},[]{});
    fails<std::logic_error>([&]{empty.declare_member(es,"a");});
    empty.finish(es);
}
