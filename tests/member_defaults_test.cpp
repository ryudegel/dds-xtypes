// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/MemberDefaults.hpp>
#include <cstdlib>
#include <iostream>
using namespace dds::xtypes::detail;
void check(bool ok) { if (!ok) { std::cerr<<"member default check failed\n"; std::exit(1); } }
template<class E,class F> void rejects(F f) { try { f(); } catch(const E&) {return;} check(false); }
int main() {
    using K=MemberDefaultKind;
    TypeArenaBuilder b({{10,30},300}); for(int i=0;i<10;++i)b.reserve_node();
    b.define_node(0,PrimitiveSpec{Kind::Int8});
    b.define_node(1,PrimitiveSpec{Kind::UInt64});
    b.define_node(2,StringSpec{Kind::String8,4});
    b.define_node(3,EnumSpec{"E",32,Extensibility::Final,{{"A",-7},{"B",42,true}}});
    b.define_node(4,AliasSpec{"AliasE",3});
    b.define_node(5,SequenceSpec{0,0});
    b.define_node(6,StructSpec{"S",AggregateExt::Final,{},{{0,"a",0},{1,"b",1},{2,"c",2},{3,"e",4},{4,"optional",0,false,true},{5,"seq",5}}});
    b.define_node(7,UnionSpec{"U",AggregateExt::Final,0,{{1,"x",2,{{std::int64_t{1}}}}}});
    b.define_node(8,StructSpec{"D",AggregateExt::Final,6,{{6,"derived",0}}});
    b.define_node(9,PrimitiveSpec{Kind::Float128});
    auto arena=b.freeze();
    MemberDefaultBuilder defaults(arena);
    const auto initial=defaults.freeze();
    check(initial->lookup({6,0}).kind==K::TypeDefault);
    check(initial->lookup({6,4}).kind==K::Absent && !initial->lookup({6,4}).value);
    check(initial->lookup({6,5}).kind==K::TypeDefault && initial->lookup({6,5}).type==5);
    rejects<std::invalid_argument>([&]{defaults.add({6,4},std::int64_t{1});});
    rejects<std::invalid_argument>([&]{defaults.add({6,0},std::int64_t{128});});
    rejects<std::invalid_argument>([&]{defaults.add({6,1},std::int64_t{-1});});
    rejects<std::invalid_argument>([&]{defaults.add({6,2},std::string("abcde"));});
    rejects<std::invalid_argument>([&]{defaults.add({6,3},std::int64_t{0});});
    rejects<std::invalid_argument>([&]{defaults.add({6,5},std::int64_t{0});});
    rejects<std::invalid_argument>([&]{defaults.add({0,0},std::int64_t{0});});
    rejects<std::out_of_range>([&]{defaults.add({6,6},std::int64_t{0});});
    defaults.add({6,0},std::int64_t{-128});defaults.add({6,1},std::uint64_t{UINT64_MAX});
    defaults.add({6,2},std::string(""));defaults.add({6,3},std::int64_t{-7});
    defaults.add({7,0},std::string("test"));defaults.add({8,0},std::int64_t{0});
    rejects<std::invalid_argument>([&]{defaults.add({6,0},std::int64_t{0});});
    auto snap=defaults.freeze();
    check(snap->lookup({6,0}).kind==K::Explicit && std::get<std::int64_t>(*snap->lookup({6,0}).value)==-128);
    check(std::get<std::uint64_t>(*snap->lookup({6,1}).value)==UINT64_MAX);
    check(snap->lookup({6,2}).kind==K::Explicit && std::get<std::string>(*snap->lookup({6,2}).value).empty());
    check(std::get<std::int64_t>(*snap->lookup({6,3}).value)==-7);
    check(std::get<std::string>(*snap->lookup({7,0}).value)=="test");
    check(snap->lookup({8,0}).kind==K::Explicit && std::get<std::int64_t>(*snap->lookup({8,0}).value)==0);
    check(initial->lookup({6,0}).kind==K::TypeDefault);
    check(std::get<std::int64_t>(AnnotationDeclaration::scalar_type_default(*arena,4,10))==42);
    check(std::get<std::uint64_t>(AnnotationDeclaration::scalar_type_default(*arena,1,10))==0);
    check(std::get<std::array<std::uint8_t,16>>(AnnotationDeclaration::scalar_type_default(*arena,9,10))==std::array<std::uint8_t,16>{});
    rejects<std::invalid_argument>([&]{AnnotationDeclaration::scalar_type_default(*arena,5,10);});
    rejects<std::length_error>([&]{AnnotationDeclaration::scalar_type_default(*arena,4,1);});
    { MemberDefaultBuilder limited(arena,{1,16,2});
      rejects<std::invalid_argument>([&]{limited.add({6,0},std::int64_t{128});});
      limited.add({6,0},std::int64_t{1});
      rejects<std::length_error>([&]{limited.add({6,1},std::uint64_t{1});}); }
    { MemberDefaultBuilder limited(arena,{2,3,100});
      rejects<std::length_error>([&]{limited.add({7,0},std::string("test"));});
      limited.add({7,0},std::string("abc")); }
    { MemberDefaultBuilder limited(arena,{2,100,2});
      rejects<std::length_error>([&]{limited.add({6,3},std::int64_t{-7});});
      limited.add({6,0},std::int64_t{1}); }
    rejects<std::invalid_argument>([]{MemberDefaultBuilder bad(nullptr);});
    arena.reset(); check(snap->arena()->size()==10);
    AnnotationDeclaration ann(snap->arena(),"A",{{"e",4,{}}});
    check(std::get<std::int64_t>(ann.apply({})[0])==42);
    check(std::get<std::int64_t>(ann.apply({{0,std::int64_t{-7}}})[0])==-7);
    // Typedef defaults are sparse metadata, not changes to the base type.
    TypeArenaBuilder aliases({{7,12},200});
    for (NodeId i=0;i<7;++i) aliases.reserve_node();
    aliases.define_node(0,StringSpec{Kind::String8,0});
    aliases.define_node(1,AliasSpec{"Text",0});
    aliases.define_node(2,AliasSpec{"DerivedText",1});
    aliases.define_node(3,AliasSpec{"OtherText",0});
    aliases.define_node(4,SequenceSpec{0,0});
    aliases.define_node(5,AliasSpec{"Seq",4});
    aliases.define_node(6,StructSpec{"Record",AggregateExt::Final,{},{{0,"first",2},
        {1,"optional",2,false,true},{2,"direct",1},{3,"other",3}}});
    const auto types=aliases.freeze();
    const AnnotationValue long_text{std::string(64,'x')};
    MemberDefaultBuilder inherited(types,{3,128,100});
    rejects<std::invalid_argument>([&]{inherited.add_alias(0,long_text);});
    rejects<std::invalid_argument>([&]{inherited.add_alias(5,long_text);});
    rejects<std::invalid_argument>([&]{inherited.add_alias(1,std::int64_t{1});});
    inherited.add_alias(1,long_text);
    const auto old=inherited.freeze();
    const auto first=old->lookup({6,0},2);
    check(first.kind==K::AliasDefault && first.type==2 && first.declaring_alias==1u && *first.value==long_text);
    rejects<std::length_error>([&]{old->lookup({6,0},1);});
    check(old->lookup({6,1},0).kind==K::Absent);
    check(old->lookup({6,3},2).kind==K::TypeDefault);
    check(old->lookup_alias(2).declaring_alias==1u);
    rejects<std::invalid_argument>([&]{old->lookup_alias(0);});
    rejects<std::out_of_range>([&]{old->lookup_alias(7);});
    inherited.add_alias(2,std::string("near"));
    inherited.add({6,2},std::string("direct"));
    const auto newer=inherited.freeze();
    check(newer->lookup({6,0},1).declaring_alias==2u && *newer->lookup({6,0}).value==AnnotationValue{std::string("near")});
    check(newer->lookup({6,2},0).kind==K::Explicit && !newer->lookup({6,2}).declaring_alias);
    check(*old->lookup({6,0}).value==long_text);
    rejects<std::invalid_argument>([&]{inherited.add_alias(2,std::string("duplicate"));});
    rejects<std::length_error>([&]{inherited.add_alias(3,std::string("extra"));});
    std::size_t alias_count=0,member_count=0;
    newer->visit_alias_explicit([&](NodeId,const AnnotationValue&){++alias_count;});
    newer->visit_explicit([&](MemberDefaultSite,const AnnotationValue&){++member_count;});
    check(alias_count==2 && member_count==1);
    std::cout<<"member_defaults_test: PASS\n";
}
