// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/ScopeArena.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
static void check(bool ok) { if (!ok) std::abort(); }
template<class E, class F> static void fails(F f) {
    try { f(); } catch (const E&) { return; }
    std::abort();
}
int main() {
    using K = ScopeSymbolKind;
    constexpr auto ext = AggregateExt::Final;
    const ArenaLimits al{{64,128},5000};
    const ScopeLimits sl{128,8192,512,128};
    ScopeArenaBuilder b(al,sl,8);
    auto p=b.reserve_node(), s=b.reserve_node();
    b.define_node(p,PrimitiveSpec{Kind::Int32});
    const auto pid=b.local_id(p);
    auto ss=b.begin_aggregate("S",K::Structure,s);
    b.declare_other("Existing",K::Constant);
    auto one=StructMember{0,"value",pid};
    auto two=StructMember{1,"Existing",pid};
    fails<std::invalid_argument>([&]{b.define_node(s,StructSpec{"S",ext,{}, {one,two}},{p,p});});
    two.name="VALUE";
    fails<std::invalid_argument>([&]{b.define_node(s,StructSpec{"S",ext,{}, {one,two}},{p,p});});
    two.name="s";
    fails<std::invalid_argument>([&]{b.define_node(s,StructSpec{"S",ext,{}, {one,two}},{p,p});});
    for (auto bad:{"long","Boolean","a-b","9bad","A::B","_x",""}) {
        two.name=bad;
        fails<std::invalid_argument>([&]{b.define_node(s,StructSpec{"S",ext,{}, {one,two}},{p,p});});
    }
    two.name="struct";
    fails<std::invalid_argument>([&]{b.define_node(s,StructSpec{"S",ext,{}, {one,two}},{p,p});});
    fails<std::invalid_argument>([&]{b.define_node(s,StructSpec{"S",ext,{}, {one,two}},{p,p},{{},{"value","_union"}});});
    fails<std::invalid_argument>([&]{b.define_node(s,StructSpec{"S",ext,{}, {one,two}},{p,p},{{},{"value"}});});
    two.id=0; // arena local validation fails AFTER member registry insertion
    fails<std::invalid_argument>([&]{b.define_node(s,StructSpec{"S",ext,{}, {one,two}},{p,p},{{},{"value","_struct"}});});
    two.id=1;
    fails<std::invalid_argument>([&]{b.define_node(s,StructSpec{"S",ext,{}, {one,two}},{p},{{},{"value","_struct"}});});
    b.define_node(s,StructSpec{"S",ext,{}, {one,two}},{p,p},{{},{"value","_struct"}});
    fails<std::invalid_argument>([&]{b.resolve_type("value");});
    fails<std::invalid_argument>([&]{b.declare_other("VALUE",K::Other);});
    b.leave(ss);
    auto a=b.reserve_node();b.declare_type("AliasS",K::Alias,a);
    b.define_node(a,AliasSpec{"AliasS",b.local_id(s)},{s});
    auto d=b.reserve_node();auto ds=b.begin_aggregate("D",K::Structure,d);
    one.id=2;one.name="Value";
    fails<std::invalid_argument>([&]{b.define_node(d,StructSpec{"D",ext,b.local_id(a),{one}},{a,p});});
    one.name="other";b.define_node(d,StructSpec{"D",ext,b.local_id(a),{one}},{a,p});b.leave(ds);
    auto u=b.reserve_node();auto us=b.begin_aggregate("U",K::Union,u);
    auto br=UnionBranch{1,"x",pid,{{std::int64_t{0}}}};
    auto br2=UnionBranch{2,"X",pid,{{std::int64_t{1}}}};
    fails<std::invalid_argument>([&]{b.define_node(u,UnionSpec{"U",ext,pid,{br,br2}},{p,p,p});});
    b.define_node(u,UnionSpec{"U",ext,pid,{br}},{p,p});b.leave(us);
    auto du=b.reserve_node();auto dus=b.begin_aggregate("DU",K::Union,du);
    UnionSpec du_spec{"DU",ext,pid,{br2}};du_spec.base=b.local_id(u);
    fails<std::invalid_argument>([&]{b.define_node(du,du_spec,{p,u,p});});
    du_spec.branches[0].name="y";b.define_node(du,du_spec,{p,u,p});b.leave(dus);
    auto m=b.reserve_node();b.declare_type("Mask",K::Bitmask,m);
    fails<std::invalid_argument>([&]{b.define_node(m,BitmaskSpec{"Mask",8,Extensibility::Final,{}});});
    fails<std::invalid_argument>([&]{b.define_node(m,BitmaskSpec{"Mask",8,Extensibility::Final,{{"Flag",0},{"flag",1}}});});
    fails<std::invalid_argument>([&]{b.define_node(m,BitmaskSpec{"Mask",8,Extensibility::Final,{{"short",0}}});});
    b.define_node(m,BitmaskSpec{"Mask",8,Extensibility::Final,{{"short",0}}},{},{{},{"_short"}});
    auto bits=b.reserve_node();b.declare_type("Bits",K::Bitset,bits);
    fails<std::invalid_argument>([&]{b.define_node(bits,BitsetSpec{"Bits",2,{{"a",0,1,Kind::Boolean},{"A",1,1,Kind::Boolean}}});});
    b.define_node(bits,BitsetSpec{"Bits",2,{{"a",0,1,Kind::Boolean}}});
    auto db=b.reserve_node();b.declare_type("MoreBits",K::Bitset,db);
    fails<std::invalid_argument>([&]{b.define_node(db,BitsetSpec{"MoreBits",1,{{"A",0,1,Kind::Boolean}},b.local_id(bits)},{bits});});
    b.define_node(db,BitsetSpec{"MoreBits",1,{{"b",0,1,Kind::Boolean}},b.local_id(bits)},{bits});
    auto anon=b.reserve_node();
    fails<std::invalid_argument>([&]{b.define_node(anon,PrimitiveSpec{Kind::Int32},{},{{},{"x"}});});
    b.define_node(anon,PrimitiveSpec{Kind::Int32});
    auto snap=b.freeze(); const auto& reg=snap->scopes();
    auto v=reg.lookup(0,"::S::value"); auto escaped=reg.lookup(0,"::S::_struct");
    check(reg.at(v).kind==K::Member && reg.at(v).member_index==0 && reg.at(v).parent==ss);
    check(reg.at(escaped).name=="struct" && reg.at(escaped).member_index==1);
    check(reg.at(reg.lookup(0,"::S::Existing")).kind==K::Constant);
    check(reg.at(reg.lookup(0,"::DU::y")).member_index==0);
    fails<std::invalid_argument>([&]{snap->lookup_type(0,"::S::value");});
    fails<std::invalid_argument>([&]{reg.lookup(0,"::S::VALUE");});
    // Late collision with an introduced external type; reject even though the
    // member name was not registered at the moment of the earlier reference.
    ScopeArenaBuilder introduced(al,sl,4);
    auto q=introduced.reserve_node();introduced.define_node(q,PrimitiveSpec{Kind::Int32});
    auto alias=introduced.reserve_node();introduced.declare_type("T",K::Alias,alias);
    introduced.define_node(alias,AliasSpec{"T",introduced.local_id(q)},{q});
    auto owner=introduced.reserve_node();auto os=introduced.begin_aggregate("Owner",K::Structure,owner);
    auto ref=introduced.resolve_type("T");
    fails<std::invalid_argument>([&]{introduced.define_node(owner,StructSpec{"Owner",ext,{},{{0,"t",introduced.local_id(ref)}}},{ref});});
    introduced.define_node(owner,StructSpec{"Owner",ext,{},{{0,"v",introduced.local_id(ref)}}},{ref});introduced.leave(os);
    check(introduced.freeze()->scopes().lookup(0,"::Owner::v")!=0);
    // Registry transaction rollback preserves existing name and quota, even
    // when the finalizer itself throws or a later member collides.
    ScopeRegistry r({3,3,32,32});auto root=r.declare(0,"R",K::Structure,0);
    r.declare(root,"z",K::Other);
    fails<std::length_error>([&]{r.declare_members(root,{"a","b"},[]{});});
    fails<std::runtime_error>([&]{r.declare_members(root,{"a"},[]{throw std::runtime_error("finalizer");});});
    fails<std::out_of_range>([&]{r.lookup(root,"a");});
    r.declare_members(root,{"a"},[]{});r.finish(root);
    check(r.size()==4 && r.at(r.lookup(root,"a")).member_index==0);
    fails<std::invalid_argument>([&]{r.declare(0,"x",K::Member);});
    // Low-level/wire model deliberately does not apply IDL token or case rules.
    TypeArenaBuilder wire({{2,2},100});wire.reserve_node();wire.reserve_node();
    wire.define_node(0,PrimitiveSpec{Kind::Int32});
    wire.define_node(1,StructSpec{"Wire",ext,{},{{0,"x",0},{1,"X",0}}});
    check(wire.freeze()->size()==2);
}
