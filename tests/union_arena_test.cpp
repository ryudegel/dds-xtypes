// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/TypeArena.hpp>
#include <cstdlib>
#include <iostream>
using namespace dds::xtypes::detail;
void check(bool ok) { if (!ok) { std::cerr << "union arena check failed\n"; std::exit(1); } }
template<class E,class F> void rejects(F f) { try { f(); } catch (const E&) { return; } check(false); }
DiscriminatorValue s(std::int64_t v) { return v; }
DiscriminatorValue u(std::uint64_t v) { return v; }
int main() {
    constexpr auto ext=AggregateExt::Mutable;
    {
        TypeArenaBuilder b({{5,8},100});
        for (int i=0;i<5;++i) b.reserve_node();
        b.define_node(0,UnionSpec{"U",ext,1,{{7,"a",3,{{s(-2),u(3)}}},{9,"b",4,{{},true}}},true});
        b.define_node(1,AliasSpec{"Disc",2});
        b.define_node(2,EnumSpec{"E",32,Extensibility::Final,{{"A",-2},{"B",3},{"C",8}}});
        b.define_node(3,PrimitiveSpec{Kind::Int32});
        b.define_node(4,StringSpec{Kind::String8,0});
        auto a=b.freeze();
        check(a->select_union_branch(0,s(-2))==0 && a->select_union_branch(0,u(3))==0);
        check(a->select_union_branch(0,s(8))==1);
        check(std::get<UnionSpec>(a->at(0)).branches[1].id==9);
        rejects<std::invalid_argument>([&]{a->select_union_branch(0,s(0));});
        rejects<std::out_of_range>([&]{a->select_union_branch(3,s(0));});
        check(b.freeze()->select_union_branch(0,s(8))==1);
    }
    for (auto kind : {Kind::Boolean,Kind::Float32,Kind::UInt64}) {
        TypeArenaBuilder b({{2,3},32}); b.reserve_node(); b.reserve_node();
        b.define_node(0,PrimitiveSpec{kind});
        b.define_node(1,UnionSpec{"U",ext,0,{{1,"m",0,{{u(UINT64_MAX)}}}}});
        if (kind==Kind::UInt64) {
            auto a=b.freeze(); check(a->select_union_branch(1,u(UINT64_MAX))==0);
            check(!a->select_union_branch(1,u(0)));
            check(a->union_default_discriminator(1)==u(0) && !a->union_default_selection(1));
            rejects<std::overflow_error>([&]{a->union_checked_v13_labels(1,0);});
        } else rejects<std::invalid_argument>([&]{b.freeze();});
    }
    {
        TypeArenaBuilder b({{2,4},32}); b.reserve_node(); b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});
        auto bad=[&](std::vector<UnionBranch> branches){
            rejects<std::invalid_argument>([&]{b.define_node(1,UnionSpec{"U",ext,0,branches});});
        };
        bad({{1,"discriminator",0,{{s(0)}}}});
        bad({{1,"Discriminator",0,{{s(0)}}}});
        bad({{1,"DISCRIMINATOR",0,{{s(0)}}}});
        bad({{1,"a",0,{{s(0)}}},{1,"b",0,{{s(1)}}}});
        bad({{1,"a",0,{{s(0)}}},{2,"a",0,{{s(1)}}}});
        bad({{max_wire_member_id+1,"a",0,{{s(0)}}}});
        bad({});
        b.define_node(1,UnionSpec{"U",ext,0,{{1,"a",0,{{s(0)}}},{2,"b",0,{{u(0)}}}}});
        rejects<std::invalid_argument>([&]{b.freeze();});
    }
    {
        TypeArenaBuilder b({{2,3},32}); b.reserve_node(); b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});
        b.define_node(1,UnionSpec{"U",ext,0,{{1,"a",0,{{},true}},{2,"b",0,{{},true}}}});
        rejects<std::invalid_argument>([&]{b.freeze();});
    }
    // Recursive branches through sequences are legal storage shapes; inline self cycles are not.
    for (bool indirect : {false,true}) {
        TypeArenaBuilder b({{3,3},40}); for(int i=0;i<3;++i)b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Boolean});
        b.define_node(1,UnionSpec{"U",ext,0,{{1,"next",indirect?2u:1u,{{u(1)}}}}});
        b.define_node(2,SequenceSpec{1,0});
        if(indirect) check(b.freeze()->select_union_branch(1,u(1))==0);
        else rejects<std::invalid_argument>([&]{b.freeze();});
    }
    // A keyed discriminator excludes non-key branches from the selected key projection.
    for (bool key : {false,true}) {
        TypeArenaBuilder b({{4,6},64}); for(int i=0;i<4;++i)b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});
        b.define_node(1,MapSpec{0,0,0});
        b.define_node(2,UnionSpec{"U",ext,0,{{1,"m",1,{{s(1)}}}},key});
        b.define_node(3,StructSpec{"Outer",ext,{},{{0,"k",2,true,false,true}}});
        if(key) check(b.freeze()->size()==4);
        else rejects<std::invalid_argument>([&]{b.freeze();});
    }
    // Labels count towards the cumulative metadata budget and freeze work budget.
    {
        TypeArenaBuilder b({{2,2},32,2,100}); b.reserve_node(); b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});
        rejects<std::length_error>([&]{b.define_node(1,UnionSpec{"U",ext,0,{{1,"m",0,{{s(0),s(1)}}}}});});
        b.define_node(1,UnionSpec{"U",ext,0,{{1,"m",0,{{s(0)}}}}});
        check(b.freeze()->select_union_branch(1,s(0))==0);
    }
    {
        TypeArenaBuilder b({{2,2},5}); b.reserve_node(); b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});
        b.define_node(1,UnionSpec{"U",ext,0,{{1,"m",0,{{s(0),s(1),s(2)}}}}});
        rejects<std::length_error>([&]{b.freeze();});
    }
}
