// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/NativeData.hpp>
#include "allocation_failure_fixture.hpp"
#include <array>

using namespace dds::xtypes::detail;
namespace {
OperationBudget enough(){return OperationBudget({100000,100000,64,4*1024*1024});}
constexpr DataAccessLimits cap{3,0,2,1024*1024};
ValueSelector member(MemberId id){return ValueSelector{{MemberSelector{id}}};}
ValueSelector at(std::uint64_t i){return ValueSelector{{IndexSelector{i}}};}
}
int main(){
    TypeArenaBuilder builder({{4,6},10000});
    for(unsigned i=0;i<4;++i) builder.reserve_node();
    builder.define_node(0,PrimitiveSpec{Kind::Int32});
    builder.define_node(1,SequenceSpec{0,0});
    builder.define_node(2,StructSpec{"Child",AggregateExt::Mutable,{},{{7,"seq",1},{8,"value",0},
        {9,"optional",0,false,true,false}}});
    builder.define_node(3,StructSpec{"Root",AggregateExt::Mutable,{},{{2,"child",2}}});
    const auto arena=builder.freeze();
    auto budget=enough();ValueLayout layout;
    check(ValueLayout::compile(TypeRef(arena,3),budget,layout)==Status::Ok);
    NativeData root;check(NativeData::create(layout,{},cap,budget,root)==Status::Ok);
    LoanLease parent,leaf;
    const auto child=member(2),seq=member(7),value=member(8);
    {FailAllocation fail(0);check(root.loan(child,parent,budget)==Status::NoMemory);}
    check(root.loan(child,LoanMode::ReadOnly,parent,budget)==Status::Ok);
    check(parent.write(value,{Kind::Int32,std::int64_t{4}},budget)==Status::Precondition);
    check(parent.loan(seq,LoanMode::ReadWrite,leaf,budget)==Status::Precondition);
    check(parent.loan(seq,leaf,budget)==Status::Ok);
    check(leaf.resize({},3,budget)==Status::Precondition);
    check(root.return_loan(parent)==Status::Precondition);
    check(parent.return_loan(leaf)==Status::Ok);
    check(root.return_loan(parent)==Status::Ok);
    ConstBoundAccess bound;check(root.bind_read(layout,bound)==Status::Ok);
    check(root.loan(child,parent,budget)==Status::Ok);
    check(parent.write(value,{Kind::Int32,std::int64_t{4}},budget)==Status::Ok);
    TypeRef type;check(parent.view_type(type)==Status::Ok && type.node()==2);
    check(parent.loan(seq,leaf,budget)==Status::Ok);
    DataStorageUsage usage{};check(root.storage_usage(usage)==Status::Ok && usage.live_loans==2);
    ValueInput result{};
    check(parent.read(value,result,budget)==Status::Precondition);
    StagedWrite stage;check(root.begin_write(layout,stage,budget)==Status::Precondition);
    check(leaf.resize({},2,budget)==Status::Ok);
    check(leaf.write(at(1),{Kind::Int32,std::int64_t{9}},budget)==Status::Ok);
    check(leaf.read(at(1),result,budget)==Status::Ok && std::get<std::int64_t>(result.scalar)==9);
    LoanLease moved(std::move(leaf));
    check(leaf.read(at(1),result,budget)==Status::Precondition);
    check(parent.return_loan(moved)==Status::Ok);
    check(parent.read(value,result,budget)==Status::Ok && std::get<std::int64_t>(result.scalar)==4);
    check(root.return_loan(parent)==Status::Ok);
    std::uint64_t instance=0;check(bound.root_instance(instance)==Status::Precondition);
    check(root.begin_write(layout,stage,budget)==Status::Ok);
    check(root.loan(child,parent,budget)==Status::Precondition);
    stage.abort();
    check(root.loan(child,parent,budget)==Status::Ok);
    check(parent.loan(seq,leaf,budget)==Status::Ok);
    parent=LoanLease{}; // parent destruction revokes all descendants
    check(leaf.read(at(1),result,budget)==Status::Precondition);
    check(root.storage_usage(usage)==Status::Ok && usage.live_loans==0);
    leaf=LoanLease{};
    check(root.loan(child,parent,budget)==Status::Ok);
    root=NativeData{};
    check(parent.read(value,result,budget)==Status::Precondition);
    // 서로 다른 loan view의 예약은 serial 순서를 유지하며 반환 시 해당 suffix만 회수.
    auto with_reservations=cap;with_reservations.max_lookup_tokens=4;
    check(NativeData::create(layout,{},with_reservations,budget,root)==Status::Ok);
    parent=LoanLease{};leaf=LoanLease{};
    check(root.loan(child,parent,budget)==Status::Ok);
    DataMemberHandle parent_handle{},leaf_handle{};
    check(parent.member_by_name("optional",MemberLookupMode::AllowInsertReservation,budget,parent_handle)==Status::Ok);
    check(parent.loan(seq,leaf,budget)==Status::Ok);
    check(parent.phase()==LoanPhase::Suspended && leaf.phase()==LoanPhase::Active);
    check(leaf.member_by_index(0,MemberLookupMode::AllowInsertReservation,budget,leaf_handle)==Status::Ok);
    check(root.storage_usage(usage)==Status::Ok && usage.lookup_tokens==2);
    auto forged=leaf_handle;forged.serial=parent_handle.serial;
    RuntimeMemberInfo info{};
    check(leaf.describe_member(forged,budget,info)==Status::Precondition);
    {
        FailAllocation fail(0);
        check(parent.return_loan(leaf)==Status::Ok);
    }
    check(leaf.phase()==LoanPhase::Returned && parent.phase()==LoanPhase::Active);
    check(root.storage_usage(usage)==Status::Ok && usage.lookup_tokens==1);
    check(parent.describe_member(parent_handle,budget,info)==Status::Ok && !info.present);
    check(parent.loan(seq,leaf,budget)==Status::Ok);
    check(leaf.describe_member(leaf_handle,budget,info)==Status::Precondition);
    parent=LoanLease{};
    check(leaf.phase()==LoanPhase::Revoked);
    check(root.storage_usage(usage)==Status::Ok && usage.lookup_tokens==0 && usage.live_loans==0);
    leaf=LoanLease{};
}
