// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/EnumeratedResolver.hpp>
#include <cstdlib>
#include <iostream>
using namespace dds::xtypes::detail;
void check(bool ok) { if(!ok) {std::cerr<<"enumerated resolver check failed\n";std::exit(1);} }
template<class E,class F> void rejects(F f) {try{f();}catch(const E&){return;}check(false);}
int main() {
    const auto e=resolve_enum("E",{{"a",{}},{"b",10},{"c",{},true},{"d",-5},{"e",{}}});
    check(e.bound==32 && e.ext==Extensibility::Appendable && default_literal_index(e.literals)==2);
    const std::int32_t expected[]{0,10,11,-5,-4};
    for(std::size_t i=0;i<5;++i) check(e.literals[i].value==expected[i]);
    const auto edges=resolve_enum("Edges",{{"max",INT32_MAX},{"min",INT32_MIN},{"next",{}}});
    check(edges.literals[2].value==INT32_MIN+1 && default_literal_index(edges.literals)==0);
    for(auto value:{INT64_MIN,INT64_MAX,std::int64_t{INT32_MAX}+1,std::int64_t{INT32_MIN}-1})
        rejects<std::invalid_argument>([&]{resolve_enum("E",{{"a",value}});});
    rejects<std::invalid_argument>([]{resolve_enum("E",{{"a",INT32_MAX},{"b",{}}});});
    rejects<std::invalid_argument>([]{resolve_enum("E",{{"a",1},{"b",1}});});
    rejects<std::invalid_argument>([]{resolve_enum("E",{{"a",{}},{"a",{}}});});
    rejects<std::invalid_argument>([]{resolve_enum("E",{{"a",{},true},{"b",{},true}});});
    rejects<std::invalid_argument>([]{resolve_enum("E",{{"a",127},{"b",{}}},8);});
    check(resolve_enum("E",{{"a",-128},{"b",127}},8).literals.size()==2);
    for(auto bound:{0u,33u,UINT32_MAX}) rejects<std::invalid_argument>([&]{resolve_enum("E",{{"a",{}}},bound);});
    rejects<std::invalid_argument>([]{resolve_enum("E",{});});
    rejects<std::length_error>([]{resolve_enum("E",{{"a",{}}},32,Extensibility::Final,{0});});
    const auto mask=resolve_bitmask("M",{{"a",0},{"b",{}},{"c",4},{"d",2},{"e",{}}},8);
    const std::uint32_t positions[]{0,1,4,2,3};
    for(std::size_t i=0;i<5;++i)check(mask.flags[i].position==positions[i]);
    rejects<std::invalid_argument>([]{resolve_bitmask("M",{{"a",0},{"b",{}},{"c",4},{"d",2},{"e",{}},{"f",{}}},8);});
    rejects<std::invalid_argument>([]{resolve_bitmask("M",{{"a",63},{"b",{}}},64);});
    rejects<std::invalid_argument>([]{resolve_bitmask("M",{{"a",UINT64_MAX}},64);});
    rejects<std::invalid_argument>([]{resolve_bitmask("M",{{"a",0},{"a",1}});});
    rejects<std::invalid_argument>([]{resolve_bitmask("M",{});});
    for(auto bound:{0u,65u,UINT32_MAX}) rejects<std::invalid_argument>([&]{resolve_bitmask("M",{{"a",{}}},bound);});
    std::vector<BitFlagDeclaration> all;
    for(unsigned i=0;i<64;++i) all.push_back({"f"+std::to_string(i),{}});
    const auto wide=resolve_bitmask("Wide",all,64);
    check(wide.flags.back().position==63);
    all.push_back({"extra",{}});
    rejects<std::invalid_argument>([&]{resolve_bitmask("Wide",all,64);});
    // End-to-end lowering: declarations become frozen model nodes and the
    // enum default drives a union's initial branch selection.
    TypeArenaBuilder b({{3,4},100}); for(int i=0;i<3;++i)b.reserve_node();
    b.define_node(0,e); b.define_node(1,wide);
    b.define_node(2,UnionSpec{"U",AggregateExt::Final,0,{{1,"x",1,{{std::int64_t{11}}}}}});
    auto a=b.freeze();
    check(a->union_default_selection(2)==0);
    check(std::get<BitmaskSpec>(a->at(1)).flags.back().position==63);
}
