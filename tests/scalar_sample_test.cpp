// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/NativeData.hpp>
#include <dds/xtypes/detail/ValueLayout.hpp>
#include <dds/xtypes/detail/SampleStorageAllocator.hpp>
#include <cstddef>
#include <cstdlib>
#include <optional>
#include <cstdint>
#include <memory>
#include <memory_resource>
#include <stdexcept>
#include <vector>
#include <limits>
#include <string>
#include <string_view>
#include <type_traits>

using namespace dds::xtypes::detail;
namespace {
void check(bool ok) { if (!ok) std::abort(); }
OperationBudget enough(){return OperationBudget({200000,200000,64,4*1024*1024});}
constexpr DataAccessLimits limits{4,0,2,65536};
ValueSelector member(MemberId id){return ValueSelector{{MemberSelector{id}}};}
ValueInput integer(std::int64_t value){return {Kind::Int32,value};}
void expect_int(const NativeData& data,const ValueSelector& selector,std::int64_t expected,OperationBudget& budget){
    ValueInput value{};
    check(data.read(selector,value,budget)==Status::Ok && value.kind==Kind::Int32 &&
        std::get<std::int64_t>(value.scalar)==expected);
}
void expect_bool(const NativeData& data,const ValueSelector& selector,bool expected,OperationBudget& budget){
    ValueInput value{};
    check(data.read(selector,value,budget)==Status::Ok && value.kind==Kind::Boolean &&
        std::get<bool>(value.scalar)==expected);
}
void expect_member(NativeData& data,std::uint64_t index,MemberId expected,OperationBudget& budget){
    DataMemberHandle handle{};
    check(data.member_by_index(index,MemberLookupMode::ExistingOnly,budget,handle)==Status::Ok);
    RuntimeMemberInfo info{};
    check(data.describe_member(handle,budget,info)==Status::Ok && info.present && info.declaration_id==expected);
}
template<class Exception,class Call>
void rejects(Call call) {
    try { call(); }
    catch (const Exception&) { return; }
    std::abort();
}
}

