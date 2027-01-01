// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/ValueLayout.hpp>
#include <cstdlib>
#include <type_traits>
using namespace dds::xtypes::detail;
namespace {
void check(bool ok) { if (!ok) std::abort(); }
template<class E,class F> void rejects(F f) { try { f(); } catch (const E&) { return; } check(false); }
NodeId add(TypeArenaBuilder& b,TypeSpec spec) { auto id=b.reserve_node(); b.define_node(id,std::move(spec)); return id; }
}
int main() {
    constexpr auto ext=AggregateExt::Appendable;
    TypeArenaBuilder b({{32,64},10000});
    const auto p=add(b,PrimitiveSpec{Kind::Int32});
    const auto str=add(b,StringSpec{Kind::String16,42});
    const auto seq=add(b,SequenceSpec{p,65536});
    const auto arr=add(b,ArraySpec{str,{2,3}});
    const auto map=add(b,MapSpec{p,arr,8});
    const auto base=add(b,StructSpec{"Base",ext,{},{{7,"key",p,true,false,true},{3,"optional",str,false,true}}});
    const auto sequence_alias=add(b,AliasSpec{"SequenceAlias",seq});
    const auto utf8=add(b,StringSpec{Kind::String8,0});
    const auto ba=add(b,AliasSpec{"BaseAlias",base});
    const auto derived=add(b,StructSpec{"Derived",ext,ba,{{1,"values",seq}}});
    const auto alias=add(b,AliasSpec{"DerivedAlias",derived});
    const auto arena=b.freeze(),foreign=b.freeze();
    const auto metadata=std::make_shared<const DeclarationMetadata>(arena);
    const TypeView dt(TypeRef(arena,alias,metadata));
    using Layout=StructureSlotLayout;
    using AL=ArrayIndexLayout;
    const Layout layout(dt.model_type(),3,8);
    const auto type=[&](NodeId id){return TypeView(TypeRef(arena,id,metadata));};
    using SampleView=StructureSampleIndexView;
    static_assert(!std::is_convertible_v<SampleIndex,Layout::MemberId>);
    static_assert(!std::is_convertible_v<SampleIndex,Layout::MemberIndex>);
    static_assert(!std::is_convertible_v<SampleIndex,Layout::SlotIndex>);
    std::vector<Layout::SlotIndex> visible{{2},{0}};
    const SampleView sample(layout,visible,2,2);
    visible[0]={1};
    check(sample.matches_schema(dt.model_type()) && !sample.matches_schema(TypeRef(foreign,alias)));
    check(sample.size()==2);
    check(sample.slot_at({0}).value==2 && sample.slot_at({1}).value==0);
    check(sample.find_index({2})->value==0 && sample.find_index({0})->value==1 && !sample.find_index({1}));
    check(layout.member_at(sample.slot_at({0})).get_id()==1u);
    check(layout.member_at(sample.slot_at({1})).get_id()==7u);
    check(SampleView(layout,{{1}},1,1).find_index({1})->value==0);
    check(SampleView(layout,{},0,0).size()==0);
    rejects<std::out_of_range>([&]{sample.slot_at({(std::numeric_limits<std::uint64_t>::max)()});});
    rejects<std::out_of_range>([&]{SampleView invalid(layout,{{3}},3,3);});
    rejects<std::invalid_argument>([&]{SampleView invalid(layout,{{1},{1}},3,3);});
    rejects<std::length_error>([&]{SampleView invalid(layout,{{0},{2}},1,2);});
    rejects<std::length_error>([&]{SampleView invalid(layout,{{0},{2}},2,1);});
    check(SampleView(layout,{{0},{2}},2,2).slot_at({0}).value==0);
    // 정렬 fast path와 기존 임의 순서 path의 조회 계약은 동일하다.
    const auto ordered=SampleView::from_ordered_slots(layout,{{0},{2}},2,2);
    check(ordered.size()==2 && ordered.slot_at({1}).value==2);
    check(ordered.find_index({0})->value==0 && ordered.find_index({2})->value==1);
    check(!ordered.find_index({1}) && !ordered.find_index({3}));
    const auto ordered_copy=ordered;
    check(ordered_copy.find_index({2})->value==1);
    check(SampleView::from_ordered_slots(layout,{},0,0).size()==0);
    rejects<std::invalid_argument>([&]{(void)SampleView::from_ordered_slots(layout,{{2},{0}},2,2);});
    rejects<std::invalid_argument>([&]{(void)SampleView::from_ordered_slots(layout,{{1},{1}},2,2);});
    rejects<std::out_of_range>([&]{(void)SampleView::from_ordered_slots(layout,{{3}},1,1);});
    rejects<std::length_error>([&]{(void)SampleView::from_ordered_slots(layout,{{0},{2}},1,2);});
    rejects<std::length_error>([&]{(void)SampleView::from_ordered_slots(layout,{{0},{2}},2,1);});
    using VL=VariableCollectionIndexLayout;
    static_assert(!std::is_convertible_v<VL::SampleIndex,AL::FlatIndex>);
    static_assert(!std::is_convertible_v<VL::SampleIndex,Layout::MemberId>);
    static_assert(!std::is_convertible_v<VL::SampleIndex,Layout::MemberIndex>);
    static_assert(!std::is_convertible_v<VL::SampleIndex,Layout::SlotIndex>);
    const auto seq_ref=type(sequence_alias).model_type();
    const VL collection(seq_ref,2,3);
    check(collection.size()==2 && collection.element_limit()==3 && collection.can_grow());
    check(variable_collection_element_limit(seq_ref,3)==collection.element_limit());
    check(variable_collection_element_limit(type(str).model_type(),100)==42);
    rejects<std::invalid_argument>([&]{(void)variable_collection_element_limit(type(arr).model_type(),100);});
    rejects<std::length_error>([&]{(void)variable_collection_element_limit(seq_ref,3,0);});
    check(collection.contains({0}) && collection.contains({1}) && !collection.contains({2}));
    check(collection.append_index() && collection.append_index()->value==2);
    check(collection.descriptor().element_type().node()==p);
    check(collection.belongs_to(seq_ref) && !collection.belongs_to(type(seq).model_type()));
    check(!collection.belongs_to(TypeRef(foreign,sequence_alias)));
    check(!collection.belongs_to(TypeRef(arena,sequence_alias)));
    const VL bounded(type(str).model_type(),42,100);
    check(bounded.element_limit()==42 && bounded.contains({41}) && !bounded.contains({42}));
    check(!bounded.can_grow() && !bounded.append_index());
    check(bounded.descriptor().implicit_element_kind()==Kind::Char16);
    const VL narrow(type(utf8).model_type(),0);
    check(narrow.descriptor().implicit_element_kind()==Kind::Char8 && narrow.append_index()->value==0);
    const VL no_space(type(utf8).model_type(),0,0);
    check(!no_space.contains({0}) && !no_space.append_index());
    const auto max_count=(std::numeric_limits<std::uint64_t>::max)();
    check(VL(type(utf8).model_type(),max_count-1).append_index()->value==max_count-1);
    check(!VL(type(utf8).model_type(),max_count).append_index());
    const VL mapped(type(map).model_type(),2);
    check(mapped.descriptor().key_element_type().node()==p);
    check(mapped.descriptor().element_type().node()==arr);
    check(mapped.can_grow() && mapped.contains({1}) && !mapped.contains({2}) && !mapped.append_index());
    rejects<std::invalid_argument>([&]{VL invalid(type(arr).model_type(),0);});
    rejects<std::invalid_argument>([&]{VL invalid(type(p).model_type(),0);});
    rejects<std::length_error>([&]{VL invalid(type(str).model_type(),43,100);});
    rejects<std::length_error>([&]{VL invalid(seq_ref,4,3);});
    rejects<std::length_error>([&]{VL invalid(seq_ref,0,3,0);});
    check(VL(seq_ref,1,3).append_index()->value==1);
}
