// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/AnnotationAttachments.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
namespace {
void check(bool ok) {if (!ok) std::abort();}
template<class E,class F> void rejects(F f) {try {f();} catch(const E&) {return;} std::abort();}
}
int main() {
    using P=AnnotationOmissionPolicy;
    TypeArenaBuilder b({{2,0},100}); b.reserve_node(); b.reserve_node();
    b.define_node(0,PrimitiveSpec{Kind::Int32});
    b.define_node(1,StringSpec{Kind::String8,0});
    const auto arena=b.freeze();
    const auto num=[](std::int64_t x){return AnnotationValue{x};};
    auto a=std::make_shared<const AnnotationDeclaration>(arena,"A",std::vector<AnnotationParameter>{
        {"Count",0,{}},{"Text",1,AnnotationValue{std::string("default")}}});
    const auto expected=std::vector<AnnotationValue>{num(7),std::string("test")};
    check(a->apply_named({{"TEXT",std::string("test")},{"cOuNt",num(7)}})==expected);
    check(a->apply_named({{"Text",std::string("test")},{"Count",num(7)}},P::Idl42)==expected);
    check(a->apply_bare()[0]==num(0));
    check(a->apply_named({})==a->apply_bare());
    rejects<std::invalid_argument>([&]{a->apply_named({{"count",num(7)}},P::Idl42);});
    rejects<std::invalid_argument>([&]{a->apply_named({{"Count",num(7)},{"COUNT",num(8)}});});
    rejects<std::invalid_argument>([&]{a->apply_named({{"unknown",num(7)}});});
    rejects<std::invalid_argument>([&]{a->apply_named({{"",num(7)}});});
    rejects<std::invalid_argument>([&]{a->apply_named({{std::string(257,'x'),num(7)}});});
    rejects<std::invalid_argument>([&]{a->apply_named({{"Count",true}});});
    rejects<std::invalid_argument>([&]{a->apply_named({{"Text",std::string("x")}},P::Idl42);});
    rejects<std::invalid_argument>([&]{a->apply_bare(P::Idl42);});
    rejects<std::invalid_argument>([&]{a->apply_named({},P::Idl42);});
    rejects<std::invalid_argument>([&]{a->apply_positional(num(7));});
    rejects<std::invalid_argument>([&]{a->apply_bare(static_cast<P>(99));});
    auto one=std::make_shared<const AnnotationDeclaration>(arena,"One",std::vector<AnnotationParameter>{{"value",0,num(1)}});
    check(one->apply_bare(P::Idl42)[0]==num(1));
    check(one->apply_positional(num(2),P::Idl42)[0]==num(2));
    check(one->apply_positional(num(3))[0]==num(3));
    const AnnotationDeclaration marker(arena,"Marker",{});
    check(marker.apply_bare(P::Idl42).empty());
    rejects<std::invalid_argument>([&]{marker.apply_positional(num(2));});
    const AnnotationDeclaration required(arena,"Required",{{"value",0,{}}});
    rejects<std::invalid_argument>([&]{required.apply_bare(P::Idl42);});
    check(required.apply_positional(num(4),P::Idl42)[0]==num(4));
    const AnnotationDeclaration both(arena,"Both",{{"a",0,num(1)},{"b",0,num(2)}});
    rejects<std::invalid_argument>([&]{both.apply_bare(P::Idl42);});
    check(both.apply_named({{"a",num(5)}},P::Idl42)==std::vector<AnnotationValue>{num(5),num(2)});
    // Declaration construction costs four steps. Named application of the
    // second member costs five (one argument, two comparisons, two values).
    const AnnotationDeclaration small(arena,"Small",{{"a",0,{}},{"b",0,{}}},{2,32,4});
    rejects<std::length_error>([&]{small.apply_named({{"b",num(2)}});});
    check(small.apply_named({{"a",num(1)}})[0]==num(1));
    // Named/source form failure leaves retained application quotas unchanged.
    AnnotationAttachmentBuilder attached(arena,{3,4,56});
    const AnnotationSite site{0,AnnotationSiteKind::Type};
    rejects<std::invalid_argument>([&]{attached.add_custom_named(site,a,{{"count",num(7)}},P::Idl42);});
    check(attached.freeze()->at(site).empty());
    attached.add_custom_named(site,a,{{"Count",num(7)},{"Text",std::string("test")}},P::Idl42);
    attached.add_custom_bare(site,one,P::Idl42);
    attached.add_custom_positional(site,one,num(4),P::Idl42);
    const auto snapshot=attached.freeze();
    check(snapshot->at(site).size()==3 && snapshot->at(site)[0].values==expected);
    check(snapshot->at(site)[1].values[0]==num(1) && snapshot->at(site)[2].values[0]==num(4));
    rejects<std::length_error>([&]{attached.add_custom_bare(site,one);});
}
