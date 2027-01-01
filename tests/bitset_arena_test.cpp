// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/TypeArena.hpp>
#include <cstdlib>
#include <iostream>
using namespace dds::xtypes::detail;
void check(bool ok) { if (!ok) { std::cerr << "bitset arena check failed\n"; std::exit(1); } }
template<class E, class F> void rejects(F f) { try { f(); } catch(const E&) { return; } check(false); }
int main() {
    // Base padding is retained; siblings may reuse names, aliases resolve.
    {
        TypeArenaBuilder b({{6,8},100}); for(int i=0;i<6;++i)b.reserve_node();
        b.define_node(0,BitsetSpec{"Leaf",9,{{"c",2,7,Kind::Byte}},1});
        b.define_node(1,BitsetSpec{"Middle",12,{{"b",4,4,Kind::Byte}},2});
        b.define_node(2,AliasSpec{"BaseAlias",3});
        b.define_node(3,BitsetSpec{"Base",16,{{"a",0,3,Kind::Byte}}});
        b.define_node(4,BitsetSpec{"Sibling",4,{{"b",0,4,Kind::Byte}},3});
        b.define_node(5,StructSpec{"S",AggregateExt::Final,{},{{0,"bits",0}}});
        const auto a=b.freeze();
        check(a->bitset_extent(3)==16 && a->bitset_extent(1)==28 && a->bitset_extent(0)==37);
        check(a->bitfield_position(1,0)==20 && a->bitfield_position(0,0)==30);
        check(a->bitfield_position(4,0)==16 && a->bitset_extent(4)==20);
        rejects<std::out_of_range>([&]{a->bitset_extent(2);});
        rejects<std::out_of_range>([&]{a->bitfield_position(1,1);});
        check(b.freeze()->bitset_extent(0)==37);
    }
    for(unsigned mode=0;mode<4;++mode) {
        TypeArenaBuilder b({{3,4},100}); for(int i=0;i<3;++i)b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});
        b.define_node(1,BitsetSpec{"Base",mode==3?65536u:8u,{{"a",0,8,Kind::Byte}}});
        b.define_node(2,BitsetSpec{"Derived",1,{{mode==0?"a":"b",0,1,Kind::Boolean}},mode==1?0u:mode==2?2u:1u});
        if(mode==3) rejects<std::length_error>([&]{b.freeze();});
        else rejects<std::invalid_argument>([&]{b.freeze();});
    }
    // Absolute bitfield position exceeds Annex B uint16, even when extent cap allows it.
    {
        TypeArenaBuilder b({{2,1},32,10,100,MemberIdRange::StrictV13,70000});
        b.reserve_node(); b.reserve_node();
        b.define_node(0,BitsetSpec{"Base",65536,{}});
        b.define_node(1,BitsetSpec{"Derived",1,{{"x",0,1,Kind::Boolean}},0});
        rejects<std::invalid_argument>([&]{b.freeze();});
    }
    // Local field quotas, and invalid definition does not consume them.
    {
        TypeArenaBuilder b({{1,0},32,1,10}); b.reserve_node();
        rejects<std::length_error>([&]{b.define_node(0,BitsetSpec{"B",2,{{"a",0,1,Kind::Boolean},{"b",1,1,Kind::Boolean}}});});
        rejects<std::invalid_argument>([&]{b.define_node(0,BitsetSpec{"B",1,{{"a",0,2,Kind::Boolean}}});});
        b.define_node(0,BitsetSpec{"B",1,{{"a",0,1,Kind::Boolean}}});
        check(b.freeze()->bitset_extent(0)==1);
    }
    for(bool key:{false,true}) {
        TypeArenaBuilder b({{3,3},64}); for(int i=0;i<3;++i)b.reserve_node();
        b.define_node(0,BitsetSpec{"B",1,{{"a",0,1,Kind::Boolean}}});
        b.define_node(1,AliasSpec{"A",0});
        b.define_node(2,StructSpec{"S",AggregateExt::Final,{},{{0,"bits",1,key,false,key}}});
        if(key) rejects<std::invalid_argument>([&]{b.freeze();});
        else check(b.freeze()->size()==3);
    }
    // Long chains use iterative validation without flattened field copies.
    for(bool enough:{false,true}) {
        constexpr NodeId depth=4000;
        TypeArenaBuilder b({{depth,depth},enough?40000u:10000u});
        for(NodeId i=0;i<depth;++i)b.reserve_node();
        for(NodeId i=0;i<depth;++i) {
            auto base=i?std::optional<NodeId>{i-1}:std::optional<NodeId>{};
            b.define_node(i,BitsetSpec{"B"+std::to_string(i),1,{{"m"+std::to_string(i),0,1,Kind::Boolean}},base});
        }
        if(enough) check(b.freeze()->bitfield_position(depth-1,0)==depth-1);
        else rejects<std::length_error>([&]{b.freeze();});
    }
}
