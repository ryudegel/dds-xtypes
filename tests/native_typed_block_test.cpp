// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/NativeData.hpp>
#include "allocation_failure_fixture.hpp"
#include <limits>
#include <utility>

using namespace dds::xtypes::detail;
namespace {
OperationBudget enough() { return OperationBudget({4000000,4000000,64,32*1024*1024}); }
constexpr DataAccessLimits cap{1,0,0,1024*1024};
ValueSelector at(std::uint64_t index) {return ValueSelector{{IndexSelector{index}}};}
std::int64_t read_int(const NativeData& data,std::uint64_t index,OperationBudget& budget) {
    ValueInput result{};
    check(data.read(at(index),result,budget)==Status::Ok && result.kind==Kind::Int32);
    return std::get<std::int64_t>(result.scalar);
}
}
int main() {
    TypeArenaBuilder builder({{10,16},10000});
    for (unsigned i=0;i<10;++i) builder.reserve_node();
    builder.define_node(0,PrimitiveSpec{Kind::Int32});
    builder.define_node(1,PrimitiveSpec{Kind::Boolean});
    builder.define_node(2,AliasSpec{"Number",0});
    builder.define_node(3,ArraySpec{2,{2,3}});
    builder.define_node(4,SequenceSpec{2,0});
    builder.define_node(5,ArraySpec{1,{3}});
    builder.define_node(6,SequenceSpec{1,4});
    builder.define_node(7,AliasSpec{"Unknown",0});
    builder.define_node(8,ArraySpec{7,{2}});
    builder.define_node(9,SequenceSpec{7,4});
    const auto arena=builder.freeze();
    MemberDefaultBuilder defaults(arena);
    defaults.add_alias(2,AnnotationValue{std::int64_t{17}});
    defaults.mark_unknown_alias(7);
    DeclarationMetadataParts parts;
    parts.defaults=defaults.freeze();
    const auto metadata=std::make_shared<const DeclarationMetadata>(arena,parts);
    auto budget=enough();
    ValueLayout layouts[10];
    for (NodeId i=0;i<10;++i)
        check(ValueLayout::compile(TypeRef(arena,i,metadata),budget,layouts[i])==Status::Ok);

    // 다차원 배열은 기존 layout의 flat extent/alias 기본값을 사용한다.
    NativeData data;
    check(NativeData::create(layouts[3],{},cap,budget,data)==Status::Ok);
    std::size_t count=0;
    check(data.item_count({},count,budget)==Status::Ok && count==6);
    for (std::uint64_t i=0;i<6;++i) check(read_int(data,i,budget)==17);
    DataStorageUsage usage{};
    check(data.storage_usage(usage)==Status::Ok && usage.live_instances==1 && usage.live_loans==0);
    ValueAddress address{};
    check(data.resolve_existing(at(5),address,budget)==Status::Ok &&
        address.kind==AddressKind::CollectionIndex && address.instance_id==1 && address.selector==5);
    const auto before=address;
    check(data.resolve_existing(at(6),address,budget)==Status::NotFound && address.epoch==before.epoch);
    check(data.resize({},6,budget)==Status::Unsupported);
    check(data.write(at(1),{Kind::Int32,std::int64_t{2147483648LL}},budget)==Status::InvalidArgument);
    check(data.write(at(1),{Kind::Boolean,true},budget)==Status::InvalidArgument);
    check(read_int(data,1,budget)==17);
    check(data.write(at(1),{Kind::Int32,std::int64_t{-4}},budget)==Status::Ok);
    check(read_int(data,1,budget)==-4);

    ConstBoundAccess access;
    check(data.bind_read(layouts[3],access)==Status::Ok);
    std::uint64_t instance=0;
    check(access.root_instance(instance)==Status::Ok && instance==1);
    check(access.collection_count(instance,count,budget)==Status::Ok && count==6);
    ValueInput result{Kind::Int32,std::int64_t{99}};
    check(access.read_root_value(result,budget)==Status::Unsupported);
    check(access.collection_value(instance,1,result,budget)==Status::Ok &&
        std::get<std::int64_t>(result.scalar)==-4);
    check(access.collection_value(2,1,result,budget)==Status::NotFound);
    check(data.write(at(1),{Kind::Int32,std::int64_t{3}},budget)==Status::Ok);
    check(access.collection_value(instance,1,result,budget)==Status::Precondition);

    NativeData copy;
    check(data.clone(budget,copy)==Status::Ok && read_int(copy,1,budget)==3);
    check(copy.write(at(1),{Kind::Int32,std::int64_t{8}},budget)==Status::Ok && read_int(data,1,budget)==3);
    auto zero_instances=cap; zero_instances.max_live_instances=0;
    check(NativeData::create(layouts[3],{},zero_instances,budget,data)==Status::LimitExceeded);
    check(read_int(data,1,budget)==3);

    // 명시 인덱스는 입력 순서와 무관하며 누락 원소에만 alias 기본값을 사용한다.
    const InitialValues sparse{{at(5),{Kind::Int32,std::int64_t{55}}},
                               {at(1),{Kind::Int32,std::int64_t{-8}}}};
    check(NativeData::create(layouts[3],sparse,cap,budget,data)==Status::Ok);
    check(read_int(data,0,budget)==17 && read_int(data,1,budget)==-8 && read_int(data,5,budget)==55);
    check(data.bind_read(layouts[3],access)==Status::Ok);
    const InitialValues duplicate{{at(1),{Kind::Int32,std::int64_t{1}}},
                                  {at(1),{Kind::Int32,std::int64_t{2}}}};
    check(NativeData::create(layouts[3],duplicate,cap,budget,data)==Status::InvalidArgument);
    check(NativeData::create(layouts[3],{{at(6),{Kind::Int32,std::int64_t{2}}}},cap,budget,data)==Status::LimitExceeded);
    check(NativeData::create(layouts[3],{{at(1),{Kind::Boolean,true}}},cap,budget,data)==Status::InvalidArgument);
    check(access.collection_count(1,count,budget)==Status::Ok && count==6 && read_int(data,1,budget)==-8);
    // 완전 명시 값은 Unknown alias 기본값을 요구하지 않는다. 구멍이 있으면 실패.
    const InitialValues full{{at(1),{Kind::Int32,std::int64_t{22}}},
                             {at(0),{Kind::Int32,std::int64_t{11}}}};
    check(NativeData::create(layouts[8],full,cap,budget,data)==Status::Ok);
    check(read_int(data,0,budget)==11 && read_int(data,1,budget)==22);
    check(NativeData::create(layouts[8],{{at(1),{Kind::Int32,std::int64_t{1}}}},cap,budget,data)==Status::InsufficientInformation);
    check(NativeData::create(layouts[9],full,cap,budget,data)==Status::Ok);
    check(NativeData::create(layouts[9],{{at(2),{Kind::Int32,std::int64_t{1}}}},cap,budget,data)==Status::InsufficientInformation);
    check(read_int(data,1,budget)==22);
    check(NativeData::create(layouts[4],sparse,cap,budget,data)==Status::Ok);
    check(data.item_count({},count,budget)==Status::Ok && count==6 && read_int(data,4,budget)==17);
    check(NativeData::create(layouts[4],{{at((std::numeric_limits<std::uint64_t>::max)()),
        {Kind::Int32,std::int64_t{1}}}},cap,budget,data)==Status::LimitExceeded);
    check(data.item_count({},count,budget)==Status::Ok && count==6);
    // Boolean canonical octet 저장은 vector<bool>을 사용하지 않는다.
    check(NativeData::create(layouts[5],{},cap,budget,data)==Status::Ok);
    check(data.read(at(2),result,budget)==Status::Ok && !std::get<bool>(result.scalar));
    check(data.write(at(2),{Kind::Boolean,true},budget)==Status::Ok);
    check(data.read(at(2),result,budget)==Status::Ok && std::get<bool>(result.scalar));
    check(NativeData::create(layouts[6],{},cap,budget,data)==Status::Ok);
    check(data.resize({},4,budget)==Status::Ok);
    check(data.resize({},5,budget)==Status::LimitExceeded);
    check(data.item_count({},count,budget)==Status::Ok && count==4);
    check(data.write(at(3),{Kind::Boolean,true},budget)==Status::Ok);
    check(data.resize({},2,budget)==Status::Ok);
    check(data.resize({},4,budget)==Status::Ok);
    check(data.read(at(3),result,budget)==Status::Ok && !std::get<bool>(result.scalar));

    // 80KB 이상의 연속 Int32 sequence 및 같은 owner cap을 검증한다.
    check(NativeData::create(layouts[4],{},cap,budget,data)==Status::Ok);
    check(data.resize({},20000,budget)==Status::Ok);
    check(data.write(at(19999),{Kind::Int32,std::int64_t{42}},budget)==Status::Ok);
    check(data.storage_usage(usage)==Status::Ok && usage.charged_bytes>=80000);
    check(data.bind_read(layouts[4],access)==Status::Ok);
    OperationBudget none({0,0,0,0});
    check(data.resize({},30000,none)==Status::BudgetExceeded);
    check(data.resize({},(std::numeric_limits<std::uint64_t>::max)(),budget)==Status::LimitExceeded);
    {
        FailAllocation fail(0);
        check(data.resize({},200000,budget)==Status::NoMemory);
    }
    check(access.collection_count(1,count,budget)==Status::Ok && count==20000);
    check(read_int(data,19999,budget)==42);
    check(data.resize({},300000,budget)==Status::LimitExceeded);
    check(access.collection_count(1,count,budget)==Status::Ok && count==20000);
    // 큰 old block 대신 새 2개 원소만 준비: 작은 budget으로도 exact copy 가능.
    NativeData replacement;
    check(NativeData::create(layouts[4],{{at(0),{Kind::Int32,std::int64_t{8}}},
        {at(1),{Kind::Int32,std::int64_t{9}}}},cap,budget,replacement)==Status::Ok);
    DataStorageUsage old_usage{};
    check(data.storage_usage(old_usage)==Status::Ok);
    {
        FailAllocation fail(0);
        check(data.copy_same_layout(replacement,budget)==Status::NoMemory);
    }
    check(access.collection_count(1,count,budget)==Status::Ok && count==20000);
    check(data.storage_usage(usage)==Status::Ok && usage.charged_bytes==old_usage.charged_bytes);
    OperationBudget small_copy({32,32,64,256});
    check(data.copy_same_layout(replacement,small_copy)==Status::Ok);
    check(access.collection_count(1,count,budget)==Status::Precondition);
    check(data.item_count({},count,budget)==Status::Ok && count==2 && read_int(data,1,budget)==9);
    check(data.resize({},20000,budget)==Status::Ok);
    check(data.write(at(19999),{Kind::Int32,std::int64_t{42}},budget)==Status::Ok);
    check(data.bind_read(layouts[4],access)==Status::Ok);
    check(data.clone(budget,data)==Status::Ok);
    check(access.collection_count(1,count,budget)==Status::Precondition);
    check(read_int(data,19999,budget)==42);
    check(data.bind_read(layouts[4],access)==Status::Ok);
    data=NativeData{};
    check(access.collection_count(1,count,budget)==Status::Precondition);
}
