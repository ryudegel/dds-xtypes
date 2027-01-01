// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/ScopeSession.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
namespace {
void check(bool ok) { if (!ok) std::abort(); }
template<class E,class F> void rejects(F f) {
    try { f(); } catch (const E&) { return; }
    std::abort();
}
}
int main() {
    using K=ScopeSymbolKind;
    using C=AnnotationNameCase;
    ScopeSession s({32,1024,300,64},4);
    const auto global=s.declare_annotation("Tag");
    const auto type=s.declare("Tag",K::Alias,0);
    check(global!=type && s.lookup("Tag")==type && s.lookup_annotation("tAG")==global);
    check(s.at(global).kind==K::Annotation && !s.at(global).node);
    check(s.at(global).state==DeclarationState::Complete);
    check(s.qualified_name(global)=="::Tag");
    rejects<std::invalid_argument>([&]{s.lookup_annotation("tag",C::Exact);});
    rejects<std::invalid_argument>([&]{s.declare_annotation("TAG");});
    rejects<std::invalid_argument>([&]{s.declare("Other",K::Annotation);});
    rejects<std::invalid_argument>([&]{s.lookup_annotation("Tag",static_cast<C>(99));});
    const auto m=s.enter_module("M");
    check(s.lookup_annotation("Tag",C::Exact)==global);
    // Looking up an outer annotation neither introduces a normal symbol nor
    // prevents a later local annotation declaration.
    const auto local=s.declare_annotation("Tag");
    check(local!=global && s.lookup_annotation("TAG")==local);
    check(s.lookup_annotation("::Tag")==global && s.lookup("Tag")==type);
    const auto local_type=s.declare("Tag",K::Alias,1);
    check(s.lookup("Tag")==local_type);
    const auto only=s.declare_annotation("OnlyAnnotation");
    rejects<std::out_of_range>([&]{s.lookup("OnlyAnnotation");});
    const auto escaped=s.declare_annotation("_struct");
    check(s.lookup_annotation("_STRUCT")==escaped);
    rejects<std::invalid_argument>([&]{s.lookup_annotation("struct");});
    const auto n=s.enter_module("N");
    check(s.lookup_annotation("Tag")==local);
    check(s.lookup_annotation("::M::tAg")==local);
    check(s.lookup_annotation("M::Tag",C::Exact)==local);
    check(s.lookup_annotation("::M::OnlyAnnotation")==only);
    rejects<std::invalid_argument>([&]{s.lookup_annotation("::m::Tag");});
    rejects<std::invalid_argument>([&]{s.lookup_annotation("::M::tag",C::Exact);});
    rejects<std::invalid_argument>([&]{s.lookup_annotation("::M::Tag::Child");});
    rejects<std::out_of_range>([&]{s.lookup_annotation("Missing");});
    for (auto bad:{"","::","M::","M::::Tag","__Tag","9Tag","@Tag"})
        rejects<std::invalid_argument>([&]{s.lookup_annotation(bad);});
    s.leave(n); s.leave(m);
    const auto first=s.snapshot();
    check(first->lookup_annotation(n,"Tag")==local);
    check(first->lookup(0,"Tag")==type && first->symbol_for(1)==local_type);
    check(first->qualified_name(local)=="::M::Tag");
    check(s.enter_module("M")==m);
    const auto later=s.declare_annotation("Later");
    s.leave(m);
    rejects<std::out_of_range>([&]{first->lookup_annotation(m,"Later");});
    check(s.snapshot()->lookup_annotation(m,"Later")==later);
    // Annotation entries and ordinary entries share the same count/byte quota.
    ScopeRegistry limited({3,3,300,8});
    const auto ordinary=limited.declare(0,"A",K::Other);
    const auto ann=limited.declare_annotation(0,"A");
    rejects<std::length_error>([&]{limited.declare_annotation(0,"Larger");});
    rejects<std::invalid_argument>([&]{limited.declare_annotation(0,"a");});
    check(limited.declare_annotation(0,"B")!=ann);
    rejects<std::length_error>([&]{limited.declare(0,"C",K::Other);});
    check(limited.lookup(0,"A")==ordinary && limited.lookup_annotation(0,"a")==ann);
    // Explicit occurrence registration is separate from strict single declaration.
    ScopeSession repeated({5,8,64,16},2);
    const auto d0=repeated.declare_annotation_definition("Tag");
    const auto before=repeated.snapshot();
    const auto d1=repeated.declare_annotation_definition("Tag");
    check(d0.annotation==d1.annotation && d0.ordinal==0 && d1.ordinal==1);
    rejects<std::invalid_argument>([&]{repeated.declare_annotation_definition("TAG");});
    rejects<std::invalid_argument>([&]{repeated.declare_annotation("Tag");});
    const auto module=repeated.enter_module("M");
    const auto child=repeated.declare_annotation_definition("Tag");
    check(child.annotation!=d0.annotation && child.ordinal==0);
    repeated.leave(module);
    const auto d2=repeated.declare_annotation_definition("Tag");
    check(d2.annotation==d0.annotation && d2.ordinal==2);
    rejects<std::length_error>([&]{repeated.declare_annotation_definition("Tag");});
    const auto after=repeated.snapshot();
    check(before->annotation_definition_count(d0.annotation)==1);
    check(after->annotation_definition_count(d0.annotation)==3 && after->annotation_count()==2);
    check(after->annotation_definition_count(child.annotation)==1);
    rejects<std::invalid_argument>([&]{after->annotation_definition_count(module);});
    ScopeRegistry bounds({4,1024,300,2});
    const auto a=bounds.declare_annotation(0,"A");
    const auto mod=bounds.declare_module(0,"M");
    check(bounds.lookup_annotation(0,"a")==a);
    rejects<std::length_error>([&]{bounds.lookup_annotation(mod,"a");});
    rejects<std::invalid_argument>([&]{bounds.declare_annotation(0,std::string(257,'x'));});
    rejects<std::length_error>([&]{bounds.declare_annotation(0,std::string(301,'x'));});
    rejects<std::invalid_argument>([&]{bounds.declare_annotation(a,"Bad");});
    ScopeRegistry forward({4,128,64,8});
    const auto f=forward.declare(0,"F",K::Structure,0,true);
    rejects<std::invalid_argument>([&]{forward.declare_annotation(f,"Bad");});
    const auto same=forward.declare_annotation(0,"F");
    check(forward.lookup_annotation(0,"f")==same && forward.lookup(0,"F")==f);
}
