// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/AnnotationAttachments.hpp>
#include <cstdlib>
#include <iostream>
using namespace dds::xtypes::detail;
void check(bool ok) { if(!ok) {std::cerr<<"annotation attachment check failed\n";std::exit(1);} }
template<class E,class F> void rejects(F f) {try{f();}catch(const E&){return;}check(false);}
int main() {
    using S=AnnotationSiteKind;
    TypeArenaBuilder b({{12,20},300});
    for(int i=0;i<12;++i)b.reserve_node();
    b.define_node(0,PrimitiveSpec{Kind::Int32});
    b.define_node(1,StringSpec{Kind::String8,8});
    b.define_node(2,StructSpec{"Base",AggregateExt::Final,{},{{7,"member",0}}});
    b.define_node(3,StructSpec{"Derived",AggregateExt::Final,2,{{9,"other",1}}});
    b.define_node(4,UnionSpec{"U",AggregateExt::Final,0,{{1,"x",0,{{std::int64_t{0}}}}}});
    b.define_node(5,SequenceSpec{0,0});
    b.define_node(6,ArraySpec{0,{2}});
    b.define_node(7,MapSpec{0,1,0});
    b.define_node(8,AliasSpec{"Alias",0});
    b.define_node(9,EnumSpec{"E",32,Extensibility::Final,{{"A",0}}});
    b.define_node(10,BitmaskSpec{"M",8,Extensibility::Final,{{"X",0}}});
    b.define_node(11,BitsetSpec{"Bits",1,{{"X",0,1,Kind::Boolean}}});
    auto arena=b.freeze();
    auto ann=std::make_shared<const AnnotationDeclaration>(arena,"Tag",std::vector<AnnotationParameter>{{"v",0,AnnotationValue{std::int64_t{5}}}});
    auto txt=std::make_shared<const AnnotationDeclaration>(arena,"Text",std::vector<AnnotationParameter>{{"v",1,{}}});
    AnnotationAttachmentBuilder builder(arena);
    const std::vector<AnnotationSite> sites{{2,S::Type},{2,S::StructMember},{3,S::StructMember},{4,S::UnionBranch},
        {4,S::Discriminator},{5,S::CollectionElement},{6,S::CollectionElement},{7,S::CollectionElement},
        {7,S::MapKey},{8,S::AliasBase},{9,S::EnumLiteral},{10,S::BitFlag},{11,S::Bitfield}};
    for(auto site:sites)builder.add_custom(site,ann);
    const auto first=builder.freeze();
    builder.add_custom(sites[0],ann,{{0,std::int64_t{9}}});
    builder.add_custom(sites[0],txt,{{0,std::string("hello")}});
    const auto second=builder.freeze();
    for(auto site:sites){check(first->at(site).size()==1);check(std::get<std::int64_t>(first->at(site)[0].values[0])==5);}
    check(second->at(sites[0]).size()==3 && second->at(sites[0])[1].declaration==ann);
    check(std::get<std::int64_t>(second->at(sites[0])[1].values[0])==9);
    check(std::get<std::string>(second->at(sites[0])[2].values[0])=="hello");
    check(second->at({3,S::Type}).empty()); // no implicit annotation inheritance
    for(auto site:std::vector<AnnotationSite>{{0,S::StructMember},{2,S::StructMember,1},{3,S::StructMember,1},
        {4,S::UnionBranch,1},{4,S::Discriminator,1},{5,S::MapKey},{7,S::CollectionElement,1},
        {0,S::AliasBase},{9,S::EnumLiteral,1},{10,S::BitFlag,1},{11,S::Bitfield,1},
        {2,S::Type,1},{2,static_cast<S>(99)}}) {
        rejects<std::invalid_argument>([&]{builder.add_custom(site,ann);});
        rejects<std::invalid_argument>([&]{second->at(site);});
    }
    rejects<std::out_of_range>([&]{builder.add_custom({12,S::Type},ann);});
    rejects<std::invalid_argument>([&]{builder.add_custom(sites[0],{});});
    rejects<std::invalid_argument>([]{AnnotationAttachmentBuilder invalid(nullptr);});
    { AnnotationAttachmentBuilder limited(arena,{2,2,32});
      rejects<std::invalid_argument>([&]{limited.add_custom(sites[0],ann,{{0,true}});});
      limited.add_custom(sites[0],ann); limited.add_custom(sites[0],ann);
      rejects<std::length_error>([&]{limited.add_custom(sites[0],ann);});
      check(limited.freeze()->at(sites[0]).size()==2); }
    { AnnotationAttachmentBuilder limited(arena,{3,1,32});
      limited.add_custom(sites[0],ann);
      rejects<std::length_error>([&]{limited.add_custom(sites[1],ann);});
      check(limited.freeze()->at(sites[1]).empty()); }
    { AnnotationAttachmentBuilder limited(arena,{2,2,4});
      rejects<std::length_error>([&]{limited.add_custom(sites[0],txt,{{0,std::string("hello")}});});
      limited.add_custom(sites[0],txt,{{0,std::string("abcd")}});
      limited.add_custom(sites[0],txt);
      check(limited.freeze()->at(sites[0]).size()==2); }
    { // Source policy failure must not consume attachment quotas or publish.
      using P=AnnotationOmissionPolicy;
      AnnotationAttachmentBuilder limited(arena,{2,2,4});
      rejects<std::invalid_argument>([&]{limited.add_custom(sites[0],txt,{},P::Idl42);});
      check(limited.freeze()->at(sites[0]).empty());
      limited.add_custom(sites[0],txt,{{0,std::string("abcd")}},P::Idl42);
      const auto saved=limited.freeze();
      rejects<std::invalid_argument>([&]{limited.add_custom(sites[0],txt,{},P::Idl42);});
      limited.add_custom(sites[0],txt); // legacy XTypes 1.3 omission
      check(saved->at(sites[0]).size()==1 && limited.freeze()->at(sites[0]).size()==2);
      rejects<std::length_error>([&]{limited.add_custom(sites[0],txt);}); }
    { // Retained decoded-origin budgets include the hash and explicit indices.
      using Storage=AnnotationApplicationStorage<AnnotationSite>;
      const auto origin=std::make_shared<const DecodedAnnotationOrigin>(DecodedAnnotationOrigin{{},std::vector<std::size_t>{0}});
      const auto apply=[](const AnnotationDeclaration& declaration){return declaration.apply({{0,std::int64_t{5}}});};
      Storage low_bytes({2,2,29+sizeof(std::size_t)});
      rejects<std::length_error>([&]{low_bytes.add(sites[0],ann,apply,{},{},origin);});
      check(low_bytes.snapshot().empty());
      low_bytes.add(sites[0],ann,apply);
      check(!low_bytes.snapshot().at(sites[0])[0].decoded_origin);
      Storage low_items({2,1,100});
      rejects<std::length_error>([&]{low_items.add(sites[0],ann,apply,{},{},origin);});
      check(low_items.snapshot().empty());
      Storage exact({1,2,30+sizeof(std::size_t)});
      exact.add(sites[0],ann,apply,{},{},origin);
      check(exact.snapshot().at(sites[0])[0].decoded_origin==origin);
    }
    // Declaration NodeIds refer to their own arena, not the target arena.
    { TypeArenaBuilder other({{1,0},16});other.reserve_node();other.define_node(0,PrimitiveSpec{Kind::Boolean});
      auto foreign=std::make_shared<const AnnotationDeclaration>(other.freeze(),"Foreign",std::vector<AnnotationParameter>{{"v",0,{}}});
      builder.add_custom(sites[0],foreign,{{0,true}});
      foreign.reset();
      check(std::get<bool>(builder.freeze()->at(sites[0]).back().values[0])); }
    arena.reset();ann.reset();txt.reset();
    check(second->arena()->size()==12 && second->at(sites[0])[0].declaration->name()=="Tag");
}
