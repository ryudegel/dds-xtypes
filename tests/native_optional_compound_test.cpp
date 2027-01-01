// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/NativeData.hpp>
#include "allocation_failure_fixture.hpp"

using namespace dds::xtypes::detail;
namespace {
OperationBudget enough(){return OperationBudget({200000,200000,64,4*1024*1024});}
constexpr DataAccessLimits cap{3,0,0,1024*1024};
ValueSelector member(MemberId id){return ValueSelector{{MemberSelector{id}}};}
ValueSelector nested(MemberId a,MemberId b){return ValueSelector{{MemberSelector{a},MemberSelector{b}}};}
}
int main(){
    TypeArenaBuilder builder({{4,6},10000});
    for(unsigned i=0;i<4;++i) builder.reserve_node();
    builder.define_node(0,PrimitiveSpec{Kind::Int32});
    builder.define_node(1,SequenceSpec{0,0});
    builder.define_node(2,StructSpec{"Child",AggregateExt::Mutable,{},{{7,"seq",1}}});
    builder.define_node(3,StructSpec{"Root",AggregateExt::Mutable,{},{{2,"child",2,false,true,false}}});
    const auto arena=builder.freeze();
    auto budget=enough();ValueLayout layout;
    check(ValueLayout::compile(TypeRef(arena,3),budget,layout)==Status::Ok);
    NativeData root;check(NativeData::create(layout,{},cap,budget,root)==Status::Ok);
    LayoutAddress address{};check(layout.resolve_declared(2,address)==Status::Ok);
    const auto node=(*layout.nodes())[address.node].slots[address.slot].child;
    const LayoutAddress seq{layout.identity(),node,0};
    StagedWrite stage;check(root.begin_write(layout,stage,budget)==Status::Ok);
    std::uint64_t child=0,block=0;
    check(stage.prepare_child(1,address,child,budget)==Status::Ok && child==2);
    check(stage.prepare_child(child,seq,block,budget)==Status::Ok && block==3);
    check(stage.prepare_collection(block,20000,budget)==Status::Ok);
    check(stage.write_collection_value(block,0,{Kind::Int32,std::int64_t{9}},budget)==Status::Ok);
    check(stage.commit()==Status::Ok);
    DataStorageUsage usage{};check(root.storage_usage(usage)==Status::Ok && usage.live_instances==3);
    const auto selector=nested(2,7);
    std::size_t n=0;check(root.item_count(selector,n,budget)==Status::Ok && n==20000);
    ConstBoundAccess bound;check(root.bind_read(layout,bound)==Status::Ok);
    check(root.erase(member(2),budget)==Status::Ok);
    check(root.storage_usage(usage)==Status::Ok && usage.live_instances==1);
    check(root.item_count(selector,n,budget)==Status::NotFound);
    check(bound.collection_count(block,n,budget)==Status::Precondition);
    check(root.bind_read(layout,bound)==Status::Ok);
    check(bound.collection_count(block,n,budget)==Status::NotFound);
    // 기존 tombstone ID는 재사용하지 않고 실제 live cap은 재사용한다.
    check(root.begin_write(layout,stage,budget)==Status::Ok);
    check(stage.prepare_child(1,address,child,budget)==Status::Ok && child==4);
    check(stage.prepare_child(child,seq,block,budget)==Status::Ok && block==5);
    check(stage.clear_optional(1,address,budget)==Status::Ok);
    check(stage.commit()==Status::Ok);
    check(root.storage_usage(usage)==Status::Ok && usage.live_instances==1);
    NativeData clone;check(root.clone(budget,clone)==Status::Ok);
    check(clone.storage_usage(usage)==Status::Ok && usage.live_instances==1);
    check(root.begin_write(layout,stage,budget)==Status::Ok);
    check(stage.prepare_child(1,address,child,budget)==Status::Ok && child==6);
    stage.abort();
    check(root.storage_usage(usage)==Status::Ok && usage.live_instances==1);
    // An aborted stage may have returned an ID. It must never resolve to a
    // child created in a later stage, even after physical slot reuse.
    const auto abandoned=child;
    check(root.begin_write(layout,stage,budget)==Status::Ok);
    check(stage.prepare_child(1,address,child,budget)==Status::Ok && child>abandoned);
    check(stage.prepare_child(child,seq,block,budget)==Status::Ok && block>child);
    // 기존 소멸 작업량만으로는 간격 있는 부모 ID의 추가 탐색 비용을 충당할 수 없다.
    OperationBudget without_parent_scan({7,32,64,0});
    check(stage.clear_optional(1,address,without_parent_scan)==Status::BudgetExceeded);
    std::uint64_t retained=0;
    check(stage.prepare_child(1,address,retained,budget)==Status::Ok && retained==child);
    check(stage.commit_checked(budget)==Status::Ok);
    check(root.erase(member(2),budget)==Status::Ok);
    std::size_t plateau=0;
    for(unsigned i=0;i<512;++i){
        auto churn=enough();
        check(root.ensure_optional(member(2),churn)==Status::Ok);
        check(root.item_count(selector,n,churn)==Status::Ok && n==0);
        check(root.bind_read(layout,bound)==Status::Ok);
        check(bound.collection_count(block,n,churn)==Status::NotFound);
        check(root.erase(member(2),churn)==Status::Ok);
        check(root.storage_usage(usage)==Status::Ok && usage.live_instances==1);
        if(!i)plateau=usage.charged_bytes;
        check(usage.charged_bytes==plateau);
    }
    auto small=cap;small.max_live_instances=2;
    check(NativeData::create(layout,{},small,budget,root)==Status::Ok);
    check(root.begin_write(layout,stage,budget)==Status::Ok);
    child=99;
    check(stage.prepare_child(1,address,child,budget)==Status::LimitExceeded && child==99);
    check(stage.commit()==Status::Precondition);
    stage.abort();
    check(root.storage_usage(usage)==Status::Ok && usage.live_instances==1);
}
