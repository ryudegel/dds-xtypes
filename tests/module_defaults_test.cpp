// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/ScopeSession.hpp>
#include <dds/xtypes/detail/MemberId.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
static void check(bool ok) { if (!ok) std::abort(); }
template<class E, class F> static void fails(F f) {
    try { f(); } catch (const E&) { return; }
    std::abort();
}
static void expect(ScopeDefaults value, AutoId autoid, bool nested) {
    check(value.autoid == autoid && value.nested == nested);
}
int main() {
    using A = AnnotationSetting<AutoId>;
    using B = AnnotationSetting<bool>;
    using K = ScopeSymbolKind;
    ScopeSession s({32,1024,128,32}, 4);
    expect(s.current_defaults(), AutoId::Sequential, false);
    auto m = s.enter_module("M", {A::bare(), B::bare()});
    expect(s.current_defaults(), AutoId::Hash, true);
    check(assign_member_ids(s.current_defaults().autoid, {}, {{"color", {}, {}}})[0] == 0x0fa5dd70u);
    auto n = s.enter_module("N", {{}, B::explicit_value(false)});
    expect(s.current_defaults(), AutoId::Hash, false);
    auto t = s.begin_aggregate("T", K::Structure, 0);
    expect(s.current_defaults(), AutoId::Hash, false);
    s.leave(t); s.leave(n);
    expect(s.current_defaults(), AutoId::Hash, true);
    auto p = s.enter_module("P", {A::explicit_value(AutoId::Sequential), {}});
    expect(s.current_defaults(), AutoId::Sequential, true);
    check(assign_member_ids(s.current_defaults().autoid, {}, {{"color", {}, {}}})[0] == 0);
    s.leave(p); s.leave(m);
    expect(s.current_defaults(), AutoId::Sequential, false);
    auto snapshot = s.snapshot();
    check(snapshot->module_defaults(m).declared.autoid.present());
    check(!snapshot->module_defaults(m).declared.autoid.argument());
    check(snapshot->module_defaults(n).declared.default_nested.argument() == false);
    check(!snapshot->module_defaults(n).declared.autoid.present());
    expect(snapshot->enclosing_defaults(t), AutoId::Hash, false);
    fails<std::invalid_argument>([&]{snapshot->module_defaults(t);});
    fails<std::out_of_range>([&]{snapshot->module_defaults(99);});
    fails<std::invalid_argument>([&]{s.enter_module("M", {A::explicit_value(AutoId::Sequential), {}});});
    fails<std::invalid_argument>([&]{s.enter_module("M", {{}, B::explicit_value(false)});});
    check(s.current()==0 && s.depth()==0 && s.snapshot()->size()==snapshot->size());
    check(s.enter_module("M")==m);
    expect(s.current_defaults(), AutoId::Hash, true);
    check(s.enter_module("N")==n);
    expect(s.current_defaults(), AutoId::Hash, false);
    s.leave(n); s.leave(m);
    check(s.enter_module("M", {A::explicit_value(AutoId::Hash), B::explicit_value(true)})==m);
    s.leave(m);
    check(!s.snapshot()->module_defaults(m).declared.autoid.argument()); // first occurrence retained
    fails<std::invalid_argument>([&]{s.enter_module("Bad", {A::explicit_value(static_cast<AutoId>(99)), {}});});
    check(s.current()==0 && s.snapshot()->size()==snapshot->size());
    auto good=s.enter_module("Bad"); s.leave(good);
    check(snapshot->size()+1==s.snapshot()->size());
    auto plain=s.enter_module("Plain"); s.leave(plain);
    fails<std::invalid_argument>([&]{s.enter_module("Plain", {A::bare(), {}});});
    check(s.enter_module("Plain")==plain); s.leave(plain);
    ScopeSession configurable({8,128,64,16},2,{AutoId::Hash,true});
    auto c=configurable.enter_module("C");
    expect(configurable.current_defaults(),AutoId::Hash,true);
    configurable.leave(c);
    fails<std::invalid_argument>([]{ScopeSession bad({8,128,64,16},2,{static_cast<AutoId>(99),false});});
    ScopeSession limited({1,32,32,8},2);
    auto l=limited.enter_module("L",{A::bare(),{}});
    fails<std::length_error>([&]{limited.enter_module("No");});
    check(limited.current()==l);limited.leave(l);
    check(limited.enter_module("L")==l);limited.leave(l);
    expect(limited.snapshot()->module_defaults(l).effective,AutoId::Hash,false);
    ScopeSession depth({4,32,32,8},0);
    fails<std::length_error>([&]{depth.enter_module("No",{A::bare(),B::bare()});});
    check(depth.snapshot()->size()==1);
    ScopeSession bounded({8,128,64,1},3);
    auto bm=bounded.enter_module("M");
    auto bt=bounded.begin_aggregate("T",K::Structure,0);
    fails<std::length_error>([&]{bounded.current_defaults();});
    fails<std::length_error>([&]{bounded.enter_module("No");});
    check(bounded.current()==bt && bounded.depth()==2);
    bounded.leave(bt); bounded.leave(bm);
    check(bounded.snapshot()->size()==3);
    // Reopening must compare masks relative to the original parent, not
    // to the already restricted effective mask (both declaration orders).
    ScopeRegistry masks({16,256,64,16});
    auto narrow=masks.declare_module(0,"Narrow",{{},{},1u});
    auto wide=masks.declare_module(0,"Wide",{{},{},5u});
    fails<std::invalid_argument>([&]{masks.declare_module(0,"Narrow",{{},{},5u});});
    fails<std::invalid_argument>([&]{masks.declare_module(0,"Wide",{{},{},1u});});
    check(masks.declare_module(0,"Narrow")==narrow);
    check(masks.module_defaults(narrow).effective.representations==1u);
    check(masks.module_defaults(wide).effective.representations==5u);
    auto child=masks.declare_module(narrow,"Child",{{},{},5u});
    check(masks.declare_module(narrow,"Child",{{},{},1u})==child);
    check(masks.module_defaults(child).declared.representations==5u);
    check(masks.module_defaults(child).effective.representations==1u);
    fails<std::invalid_argument>([&]{masks.declare_module(narrow,"Child",{{},{},4u});});
    auto zero=masks.declare_module(0,"Zero",{{},{},0u});
    fails<std::invalid_argument>([&]{masks.declare_module(0,"Zero",{{},{},4u});});
    check(masks.declare_module(0,"Zero",{{},{},0u})==zero);
    check(masks.declare_module(0,"Zero")==zero);
    auto zero_child=masks.declare_module(zero,"Child",{{},{},4u});
    check(masks.declare_module(zero,"Child",{{},{},1u})==zero_child);
    check(masks.module_defaults(zero_child).declared.representations==4u);
    // Existing low-level declare API uses the same module policy path.
    ScopeRegistry raw({8,128,64,16});
    auto r=raw.declare(0,"R",K::Module);
    expect(raw.module_defaults(r).effective,AutoId::Sequential,false);
    check(raw.declare_module(0,"R")==r);
    fails<std::invalid_argument>([&]{raw.declare_module(0,"R",{A::bare(),{}});});
}
