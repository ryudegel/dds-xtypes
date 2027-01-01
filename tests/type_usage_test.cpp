// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/TypeUsage.hpp>
#include <dds/xtypes/detail/AggregateResolver.hpp>
#include <cstdlib>
#include <iostream>
using namespace dds::xtypes::detail;
void check(bool ok) { if(!ok) {std::cerr<<"type usage check failed\n";std::exit(1);} }
template<class E,class F> void rejects(F f) {try{f();}catch(const E&){return;}check(false);}
int main() {
    using R=RepresentationId;
    check(representation_bit(R::Xcdr1)==1 && representation_bit(R::Xml)==2 && representation_bit(R::Xcdr2)==4);
    rejects<std::invalid_argument>([]{representation_bit(static_cast<R>(-1));});
    rejects<std::invalid_argument>([]{representation_bit(static_cast<R>(32));});
    RepresentationRestriction unrestricted{};
    check(unrestricted.effective()==0xffffffffu && unrestricted.available(5)==5);
    const auto module=restrict_representation_scope(all_representations,5u);
    check(restrict_representation_scope(module)==5 && restrict_representation_scope(module,6u)==4);
    const RepresentationRestriction raw{all_representations,0x80000005u};
    check(raw.effective()==0x80000005u && raw.available(0xffffffffu)==5 && !raw.permits(R::Xml));
    check(raw.permits(R::Xcdr1) && raw.permits(R::Xcdr2));
    const RepresentationRestriction none{module,2u};
    check(none.effective()==0 && none.available(7)==0);
    check(RepresentationRestriction{all_representations,0u}.effective()==0);
    rejects<std::invalid_argument>([&]{none.require_available(7);});
    rejects<std::invalid_argument>([&]{raw.require_available(2);});
    rejects<std::invalid_argument>([]{RepresentationRestriction{all_representations,0x80000000u}.require_available(0xffffffffu);});
    check(raw.require_available(7)==5 && raw.require_available(4)==4);
    TypeArenaBuilder b({{8,16},200});for(int i=0;i<8;++i)b.reserve_node();
    b.define_node(0,PrimitiveSpec{Kind::Int32});
    StructMemberDeclaration m{};m.name="id";m.type=0;
    const ScopeDefaults scope{AutoId::Sequential,true};
    TypeSpec s=resolve_struct(b,"TopicStruct",{}, {m},{},scope);
    check(!topic_eligible(s));
    rejects<std::invalid_argument>([&]{apply_topic_annotation(s,{"bad","dds"});});
    check(!topic_eligible(s));
    rejects<std::invalid_argument>([&]{apply_topic_annotation(s,{std::string("a\0b",3),"DDS"});});
    apply_topic_annotation(s,{"Telemetry","DDS"});check(topic_eligible(s));b.define_node(1,s);
    b.define_node(2,resolve_struct(b,"Nested",{}, {m},{},scope));
    b.define_node(3,resolve_struct(b,"Ordinary",{}, {m}));
    TypeSpec u=resolve_union(b,UnionIdPolicy::ReserveZero,"U",0,{},{{"x",0,{{std::int64_t{0}}}}},{},{},scope);
    check(!topic_eligible(u));apply_topic_annotation(u,{});check(topic_eligible(u));b.define_node(4,u);
    b.define_node(5,AliasSpec{"Alias",1});
    b.define_node(6,EnumSpec{"E",32,Extensibility::Final,{{"A",0}}});
    b.define_node(7,SequenceSpec{0,0});
    auto arena=b.freeze();
    for(auto id:{0u,5u,6u,7u}) {
        auto type=arena->at(id);check(!topic_eligible(type));
        rejects<std::invalid_argument>([&]{apply_topic_annotation(type,{});});
    }
    TypeUsageBuilder builder(arena);
    const auto initial=builder.freeze();
    check(initial->can_be_topic(1) && initial->can_be_topic(3) && initial->can_be_topic(4));
    check(!initial->can_be_topic(2) && !initial->can_be_topic(5));
    check(initial->resolved_type_can_be_topic(5,2));
    check(!initial->resolved_type_can_be_topic(2) && !initial->resolved_type_can_be_topic(0));
    rejects<std::length_error>([&]{initial->resolved_type_can_be_topic(5,1);});
    rejects<std::out_of_range>([&]{initial->resolved_type_can_be_topic(8);});
    check(!initial->at(1).topic && initial->at(1).representations.effective()==all_representations);
    builder.add(1,{TopicAnnotation{"Telemetry","DDS"},{module,6u}});
    builder.add(4,{TopicAnnotation{},raw});
    builder.add(6,{{},{module,0u}});
    rejects<std::invalid_argument>([&]{builder.add(2,{TopicAnnotation{}, {}});});
    rejects<std::invalid_argument>([&]{builder.add(0,{TopicAnnotation{}, {}});});
    rejects<std::invalid_argument>([&]{builder.add(3,{TopicAnnotation{"bad","other"}, {}});});
    rejects<std::invalid_argument>([&]{builder.add(1,{});});
    rejects<std::out_of_range>([&]{builder.add(8,{});});
    auto snap=builder.freeze();
    check(snap->at(1).topic->name=="Telemetry" && snap->at(1).representations.effective()==4);
    check(snap->at(4).topic->name.empty() && snap->at(4).topic->platform=="*");
    check(snap->at(4).representations.declared==0x80000005u);
    check(snap->at(6).representations.declared==0u && !initial->at(6).representations.declared);
    check(!initial->at(1).topic);
    { TypeUsageBuilder limited(arena,{1,4});
      rejects<std::length_error>([&]{limited.add(1,{TopicAnnotation{"long","DDS"}, {}});});
      limited.add(1,{TopicAnnotation{"x","DDS"}, {}});
      rejects<std::length_error>([&]{limited.add(3,{});}); }
    rejects<std::invalid_argument>([]{TypeUsageBuilder bad(nullptr);});
    arena.reset();check(snap->arena()->size()==8);
    // Preserve declaration provenance and unknown bits across aliases.
    TypeArenaBuilder aliases({{12,24},1000});
    for (int i=0;i<10;++i) aliases.reserve_node();
    aliases.define_node(0,PrimitiveSpec{Kind::Int32});
    aliases.define_node(1,StructSpec{"Root",AggregateExt::Final,{},{{1,"value",0}}});
    aliases.define_node(2,AliasSpec{"First",1});
    aliases.define_node(3,AliasSpec{"Second",2});
    aliases.define_node(4,AliasSpec{"Other",1});
    aliases.define_node(5,StructSpec{"NestedRoot",AggregateExt::Final,{},{{1,"value",0}},true});
    aliases.define_node(6,AliasSpec{"NestedAlias",5});
    aliases.define_node(7,AliasSpec{"ScalarAlias",0});
    aliases.define_node(8,AliasSpec{"Unrestricted",3});
    aliases.define_node(9,AliasSpec{"UnknownOnly",1});
    TypeUsageBuilder usage(aliases.freeze());
    usage.add(1,{TopicAnnotation{"RootTopic","DDS"},{all_representations,0x80000005u}});
    usage.add(2,{{},{0x80000006u,{}}});
    usage.add(3,{{},{all_representations,0x80000007u}});
    usage.add(4,{{},{all_representations,2u}});
    usage.add(9,{{},{all_representations,0x80000000u}});
    const auto alias_usage=usage.freeze();
    const auto resolved=alias_usage->resolve_alias_usage(8,4);
    check(resolved.base==1 && resolved.base_can_be_topic && resolved.conservative_allowed==0x80000004u);
    check(resolved.available(all_representations)==4u && resolved.available(1u)==0);
    check(alias_usage->resolve_alias_usage(4).conservative_allowed==0);
    check(alias_usage->resolve_alias_usage(9).conservative_allowed==0x80000000u);
    check(alias_usage->resolve_alias_usage(9).available(all_representations)==0);
    check(!alias_usage->resolve_alias_usage(6).base_can_be_topic);
    check(!alias_usage->resolve_alias_usage(7).base_can_be_topic);
    check(alias_usage->resolve_alias_usage(7).conservative_allowed==all_representations);
    check(alias_usage->resolve_alias_usage(1,1).conservative_allowed==0x80000005u);
    check(!alias_usage->can_be_topic(8) && !alias_usage->at(8).topic);
    check(!alias_usage->at(8).representations.declared);
    check(alias_usage->at(2).representations.enclosing==0x80000006u);
    rejects<std::length_error>([&]{alias_usage->resolve_alias_usage(8,3);});
    rejects<std::length_error>([&]{alias_usage->resolve_alias_usage(1,0);});
    rejects<std::out_of_range>([&]{alias_usage->resolve_alias_usage(10);});
    check(alias_usage->resolve_alias_usage(8,4).conservative_allowed==0x80000004u);
    std::cout<<"type_usage_test: PASS\n";
}
