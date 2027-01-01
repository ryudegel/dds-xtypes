// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/NativeData.hpp>
#include <dds/xtypes/detail/ValueLayout.hpp>
#include "allocation_failure_fixture.hpp"
#include <optional>
#include <vector>
#include <limits>

using namespace dds::xtypes::detail;
namespace {
OperationBudget enough(){return OperationBudget({200000,200000,64,4*1024*1024});}
constexpr DataAccessLimits limits{2,0,2,1024*1024};
ValueSelector member(MemberId id){return ValueSelector{{MemberSelector{id}}};}
ValueSelector field(MemberId a,MemberId b){return ValueSelector{{MemberSelector{a},MemberSelector{b}}};}
ValueInput integer(std::int64_t v){return {Kind::Int32,v};}
}
int main(){
    // 기존 owner 장부의 exact cap, zero-byte, rebind 및 실제 allocation 실패 회계.
    {
        SampleStorageAllocator<std::uint32_t> account(2*sizeof(std::uint32_t));
        SampleStorageAllocator<std::byte> rebound(account);
        check(account.requested_bytes()==0u && rebound.limit()==account.limit());
        auto* zero=rebound.allocate(0);
        check(account.requested_bytes()==0u);
        rebound.deallocate(zero,0);
        auto* first=account.allocate(1);
        check(rebound.requested_bytes()==sizeof(std::uint32_t));
        // 실패 주입 중에는 할당 결과를 버리는 호출이 최적화로 사라지지 않도록
        // 실제 할당 함수를 간접 호출한다. 예상 밖의 성공 시에도 장부를 복원한다.
        auto volatile allocate_one=&decltype(account)::allocate;
        check(fail_at(0,[&]{
            auto* unexpected=(account.*allocate_one)(1);
            account.deallocate(unexpected,1);
        }));
        check(account.peak_requested_bytes()==2*sizeof(std::uint32_t));
        check(account.requested_bytes()==sizeof(std::uint32_t));
        auto* second=rebound.allocate(sizeof(std::uint32_t));
        check(account.requested_bytes()==2*sizeof(std::uint32_t));
        bool limit_rejected=false;
        try {(void)rebound.allocate(1);}
        catch(const std::length_error&) {limit_rejected=true;}
        check(limit_rejected && account.requested_bytes()==2*sizeof(std::uint32_t));
        auto* at_cap=rebound.allocate(0);
        rebound.deallocate(at_cap,0);
        check(account.requested_bytes()==2*sizeof(std::uint32_t));
        rebound.deallocate(second,sizeof(std::uint32_t));
        account.deallocate(first,1);
        bool overflow_rejected=false;
        try {(void)account.allocate((std::numeric_limits<std::size_t>::max)()/sizeof(std::uint32_t)+1);}
        catch(const std::bad_array_new_length&) {overflow_rejected=true;}
        check(overflow_rejected && rebound.requested_bytes()==0u);
    }
    TypeArenaBuilder b({{4,8},128});
    const auto p=b.reserve_node(),f=b.reserve_node(),r=b.reserve_node(),outer=b.reserve_node();
    b.define_node(p,PrimitiveSpec{Kind::Int32});
    b.define_node(f,PrimitiveSpec{Kind::Boolean});
    b.define_node(r,StructSpec{"Record",AggregateExt::Final,{},{{7,"number",p},{9,"flag",f,false,true}}});
    b.define_node(outer,StructSpec{"Outer",AggregateExt::Final,{},{{2,"record",r}}});
    const auto arena=b.freeze();const TypeRef type(arena,r);
    auto budget=enough();
    ValueLayout layout,outer_layout;
    check(ValueLayout::compile(type,budget,layout)==Status::Ok);
    check(ValueLayout::compile(TypeRef(arena,outer),budget,outer_layout)==Status::Ok);
    NativeData original;
    check(NativeData::create(outer_layout,{},limits,budget,original)==Status::Ok);
    check(original.write(field(2,7),integer(5),budget)==Status::Ok);
    const auto child=member(2),number=member(7),flag=member(9);
    LoanLease loan;
    check(original.loan(child,LoanMode::ReadWrite,loan,budget)==Status::Ok);
    NativeData denied;
    check(original.clone(budget,denied)==Status::Precondition && !denied);
    DataStorageUsage pinned{};
    check(original.storage_usage(pinned)==Status::Ok && pinned.live_loans==1);
    auto verify_original=[&]{
        auto verify=enough();ValueInput value{};
        check(loan.phase()==LoanPhase::Active);
        check(loan.read(number,value,verify)==Status::Ok && std::get<std::int64_t>(value.scalar)==5);
        check(loan.read(flag,value,verify)==Status::NotFound);
        DataStorageUsage after{};
        check(original.storage_usage(after)==Status::Ok && after.charged_bytes==pinned.charged_bytes && after.live_loans==1);
    };
    const auto clone_failures=sweep([&](std::size_t i){
        auto attempt=enough();NativeData copy;Status status;
        {FailAllocation fail(i);status=loan.clone(attempt,copy);}
        if(status==Status::Ok){
            check(copy.layout().model_type().same_snapshot(type));
            auto verify=enough();ValueInput value{};
            check(copy.read(number,value,verify)==Status::Ok && std::get<std::int64_t>(value.scalar)==5);
            check(copy.read(flag,value,verify)==Status::NotFound);
            check(copy.write(number,integer(6),verify)==Status::Ok);
        }else{
            check(status==Status::NoMemory && !copy);
        }
        verify_original();
        return status==Status::NoMemory;
    });
    const auto construction_failures=sweep([&](std::size_t i){
        auto attempt=enough();NativeData sample;Status status;
        {FailAllocation fail(i);status=NativeData::create(layout,{},limits,attempt,sample);}
        if(status==Status::Ok){
            auto verify=enough();ValueInput value{};
            check(sample.read(number,value,verify)==Status::Ok && std::get<std::int64_t>(value.scalar)==0);
            check(sample.read(flag,value,verify)==Status::NotFound);
        }else check(status==Status::NoMemory && !sample);
        verify_original();
        return status==Status::NoMemory;
    });

    // Approved DAT source must be independently accessible; clone the active
    // compound view before the replacement, instead of bypassing its authority.
    NativeData source;
    check(loan.clone(budget,source)==Status::Ok);
    // cross-layout remap은 source와 독립 layout identity에서 원본 Arena NodeId로 해소한다.
    check(source.layout().identity()!=layout.identity() && source.layout().model_type().same_snapshot(type));
    const auto replacement_failures=sweep([&](std::size_t i){
        auto attempt=enough();NativeData target;
        check(NativeData::create(layout,{{number,integer(19)},{flag,{Kind::Boolean,true}}},limits,attempt,target)==Status::Ok);
        DataStorageUsage before{};check(target.storage_usage(before)==Status::Ok);
        ConstBoundAccess stable;check(target.bind_read(layout,stable)==Status::Ok);
        LayoutAddress slot{};check(layout.resolve_declared(7,slot)==Status::Ok);
        Status status;
        // Source clone may have a separately compiled layout; write_complex_copy
        // checks the same immutable declaration snapshot instead of layout ID.
        {FailAllocation fail(i);status=target.write_complex_copy({},source,attempt);}
        auto verify=enough();ValueInput value{};
        if(status==Status::NoMemory){
            DataStorageUsage after{};
            check(target.storage_usage(after)==Status::Ok && after.charged_bytes==before.charged_bytes);
            check(stable.read_slot(1,slot,value,verify)==Status::Ok && std::get<std::int64_t>(value.scalar)==19);
            check(target.read(flag,value,verify)==Status::Ok && std::get<bool>(value.scalar));
        }else{
            check(status==Status::Ok);
            check(stable.read_slot(1,slot,value,verify)==Status::Precondition);
            check(target.read(number,value,verify)==Status::Ok && std::get<std::int64_t>(value.scalar)==5);
            check(target.read(flag,value,verify)==Status::NotFound);
        }
        verify_original();
        return status==Status::NoMemory;
    });
    // Existing-member lookup should not allocate. Owning selector resolution
    // may allocate; fault sweep must preserve caller output and revision.
    DataMemberHandle first{};
    check(!fail_at(0,[&]{check(source.member_by_index(0,MemberLookupMode::ExistingOnly,budget,first)==Status::Ok && first.public_id==7);}));
    check(source.write(flag,{Kind::Boolean,false},budget)==Status::Ok);
    DataMemberHandle second{};
    check(!fail_at(0,[&]{check(source.member_by_index(1,MemberLookupMode::ExistingOnly,budget,second)==Status::Ok && second.public_id==9);}));
    check(source.clear(ClearMode::Value,flag,budget)==Status::Ok);
    check(source.member_by_index(0,MemberLookupMode::ExistingOnly,budget,first)==Status::Ok);
    const auto previous=flag;
    const auto selector_failures=sweep([&](std::size_t i){
        auto attempt=enough();auto out=previous;Status status;
        {FailAllocation fail(i);status=source.resolve_member(first,attempt,out);}
        check(out.path.size()==1);
        if(status==Status::NoMemory)check(std::get<MemberSelector>(out.path.front()).id==9);
        else check(status==Status::Ok && std::get<MemberSelector>(out.path.front()).id==7);
        verify_original();
        return status==Status::NoMemory;
    });
    // The independent owning index view remains supported by TypeView.
    const StructureSlotLayout schema(type);
    using Slot=StructureSlotLayout::SlotIndex;
    const auto old=StructureSampleIndexView::from_ordered_slots(schema,std::vector<Slot>{{0}});
    const auto index_failures=sweep([&](std::size_t i){
        std::optional<StructureSampleIndexView> result;
        const bool failed=fail_at(i,[&]{
            result.emplace(StructureSampleIndexView::from_ordered_slots(schema,std::vector<Slot>{{0}}));
        });
        if(failed)check(!result);
        else check(result->size()==1 && result->slot_at({0}).value==0);
        check(old.size()==1 && old.slot_at({0}).value==0);
        verify_original();
        return failed;
    });
    check(original.return_loan(loan)==Status::Ok && loan.phase()==LoanPhase::Returned);
    check(original.loan(child,loan,budget)==Status::Ok);
    original=NativeData{};
    check(loan.phase()==LoanPhase::Revoked);
    ValueInput value{};
    check(loan.read(number,value,budget)==Status::Precondition);
    // Cloned payload remains independent after root destruction.
    check(source.read(number,value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==5);
    // 전체 compound root 교체: old 70KB text를 복제하지 않으며 old child ID는 재사용하지 않는다.
    {
        TypeArenaBuilder large({{3,4},1000});
        for(NodeId i=0;i<3;++i) large.reserve_node();
        large.define_node(0,StringSpec{Kind::String8,0});
        large.define_node(1,StructSpec{"TextItem",AggregateExt::Final,{},{{7,"text",0}}});
        large.define_node(2,SequenceSpec{1,4});
        auto work=enough();ValueLayout shape;
        check(ValueLayout::compile(TypeRef(large.freeze(),2),work,shape)==Status::Ok);
        const ValueSelector firstText{{IndexSelector{0},MemberSelector{7}}};
        const ValueSelector second_text{{IndexSelector{1},MemberSelector{7}}};
        DataAccessLimits small_owner{3,0,0,120*1024};
        NativeData target,replacement;
        check(NativeData::create(shape,{{firstText,{Kind::String8,std::string(70000,'a')}},
            {second_text,{Kind::String8,std::string("old")}}},small_owner,work,target)==Status::Ok);
        check(NativeData::create(shape,{{firstText,{Kind::String8,std::string("new")}}},
            small_owner,work,replacement)==Status::Ok);
        ConstBoundAccess stable;
        check(target.bind_read(shape,stable)==Status::Ok);
        std::uint64_t old_id=0,old_second=0;
        check(stable.collection_child(1,0,old_id,work)==Status::Ok);
        check(stable.collection_child(1,1,old_second,work)==Status::Ok);
        DataStorageUsage before{},after{};
        check(target.storage_usage(before)==Status::Ok && before.live_instances==3);
        StagedWrite edit;
        // 새 작업량 계정으로 owner cap 실패와 누적 budget 소진을 구분한다.
        auto edit_work=enough();
        check(target.begin_write(shape,edit,edit_work)==Status::Ok);
        check(edit.clear(ClearMode::All,{},edit_work)==Status::LimitExceeded);
        edit.abort();
        auto copy_work=enough();
        {
            FailAllocation fail(0);
            check(target.copy_same_layout(replacement,copy_work)==Status::NoMemory);
        }
        check(target.storage_usage(after)==Status::Ok && after.charged_bytes==before.charged_bytes);
        check(stable.collection_child(1,0,old_id,copy_work)==Status::Ok);
        check(target.copy_same_layout(replacement,copy_work)==Status::Ok);
        check(stable.collection_child(1,0,old_id,copy_work)==Status::Precondition);
        check(target.bind_read(shape,stable)==Status::Ok);
        std::uint64_t new_id=0;
        check(stable.collection_child(1,0,new_id,copy_work)==Status::Ok && new_id>old_second);
        check(target.storage_usage(after)==Status::Ok && after.live_instances==2);
        ValueInput read{};
        check(target.read(firstText,read,copy_work)==Status::Ok && std::get<std::string>(read.scalar)=="new");
        check(target.read(second_text,read,copy_work)==Status::NotFound);
        check(replacement.read(firstText,read,copy_work)==Status::Ok && std::get<std::string>(read.scalar)=="new");
    }
    std::cout<<"clone allocation failures="<<clone_failures<<", construction="<<construction_failures
        <<", replacement="<<replacement_failures<<", selector="<<selector_failures<<", index="<<index_failures<<'\n';
}
