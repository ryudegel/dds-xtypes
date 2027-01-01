// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/NativeData.hpp>
#include "allocation_failure_fixture.hpp"
#include <array>
#include <cstring>
#include <limits>
#include <type_traits>

using namespace dds::xtypes::detail;
namespace {
OperationBudget enough() { return OperationBudget({2000000,2000000,64,32*1024*1024}); }
constexpr DataAccessLimits limits{1,0,0,1024*1024};
ValueSelector at(std::uint64_t index) {return ValueSelector{{IndexSelector{index}}};}
bool equal_scalar(const ScalarValue& left,const ScalarValue& right) {
    if (left.index()!=right.index()) return false;
    return std::visit([&](const auto& item) {
        using T=std::decay_t<decltype(item)>;
        if constexpr (std::is_same_v<T,Binary128>) return item.bits==std::get<T>(right).bits;
        else return item==std::get<T>(right);
    },left);
}
}
int main() {
    const std::array<Kind,17> kinds{Kind::Boolean,Kind::Byte,Kind::Int8,Kind::UInt8,
        Kind::Int16,Kind::UInt16,Kind::Int32,Kind::UInt32,Kind::Int64,Kind::UInt64,
        Kind::Float32,Kind::Float64,Kind::Float128,Kind::Char8,Kind::Char16,Kind::Enum,Kind::Bitmask};
    TypeArenaBuilder builder({{38,32},10000});
    for (unsigned i=0;i<38;++i) builder.reserve_node();
    for (NodeId i=0;i<15;++i) builder.define_node(i,PrimitiveSpec{kinds[i]});
    builder.define_node(15,EnumSpec{"E",8,Extensibility::Final,{{"A",-3},{"B",7}}});
    builder.define_node(16,BitmaskSpec{"Mask",17,Extensibility::Final,{{"X",16}}});
    for (NodeId i=0;i<17;++i) builder.define_node(i+17,SequenceSpec{i,0});
    builder.define_node(34,ArraySpec{4,{2,2}});
    builder.define_node(35,EnumSpec{"E16",16,Extensibility::Final,{{"A",-32768},{"B",32767}}});
    builder.define_node(36,SequenceSpec{35,0});
    builder.define_node(37,SequenceSpec{0,3});
    const auto arena=builder.freeze();
    const Binary128 bits{{0x3f,0xff,0,0,0,0,0,0,0,0,0,0,0,0,0,1}};
    const std::array<ScalarValue,17> values{true,std::uint64_t{255},std::int64_t{-128},
        std::uint64_t{255},std::int64_t{-32768},std::uint64_t{65535},
        std::int64_t{2147483647},std::uint64_t{4294967295ULL},
        (std::numeric_limits<std::int64_t>::min)(),(std::numeric_limits<std::uint64_t>::max)(),
        1.25f,-2.5,bits,std::uint64_t{255},std::uint64_t{0xac00},std::int64_t{-3},std::uint64_t{65536}};
    auto budget=enough();
    NativeData data;
    for (NodeId i=0;i<kinds.size();++i) {
        ValueLayout layout;
        check(ValueLayout::compile(TypeRef(arena,i+17),budget,layout)==Status::Ok);
        if (!FixedScalarStorage::width(arena->at(i))) {
            check(NativeData::create(layout,{},limits,budget,data)==Status::Unsupported);
            continue;
        }
        check(NativeData::create(layout,{},limits,budget,data)==Status::Ok);
        check(data.resize({},2,budget)==Status::Ok);
        check(data.write(at(0),{kinds[i],values[i]},budget)==Status::Ok);
        ValueInput result{};
        check(data.read(at(0),result,budget)==Status::Ok && equal_scalar(result.scalar,values[i]));
        std::vector<ValueInput> input{{kinds[i],values[i]},{kinds[i],values[i]},{kinds[i],values[i]}};
        check(data.replace_collection({},input,budget)==Status::Ok);
        std::vector<ValueInput> output;
        check(data.read_collection_as({},kinds[i],budget,output)==Status::Ok && output.size()==3);
        for (const auto& item:output) check(item.kind==kinds[i] && equal_scalar(item.scalar,values[i]));
        NativeData clone;
        check(data.clone(budget,clone)==Status::Ok);
        check(clone.read(at(2),result,budget)==Status::Ok && equal_scalar(result.scalar,values[i]));
        std::size_t needed=99;
        check(data.measure_bulk({}, {1,2,kinds[i]},needed,budget)==Status::Ok && needed==2);
        check(data.measure_bulk({}, {3,1,kinds[i]},needed,budget)==Status::NotFound && needed==2);
        check(data.measure_bulk({}, {3,0,kinds[i]},needed,budget)==Status::Ok && needed==0);
        ConstBoundAccess bound;
        check(data.bind_read(layout,bound)==Status::Ok);
        input[2].scalar=std::string("invalid");
        check(data.replace_collection({},input,budget)==Status::InvalidArgument);
        check(bound.collection_value(1,2,result,budget)==Status::Ok && equal_scalar(result.scalar,values[i]));
        OperationBudget no_budget({0,0,0,0});
        check(data.read_collection_as({},kinds[i],no_budget,output)==Status::BudgetExceeded && output.size()==3);
        check(data.resize({},1,budget)==Status::Ok);
        check(bound.collection_value(1,0,result,budget)==Status::Precondition);
    }

    // RFA-003i1: trusted fill은 이미 기록된 native block을 self-copy하지 않는다.
    // 4개 Int32의 fill 자체 예산만으로 성공해야 하며 raw write는 별도 복사 예산 필요.
    {
        ValueLayout layout;
        check(ValueLayout::compile(TypeRef(arena,23),budget,layout)==Status::Ok);
        check(NativeData::create(layout,{},limits,budget,data)==Status::Ok);
        check(data.resize({},4,budget)==Status::Ok);
        const std::int32_t incoming[]{1,2,3,4};
        StagedWrite stage;
        check(data.begin_write(layout,stage,budget)==Status::Ok);
        const auto fill=[](void* context,void* output,std::size_t count,OperationBudget&) noexcept {
            if(count!=4 || !context || !output)return Status::Error;
            std::memcpy(output,context,count*sizeof(std::int32_t));
            return Status::Ok;
        };
        // 기존 fill→write_block의 중복 range/copy debit은 이 예산으로 실패했다.
        std::int32_t payload[]{1,2,3,4};
        check(stage.prepare_collection(1,4,budget)==Status::Ok);
        OperationBudget only_fill({2,4,64,sizeof(payload)});
        check(stage.fill_collection_block(1,{0,4,Kind::Int32},payload,fill,only_fill)==Status::Ok);
        check(only_fill.remaining().bytes==0);
        check(stage.commit_checked(budget)==Status::Ok);
        ValueInput v{};check(data.read(at(3),v,budget)==Status::Ok && std::get<std::int64_t>(v.scalar)==4);
        check(data.begin_write(layout,stage,budget)==Status::Ok);
        check(stage.prepare_collection(1,4,budget)==Status::Ok);
        OperationBudget no_copy({2,4,64,0});
        check(stage.write_collection_block(1,{0,4,Kind::Int32},
            {reinterpret_cast<const std::uint8_t*>(incoming),sizeof(incoming)},no_copy)==Status::BudgetExceeded);
        stage.abort();
    }
    // Core raw array와 일반 fill callback은 schema domain을 보장하지 않는다.
    // 잘못된 Boolean/Char16/Enum/Bitmask를 채운 후보는 poison, 원본은 불변.
    for(NodeId i:{0u,14u,15u,16u}) {
        ValueLayout layout;
        check(ValueLayout::compile(TypeRef(arena,i+17),budget,layout)==Status::Ok);
        check(NativeData::create(layout,{},limits,budget,data)==Status::Ok);
        check(data.resize({},2,budget)==Status::Ok);
        check(data.write(at(0),{kinds[i],values[i]},budget)==Status::Ok);
        ConstBoundAccess stable;check(data.bind_read(layout,stable)==Status::Ok);
        DataStorageUsage before{},after{};check(data.storage_usage(before)==Status::Ok);
        StagedWrite stage;check(data.begin_write(layout,stage,budget)==Status::Ok);
        const auto invalid=[](void* context,void* output,std::size_t count,OperationBudget&) noexcept {
            if(count!=2 || !context || !output)return Status::Error;
            const auto kind=*static_cast<const Kind*>(context);
            if(kind==Kind::Boolean)static_cast<std::uint8_t*>(output)[1]=2;
            else if(kind==Kind::Char16)static_cast<std::uint16_t*>(output)[1]=0xd800;
            else if(kind==Kind::Enum)static_cast<std::int8_t*>(output)[1]=99;
            else if(kind==Kind::Bitmask)static_cast<std::uint32_t*>(output)[1]=1u<<17;
            else return Status::Error;
            return Status::Ok;
        };
        auto kind=kinds[i];
        check(stage.fill_collection_block(1,{0,2,kind},&kind,invalid,budget)==Status::InvalidArgument);
        check(stage.commit()==Status::Precondition);stage.abort();
        check(data.storage_usage(after)==Status::Ok && before.charged_bytes==after.charged_bytes);
        ValueInput v{};check(stable.collection_value(1,0,v,budget)==Status::Ok && equal_scalar(v.scalar,values[i]));
    }

    // 고정 배열은 전체 extent 교체만 허용한다.
    ValueLayout array;
    check(ValueLayout::compile(TypeRef(arena,34),budget,array)==Status::Ok);
    check(NativeData::create(array,{},limits,budget,data)==Status::Ok);
    std::vector<ValueInput> input(4,ValueInput{Kind::Int16,std::int64_t{-17}});
    check(data.replace_collection({},input,budget)==Status::Ok);
    input.pop_back();
    check(data.replace_collection({},input,budget)==Status::LimitExceeded);
    std::vector<ValueInput> output;
    check(data.read_collection_as({},Kind::Int16,budget,output)==Status::Ok && output.size()==4);
    for (const auto& item:output) check(std::get<std::int64_t>(item.scalar)==-17);

    // Enum holder 폭 및 bounded Boolean sequence.
    ValueLayout enumeration;
    check(ValueLayout::compile(TypeRef(arena,36),budget,enumeration)==Status::Ok);
    check(NativeData::create(enumeration,{},limits,budget,data)==Status::Ok);
    check(data.replace_collection({},{{Kind::Enum,std::int64_t{-32768}},{Kind::Enum,std::int64_t{32767}}},budget)==Status::Ok);
    check(data.read_collection_as({},Kind::Enum,budget,output)==Status::Ok && output.size()==2);
    check(std::get<std::int64_t>(output[0].scalar)==-32768);
    for(const auto invalid:{-32769,0,32768}){
        check(data.replace_collection({},{{Kind::Enum,std::int64_t{32767}},{Kind::Enum,std::int64_t{invalid}}},budget)!=Status::Ok);
        check(data.read_collection_as({},Kind::Enum,budget,output)==Status::Ok && output.size()==2);
        check(std::get<std::int64_t>(output[0].scalar)==-32768 && std::get<std::int64_t>(output[1].scalar)==32767);
    }
    {
        StagedWrite stage;
        check(data.begin_write(enumeration,stage,budget)==Status::Ok);
        check(stage.prepare_collection(1,2,budget)==Status::Ok);
        std::int16_t raw[]{32767,-32768};
        const auto steps=2+2*(1+binary_lookup_steps(2));
        OperationBudget shortfall({steps-1,2,64,2*sizeof(raw)});
        check(stage.write_collection_block(1,{0,2,Kind::Enum},
            {reinterpret_cast<const std::uint8_t*>(raw),sizeof(raw)},shortfall)==Status::BudgetExceeded);
        OperationBudget exact({steps,2,64,2*sizeof(raw)});
        check(stage.write_collection_block(1,{0,2,Kind::Enum},
            {reinterpret_cast<const std::uint8_t*>(raw),sizeof(raw)},exact)==Status::Ok);
        check(!exact.remaining().steps && !exact.remaining().bytes && !exact.remaining().items);
        stage.abort();
        check(data.read_collection_as({},Kind::Enum,budget,output)==Status::Ok && std::get<std::int64_t>(output[0].scalar)==-32768);
    }
    ValueLayout bounded;
    check(ValueLayout::compile(TypeRef(arena,37),budget,bounded)==Status::Ok);
    check(NativeData::create(bounded,{},limits,budget,data)==Status::Ok);
    check(data.replace_collection({},std::vector<ValueInput>(4,{Kind::Boolean,true}),budget)==Status::LimitExceeded);

    // old+candidate를 동시에 청구한다. output 할당 실패도 이전 값 유지.
    ValueLayout seq;
    check(ValueLayout::compile(TypeRef(arena,23),budget,seq)==Status::Ok); // Int32
    check(NativeData::create(seq,{},limits,budget,data)==Status::Ok);
    check(data.resize({},20000,budget)==Status::Ok);
    DataStorageUsage usage{};
    check(data.storage_usage(usage)==Status::Ok && usage.charged_bytes>=80000);
    const DataAccessLimits tight_limit{1,0,0,usage.charged_bytes};
    NativeData tight;
    check(NativeData::create(seq,{},tight_limit,budget,tight)==Status::Ok);
    check(tight.resize({},20000,budget)==Status::Ok);
    std::vector<ValueInput> large(20000,{Kind::Int32,std::int64_t{5}});
    ConstBoundAccess bound;
    check(tight.bind_read(seq,bound)==Status::Ok);
    check(tight.replace_collection({},large,budget)==Status::LimitExceeded);
    ValueInput result{};
    check(bound.collection_value(1,0,result,budget)==Status::Ok && std::get<std::int64_t>(result.scalar)==0);
    check(data.bind_read(seq,bound)==Status::Ok);
    {
        FailAllocation fail(0);
        check(data.replace_collection({},large,budget)==Status::NoMemory);
    }
    check(bound.collection_value(1,0,result,budget)==Status::Ok && std::get<std::int64_t>(result.scalar)==0);
    const auto old_size=output.size();
    {
        FailAllocation fail(0);
        check(data.read_collection_as({},Kind::Int32,budget,output)==Status::NoMemory);
    }
    check(output.size()==old_size);
    check(data.replace_collection({},large,budget)==Status::Ok);
    check(bound.collection_value(1,0,result,budget)==Status::Precondition);
    check(data.read_collection_as({},Kind::Int32,budget,output)==Status::Ok && output.size()==20000);
    check(std::get<std::int64_t>(output.back().scalar)==5);
}
