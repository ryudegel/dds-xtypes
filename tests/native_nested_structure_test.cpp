// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/NativeData.hpp>
#include "allocation_failure_fixture.hpp"
#include <initializer_list>

using namespace dds::xtypes::detail;
namespace {
OperationBudget enough(){return OperationBudget({100000,100000,64,4*1024*1024});}
constexpr DataAccessLimits limits{4,0,0,1024*1024};
ValueSelector path(std::initializer_list<MemberId> ids){
    ValueSelector result;
    for(auto id:ids) result.path.emplace_back(MemberSelector{id});
    return result;
}
}
int main(){
    TypeArenaBuilder builder({{5,12},10000});
    for(unsigned i=0;i<5;++i) builder.reserve_node();
    builder.define_node(0,PrimitiveSpec{Kind::Int32});
    builder.define_node(1,StringSpec{Kind::String8,0});
    builder.define_node(2,StructSpec{"Leaf",AggregateExt::Mutable,{},{{7,"number",0},{8,"text",1}}});
    builder.define_node(3,StructSpec{"Middle",AggregateExt::Mutable,{},{{3,"leaf",2}}});
    builder.define_node(4,StructSpec{"Root",AggregateExt::Mutable,{},{
        {1,"first",3},{2,"second",2},{9,"optional",2,false,true,false}}});
    const auto arena=builder.freeze();
    MemberDefaultBuilder defaults(arena);
    defaults.mark_unknown_member({2,0});
    DeclarationMetadataParts parts;
    parts.defaults=defaults.freeze();
    const auto metadata=std::make_shared<const DeclarationMetadata>(arena,parts);
    auto budget=enough();
    ValueLayout layout;
    check(ValueLayout::compile(TypeRef(arena,4,metadata),budget,layout)==Status::Ok);
    NativeData root;
    const InitialValues initial{{path({1,3,7}),{Kind::Int32,std::int64_t{42}}},
        {path({2,7}),{Kind::Int32,std::int64_t{9}}},
        {path({1,3,8}),{Kind::String8,std::string(100,'a')}}};
    check(NativeData::create(layout,{},limits,budget,root)==Status::InsufficientInformation);
    check(NativeData::create(layout,initial,limits,budget,root)==Status::Ok);
    DataStorageUsage usage{};
    check(root.storage_usage(usage)==Status::Ok && usage.live_instances==4);
    ValueInput value{};
    check(root.read(path({1,3,7}),value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==42);
    check(root.read(path({2,7}),value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==9);
    check(root.read(path({9,7}),value,budget)==Status::NotFound);
    check(root.read(path({1}),value,budget)==Status::Unsupported);
    std::size_t count=0;
    check(root.item_count(path({1,3}),count,budget)==Status::Ok && count==2);
    ValueAddress addr{};
    check(root.resolve_existing(path({1,3,7}),addr,budget)==Status::Ok &&
        addr.instance_id==4 && addr.kind==AddressKind::MemberSlot);
    ConstBoundAccess bound;
    check(root.bind_read(layout,bound)==Status::Ok);
    LayoutAddress first{},second{},optional{};
    check(layout.resolve_declared(1,first)==Status::Ok);
    check(layout.resolve_declared(2,second)==Status::Ok);
    check(layout.resolve_declared(9,optional)==Status::Ok);
    std::optional<std::uint64_t> child;
    check(bound.resolve_child(1,first,child,budget)==Status::Ok && child==2);
    check(bound.resolve_child(1,second,child,budget)==Status::Ok && child==3);
    check(bound.resolve_child(1,optional,child,budget)==Status::Ok && !child);
    const auto& nodes=*layout.nodes();
    const auto middle_node=nodes[first.node].slots[first.slot].child;
    const LayoutAddress leaf_addr{layout.identity(),middle_node,0};
    check(bound.resolve_child(2,leaf_addr,child,budget)==Status::Ok && child==4);
    const auto leaf_node=nodes[middle_node].slots[0].child;
    const LayoutAddress number{layout.identity(),leaf_node,0};
    check(bound.read_slot(4,number,value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==42);
    check(bound.read_slot(2,number,value,budget)==Status::InvalidArgument);
    check(root.write(path({1,3,7}),{Kind::Int32,std::int64_t{55}},budget)==Status::Ok);
    check(bound.read_slot(4,number,value,budget)==Status::Precondition);
    check(root.bind_read(layout,bound)==Status::Ok);
    // 복사 대기열이 커지는 동안 형제와 손자 레코드의 ID를 모두 보존해야 한다.
    auto tree_budget=enough();
    NativeData tree_copy;
    check(root.read_complex_copy({},tree_budget,tree_copy)==Status::Ok);
    check(tree_copy.read(path({1,3,7}),value,tree_budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==55);
    check(tree_copy.read(path({2,7}),value,tree_budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==9);
    NativeData copy;
    check(root.clone(budget,copy)==Status::Ok);
    check(copy.read(path({1,3,8}),value,budget)==Status::Ok && std::get<std::string>(value.scalar).size()==100);
    check(copy.write(path({1,3,7}),{Kind::Int32,std::int64_t{66}},budget)==Status::Ok);
    check(root.read(path({1,3,7}),value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==55);
    auto small=limits;small.max_live_instances=3;
    check(NativeData::create(layout,initial,small,budget,root)==Status::LimitExceeded);
    OperationBudget shallow({100000,100000,2,1024*1024});
    check(NativeData::create(layout,initial,limits,shallow,root)==Status::BudgetExceeded);
    check(bound.read_slot(4,number,value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==55);
    const auto failures=sweep([&](std::size_t index){
        auto attempt=enough();NativeData candidate;Status status=Status::Error;
        {FailAllocation fail(index);status=root.clone(attempt,candidate);}
        if(status==Status::NoMemory) check(!candidate);
        else check(status==Status::Ok && candidate);
        check(bound.read_slot(4,number,value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==55);
        return status==Status::NoMemory;
    });
    check(failures>0);
    // 같은 optional compound prefix를 두 초기값이 공유해도 새 child는 한 번만 생성된다.
    auto optional_limits=limits;optional_limits.max_live_instances=5;
    auto optional_initial=initial;
    optional_initial.push_back({path({9,7}),{Kind::Int32,std::int64_t{81}}});
    optional_initial.push_back({path({9,8}),{Kind::String8,std::string("optional")}});
    NativeData optional_root;auto attempt=enough();
    check(NativeData::create(layout,optional_initial,optional_limits,attempt,optional_root)==Status::Ok);
    check(optional_root.storage_usage(usage)==Status::Ok && usage.live_instances==5);
    const auto optional_path=path({9,7});
    {
        FailAllocation fail(0);
        check(optional_root.read(optional_path,value,attempt)==Status::Ok &&
            std::get<std::int64_t>(value.scalar)==81);
    }
    check(optional_root.read(path({9,8}),value,attempt)==Status::Ok &&
        std::get<std::string>(value.scalar)=="optional");
    auto duplicates=optional_initial;duplicates.push_back(optional_initial.back());
    check(NativeData::create(layout,duplicates,optional_limits,attempt,optional_root)==Status::InvalidArgument);
    check(optional_root.read(optional_path,value,attempt)==Status::Ok &&
        std::get<std::int64_t>(value.scalar)==81);
    // 이름/순번으로 찾은 slot을 다시 MemberId 탐색하지 않으며 fixed handle 쓰기는 allocation 없이 수행.
    LoanLease lease;
    // 원래 root는 lookup/loan cap이 0이므로 독립 후보에서 검증한다.
    auto lease_limits=optional_limits;lease_limits.max_live_loans=1;
    NativeData handle_root;
    auto hb=enough();
    check(NativeData::create(layout,optional_initial,lease_limits,hb,handle_root)==Status::Ok);
    check(handle_root.loan(path({9}),lease,hb)==Status::Ok);
    DataMemberHandle handle{},by_index{};
    check(lease.member_by_name("number",MemberLookupMode::ExistingOnly,hb,handle)==Status::Ok);
    check(lease.member_by_index(0,MemberLookupMode::ExistingOnly,hb,by_index)==Status::Ok &&
        by_index.public_id==handle.public_id && by_index.view_id==handle.view_id);
    {
        FailAllocation fail(0);
        check(lease.write_member(handle,{Kind::Int32,std::int64_t{82}},hb)==Status::Ok);
    }
    RuntimeMemberInfo info{};
    check(lease.describe_member(handle,hb,info)==Status::Precondition);
    check(lease.read(path({7}),value,hb)==Status::Ok && std::get<std::int64_t>(value.scalar)==82);
    // nested WriteIntent는 재해소한 현재 parent/slot만 사용한다. 조작된 parent는 거부.
    WriteIntent intent{};
    const auto direct=path({1,3,7});
    check(optional_root.resolve_for_write(direct,intent,hb)==Status::Ok);
    auto forged=intent;forged.parent_instance_id=1;
    check(optional_root.apply_write(forged,{Kind::Int32,std::int64_t{90}},hb)==Status::Precondition);
    // root 3 slots=3 steps, middle 1=2, leaf 2=3, fixed value=1.
    OperationBudget once({9,4,64,4});
    check(optional_root.apply_write(intent,{Kind::Int32,std::int64_t{90}},once)==Status::Ok);
    check(optional_root.read(direct,value,hb)==Status::Ok && std::get<std::int64_t>(value.scalar)==90);
    check(optional_root.apply_write(intent,{Kind::Int32,std::int64_t{91}},hb)==Status::Precondition);
    root=NativeData{};
    check(bound.read_slot(4,number,value,budget)==Status::Precondition);
}