int main() {
    // Union 선택 및 실패 보존 시험은 공통 NativeData의 native_data_test.cpp에서 수행한다.
    // 문자열 검증과 기본값/한도 시험은 공통 NativeData의 native_text_test.cpp에서 수행한다.

    // 실제 공통 allocator 자체의 재바인딩, 제어 블록, 후보 및 실패 회계를 검증한다.
    // 제품 NativeData의 loan/revision은 native_data_test와 native_nested_collection_test에서 검증한다.
    using Values=std::vector<std::int32_t,SampleStorageAllocator<std::int32_t>>;
    const SampleStorageAllocator<std::int32_t> account(4096);
    const SampleStorageAllocator<std::int32_t> untracked;
    check(!untracked.requested_bytes() && !untracked.limit());
    const SampleStorageAllocator<std::int32_t> exhausted(0);
    rejects<std::length_error>([&] {
        (void)std::allocate_shared<Values>(SampleStorageAllocator<Values>(exhausted),exhausted);
    });
    check(exhausted.requested_bytes()==0u);
    std::shared_ptr<Values> retained_storage;
    std::size_t retained=0;
    {
        auto storage=std::allocate_shared<Values>(SampleStorageAllocator<Values>(account),account);
        check(account.requested_bytes().value()>0);
        storage->assign(4,17);
        retained=account.requested_bytes().value();
        {
            auto candidate=prepare_sample_storage(*storage,4,[](auto* output){output[0]=23;});
            check(candidate[0]==23 && (*storage)[0]==17);
            check(account.requested_bytes().value()>retained);
        }
        check(account.requested_bytes()==retained);
        rejects<std::runtime_error>([&] {
            (void)prepare_sample_storage(*storage,4,[](auto*){throw std::runtime_error("candidate");});
        });
        check(account.requested_bytes()==retained && (*storage)[0]==17);
        bool reader_called=false;
        rejects<std::length_error>([&] {
            (void)prepare_sample_storage(*storage,4096u/sizeof(std::int32_t)+1,
                [&](auto*){reader_called=true;});
        });
        check(!reader_called && account.requested_bytes()==retained && (*storage)[0]==17);
        // 단순 shared ownership 회계 시험이며 DAT loan API가 아니다.
        retained_storage=storage;
    }
    check(retained_storage && account.requested_bytes()==retained);
    retained_storage.reset();
    check(account.requested_bytes()==0u);

    TypeArenaBuilder builder({{16,32},10000});
    const auto flag_node=builder.reserve_node();
    const auto number_node=builder.reserve_node();
    const auto alias_node=builder.reserve_node();
    const auto other_node=builder.reserve_node();
    const auto base_node=builder.reserve_node();
    const auto record_node=builder.reserve_node();
    const auto empty_structure=builder.reserve_node();
    builder.define_node(flag_node,PrimitiveSpec{Kind::Boolean});
    builder.define_node(number_node,PrimitiveSpec{Kind::Int32});
    builder.define_node(alias_node,AliasSpec{"M::Number",number_node});
    builder.define_node(other_node,PrimitiveSpec{Kind::Int64});
    builder.define_node(base_node,StructSpec{"M::Base",AggregateExt::Appendable,{},{{8,"number",alias_node},
        {3,"flag",flag_node,false,true}}});
    builder.define_node(record_node,StructSpec{"M::Record",AggregateExt::Appendable,base_node,
        {{9,"last",number_node}}});
    builder.define_node(empty_structure,StructSpec{"M::Empty",AggregateExt::Appendable,{},{}});
    const auto arena=builder.freeze();

    auto budget=enough();
    const TypeRef empty_type(arena,empty_structure);
    ValueLayout empty_layout;
    check(ValueLayout::compile(empty_type,budget,empty_layout)==Status::Ok);
    NativeData empty;
    auto zero=limits;zero.max_storage_bytes=0;
    // Common DAT always charges actual owner control/payload, even for an empty struct.
    check(NativeData::create(empty_layout,{},zero,budget,empty)==Status::LimitExceeded && !empty);
    check(NativeData::create(empty_layout,{},limits,budget,empty)==Status::Ok);
    std::size_t count=99;
    check(empty.item_count({},count,budget)==Status::Ok && count==0);
    DataMemberHandle handle{};
    check(empty.member_by_index(0,MemberLookupMode::ExistingOnly,budget,handle)==Status::NotFound);

    ValueLayout flag_layout,number_layout,other_layout;
    check(ValueLayout::compile(TypeRef(arena,flag_node),budget,flag_layout)==Status::Ok);
    NativeData flag;
    check(NativeData::create(flag_layout,{},limits,budget,flag)==Status::Ok);
    expect_bool(flag,{},false,budget);
    check(flag.write({}, {Kind::Boolean,true},budget)==Status::Ok);
    check(flag.write({},integer(1),budget)==Status::InvalidArgument);
    expect_bool(flag,{},true,budget);
    check(flag.clear(ClearMode::Value,{},budget)==Status::Ok);
    expect_bool(flag,{},false,budget);

    const TypeRef number_type(arena,number_node);
    check(ValueLayout::compile(number_type,budget,number_layout)==Status::Ok);
    NativeData number;
    check(NativeData::create(number_layout,{},limits,budget,number)==Status::Ok);
    check(number.layout().model_type().same_snapshot(number_type));
    expect_int(number,{},0,budget);
    const auto min=(std::numeric_limits<std::int32_t>::min)();
    check(number.write({},integer(min),budget)==Status::Ok);
    expect_int(number,{},min,budget);
    check(number.clear(ClearMode::Value,{},budget)==Status::Ok);
    expect_int(number,{},0,budget);
    check(NativeData::create(number_layout,{{{}, {Kind::Boolean,true}}},limits,budget,number)==Status::InvalidArgument);
    expect_int(number,{},0,budget);
    // Int64 is supported by common DAT, unlike the old Boolean/Int32 prototype.
    check(ValueLayout::compile(TypeRef(arena,other_node),budget,other_layout)==Status::Ok);
    NativeData other;
    check(NativeData::create(other_layout,{},limits,budget,other)==Status::Ok);
    ValueInput wide{};
    check(other.read({},wide,budget)==Status::Ok && wide.kind==Kind::Int64 && std::get<std::int64_t>(wide.scalar)==0);

    MemberDefaultBuilder defaults(arena);
    defaults.add_alias(alias_node,std::int64_t{23});
    defaults.add({base_node,0},std::int64_t{34});
    DeclarationMetadataParts parts;parts.defaults=defaults.freeze();
    const TypeRef alias_type(arena,alias_node,std::make_shared<const DeclarationMetadata>(arena,parts));
    ValueLayout alias_layout;
    check(ValueLayout::compile(alias_type,budget,alias_layout)==Status::Ok);
    NativeData alias;
    check(NativeData::create(alias_layout,{{{},integer(-1)}},limits,budget,alias)==Status::Ok);
    expect_int(alias,{},-1,budget);
    check(alias.clear(ClearMode::Value,{},budget)==Status::Ok);
    expect_int(alias,{},23,budget);
    check(alias.layout().model_type().same_snapshot(alias_type));
    const auto record_type=alias_type.related(record_node);

    // Layout용 PMR 요청은 기존 allocator 계정과 정렬 계약을 공유한다.
    const SampleStorageAllocator<StructureSlotLayout> layout_account(65536);
    rejects<std::invalid_argument>([&] {
        SampleStorageMemoryResource invalid_resource(untracked);
        (void)invalid_resource;
    });
    std::weak_ptr<std::pmr::memory_resource> weak_resource;
    std::shared_ptr<const StructureSlotLayout> retained_layout;
    {
        auto resource=std::allocate_shared<SampleStorageMemoryResource>(
            SampleStorageAllocator<SampleStorageMemoryResource>(layout_account),layout_account);
        weak_resource=resource;
        const auto control_bytes=layout_account.requested_bytes().value();
        void* aligned=resource->allocate(128,64);
        check(reinterpret_cast<std::uintptr_t>(aligned)%64u==0u);
        check(layout_account.requested_bytes()==control_bytes+128u);
        resource->deallocate(aligned,128,64);
        rejects<std::length_error>([&] {(void)resource->allocate(65536,alignof(std::max_align_t));});
        check(layout_account.requested_bytes()==control_bytes);

        // 슬롯 초과로 생성 도중 실패해도 chain, 슬롯, ID 테이블, 제어 블록을 반환한다.
        rejects<std::length_error>([&] {
            (void)std::allocate_shared<StructureSlotLayout>(
                layout_account,record_type,1,1000,resource);
        });
        check(layout_account.requested_bytes()==control_bytes);
        retained_layout=std::allocate_shared<StructureSlotLayout>(
            layout_account,record_type,3,1000,resource);
        check(layout_account.requested_bytes().value()>control_bytes);
        check(retained_layout->slot_count()==3);
        check(retained_layout->find_slot(StructureSlotLayout::MemberId{8})->value==0);
        check(retained_layout->find_slot(StructureSlotLayout::MemberId{9})->value==2);
    }
    const auto layout_bytes=layout_account.requested_bytes().value();
    check(!weak_resource.expired() && layout_bytes>0);
    auto shared_layout=retained_layout;
    retained_layout.reset();
    check(layout_account.requested_bytes()==layout_bytes);
    shared_layout.reset();
    check(weak_resource.expired());
    // weak_ptr가 resource 제어 블록을 보유하므로 마지막 weak pin 해제 후 0이다.
    weak_resource.reset();
    check(layout_account.requested_bytes()==0u);

    // ValueLayout has its own compile budget, separate from per-sample owner cap.
    ValueLayout layout;
    OperationBudget no_layout_work({0,0,0,0});
    check(ValueLayout::compile(record_type,no_layout_work,layout)==Status::BudgetExceeded && !layout);
    check(ValueLayout::compile(record_type,budget,layout)==Status::Ok);
    NativeData record;
    check(NativeData::create(layout,{},limits,budget,record)==Status::Ok);
    check(record.layout().model_type().same_snapshot(record_type));
    expect_int(record,member(8),34,budget);
    expect_int(record,member(9),0,budget);
    ValueInput value{};
    check(record.read(member(3),value,budget)==Status::NotFound);
    check(record.item_count({},count,budget)==Status::Ok && count==2);
    expect_member(record,0,8,budget);expect_member(record,1,9,budget);
    // Owning slot snapshots remain a TypeView facility, independent of DAT.
    const StructureSlotLayout schema(record_type);
    using Slot=StructureSlotLayout::SlotIndex;
    const auto old_indices=StructureSampleIndexView::from_ordered_slots(schema,std::vector<Slot>{{0},{2}});
    DataMemberHandle previous{};
    check(record.member_by_index(1,MemberLookupMode::ExistingOnly,budget,previous)==Status::Ok);
    check(record.write(member(3),{Kind::Boolean,true},budget)==Status::Ok);
    check(record.item_count({},count,budget)==Status::Ok && count==3);
    expect_member(record,1,3,budget);
    RuntimeMemberInfo stale{};
    check(record.describe_member(previous,budget,stale)==Status::Precondition);
    check(old_indices.size()==2 && old_indices.slot_at({1}).value==2);
    check(!old_indices.find_index({1}) && old_indices.find_index({2})->value==1);
    const auto present_indices=StructureSampleIndexView::from_ordered_slots(schema,std::vector<Slot>{{0},{1},{2}});
    check(present_indices.find_index({1})->value==1);
    check(record.clear(ClearMode::Value,member(3),budget)==Status::Ok);
    check(record.read(member(3),value,budget)==Status::NotFound);
    expect_member(record,1,9,budget);
    check(record.member_by_index(2,MemberLookupMode::ExistingOnly,budget,handle)==Status::NotFound);
    check(record.member_by_index((std::numeric_limits<std::uint64_t>::max)(),MemberLookupMode::ExistingOnly,budget,handle)==Status::NotFound);
    check(record.clear(ClearMode::Value,member(6),budget)==Status::NotFound);
    check(record.write(member(8),{Kind::Boolean,true},budget)==Status::InvalidArgument);
    expect_int(record,member(8),34,budget);
    check(record.write(member(8),integer(44),budget)==Status::Ok);
    check(record.clear(ClearMode::Value,member(8),budget)==Status::Ok);
    expect_int(record,member(8),34,budget);
    check(NativeData::create(layout,{{member(8),integer(1)},{member(8),integer(2)}},limits,budget,record)==Status::InvalidArgument);
    expect_int(record,member(8),34,budget);

    DataStorageUsage before{};
    check(record.storage_usage(before)==Status::Ok && before.charged_bytes>0);
    auto too_small=limits;too_small.max_storage_bytes=before.charged_bytes-1;
    check(NativeData::create(layout,{},too_small,budget,record)==Status::LimitExceeded);
    expect_int(record,member(8),34,budget);
    NativeData clone;
    {
        NativeData original;
        check(NativeData::create(layout,{},limits,budget,original)==Status::Ok);
        check(original.clone(budget,clone)==Status::Ok);
        check(original.write(member(8),integer(41),budget)==Status::Ok);
        expect_int(clone,member(8),34,budget);
    }
    check(clone.layout().model_type().same_snapshot(record_type));
    check(clone.write(member(8),integer(52),budget)==Status::Ok);
    expect_int(clone,member(8),52,budget);

    // NativeData handles require the same layout/revision; old scalar loan and
    // payload-pinning after root destruction are not approved DAT semantics.
    static_assert(!std::is_copy_constructible_v<LoanLease>);
    static_assert(!std::is_copy_constructible_v<NativeData>);
    LoanLease rejected;
    check(record.loan(member(8),rejected,budget)!=Status::Ok);
    NativeData source,target;
    check(NativeData::create(layout,{{member(8),integer(52)}},limits,budget,source)==Status::Ok);
    check(NativeData::create(layout,{{member(3),{Kind::Boolean,true}},{member(9),integer(7)}},limits,budget,target)==Status::Ok);
    StagedWrite stage;
    check(target.begin_write(layout,stage,budget)==Status::Ok);
    check(target.copy_same_layout(source,budget)==Status::Precondition);
    stage.abort();
    expect_int(target,member(9),7,budget);
    expect_bool(target,member(3),true,budget);
    check(target.copy_same_layout(target,budget)==Status::InvalidArgument);
    ValueLayout different_layout;
    check(ValueLayout::compile(TypeRef(arena,record_node),budget,different_layout)==Status::Ok);
    NativeData different;
    check(NativeData::create(different_layout,{},limits,budget,different)==Status::Ok);
    check(target.copy_same_layout(different,budget)==Status::InvalidArgument);
    check(target.copy_same_layout(source,budget)==Status::Ok);
    expect_int(target,member(8),52,budget);
    expect_int(target,member(9),0,budget);
    check(target.read(member(3),value,budget)==Status::NotFound);
    check(source.write(member(3),{Kind::Boolean,false},budget)==Status::Ok);
    check(target.copy_same_layout(source,budget)==Status::Ok);
    expect_bool(target,member(3),false,budget);
    check(target.clear(ClearMode::Value,member(3),budget)==Status::Ok);
    check(target.clear(ClearMode::Value,member(8),budget)==Status::Ok);
    check(target.read(member(3),value,budget)==Status::NotFound);
    expect_int(target,member(8),34,budget);
    expect_int(source,member(8),52,budget);
    expect_bool(source,member(3),false,budget);
}
