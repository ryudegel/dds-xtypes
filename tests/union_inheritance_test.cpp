// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/TypeArena.hpp>
#include <cstdlib>
#include <iostream>
using namespace dds::xtypes::detail;
void check(bool ok) { if (!ok) { std::cerr << "union inheritance check failed\n"; std::exit(1); } }
template<class E,class F> void rejects(F f) { try { f(); } catch (const E&) { return; } check(false); }
DiscriminatorValue s(std::int64_t v) { return v; }
DiscriminatorValue u(std::uint64_t v) { return v; }
int main() {
    constexpr auto ext=AggregateExt::Mutable;
    // Forward references, aliases, same primitive kind at different nodes,
    // inherited key, base-first index and exact branch descriptor ownership.
    {
        TypeArenaBuilder b({{8,16},200});
        for(int i=0;i<8;++i)b.reserve_node();
        b.define_node(0,UnionSpec{"Leaf",ext,3,{{9,"c",5,{{},true}}},false,false,AutoId::Sequential,TryConstruct::Discard,1});
        b.define_node(1,UnionSpec{"Middle",ext,4,{{7,"b",5,{{s(2)}}}},false,false,AutoId::Sequential,TryConstruct::Discard,2});
        b.define_node(2,AliasSpec{"RootAlias",6});
        b.define_node(3,PrimitiveSpec{Kind::Int32});
        b.define_node(4,AliasSpec{"Disc",7});
        b.define_node(5,MapSpec{3,3,0});
        b.define_node(6,UnionSpec{"Root",ext,7,{{4,"a",5,{{s(1)}}}},true});
        b.define_node(7,PrimitiveSpec{Kind::Int32});
        auto a=b.freeze();
        check(a->union_branch_count(0)==3 && a->union_discriminator_is_key(0));
        check(a->select_union_branch(0,s(1))==0 && a->select_union_branch(0,u(2))==1 && a->select_union_branch(0,s(99))==2);
        check(a->union_branch_at(0,0).id==4 && a->union_branch_at(0,1).id==7 && a->union_branch_at(0,2).id==9);
        check(&a->union_branch_at(0,0)==&std::get<UnionSpec>(a->at(6)).branches[0]);
        check(!a->select_union_branch(1,s(99)) && a->union_branch_count(6)==1);
        check(a->union_default_discriminator(0)==s(0) && a->union_default_selection(0)==2);
        check(!a->union_default_selection(1));
        check(a->union_checked_v13_labels(0,0)==std::vector<std::int32_t>({1}));
        check(a->union_checked_v13_labels(0,1)==std::vector<std::int32_t>({2}));
        check(a->union_checked_v13_labels(0,2).empty());
        rejects<std::out_of_range>([&]{a->union_branch_at(0,3);});
    }
    // Negative cases: mismatch, ancestor default, duplicate normalized labels,
    // duplicate ID/name, wrong base kind, inheritance cycle, derived key.
    for (unsigned mode=0;mode<9;++mode) {
        TypeArenaBuilder b({{5,10},100}); for(int i=0;i<5;++i)b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});
        b.define_node(1,PrimitiveSpec{Kind::UInt32});
        b.define_node(2,UnionSpec{"Base",ext,0,{{1,"a",0,{{s(1)},mode==2}}}});
        b.define_node(3,AliasSpec{"B",mode==6?0u:mode==7?4u:2u});
        UnionSpec derived{"Derived",mode==0?AggregateExt::Final:ext,mode==1?1u:0u,
                          {{mode==4?1u:2u,mode==5?"a":"b",0,{{u(mode==3?1u:2u)}}}},
                          mode==8,false,AutoId::Sequential,TryConstruct::Discard,3};
        if(mode==8) rejects<std::invalid_argument>([&]{b.define_node(4,derived);});
        else { b.define_node(4,derived); rejects<std::invalid_argument>([&]{b.freeze();}); }
    }
    // Base and derived types must agree on the discriminator ID space.
    for(bool reserve:{false,true}){
        TypeArenaBuilder b({{3,8},200});
        for(unsigned i=0;i<3;++i)b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});
        UnionSpec base{"Base",ext,0,{{1,"a",0,{{s(1)}}}}};
        UnionSpec derived{"Derived",ext,0,{{2,"b",0,{{s(2)}}}},false,false,AutoId::Sequential,TryConstruct::Discard,1};
        (reserve?base:derived).id_policy=UnionIdPolicy::ReserveZero;
        b.define_node(1,std::move(base));b.define_node(2,std::move(derived));
        rejects<std::invalid_argument>([&]{b.freeze();});
    }
    // Equal-looking but distinct enum definitions are not identical discriminators.
    for (bool same : {false,true}) {
        TypeArenaBuilder b({{4,6},100}); for(int i=0;i<4;++i)b.reserve_node();
        b.define_node(0,EnumSpec{"E1",32,Extensibility::Final,{{"A",1},{"B",2}}});
        b.define_node(1,EnumSpec{"E2",32,Extensibility::Final,{{"A",1},{"B",2}}});
        b.define_node(2,UnionSpec{"Base",ext,0,{{1,"a",0,{{s(1)}}}}});
        b.define_node(3,UnionSpec{"Derived",ext,same?0u:1u,{{2,"b",1,{{s(2)}}}},false,false,AutoId::Sequential,TryConstruct::Discard,2});
        if(same) check(b.freeze()->select_union_branch(3,s(2))==1);
        else rejects<std::invalid_argument>([&]{b.freeze();});
    }
    // Effective inherited discriminator key excludes both local and base maps.
    for(bool key:{false,true}) {
        TypeArenaBuilder b({{5,9},100}); for(int i=0;i<5;++i)b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});
        b.define_node(1,MapSpec{0,0,0});
        b.define_node(2,UnionSpec{"Base",ext,0,{{1,"a",1,{{s(1)}}}},key});
        b.define_node(3,UnionSpec{"Derived",ext,0,{{2,"b",1,{{s(2)}}}},false,false,AutoId::Sequential,TryConstruct::Discard,2});
        b.define_node(4,StructSpec{"Outer",ext,{},{{0,"k",3,true,false,true}}});
        if(key) check(b.freeze()->union_discriminator_is_key(3));
        else rejects<std::invalid_argument>([&]{b.freeze();});
    }
    // Bounded flattened caches: fail on insufficient budget, not stack depth.
    for (bool enough : {false,true}) {
        constexpr NodeId depth=64;
        TypeArenaBuilder b({{depth+1,3*depth},enough?30000u:500u});
        for(NodeId i=0;i<=depth;++i)b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});
        for(NodeId i=1;i<=depth;++i) {
            auto base=i==1?std::optional<NodeId>{}:std::optional<NodeId>{i-1};
            b.define_node(i,UnionSpec{"U"+std::to_string(i),ext,0,{{i,"m"+std::to_string(i),0,{{u(i)}}}},false,false,AutoId::Sequential,TryConstruct::Discard,base});
        }
        if(enough) {auto a=b.freeze();check(a->union_branch_count(depth)==depth && a->select_union_branch(depth,u(depth))==depth-1);}
        else rejects<std::length_error>([&]{b.freeze();});
    }
}
