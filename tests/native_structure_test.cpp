// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/NativeData.hpp>
#include "allocation_failure_fixture.hpp"
#include <limits>

using namespace dds::xtypes::detail;
namespace {
OperationBudget enough(){return OperationBudget({100000,100000,64,1024*1024});}
constexpr DataAccessLimits cap{1,0,0,65536};
ValueSelector member(MemberId id){return ValueSelector{{MemberSelector{id}}};}
}
int main(){
    TypeArenaBuilder builder({{5,8},10000});
    for(unsigned i=0;i<5;++i) builder.reserve_node();
    builder.define_node(0,PrimitiveSpec{Kind::Int32});
    builder.define_node(1,PrimitiveSpec{Kind::Boolean});
    builder.define_node(2,StructSpec{"Base",AggregateExt::Mutable,{},{{8,"id",0,true,false,true}}});
    builder.define_node(3,StructSpec{"Derived",AggregateExt::Mutable,2,{{3,"flag",1,false,true,false},{9,"value",0}}});
    builder.define_node(4,AliasSpec{"Alias",3});
    const auto arena=builder.freeze();
    auto budget=enough();
    ValueLayout layout;
    check(ValueLayout::compile(TypeRef(arena,4),budget,layout)==Status::Ok);
    NativeData root;
    check(NativeData::create(layout,{{member(8),{Kind::Int32,std::int64_t{17}}}},cap,budget,root)==Status::Ok);
    ValueInput value{};
    check(root.read(member(8),value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==17);
    check(root.read(member(9),value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==0);
    check(root.read(member(3),value,budget)==Status::NotFound);
    std::size_t count=0;
    check(root.item_count({},count,budget)==Status::Ok && count==2);
    DataStorageUsage usage{};
    check(root.storage_usage(usage)==Status::Ok && usage.live_instances==1);
    LayoutAddress flag{};
    check(layout.resolve_declared(3,flag)==Status::Ok);
    ConstBoundAccess bound;
    check(root.bind_read(layout,bound)==Status::Ok);
    bool present=true;
    check(bound.slot_present(1,flag,present,budget)==Status::Ok && !present);
    check(root.write(member(3),{Kind::Int32,std::int64_t{1}},budget)==Status::InvalidArgument);
    check(bound.slot_present(1,flag,present,budget)==Status::Ok && !present);
    check(root.write(member(3),{Kind::Boolean,true},budget)==Status::Ok);
    check(bound.slot_present(1,flag,present,budget)==Status::Precondition);
    check(root.bind_read(layout,bound)==Status::Ok);
    check(bound.read_slot(1,flag,value,budget)==Status::Ok && std::get<bool>(value.scalar));
    ValueAddress address{};
    check(root.resolve_existing(member(3),address,budget)==Status::Ok &&
        address.instance_id==1 && address.kind==AddressKind::MemberSlot && address.selector==flag.slot);
    check(root.item_count({},count,budget)==Status::Ok && count==3);
    NativeData copy;
    check(root.clone(budget,copy)==Status::Ok);
    check(root.erase(member(8),budget)==Status::Precondition);
    check(root.erase(member(3),budget)==Status::Ok);
    check(root.resolve_existing(member(3),address,budget)==Status::NotFound);
    check(copy.read(member(3),value,budget)==Status::Ok && std::get<bool>(value.scalar));
    check(root.bind_read(layout,bound)==Status::Ok);
    check(root.erase(member(3),budget)==Status::Ok);
    check(bound.slot_present(1,flag,present,budget)==Status::Ok && !present);
    check(NativeData::create(layout,{{member(8),{Kind::Int32,std::int64_t{1}}},
        {member(8),{Kind::Int32,std::int64_t{2}}}},cap,budget,root)==Status::InvalidArgument);
    check(root.read(member(8),value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==17);
    auto no_instances=cap;no_instances.max_live_instances=0;
    check(NativeData::create(layout,{},no_instances,budget,root)==Status::LimitExceeded);
    OperationBudget none({0,0,0,0});
    check(root.write(member(3),{Kind::Boolean,true},none)==Status::BudgetExceeded);
    check(bound.slot_present(1,flag,present,budget)==Status::Ok && !present);
    const auto failures=sweep([&](std::size_t i){
        auto attempt=enough();
        Status status=Status::Error;
        NativeData next;
        { FailAllocation fail(i);status=root.clone(attempt,next); }
        if(status==Status::NoMemory) check(!next);
        else check(status==Status::Ok && next);
        check(bound.slot_present(1,flag,present,budget)==Status::Ok && !present);
        return status==Status::NoMemory;
    });
    check(failures>0);
    // 다른 layout identity와 잘못된 slot은 결과를 변경하지 않는다.
    auto bad=flag;++bad.layout_id;
    present=true;
    check(bound.slot_present(1,bad,present,budget)==Status::InvalidArgument && present);
    root=NativeData{};
    check(bound.read_slot(1,flag,value,budget)==Status::Precondition);
}
