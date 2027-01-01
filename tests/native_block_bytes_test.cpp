// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/NativeData.hpp>
#include "allocation_failure_fixture.hpp"
#include <algorithm>
#include <array>
#include <cstring>
#include <limits>

using namespace dds::xtypes::detail;
namespace {
OperationBudget enough() {return OperationBudget({1000000,1000000,64,16*1024*1024});}
constexpr DataAccessLimits limits{1,0,0,1024*1024};
template<class T,std::size_t N> ByteView bytes(const std::array<T,N>& v) {
    return {reinterpret_cast<const std::uint8_t*>(v.data()),N*sizeof(T)};
}
template<class T,std::size_t N> MutableByteView writable(std::array<T,N>& v) {
    return {reinterpret_cast<std::uint8_t*>(v.data()),N*sizeof(T)};
}
}
int main() {
    TypeArenaBuilder builder({{14,14},10000});
    for (unsigned i=0;i<14;++i) builder.reserve_node();
    builder.define_node(0,PrimitiveSpec{Kind::Int32});
    builder.define_node(1,PrimitiveSpec{Kind::Boolean});
    builder.define_node(2,PrimitiveSpec{Kind::Char16});
    builder.define_node(3,EnumSpec{"E",8,Extensibility::Final,{{"A",-3},{"B",7}}});
    builder.define_node(4,BitmaskSpec{"Mask",9,Extensibility::Final,{{"X",8}}});
    builder.define_node(5,PrimitiveSpec{Kind::Float128});
    builder.define_node(6,BitmaskSpec{"WideMask",64,Extensibility::Final,{{"High",63}}});
    for (NodeId i=0;i<7;++i) builder.define_node(i+7,SequenceSpec{i,0});
    const auto arena=builder.freeze();
    auto budget=enough();
    ValueLayout layouts[7];
    for (NodeId i=0;i<7;++i) check(ValueLayout::compile(TypeRef(arena,i+7),budget,layouts[i])==Status::Ok);
    NativeData data;
    check(NativeData::create(layouts[0],{},limits,budget,data)==Status::Ok);
    check(data.resize({},4,budget)==Status::Ok);
    const std::array<std::int32_t,4> values{10,-20,30,40};
    check(data.write_collection_block({}, {0,4,Kind::Int32},bytes(values),budget)==Status::Ok);
    std::array<std::uint8_t,18> output{};
    output.fill(0x5a);
    BulkResult result{99,98};
    // 비정렬 바이트 출력 및 앞/뒤 sentinel 보존.
    check(data.read_collection_block({}, {1,2,Kind::Int32},{output.data()+1,8},result,budget)==Status::Ok);
    check(result.needed==2 && result.actual==2 && output.front()==0x5a && output[9]==0x5a);
    check(std::memcmp(output.data()+1,values.data()+1,8)==0);
    const auto saved=output;
    check(data.read_collection_block({}, {0,4,Kind::Int32},{output.data(),15},result,budget)==Status::LimitExceeded);
    check(data.read_collection_block({}, {4,1,Kind::Int32},writable(output),result,budget)==Status::NotFound);
    check(data.read_collection_block({}, {0,1,Kind::UInt32},writable(output),result,budget)==Status::InvalidArgument);
    check(data.read_collection_block({}, {0,1,Kind::Int32},{nullptr,4},result,budget)==Status::InvalidArgument);
    check(output==saved && result.needed==2 && result.actual==2);
    OperationBudget denied({1,0,0,0});
    check(data.read_collection_block({}, {0,1,Kind::Int32},writable(output),result,denied)==Status::BudgetExceeded);
    check(output==saved && result.needed==2);
    check(data.read_collection_block({}, {4,0,Kind::Int32},{nullptr,0},result,budget)==Status::Ok);
    check(result.needed==0 && result.actual==0);

    ConstBoundAccess bound;
    check(data.bind_read(layouts[0],bound)==Status::Ok);
    check(data.write_collection_block({}, {4,0,Kind::Int32},{nullptr,0},budget)==Status::Ok);
    check(bound.read_collection_block(1,{0,2,Kind::Int32},writable(output),result,budget)==Status::Ok);
    check(data.write_collection_block({}, {0,1,Kind::Int32},bytes(values),budget)==Status::InvalidArgument);
    check(data.write_collection_block({}, {0,1,Kind::Int32},{nullptr,4},budget)==Status::InvalidArgument);
    std::array<std::uint8_t,5> unaligned{};
    std::int32_t replacement=-77;
    std::memcpy(unaligned.data()+1,&replacement,4);
    // 일반 fixed block 경로의 성공은 신규 할당 없이 범위를 변경한다.
    {
        FailAllocation fail(0);
        check(data.write_collection_block({}, {2,1,Kind::Int32},{unaligned.data()+1,4},budget)==Status::Ok);
    }
    check(bound.read_collection_block(1,{0,1,Kind::Int32},writable(output),result,budget)==Status::Precondition);
    std::array<std::int32_t,4> copied{};
    check(data.read_collection_block({}, {0,4,Kind::Int32},writable(copied),result,budget)==Status::Ok);
    check((copied==std::array<std::int32_t,4>{10,-20,-77,40}));

    // 제한된 도메인에서 마지막 원소가 잘못되어도 앞 원소는 반영하지 않는다.
    const auto atomic_check=[&](unsigned i,Kind kind,const auto& good,const auto& bad) {
        check(NativeData::create(layouts[i],{},limits,budget,data)==Status::Ok);
        check(data.resize({},good.size(),budget)==Status::Ok);
        check(data.write_collection_block({}, {0,good.size(),kind},bytes(good),budget)==Status::Ok);
        check(data.bind_read(layouts[i],bound)==Status::Ok);
        check(data.write_collection_block({}, {0,bad.size(),kind},bytes(bad),budget)==Status::InvalidArgument);
        std::decay_t<decltype(good)> out{};
        check(bound.read_collection_block(1,{0,good.size(),kind},writable(out),result,budget)==Status::Ok);
        check(out==good);
    };
    atomic_check(1,Kind::Boolean,std::array<std::uint8_t,3>{0,1,0},std::array<std::uint8_t,3>{1,0,2});
    atomic_check(2,Kind::Char16,std::array<std::uint16_t,2>{0xac00,0x61},std::array<std::uint16_t,2>{0x62,0xd800});
    atomic_check(3,Kind::Enum,std::array<std::int8_t,2>{-3,7},std::array<std::int8_t,2>{7,5});
    atomic_check(4,Kind::Bitmask,std::array<std::uint16_t,2>{0x100,0},std::array<std::uint16_t,2>{1,0x200});

    // bit_bound=64에서는 최상위 및 미명명 bit를 포함한 모든 native 값이 허용된다.
    check(NativeData::create(layouts[6],{},limits,budget,data)==Status::Ok);
    check(data.resize({},2,budget)==Status::Ok);
    const std::array<std::uint64_t,2> full_mask{std::uint64_t{1}<<63,(std::numeric_limits<std::uint64_t>::max)()};
    check(data.write_collection_block({}, {0,2,Kind::Bitmask},bytes(full_mask),budget)==Status::Ok);
    std::array<std::uint64_t,2> full_mask_out{};
    check(data.read_collection_block({}, {0,2,Kind::Bitmask},writable(full_mask_out),result,budget)==Status::Ok);
    check(full_mask==full_mask_out);

    // Float128은 host long double로 해석하지 않고 canonical bytes를 그대로 전달한다.
    check(NativeData::create(layouts[5],{},limits,budget,data)==Status::Ok);
    check(data.resize({},2,budget)==Status::Ok);
    std::array<std::uint8_t,32> wide{};
    wide[0]=0x3f;wide[1]=0xff;wide[31]=1;
    check(data.write_collection_block({}, {0,2,Kind::Float128},bytes(wide),budget)==Status::Ok);
    std::array<std::uint8_t,32> wide_out{};
    check(data.read_collection_block({}, {0,2,Kind::Float128},writable(wide_out),result,budget)==Status::Ok);
    check(wide==wide_out);

    // 큰 요청의 곱셈 이전 범위 검사 및 80KB 경로.
    check(NativeData::create(layouts[0],{},limits,budget,data)==Status::Ok);
    check(data.resize({},20000,budget)==Status::Ok);
    std::vector<std::int32_t> large(20000,-123),large_out(20000);
    const ByteView in{reinterpret_cast<const std::uint8_t*>(large.data()),large.size()*sizeof(std::int32_t)};
    const MutableByteView out{reinterpret_cast<std::uint8_t*>(large_out.data()),large_out.size()*sizeof(std::int32_t)};
    check(data.write_collection_block({}, {0,large.size(),Kind::Int32},in,budget)==Status::Ok);
    check(data.read_collection_block({}, {0,large.size(),Kind::Int32},out,result,budget)==Status::Ok);
    check(large==large_out);
    check(data.read_collection_block({}, {(std::numeric_limits<std::uint64_t>::max)(),1,Kind::Int32},out,result,budget)==Status::NotFound);
    check(data.read_collection_block({}, {0,(std::numeric_limits<std::size_t>::max)(),Kind::Int32},out,result,budget)==Status::NotFound);

    // result와 겹치는 output은 복사 전 거부한다.
    BulkResult overlap{17,19};
    check(data.read_collection_block({}, {0,1,Kind::Int32},
        {reinterpret_cast<std::uint8_t*>(&overlap),sizeof(overlap)},overlap,budget)==Status::InvalidArgument);
    check(overlap.needed==17 && overlap.actual==19);
}
