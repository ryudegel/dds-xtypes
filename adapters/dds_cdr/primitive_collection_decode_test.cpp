// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include "PrimitiveArrayXcdr2.hpp"
#include "CollectionTypeSupportConversion.hpp"
#include "DynamicCodec.hpp"
#include "../../tests/allocation_failure_fixture.hpp"
#include <cstdint>
#include <cstdlib>
#include <vector>

using namespace dds::xtypes::detail;
using dds::cdr::Endianness;

namespace {
OperationBudget enough(){return OperationBudget({200000,200000,64,1024*1024});}
constexpr DataAccessLimits cap{1,0,0,65536};
ValueSelector at(std::uint64_t i){return ValueSelector{{IndexSelector{i}}};}

TypeRef collection_type(Kind kind,bool sequence){
    TypeArenaBuilder builder({{4,8},100});
    const auto element=builder.reserve_node();
    const auto collection=builder.reserve_node();
    builder.define_node(element,PrimitiveSpec{kind});
    if(sequence) builder.define_node(collection,SequenceSpec{element,2});
    else builder.define_node(collection,ArraySpec{element,{2,2}});
    return TypeRef(builder.freeze(),collection);
}

// 독립 수동 fixture: primitive array에는 count가 없고 sequence에는 uint32 count가 있다.
// CDR wire engine은 고정 Core의 DynamicCodec만 사용한다.
std::vector<std::uint8_t> incoming_wire(Kind kind,bool sequence,Endianness endian){
    if(kind==Kind::Boolean){
        if(!sequence) return {1,0,1,0};
        return endian==Endianness::BIG?std::vector<std::uint8_t>{0,0,0,2,1,0}:
            std::vector<std::uint8_t>{2,0,0,0,1,0};
    }
    if(sequence) return endian==Endianness::BIG?
        std::vector<std::uint8_t>{0,0,0,1,0xff,0xff,0xff,0xfb}:
        std::vector<std::uint8_t>{1,0,0,0,0xfb,0xff,0xff,0xff};
    return endian==Endianness::BIG?
        std::vector<std::uint8_t>{0,0,0,5,0xff,0xff,0xff,0xfa,0,0,0,7,0xff,0xff,0xff,0xf8}:
        std::vector<std::uint8_t>{5,0,0,0,0xfa,0xff,0xff,0xff,7,0,0,0,0xf8,0xff,0xff,0xff};
}

void publication(Kind kind,bool sequence,Endianness endian){
    auto budget=enough();
    const auto type=collection_type(kind,sequence);
    ValueLayout layout;
    check(ValueLayout::compile(type,budget,layout)==Status::Ok);
    const BarePrimitiveProfile profile{endian,32,4,dds::cdr::CdrVersion::XCDR2};
    PrimitiveWirePlan plan;
    DynamicEncoder encoder;
    DynamicDecoder decoder;
    check(PrimitiveWirePlan::compile(layout,profile,budget,plan)==Status::Ok);
    check(DynamicEncoder::bind(plan,layout,budget,encoder)==Status::Ok);
    check(PrimitiveDynamicSupport::bind_decoder(plan,layout,profile,budget,decoder)==Status::Ok);

    InitialValues initial;
    const std::size_t count=sequence?1:4;
    for(std::size_t i=0;i<count;++i){
        auto& entry=initial.emplace_back();
        entry.selector=at(i);
        entry.value.kind=kind;
        if(kind==Kind::Boolean)entry.value.scalar=false;
        else entry.value.scalar=static_cast<std::int64_t>(17+i);
    }
    NativeData root;
    check(NativeData::create(layout,initial,cap,budget,root)==Status::Ok);
    std::vector<std::uint8_t> stable,actual;
    check(encoder.encode_atomic(root,budget,stable)==Status::Ok);
    // 초기값/기본값 모두 실제 owner 장부에 제어 블록을 포함한다.
    NativeData defaults;
    check(NativeData::create(layout,{},cap,budget,defaults)==Status::Ok);
    std::size_t n=0;
    check(defaults.item_count({},n,budget)==Status::Ok && n==(sequence?0u:4u));
    if(!sequence){
        ValueInput zero{};
        check(defaults.read(at(3),zero,budget)==Status::Ok);
        if(kind==Kind::Boolean) check(!std::get<bool>(zero.scalar));
        else check(std::get<std::int64_t>(zero.scalar)==0);
    }
    const DataAccessLimits zero_cap{1,0,0,0};
    NativeData denied;
    check(NativeData::create(layout,{},zero_cap,budget,denied)==Status::LimitExceeded && !denied);
    check(NativeData::create(layout,initial,zero_cap,budget,denied)==Status::LimitExceeded && !denied);

    ConstBoundAccess before;
    check(root.bind_read(layout,before)==Status::Ok);
    const auto preserved=[&]{
        std::uint64_t id=0;
        check(before.root_instance(id)==Status::Ok);
        check(encoder.encode_atomic(root,budget,actual)==Status::Ok && actual==stable);
    };
    const auto wire=incoming_wire(kind,sequence,endian);
    auto invalid=wire;
    invalid.push_back(0);
    check(decoder.decode_exact({invalid.data(),invalid.size()},root,budget)==Status::Malformed);
    preserved();
    check(decoder.decode_exact({wire.data(),wire.size()-1},root,budget)==Status::Malformed);
    preserved();
    if(kind==Kind::Boolean){
        invalid=wire;invalid.back()=2;
        check(decoder.decode_exact({invalid.data(),invalid.size()},root,budget)==Status::Malformed);
        preserved();
    }
    if(sequence){
        // 선언 bound=2를 초과하는 count는 후보 할당 전 거부한다.
        const std::vector<std::uint8_t> too_many=endian==Endianness::BIG?
            std::vector<std::uint8_t>{0,0,0,3}:std::vector<std::uint8_t>{3,0,0,0};
        check(decoder.decode_exact({too_many.data(),too_many.size()},root,budget)==Status::LimitExceeded);
        preserved();
    }
    // 공통 DAT는 root primitive range loan이 아닌 strict descendant compound loan을 지원한다.
    // root에서는 활성 stage의 배타적 접근을 직접 검증한다.
    StagedWrite stage;
    check(root.begin_write(layout,stage,budget)==Status::Ok);
    check(decoder.decode_exact({wire.data(),wire.size()},root,budget)==Status::Precondition);
    stage.abort();
    preserved();

    // 별도 layout/snapshot은 값이 동일해도 기존 바인딩으로 발행하지 않는다.
    ValueLayout foreign_layout;
    check(ValueLayout::compile(collection_type(kind,sequence),budget,foreign_layout)==Status::Ok);
    NativeData foreign;
    check(NativeData::create(foreign_layout,initial,cap,budget,foreign)==Status::Ok);
    check(decoder.decode_exact({wire.data(),wire.size()},foreign,budget)==Status::InvalidArgument);
    ValueInput foreign_value{};
    check(foreign.read(at(0),foreign_value,budget)==Status::Ok);
    if(kind==Kind::Boolean) check(!std::get<bool>(foreign_value.scalar));
    else check(std::get<std::int64_t>(foreign_value.scalar)==17);

    // 기존 값+후보의 동시 실제 allocator 요청을 같은 owner 한도로 제한한다.
    // 실행 환경에 따라 달라지는 제어 블록/벡터 바이트는 실제 장부에서 조회한다.
    // 초기값 처리 scratch의 일시적인 peak를 최종 요청량과 혼동하지 않는다.
    // 동일 default 생성 + resize + scalar write 경로로 baseline과 capped를 채운다.
    const auto populate=[&](NativeData& target){
        if(sequence) check(target.resize({},count,budget)==Status::Ok);
        for(const auto& entry:initial) check(target.write(entry.selector,entry.value,budget)==Status::Ok);
    };
    populate(defaults);
    DataStorageUsage usage{};
    check(defaults.storage_usage(usage)==Status::Ok && usage.charged_bytes>0);
    const DataAccessLimits tight{1,0,0,usage.charged_bytes};
    NativeData capped;
    check(NativeData::create(layout,{},tight,budget,capped)==Status::Ok);
    populate(capped);
    check(encoder.encode_atomic(capped,budget,actual)==Status::Ok && actual==stable);
    check(decoder.decode_exact({wire.data(),wire.size()},capped,budget)==Status::LimitExceeded);
    check(encoder.encode_atomic(capped,budget,actual)==Status::Ok && actual==stable);
    DataStorageUsage after{};
    check(capped.storage_usage(after)==Status::Ok && after.charged_bytes==usage.charged_bytes);

    check(decoder.decode_exact({wire.data(),wire.size()},root,budget)==Status::Ok);
    std::uint64_t stale=0;
    check(before.root_instance(stale)==Status::Precondition);
    check(encoder.encode_atomic(root,budget,actual)==Status::Ok && actual==wire);
    check(root.item_count({},n,budget)==Status::Ok &&
        n==(sequence?(kind==Kind::Boolean?2u:1u):4u));
    ValueInput result{};
    if(sequence){
        check(root.read(at(0),result,budget)==Status::Ok);
        if(kind==Kind::Boolean) check(std::get<bool>(result.scalar));
        else check(std::get<std::int64_t>(result.scalar)==-5);
    }else{
        const ArrayIndexLayout indices(type);
        const auto flat=indices.flatten({1,0});
        check(flat.value==2 && root.read(at(flat.value),result,budget)==Status::Ok);
        if(kind==Kind::Boolean) check(std::get<bool>(result.scalar));
        else check(std::get<std::int64_t>(result.scalar)==7);
    }
}
// 기존 80KiB 값에 비례하는 clone 비용 없이 작은 wire를 발행할 수 있어야 한다.
void replacement_cost(){
    constexpr std::size_t n=20000;
    TypeArenaBuilder builder({{4,8},100});
    const auto element=builder.reserve_node(),seq=builder.reserve_node();
    builder.define_node(element,PrimitiveSpec{Kind::Int32});
    builder.define_node(seq,SequenceSpec{element,static_cast<std::uint32_t>(n)});
    const TypeRef type(builder.freeze(),seq);
    auto setup=[] {return OperationBudget({2000000,2000000,64,16*1024*1024});};
    auto budget=setup();
    ValueLayout layout;check(ValueLayout::compile(type,budget,layout)==Status::Ok);
    const BarePrimitiveProfile profile{Endianness::LITTLE,1024*1024,n,dds::cdr::CdrVersion::XCDR2};
    PrimitiveWirePlan plan;DynamicEncoder encoder;DynamicDecoder decoder;
    check(PrimitiveWirePlan::compile(layout,profile,budget,plan)==Status::Ok);
    check(DynamicEncoder::bind(plan,layout,budget,encoder)==Status::Ok);
    check(PrimitiveDynamicSupport::bind_decoder(plan,layout,profile,budget,decoder)==Status::Ok);
    constexpr DataAccessLimits ample{1,0,0,1024*1024};
    NativeData probe;check(NativeData::create(layout,{},ample,budget,probe)==Status::Ok);
    DataStorageUsage empty{},during{},large{};
    check(probe.storage_usage(empty)==Status::Ok);
    StagedWrite stage;check(probe.begin_write(layout,stage,budget)==Status::Ok);
    check(stage.prepare_collection(1,0,budget)==Status::Ok);
    check(probe.storage_usage(during)==Status::Ok && during.charged_bytes>empty.charged_bytes);
    stage.abort();
    const auto headroom=during.charged_bytes-empty.charged_bytes+4096;
    check(headroom<n*sizeof(std::int32_t));
    check(probe.resize({},n,budget)==Status::Ok);
    check(probe.storage_usage(large)==Status::Ok);
    NativeData target;
    check(NativeData::create(layout,{}, {1,0,0,large.charged_bytes+headroom},budget,target)==Status::Ok);
    check(target.resize({},n,budget)==Status::Ok);
    check(target.write(at(n-1),{Kind::Int32,std::int64_t{91}},budget)==Status::Ok);
    ConstBoundAccess old;check(target.bind_read(layout,old)==Status::Ok);
    // 동일 owner에서 구형 전체 clone은 한도 부족으로 실패한다.
    check(target.begin_write(layout,stage,budget)==Status::Ok);
    check(stage.prepare_collection(1,0,budget)==Status::LimitExceeded);
    stage.abort();
    ValueInput v{};check(old.collection_value(1,n-1,v,budget)==Status::Ok &&
        std::get<std::int64_t>(v.scalar)==91);
    const std::vector<std::uint8_t> small{1,0,0,0,42,0,0,0};
    // old n에 비례하지 않는 작은 operation budget으로도 성공.
    OperationBudget tight({4096,4096,64,65536});
    check(decoder.decode_exact({small.data(),small.size()},target,tight)==Status::Ok);
    check(old.collection_value(1,n-1,v,budget)==Status::Precondition);
    std::vector<std::uint8_t> actual;
    check(encoder.encode_atomic(target,budget,actual)==Status::Ok && actual==small);
    DataStorageUsage shrunk{};check(target.storage_usage(shrunk)==Status::Ok && shrunk.charged_bytes<large.charged_bytes);
    // allocation fault sweep: 실패마다 old bytes, revision, charge 유지.
    ConstBoundAccess stable;check(target.bind_read(layout,stable)==Status::Ok);
    const std::vector<std::uint8_t> next{1,0,0,0,43,0,0,0};
    const auto failures=sweep([&](std::size_t i){
        auto attempt=setup();Status status;
        {FailAllocation fail(i);status=decoder.decode_exact({next.data(),next.size()},target,attempt);}
        if(status==Status::Ok) return false;
        // Core의 bool 반환 경로는 heap 실패를 Malformed로 매핑할 수 있다.
        check(status==Status::NoMemory || status==Status::Malformed || status==Status::Error ||
              status==Status::LimitExceeded);
        DataStorageUsage after{};check(target.storage_usage(after)==Status::Ok && after.charged_bytes==shrunk.charged_bytes);
        check(stable.collection_value(1,0,v,budget)==Status::Ok && std::get<std::int64_t>(v.scalar)==42);
        return true;
    });
    check(failures>0);
    check(encoder.encode_atomic(target,budget,actual)==Status::Ok && actual==next);
    // 0 count와 large grow를 같은 새 후보 경로로 통과시킨다.
    const std::vector<std::uint8_t> zero{0,0,0,0};
    check(decoder.decode_exact({zero.data(),zero.size()},target,budget)==Status::Ok);
    check(encoder.encode_atomic(target,budget,actual)==Status::Ok && actual==zero);
    std::vector<std::uint8_t> big(4+n*sizeof(std::int32_t),0);
    big[0]=static_cast<std::uint8_t>(n);big[1]=static_cast<std::uint8_t>(n>>8);
    big[big.size()-4]=77;
    check(decoder.decode_exact({big.data(),big.size()},target,budget)==Status::Ok);
    check(target.read(at(n-1),v,budget)==Status::Ok && std::get<std::int64_t>(v.scalar)==77);
}

// 명시적인 wire의 완전 대체는 Unknown default를 요구하지 않는다.
// 일반 resize의 기본값 의미는 변경하지 않는다.
void unknown_default_replacement(){
    TypeArenaBuilder builder({{4,8},100});
    const auto elem=builder.reserve_node(),alias=builder.reserve_node(),seq=builder.reserve_node(),arr=builder.reserve_node();
    builder.define_node(elem,PrimitiveSpec{Kind::Int32});
    builder.define_node(alias,AliasSpec{"Number",elem});
    builder.define_node(seq,SequenceSpec{alias,2});
    builder.define_node(arr,ArraySpec{alias,{2}});
    const auto arena=builder.freeze();
    MemberDefaultBuilder defaults(arena);defaults.mark_unknown_alias(alias);
    DeclarationMetadataParts parts;parts.defaults=defaults.freeze();
    const auto metadata=std::make_shared<const DeclarationMetadata>(arena,parts);
    auto budget=enough();
    const BarePrimitiveProfile profile{Endianness::LITTLE,32,2,dds::cdr::CdrVersion::XCDR2};
    for(const bool sequence:{false,true}){
        ValueLayout layout;check(ValueLayout::compile(TypeRef(arena,sequence?seq:arr,metadata),budget,layout)==Status::Ok);
        NativeData target;
        if(sequence){
            check(NativeData::create(layout,{},cap,budget,target)==Status::Ok);
            check(target.resize({},2,budget)==Status::InsufficientInformation);
        }else{
            const InitialValues initial{{at(0),{Kind::Int32,std::int64_t{1}}},{at(1),{Kind::Int32,std::int64_t{2}}}};
            check(NativeData::create(layout,initial,cap,budget,target)==Status::Ok);
        }
        PrimitiveWirePlan plan;DynamicDecoder decoder;
        check(PrimitiveWirePlan::compile(layout,profile,budget,plan)==Status::Ok);
        check(PrimitiveDynamicSupport::bind_decoder(plan,layout,profile,budget,decoder)==Status::Ok);
        const std::vector<std::uint8_t> wire=sequence?std::vector<std::uint8_t>{2,0,0,0,8,0,0,0,9,0,0,0}:
            std::vector<std::uint8_t>{8,0,0,0,9,0,0,0};
        check(decoder.decode_exact({wire.data(),wire.size()},target,budget)==Status::Ok);
        ValueInput v{};check(target.read(at(1),v,budget)==Status::Ok && std::get<std::int64_t>(v.scalar)==9);
    }
}
}
static void direct_array_receive(){
    constexpr std::size_t n=65537;
    for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2}){
        for(auto order:{Endianness::BIG,Endianness::LITTLE}){
            PrimitiveArrayCodec<std::byte> octets(order,n,n,version);
            std::vector<std::uint8_t> wire(n+1);
            for(std::size_t i=0;i<n;++i)wire[i+1]=static_cast<std::uint8_t>(i*37u);
            std::vector<std::byte> output(n,std::byte{0x5a});
            const auto old=output;
            const ByteView input{wire.data()+1,n};
            OperationBudget work({10000000,10000000,64,16000000});
            OperationBudget denied({1,1,1,1});
            check(octets.decode_exact_atomic(input,output.data(),n,denied)==Status::BudgetExceeded && output==old);
            check(octets.decode_exact_atomic({input.data,n-1},output.data(),n,work)==Status::Malformed && output==old);
            check(octets.decode_exact_atomic(input,reinterpret_cast<std::byte*>(wire.data()),n,work)==Status::InvalidArgument);
            {
                FailAllocation fail(0);
                check(octets.decode_exact_atomic(input,output.data(),n,work)==Status::Ok);
            }
            for(std::size_t i=0;i<n;++i)check(output[i]==static_cast<std::byte>(wire[i+1]));
            std::vector<std::uint8_t> encoded{42};
            // 실패 주입 구간에서는 인코더의 임시 벡터 할당이 호출자와 함께
            // 최적화되지 않도록 간접 호출한다. 정상 재시도는 기존 경로를 쓴다.
            auto volatile encode=&decltype(octets)::encode_atomic;
            {
                FailAllocation fail(0);
                check((octets.*encode)(output.data(),n,work,encoded)==Status::NoMemory);
            }
            check(encoded.size()==1 && encoded.front()==42);
            check(octets.encode_atomic(output.data(),n,work,encoded)==Status::Ok);
            check(encoded.size()==n && std::equal(encoded.begin(),encoded.end(),wire.begin()+1));
            PrimitiveArrayCodec<std::uint8_t> flags(order,n,n,version);
            std::vector<std::uint8_t> bits(n,1),target(n,0);
            const auto saved=target;
            bits.back()=2;
            check(flags.encode_atomic(bits.data(),n,work,encoded)==Status::InvalidArgument);
            check(encoded.size()==n && std::equal(encoded.begin(),encoded.end(),wire.begin()+1));
            check(flags.decode_exact_atomic({bits.data(),n},target.data(),n,work)==Status::Malformed && target==saved);
            bits.back()=0;
            check(flags.decode_exact_atomic({bits.data(),n},target.data(),n,work)==Status::Ok && target==bits);
            PrimitiveArrayCodec<std::int32_t> ints(order,513,4096,version);
            std::vector<std::int32_t> values(513,-17829),decoded(513,0);
            values.back()=12345678;
            auto bytes=ints.encode(values.data(),values.size());
            bytes.insert(bytes.begin(),std::uint8_t{0});
            check(ints.decode_exact_atomic({bytes.data()+1,bytes.size()-1},decoded.data(),decoded.size(),work)==Status::Ok);
            check(decoded==values);
        }
    }
}
int main(){
    direct_array_receive();
    for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2}){
        PrimitiveSequenceCodec<std::byte> octets(Endianness::BIG,4,32,version);
        const std::vector<std::byte> raw{std::byte{2},std::byte{255}};
        const auto bytes=octets.encode(raw.data(),raw.size());
        check(octets.decode_exact(bytes.data(),bytes.size())==raw);
        PrimitiveSequenceCodec<std::uint8_t> flags(Endianness::BIG,4,32,version);
        auto work=enough();
        std::vector<std::uint8_t> saved{1};
        check(flags.decode_exact_atomic({bytes.data(),bytes.size()},saved,work)==Status::Malformed);
        check(saved.size()==1 && saved.front()==1);
        PrimitiveArrayCodec<double> doubles(Endianness::LITTLE,2,32,version);
        const std::vector<double> values{1.25,-2.5};
        const auto encoded=doubles.encode(values.data(),values.size());
        check(doubles.decode_exact(encoded.data(),encoded.size())==values);
        using Support=StaticTypeSupport<std::vector<std::byte>>;
        std::shared_ptr<const Support> support;
        check(Support::create("Octets",{Endianness::BIG,4,32,version},work,support)==Status::Ok);
        const BarePrimitiveProfile wire{Endianness::BIG,32,4,version};
        std::shared_ptr<const DynamicTypeSupport> dynamic;
        check(DynamicTypeSupport::create("Bytes",collection_type(Kind::Byte,true),
              DynamicSupportOptions{wire,wire,cap},work,dynamic)==Status::Ok);
        OwnedSample fixed,native;
        check(support->create_data(work,fixed)==Status::Ok && dynamic->create_data(work,native)==Status::Ok);
        SampleRef dst,src;
        ConstSampleRef fixed_read,native_read;
        check(support->borrow_data(fixed,src)==Status::Ok && support->borrow_data(fixed,fixed_read)==Status::Ok);
        check(dynamic->borrow_data(native,dst)==Status::Ok && dynamic->borrow_data(native,native_read)==Status::Ok);
        check(support->set_sequence(src,raw,work)==Status::Ok);
        check(CollectionTypeSupportConversion::to_dynamic(*support,fixed_read,*dynamic,dst,work)==Status::Ok);
        check(support->set_sequence(src,{},work)==Status::Ok);
        check(CollectionTypeSupportConversion::from_dynamic(*dynamic,native_read,*support,src,work)==Status::Ok);
        std::vector<std::byte> roundtrip;
        check(support->get_sequence(fixed_read,work,roundtrip)==Status::Ok && roundtrip==raw);
    }
    for(const auto kind:{Kind::Boolean,Kind::Int32})
        for(const bool sequence:{false,true})
            for(const auto endian:{Endianness::BIG,Endianness::LITTLE})
                publication(kind,sequence,endian);
    replacement_cost();
    unknown_default_replacement();
}
