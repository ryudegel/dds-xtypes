// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/ScopeArena.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
static void check(bool ok) { if (!ok) std::abort(); }
template<class E,class F> static void fails(F f) {
    try { f(); } catch (const E&) { return; }
    std::abort();
}
int main() {
    using K = ScopeSymbolKind;
    const ArenaLimits al{{32,32},2000};
    const ScopeLimits sl{64,4096,512,64};
    ScopeArenaBuilder b(al,sl,4), foreign(al,sl,4);
    auto m=b.reserve_node(), a=b.reserve_node(), base=b.reserve_node(), ba=b.reserve_node(), child=b.reserve_node();
    auto f=foreign.reserve_node();
    b.declare_other("Ready",K::Constant); // separate lexical namespace
    b.declare_type("Mask",K::Bitmask,m);
    b.define_node(m,BitmaskSpec{"Mask",64,Extensibility::Final,{{"Ready",0},{"long",63}}},{},{{},{"Ready","_long"}});
    b.declare_type("MaskAlias",K::Alias,a);
    b.define_node(a,AliasSpec{"MaskAlias",b.local_id(m)},{m});
    b.declare_type("Base",K::Bitset,base);
    b.define_node(base,BitsetSpec{"Base",8,{{"first",2,1,Kind::Boolean}}});
    b.declare_type("BaseAlias",K::Alias,ba);
    b.define_node(ba,AliasSpec{"BaseAlias",b.local_id(base)},{base});
    b.declare_type("Child",K::Bitset,child);
    b.define_node(child,BitsetSpec{"Child",4,{{"second",1,2,Kind::Byte}},b.local_id(ba)},{ba});
    auto model=b.freeze();
    auto flag=model->lookup_bitflag(a,"_long");
    check(model->local_id(flag.bitmask)==b.local_id(m) && flag.index==1);
    check(model->bitflag_value(flag)==0x8000000000000000ULL);
    check(model->bitflag_value(model->lookup_bitflag(m,"Ready"))==1);
    auto first=model->lookup_bitfield(child,"first"), second=model->lookup_bitfield(child,"second");
    check(model->local_id(first.bitset)==b.local_id(base) && first.index==0);
    check(model->local_id(second.bitset)==b.local_id(child) && second.index==0);
    check(model->bitfield_position(first)==2 && model->bitfield_position(second)==9);
    check(model->bitfield_at(second).width==2);
    check(model->scopes().at(model->scopes().lookup(0,"Ready")).kind==K::Constant);
    fails<std::invalid_argument>([&]{model->scopes().lookup(0,"Mask::Ready");});
    fails<std::invalid_argument>([&]{model->lookup_bitflag(m,"long");});
    fails<std::invalid_argument>([&]{model->lookup_bitflag(m,"ready");});
    fails<std::invalid_argument>([&]{model->lookup_bitfield(child,"First");});
    fails<std::invalid_argument>([&]{model->lookup_bitfield(child,"Base::first");});
    fails<std::invalid_argument>([&]{model->lookup_bitflag(m,std::string(258,'a'));});
    fails<std::invalid_argument>([&]{model->lookup_bitflag(child,"Ready");});
    fails<std::invalid_argument>([&]{model->lookup_bitfield(a,"first");});
    fails<std::invalid_argument>([&]{model->lookup_bitflag(f,"Ready");});
    fails<std::invalid_argument>([&]{model->bitfield_at({f,0});});
    fails<std::out_of_range>([&]{model->bitflag_at({m,2});});
    fails<std::out_of_range>([&]{model->bitfield_at({child,1});});
    fails<std::out_of_range>([&]{model->lookup_bitflag(m,"absent");});
    fails<std::out_of_range>([&]{model->lookup_bitfield(base,"second");});
    fails<std::length_error>([&]{model->lookup_bitflag(a,"_long",3);});
    check(model->lookup_bitflag(a,"_long",4).index==1);
    fails<std::length_error>([&]{model->lookup_bitfield(child,"first",4);});
    check(model->lookup_bitfield(child,"first",5).index==0);
    auto later=b.reserve_node();b.declare_type("Later",K::Bitmask,later);
    b.define_node(later,BitmaskSpec{"Later",8,Extensibility::Final,{{"New",1}}});
    fails<std::invalid_argument>([&]{model->lookup_bitflag(later,"New");});
    check(b.freeze()->bitflag_value(b.freeze()->lookup_bitflag(later,"New"))==2);
}
