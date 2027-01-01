// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/ScopedTypeUsage.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
static void check(bool ok) { if (!ok) std::abort(); }
template<class E,class F> static void fails(F f) {
    try { f(); } catch (const E&) { return; }
    std::abort();
}
int main() {
    using K=ScopeSymbolKind;
    using R=RepresentationId;
    const ArenaLimits al{{32,32},1000};
    const ScopeLimits sl{64,4096,512,64};
    ScopeArenaBuilder b(al,sl,8,1000000,{AutoId::Sequential,false,0x80000007u});
    ScopeArenaBuilder other(al,sl,8);
    auto foreign=other.reserve_node();
    auto p=b.reserve_node(); b.define_node(p,PrimitiveSpec{Kind::Int32});
    auto global=b.reserve_node(); b.declare_type("Global",K::Alias,global);
    b.define_node(global,AliasSpec{"Global",b.local_id(p)},{p});
    auto m=b.enter_module("M",{{},{},0x80000005u});
    check(b.current_defaults().representations==0x80000005u);
    auto n=b.enter_module("N",{{},{},6u});
    check(b.current_defaults().representations==4u);
    auto s=b.reserve_node(); auto ss=b.begin_aggregate("S",K::Structure,s);
    b.define_node(s,StructSpec{"M::N::S",AggregateExt::Final,{},{{0,"v",b.local_id(p)}}},{p});
    b.leave(ss); b.leave(n);
    auto mask=b.reserve_node(); b.declare_type("Mask",K::Bitmask,mask);
    b.define_node(mask,BitmaskSpec{"M::Mask",8,Extensibility::Final,{{"Flag",0}}});
    auto z=b.enter_module("Z",{{},{},2u});
    auto e=b.reserve_node();
    b.define_enumeration("E",e,EnumSpec{"M::Z::E",32,Extensibility::Final,{{"A",0}}},{"A"});
    b.leave(z); b.leave(m);
    check(b.current_defaults().representations==0x80000007u);
    auto first=b.freeze();
    check(first->scopes().module_defaults(m).declared.representations==0x80000005u);
    check(first->scopes().module_defaults(n).effective.representations==4u);
    check(first->scopes().module_defaults(z).effective.representations==0u);
    auto restricted=scoped_representation_restriction(*first,s,5u);
    check(restricted.enclosing==4u && restricted.declared==5u && restricted.effective()==4u);
    check(restricted.permits(R::Xcdr2) && !restricted.permits(R::Xcdr1));
    check(scoped_representation_restriction(*first,mask).effective()==0x80000005u);
    check(scoped_representation_restriction(*first,mask).available(all_representations)==5u);
    check(scoped_representation_restriction(*first,global).effective()==0x80000007u);
    check(scoped_representation_restriction(*first,e).effective()==0u);
    check(scoped_representation_restriction(*first,s,0u).effective()==0u);
    fails<std::invalid_argument>([&]{scoped_representation_restriction(*first,p);});
    fails<std::invalid_argument>([&]{scoped_representation_restriction(*first,foreign);});
    TypeUsageBuilder usage(first->arena_ref());
    usage.add(first->local_id(s),{{},restricted});
    check(usage.freeze()->at(first->local_id(s)).representations.effective()==4u);
    fails<std::invalid_argument>([&]{b.enter_module("M",{{},{},1u});});
    check(b.current()==0);
    check(b.enter_module("M")==m);
    check(b.enter_module("N",{{},{},4u})!=0); // equivalent effective mask on reopen
    b.leave(n); b.leave(m);
    auto later=b.reserve_node(); b.declare_type("Later",K::Alias,later);
    b.define_node(later,AliasSpec{"Later",b.local_id(p)},{p});
    fails<std::invalid_argument>([&]{scoped_representation_restriction(*first,later);});
    check(b.freeze()->declaration_defaults(later).representations==0x80000007u);
    check(first->declaration_defaults(s).representations==4u);
    ScopeArenaBuilder unrestricted(al,sl,4);
    check(unrestricted.current_defaults().representations==all_representations);
}
