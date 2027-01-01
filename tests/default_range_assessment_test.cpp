// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/NumericRanges.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
namespace {
void check(bool ok) { if (!ok) std::abort(); }
template<class E,class F> void rejects(F f) {
    try { f(); } catch (const E&) { return; }
    std::abort();
}
void expect(DefaultRangeAssessment a,MemberDefaultKind kind,DefaultRangeStatus status) {
    check(a.kind==kind && a.status==status);
}
}
int main() {
    using K=MemberDefaultKind;
    using S=DefaultRangeStatus;
    using Q=std::array<std::uint8_t,16>;
    const auto s=[](std::int64_t v){return AnnotationValue{v};};
    const auto u=[](std::uint64_t v){return AnnotationValue{v};};
    TypeArenaBuilder b({{10,20},500});
    for (NodeId i=0;i<10;++i) check(b.reserve_node()==i);
    b.define_node(0,PrimitiveSpec{Kind::Int32});
    b.define_node(1,AliasSpec{"A",0});
    b.define_node(2,AliasSpec{"B",1});
    b.define_node(3,PrimitiveSpec{Kind::UInt64});
    b.define_node(4,PrimitiveSpec{Kind::Float128});
    b.define_node(5,PrimitiveSpec{Kind::Float64});
    b.define_node(6,StringSpec{Kind::String8,0});
    b.define_node(7,SequenceSpec{0,0});
    b.define_node(8,StructSpec{"S",AggregateExt::Final,{},{{0,"x",2},{1,"y",2,false,true},
        {2,"u",3},{3,"q",4},{4,"f",5},{5,"text",6},{6,"seq",7},{7,"free",0}}});
    b.define_node(9,UnionSpec{"U",AggregateExt::Final,0,{{1,"value",2,{{std::int64_t{1}}}}}});
    const auto arena=b.freeze();
    NumericRangeBuilder ranges(arena);
    ranges.add_alias(1,{s(1),s(20)});
    ranges.add_alias(2,{s(3),{}});
    ranges.add_member({8,0},{{},s(5)});
    ranges.add_member({8,2},{u(UINT64_MAX),u(UINT64_MAX)});
    Q one{}; one[0]=0x3f; one[1]=0xff;
    Q neg=one; neg[0]=0xbf;
    ranges.add_member({8,3},{AnnotationValue{neg},AnnotationValue{one}});
    ranges.add_member({8,4},{AnnotationValue{1.0},{}});
    const auto r=ranges.freeze();
    expect(r->assess_default({8,0}),K::TypeDefault,S::OutsideRange);
    expect(r->assess_default({8,1}),K::Absent,S::Absent);
    expect(r->assess_default({8,2}),K::TypeDefault,S::OutsideRange);
    expect(r->assess_default({8,3}),K::TypeDefault,S::WithinRange);
    expect(r->assess_default({8,4}),K::TypeDefault,S::OutsideRange);
    expect(r->assess_default({8,5}),K::TypeDefault,S::Unconstrained);
    expect(r->assess_default({8,6}),K::TypeDefault,S::Unconstrained);
    expect(r->assess_default({8,7}),K::TypeDefault,S::Unconstrained);
    expect(r->assess_default({9,0}),K::TypeDefault,S::OutsideRange);
    MemberDefaultBuilder db(arena);
    db.add({8,0},s(5)); db.add({8,2},u(UINT64_MAX));
    db.add({8,4},AnnotationValue{0.5}); db.add({8,5},std::string(64,'x'));
    db.add({9,0},s(3));
    const auto defaults=db.freeze();
    expect(r->assess_default({8,0},defaults.get()),K::Explicit,S::WithinRange);
    expect(r->assess_default({8,1},defaults.get()),K::Absent,S::Absent);
    expect(r->assess_default({8,2},defaults.get()),K::Explicit,S::WithinRange);
    expect(r->assess_default({8,4},defaults.get()),K::Explicit,S::OutsideRange);
    expect(r->assess_default({8,5},defaults.get()),K::Explicit,S::Unconstrained);
    expect(r->assess_default({9,0},defaults.get()),K::Explicit,S::WithinRange);
    check(*defaults->lookup({8,4}).value==AnnotationValue{0.5});
    std::size_t steps=100;
    rejects<std::invalid_argument>([&]{r->validate_explicit_default({8,4},*defaults->lookup({8,4}).value,steps);});
    // One shared work budget: site (1), three alias/base visits (3),
    // scalar default resolution (3), constant validation (3).
    rejects<std::length_error>([&]{r->assess_default({8,0},nullptr,9);});
    expect(r->assess_default({8,0},nullptr,10),K::TypeDefault,S::OutsideRange);
    rejects<std::length_error>([&]{r->assess_default({8,0},defaults.get(),6);});
    expect(r->assess_default({8,0},defaults.get(),7),K::Explicit,S::WithinRange);
    rejects<std::length_error>([&]{r->assess_default({8,1},nullptr,0);});
    expect(r->assess_default({8,1},nullptr,1),K::Absent,S::Absent);
    MemberDefaultBuilder foreign(b.freeze());
    const auto other=foreign.freeze();
    rejects<std::invalid_argument>([&]{r->assess_default({8,1},other.get());});
    rejects<std::invalid_argument>([&]{r->assess_default({0,0});});
    rejects<std::out_of_range>([&]{r->assess_default({8,99});});
    check(AnnotationDeclaration::scalar_type_default(*arena,2,3)==s(0));
    check(defaults->lookup({8,7}).kind==K::TypeDefault);
    MemberDefaultBuilder alias_defaults(arena);
    alias_defaults.add_alias(1,s(4));
    const auto inherited=alias_defaults.freeze();
    expect(r->assess_default({8,0},inherited.get(),9),K::AliasDefault,S::WithinRange);
    rejects<std::length_error>([&]{r->assess_default({8,0},inherited.get(),8);});
    expect(r->assess_default({8,1},inherited.get(),1),K::Absent,S::Absent);
    alias_defaults.add_alias(2,s(6));
    const auto narrowed=alias_defaults.freeze();
    expect(r->assess_default({8,0},narrowed.get()),K::AliasDefault,S::OutsideRange);
    expect(r->assess_default({9,0},narrowed.get()),K::AliasDefault,S::WithinRange);
    MemberDefaultBuilder unknown(arena,{3,0,3});
    unknown.mark_unknown_alias(2);
    unknown.mark_unknown_member({8,2});
    rejects<std::invalid_argument>([&]{unknown.mark_unknown_member({8,1});});
    rejects<std::invalid_argument>([&]{unknown.mark_unknown_alias(2);});
    const auto unknown_snapshot=unknown.freeze();
    expect(r->assess_default({8,0},unknown_snapshot.get()),K::Unknown,S::Unknown);
    expect(r->assess_default({8,1},unknown_snapshot.get()),K::Absent,S::Absent);
    expect(r->assess_default({8,2},unknown_snapshot.get()),K::Unknown,S::Unknown);
    check(unknown_snapshot->lookup({8,0}).declaring_alias==2u);
    unknown.mark_unknown_member({8,7});
    rejects<std::length_error>([&]{unknown.mark_unknown_member({8,6});});
    expect(r->assess_default({8,7},unknown.freeze().get()),K::Unknown,S::Unknown);
    check(unknown_snapshot->lookup({8,7}).kind==K::TypeDefault);
    MemberDefaultBuilder nearer(arena);
    nearer.mark_unknown_alias(1);
    nearer.add_alias(2,s(4));
    expect(r->assess_default({8,0},nearer.freeze().get()),K::AliasDefault,S::WithinRange);
    rejects<std::invalid_argument>([&]{nearer.add_alias(1,s(4));});
    rejects<std::invalid_argument>([&]{nearer.mark_unknown_alias(2);});
    MemberDefaultBuilder direct(arena);
    direct.mark_unknown_alias(2);
    direct.add({8,0},s(5));
    expect(r->assess_default({8,0},direct.freeze().get()),K::Explicit,S::WithinRange);
    alias_defaults.add({8,0},s(5));
    expect(r->assess_default({8,0},alias_defaults.freeze().get()),K::Explicit,S::WithinRange);

}
