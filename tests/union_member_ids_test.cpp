// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/UnionMemberIds.hpp>
#include <cstdlib>
#include <iostream>
using namespace dds::xtypes::detail;
void check(bool ok) { if(!ok) {std::cerr<<"union member ID check failed\n";std::exit(1);} }
template<class F> void rejects(F f) {try{f();}catch(const std::invalid_argument&){return;}check(false);}
int main() {
    using P=UnionIdPolicy;
    using R=MemberIdRange;
    using Ids=std::vector<std::uint32_t>;
    constexpr auto seq=AutoId::Sequential;
    constexpr auto hash=AutoId::Hash;
    for(auto p:{P::SeparateDiscriminator,P::ReserveZero}) {
        const auto start=p==P::ReserveZero?1u:0u;
        check(assign_union_branch_ids(p,seq,{},{{"a",{},{}},{"b",7,{}},{"c",{},{}}})==Ids({start,7,8}));
        check(assign_union_branch_ids(p,seq,{},{{"a",11,{}},{"b",3,{}},{"c",{},{}}})==Ids({11,3,4}));
        rejects([&]{assign_union_branch_ids(p,seq,{},{{"a",4,{}},{"b",3,{}},{"c",{},{}}});});
        rejects([&]{assign_union_branch_ids(p,seq,{4,3},{{"c",{},{}}});});
        check(assign_union_branch_ids(p,seq,{9,3},{{"d",{},{}}})==Ids({4}));
        check(assign_union_branch_ids(p,hash,{},{{"color",{},{}},{"size",{},std::string("shapesize")}})==Ids({0x0fa5dd70,0x047790da}));
        check(assign_union_branch_ids(p,seq,{},{{"color",{},std::string{}}})==Ids({0x0fa5dd70}));
        check(assign_union_branch_ids(p,seq,{},{{"last",max_wire_member_id,{}}},R::Full28Bit)==Ids({max_wire_member_id}));
        rejects([&]{assign_union_branch_ids(p,seq,{max_wire_member_id},{{"x",{},{}}},R::Full28Bit);});
        rejects([&]{assign_union_branch_ids(p,seq,{},{{"last",max_wire_member_id,{}}});});
        rejects([&]{assign_union_branch_ids(p,seq,{2,2},{});});
        rejects([&]{assign_union_branch_ids(p,seq,{2},{{"a",2,{}}});});
        rejects([&]{assign_union_branch_ids(p,seq,{},{{"a",2,{}},{"b",2,{}}});});
        rejects([&]{assign_union_branch_ids(p,seq,{},{{"a",2,{}},{"a",3,{}}});});
        rejects([&]{assign_union_branch_ids(p,seq,{},{{"discriminator",2,{}}});});
        rejects([&]{assign_union_branch_ids(p,seq,{},{{"a",2,std::string("color")}});});
        rejects([&]{assign_union_branch_ids(p,hash,{0x0fa5dd70},{{"color",{},{}}});});
        rejects([&]{assign_union_branch_ids(p,hash,{},{{"m63227",{},{}}});});
        check(assign_union_branch_ids(p,hash,{},{{"m63227",{},{}}},R::Full28Bit)==Ids({0x0fffd2a8}));
        rejects([&]{assign_union_branch_ids(p,seq,{}, {},static_cast<R>(99));});
        rejects([&]{assign_union_branch_ids(p,static_cast<AutoId>(99),{}, {});});
    }
    check(assign_union_branch_ids(P::SeparateDiscriminator,seq,{},{{"a",0,{}}})==Ids({0}));
    rejects([]{assign_union_branch_ids(P::ReserveZero,seq,{},{{"a",0,{}}});});
    rejects([]{assign_union_branch_ids(P::ReserveZero,seq,{0},{{"a",{},{}}});});
    rejects([]{assign_union_branch_ids(static_cast<P>(99),seq,{}, {});});
    check(assign_union_branch_ids(P::ReserveZero,seq,{},{}).empty());
    // The inherited list ends at the last declared branch, not its largest ID.
    check(assign_union_branch_ids(P::ReserveZero,seq,{20,3},{{"a",{},{}},{"b",{},{}}})==Ids({4,5}));
    // Explicit and implicit allocation must not silently skip a used ID.
    rejects([]{assign_union_branch_ids(P::ReserveZero,seq,{4,3},{{"x",{},{}}});});
    std::cout<<"union_member_ids_test: PASS\n";
}
