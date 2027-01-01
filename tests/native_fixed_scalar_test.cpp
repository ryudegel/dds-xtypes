// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/NativeData.hpp>
#include <array>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <type_traits>

using namespace dds::xtypes::detail;
namespace {
void check(bool ok) { if (!ok) std::abort(); }
OperationBudget enough() { return OperationBudget({100000,100000,64,1024*1024}); }
constexpr DataAccessLimits cap{0,0,0,65536};
bool equal_scalar(const ScalarValue& left,const ScalarValue& right) {
    if (left.index()!=right.index()) return false;
    return std::visit([&](const auto& value) {
        using T=std::decay_t<decltype(value)>;
        const auto& other=std::get<T>(right);
        if constexpr (std::is_same_v<T,Binary128>) return value.bits==other.bits;
        else return value==other;
    },left);
}
void fixed_byte_defaults() {
    TypeArenaBuilder builder({{8,8},10000});
    for(unsigned i=0;i<8;++i) builder.reserve_node();
    builder.define_node(0,PrimitiveSpec{Kind::Byte});
    builder.define_node(1,AliasSpec{"ExplicitByte",0});
    builder.define_node(2,AliasSpec{"UnknownByte",0});
    builder.define_node(3,AliasSpec{"ZeroByte",0});
    builder.define_node(4,PrimitiveSpec{Kind::Boolean});
    builder.define_node(5,PrimitiveSpec{Kind::Char8});
    builder.define_node(6,PrimitiveSpec{Kind::UInt8});
    builder.define_node(7,BitmaskSpec{"Mask",8,Extensibility::Final,{{"Active",3}}});
    const auto arena=builder.freeze();
    MemberDefaultBuilder defaults(arena);
    defaults.add_alias(1,AnnotationValue{std::uint64_t{173}});
    defaults.mark_unknown_alias(2);
    defaults.add_alias(3,AnnotationValue{std::uint64_t{0}});
    DeclarationMetadataParts parts;
    parts.defaults=defaults.freeze();
    const auto metadata=std::make_shared<const DeclarationMetadata>(arena,parts);
    const TypeRef byte(arena,0,metadata);
    constexpr std::size_t extent=65539;
    const SampleStorageAllocator<std::byte> owner(2*extent);
    for(NodeId id:{0u,1u,2u,3u}) {
        TypedBlock block(TypeRef(arena,id,metadata),byte,true,extent,owner);
        OperationBudget budget({500000,500000,64,500000});
        if(id==2) {
            check(block.initialize(budget)==Status::InsufficientInformation);
            check(block.size()==0 && owner.requested_bytes()==0);
            continue;
        }
        check(block.initialize(budget)==Status::Ok && block.size()==extent);
        check(owner.requested_bytes().value()>=extent);
        for(std::size_t i=0;i<extent;++i) {
            ScalarValue value;
            check(block.read(i,value,budget)==Status::Ok);
            check(std::get<std::uint64_t>(value)==(id==1?173u:0u));
        }
    }
    for(NodeId id:{4u,5u,6u,7u}) {
        const TypeRef type(arena,id,metadata);
        TypedBlock typed(type,type,true,17,owner);
        auto work=enough();
        check(typed.initialize(work)==Status::Ok && typed.size()==17);
        for(unsigned i=0;i<17;++i) {
            ScalarValue value;
            check(typed.read(i,value,work)==Status::Ok);
            if(id==4) check(!std::get<bool>(value));
            else check(std::get<std::uint64_t>(value)==0);
        }
    }
    check(owner.requested_bytes()==0);
    TypedBlock block(byte,byte,true,extent,owner);
    OperationBudget short_work({500000,500000,64,extent-1});
    check(block.initialize(short_work)==Status::BudgetExceeded);
    check(!block.size() && owner.requested_bytes()==0);
    const SampleStorageAllocator<std::byte> short_owner(extent-1);
    TypedBlock other(byte,byte,true,extent,short_owner);
    auto budget=enough();
    check(other.initialize(budget)==Status::LimitExceeded);
    check(!other.size() && short_owner.requested_bytes()==0);
    TypedBlock sequence(TypeRef(arena,1,metadata),byte,false,extent,owner);
    check(sequence.initialize(budget)==Status::Ok && !sequence.size());
    check(sequence.append(Kind::Byte,std::uint64_t{51},budget)==Status::Ok);
    check(sequence.resize(3,budget)==Status::Ok);
    ScalarValue value;
    check(sequence.read(0,value,budget)==Status::Ok && std::get<std::uint64_t>(value)==51);
    check(sequence.read(2,value,budget)==Status::Ok && std::get<std::uint64_t>(value)==173);
}
}
int main() {
    fixed_byte_defaults();
    // 전체 고정 primitive와 Enum/Bitmask를 동일 NativeData 권한으로 처리한다.
    const std::array<Kind,15> kinds{Kind::Boolean,Kind::Byte,Kind::Int8,Kind::UInt8,
        Kind::Int16,Kind::UInt16,Kind::Int32,Kind::UInt32,Kind::Int64,Kind::UInt64,
        Kind::Float32,Kind::Float64,Kind::Float128,Kind::Char8,Kind::Char16};
    TypeArenaBuilder builder({{21,8},10000});
    for (unsigned i=0;i<21;++i) builder.reserve_node();
    for (NodeId i=0;i<kinds.size();++i) builder.define_node(i,PrimitiveSpec{kinds[i]});
    builder.define_node(15,EnumSpec{"E",8,Extensibility::Final,{{"First",-3},{"Chosen",7,true}}});
    builder.define_node(16,BitmaskSpec{"Mask",9,Extensibility::Final,{{"First",0}}});
    builder.define_node(17,BitmaskSpec{"WideMask",64,Extensibility::Final,{{"High",63}}});
    builder.define_node(18,AliasSpec{"Int16Alias",4});
    builder.define_node(19,AliasSpec{"UnknownInt16",4});
    builder.define_node(20,AliasSpec{"Float128Alias",12});
    const auto arena=builder.freeze();
    Binary128 bits{{0x3f,0xff,0,0,0,0,0,0,0,0,0,0,0,0,0,1}};
    const std::array<ScalarValue,15> values{true,std::uint64_t{255},std::int64_t{-128},
        std::uint64_t{255},std::int64_t{-32768},std::uint64_t{65535},
        std::int64_t{2147483647},std::uint64_t{4294967295ULL},
        (std::numeric_limits<std::int64_t>::min)(),(std::numeric_limits<std::uint64_t>::max)(),
        1.25f,-2.5,bits,std::uint64_t{255},std::uint64_t{0xac00}};
    const std::array<ScalarValue,15> zero{false,std::uint64_t{0},std::int64_t{0},
        std::uint64_t{0},std::int64_t{0},std::uint64_t{0},std::int64_t{0},std::uint64_t{0},
        std::int64_t{0},std::uint64_t{0},0.0f,0.0,Binary128{},std::uint64_t{0},std::uint64_t{0}};
    auto budget=enough();
    NativeData data;
    for (NodeId i=0;i<kinds.size();++i) {
        ValueLayout layout;
        check(ValueLayout::compile(TypeRef(arena,i),budget,layout)==Status::Ok);
        const auto width=FixedScalarStorage::width(arena->at(i));
        if (!width) {
            check(NativeData::create(layout,{},cap,budget,data)==Status::Unsupported);
            continue; // non-IEEE host만 해당
        }
        check(NativeData::create(layout,{},cap,budget,data)==Status::Ok);
        ValueInput read{};
        check(data.read({},read,budget)==Status::Ok && read.kind==kinds[i] && equal_scalar(read.scalar,zero[i]));
        check(data.write({}, {kinds[i],values[i]},budget)==Status::Ok);
        check(data.read({},read,budget)==Status::Ok && equal_scalar(read.scalar,values[i]));
        ConstBoundAccess bound;
        check(data.bind_read(layout,bound)==Status::Ok);
        NativeData copy;
        check(data.clone(budget,copy)==Status::Ok);
        check(copy.read({},read,budget)==Status::Ok && equal_scalar(read.scalar,values[i]));
        check(data.write({}, {kinds[i],std::string{"wrong"}},budget)==Status::InvalidArgument);
        check(bound.read_root_value(read,budget)==Status::Ok && equal_scalar(read.scalar,values[i]));
        // 동일 layout fixed copy는 정확히 한 native 값의 논리 작업량만 요구한다.
        OperationBudget single({1,1,64,width});
        check(copy.copy_same_layout(data,single)==Status::Ok);
        OperationBudget denied({0,0,64,0});
        check(copy.copy_same_layout(data,denied)==Status::BudgetExceeded);
        check(copy.read({},read,budget)==Status::Ok && equal_scalar(read.scalar,values[i]));
    }

    // 좁은 범위 초과 및 surrogate는 기존 도메인 검증을 사용한다.
    const auto rejects=[&](NodeId id,ScalarValue invalid) {
        ValueLayout layout;
        check(ValueLayout::compile(TypeRef(arena,id),budget,layout)==Status::Ok);
        check(NativeData::create(layout,{},cap,budget,data)==Status::Ok);
        ValueAddress before{},after{};
        check(data.resolve_existing({},before,budget)==Status::Ok);
        check(data.write({}, {kinds[id],std::move(invalid)},budget)==Status::InvalidArgument);
        check(data.resolve_existing({},after,budget)==Status::Ok && before.epoch==after.epoch);
    };
    rejects(1,std::uint64_t{256});
    rejects(2,std::int64_t{128});
    rejects(3,std::uint64_t{256});
    rejects(4,std::int64_t{-32769});
    rejects(5,std::uint64_t{65536});
    rejects(6,std::int64_t{2147483648LL});
    rejects(7,std::uint64_t{4294967296ULL});
    rejects(8,std::uint64_t{1});
    rejects(13,std::uint64_t{256});
    rejects(14,std::uint64_t{0xd800});
    rejects(14,std::uint64_t{65536});

    // Enum default literal 및 정의되지 않은 값 거부. 예산 실패 시 기존 값 유지.
    ValueLayout enumeration;
    check(ValueLayout::compile(TypeRef(arena,15),budget,enumeration)==Status::Ok);
    check(NativeData::create(enumeration,{},cap,budget,data)==Status::Ok);
    ValueInput read{};
    check(data.read({},read,budget)==Status::Ok && std::get<std::int64_t>(read.scalar)==7);
    check(data.write({}, {Kind::Enum,std::int64_t{-3}},budget)==Status::Ok);
    check(data.write({}, {Kind::Enum,std::int64_t{5}},budget)==Status::InvalidArgument);
    OperationBudget small({1,1,0,1});
    check(data.write({}, {Kind::Enum,std::int64_t{7}},small)==Status::BudgetExceeded);
    check(data.read({},read,budget)==Status::Ok && std::get<std::int64_t>(read.scalar)==-3);

    // bit_bound 내부의 unnamed bit는 보존하는 로컬 정책 후보. 64-bit shift를 피한다.
    ValueLayout mask;
    check(ValueLayout::compile(TypeRef(arena,16),budget,mask)==Status::Ok);
    check(NativeData::create(mask,{},cap,budget,data)==Status::Ok);
    check(data.write({}, {Kind::Bitmask,std::uint64_t{0x100}},budget)==Status::Ok);
    check(data.write({}, {Kind::Bitmask,std::uint64_t{0x200}},budget)==Status::InvalidArgument);
    check(data.read({},read,budget)==Status::Ok && std::get<std::uint64_t>(read.scalar)==0x100);
    check(ValueLayout::compile(TypeRef(arena,17),budget,mask)==Status::Ok);
    check(NativeData::create(mask,{},cap,budget,data)==Status::Ok);
    check(data.write({}, {Kind::Bitmask,(std::numeric_limits<std::uint64_t>::max)()},budget)==Status::Ok);

    MemberDefaultBuilder defaults(arena);
    defaults.add_alias(18,AnnotationValue{std::int64_t{-17}});
    defaults.mark_unknown_alias(19);
    defaults.add_alias(20,AnnotationValue{bits.bits});
    DeclarationMetadataParts parts;
    parts.defaults=defaults.freeze();
    const auto metadata=std::make_shared<const DeclarationMetadata>(arena,parts);
    ValueLayout alias,unknown,wide;
    check(ValueLayout::compile(TypeRef(arena,18,metadata),budget,alias)==Status::Ok);
    check(ValueLayout::compile(TypeRef(arena,19,metadata),budget,unknown)==Status::Ok);
    check(ValueLayout::compile(TypeRef(arena,20,metadata),budget,wide)==Status::Ok);
    check(NativeData::create(alias,{},cap,budget,data)==Status::Ok);
    check(data.read({},read,budget)==Status::Ok && std::get<std::int64_t>(read.scalar)==-17);
    const auto retained=data.layout().identity();
    check(NativeData::create(unknown,{},cap,budget,data)==Status::InsufficientInformation);
    check(data.layout().identity()==retained);
    check(NativeData::create(unknown,{{{}, {Kind::Int16,std::int64_t{4}}}},cap,budget,data)==Status::Ok);
    check(data.read({},read,budget)==Status::Ok && std::get<std::int64_t>(read.scalar)==4);
    check(NativeData::create(wide,{},cap,budget,data)==Status::Ok);
    check(data.read({},read,budget)==Status::Ok && std::get<Binary128>(read.scalar).bits==bits.bits);
}
