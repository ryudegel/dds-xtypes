// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include "DynamicTypeSupport.hpp"
#include "../../tests/allocation_failure_fixture.hpp"
using namespace dds::xtypes::detail;
namespace {
OperationBudget enough(){return OperationBudget({20000000,20000000,64,128*1024*1024});}
void replacement_cost(dds::cdr::CdrVersion version,dds::cdr::Endianness endian,Kind kind){
    TypeArenaBuilder builder({{2,2},1000});
    const auto base=builder.reserve_node(),alias=builder.reserve_node();
    builder.define_node(base,StringSpec{kind,0});
    builder.define_node(alias,AliasSpec{"UnknownText",base});
    const auto arena=builder.freeze();
    MemberDefaultBuilder defaults(arena);defaults.mark_unknown_alias(alias);
    DeclarationMetadataParts parts;parts.defaults=defaults.freeze();
    const TypeRef type(arena,alias,std::make_shared<const DeclarationMetadata>(arena,parts));
    auto budget=enough();
    const BarePrimitiveProfile p{endian,1024*1024,100000,version};
    DynamicTypeSupport support;
    check(DynamicTypeSupport::create(type,{p,p,{1,0,0,1024*1024}},budget,support)==Status::Ok);
    const auto layout=support.layout();
    const auto make_text=[&](std::size_t units,char c)->ValueInput{
        if(kind==Kind::String8)return {kind,std::string(units,c)};
        return {kind,std::u16string(units,static_cast<char16_t>(c))};
    };
    const auto large=make_text(70000,'x'),small=make_text(1,'a'),next=make_text(1,'b'),empty=make_text(0,'a');
    constexpr DataAccessLimits ample{1,0,0,1024*1024};
    NativeData probe;
    check(NativeData::create(layout,{},ample,budget,probe)==Status::InsufficientInformation);
    check(NativeData::create(layout,{{{},empty}},ample,budget,probe)==Status::Ok);
    DataStorageUsage baseline{},during{},large_usage{};
    check(probe.storage_usage(baseline)==Status::Ok);
    StagedWrite stage;
    check(probe.begin_write(layout,stage,budget)==Status::Ok);
    check(stage.write_root_value(empty,budget)==Status::Ok);
    check(probe.storage_usage(during)==Status::Ok && during.charged_bytes>baseline.charged_bytes);
    stage.abort();
    const auto headroom=during.charged_bytes-baseline.charged_bytes+4096;
    check(headroom<70000);
    check(probe.write({},large,budget)==Status::Ok);
    check(probe.storage_usage(large_usage)==Status::Ok);
    NativeData target,source;
    const DataAccessLimits cap{1,0,0,large_usage.charged_bytes+headroom};
    check(NativeData::create(layout,{{{},large}},cap,budget,target)==Status::Ok);
    check(NativeData::create(layout,{{{},small}},ample,budget,source)==Status::Ok);
    ConstBoundAccess old;check(target.bind_read(layout,old)==Status::Ok);
    check(target.begin_write(layout,stage,budget)==Status::Ok);
    check(stage.write_root_value(empty,budget)==Status::LimitExceeded);
    stage.abort();
    std::vector<std::uint8_t> wire;
    check(support.serialize(source,budget,wire)==Status::Ok);
    OperationBudget tight({4096,4096,64,65536});
    check(support.deserialize_bare_exact({wire.data(),wire.size()},p,target,tight)==Status::Ok);
    ValueInput out{};
    check(old.read_root_value(out,budget)==Status::Precondition);
    check(target.read({},out,budget)==Status::Ok && out.kind==kind);
    const auto equal=[&](const ValueInput& value,const ValueInput& expected){
        return value.kind==kind && (kind==Kind::String8?
            std::get<std::string>(value.scalar)==std::get<std::string>(expected.scalar):
            std::get<std::u16string>(value.scalar)==std::get<std::u16string>(expected.scalar));
    };
    check(equal(out,small));
    DataStorageUsage shrunk{};check(target.storage_usage(shrunk)==Status::Ok && shrunk.charged_bytes<large_usage.charged_bytes);
    ConstBoundAccess stable;check(target.bind_read(layout,stable)==Status::Ok);
    check(source.write({},next,budget)==Status::Ok);
    check(support.serialize(source,budget,wire)==Status::Ok);
    auto trailing=wire;trailing.push_back(0);
    check(support.deserialize_bare_exact({trailing.data(),trailing.size()},p,target,budget)==Status::Malformed);
    check(stable.read_root_value(out,budget)==Status::Ok && equal(out,small));
    const auto failures=sweep([&](std::size_t i){
        auto attempt=enough();Status status;
        {FailAllocation fail(i);status=support.deserialize_bare_exact({wire.data(),wire.size()},p,target,attempt);}
        if(status==Status::Ok)return false;
        check(status==Status::NoMemory || status==Status::Malformed || status==Status::LimitExceeded || status==Status::Error);
        DataStorageUsage after{};
        check(target.storage_usage(after)==Status::Ok && after.charged_bytes==shrunk.charged_bytes);
        check(stable.read_root_value(out,budget)==Status::Ok && equal(out,small));
        return true;
    });
    check(failures>0);
    check(target.read({},out,budget)==Status::Ok && equal(out,next));
    check(target.clear(ClearMode::Value,{},budget)==Status::InsufficientInformation);
    check(source.write({},empty,budget)==Status::Ok);
    check(support.serialize(source,budget,wire)==Status::Ok);
    check(support.deserialize_bare_exact({wire.data(),wire.size()},p,target,budget)==Status::Ok);
    check(target.read({},out,budget)==Status::Ok && equal(out,empty));
    check(source.write({},large,budget)==Status::Ok);
    // 길이만 읽는 size와 작은 caller span 사전 검사는 O(1) native 작업.
    // 일반 allocation 실패 주입과 작은 budget으로 이전 owning export를 구분한다.
    const std::size_t expected=kind==Kind::String8?70005u:140004u;
    std::size_t measured=17;
    OperationBudget size_budget({8,0,64,0});
    {FailAllocation fail(0);check(support.size(source,size_budget,measured)==Status::Ok);}
    check(measured==expected);
    OperationBudget denied({0,0,64,0});
    check(support.size(source,denied,measured)==Status::BudgetExceeded && measured==expected);
    std::uint8_t tiny[2]={0x55,0x55};std::size_t written=17;
    OperationBudget preflight({8,0,64,0});
    {FailAllocation fail(0);check(support.serialize_into(source,{tiny,2},preflight,written)==Status::LimitExceeded);}
    check(written==0 && tiny[0]==0x55 && tiny[1]==0x55);
    check(support.serialize(source,budget,wire)==Status::Ok && wire.size()==expected);
    check(support.deserialize_bare_exact({wire.data(),wire.size()},p,target,budget)==Status::Ok);
    check(target.read({},out,budget)==Status::Ok && equal(out,large));
    // Core는 wide interior NUL을 허용하지만 NativeData는 no-NUL 정책이다.
    // 독립 fixture의 'a', NUL, 'b'는 marker/surrogate 오류 없이 native 단계에서 거부된다.
    if(kind==Kind::String16){
        const std::vector<std::uint8_t> invalid=endian==dds::cdr::Endianness::BIG?
            std::vector<std::uint8_t>{0,0,0,6,0,0x61,0,0,0,0x62}:
            std::vector<std::uint8_t>{6,0,0,0,0x61,0,0,0,0x62,0};
        ConstBoundAccess preserved;check(target.bind_read(layout,preserved)==Status::Ok);
        DataStorageUsage before{},after{};check(target.storage_usage(before)==Status::Ok);
        check(support.deserialize_bare_exact({invalid.data(),invalid.size()},p,target,budget)==Status::Malformed);
        check(target.storage_usage(after)==Status::Ok && before.charged_bytes==after.charged_bytes);
        check(preserved.read_root_value(out,budget)==Status::Ok && equal(out,large));
    }
}
}
int main(){
    TypeArenaBuilder builder({{2,2},1000});
    builder.reserve_node();builder.reserve_node();
    builder.define_node(0,StringSpec{Kind::String8,0});
    builder.define_node(1,StringSpec{Kind::String16,2});
    const auto arena=builder.freeze();
    OperationBudget budget({20000000,20000000,64,128*1024*1024});
    for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2})
    for(auto endian:{dds::cdr::Endianness::BIG,dds::cdr::Endianness::LITTLE}){
        replacement_cost(version,endian,Kind::String8);
        replacement_cost(version,endian,Kind::String16);
        const BarePrimitiveProfile p{endian,1024*1024,100000,version};
        for(NodeId i=0;i<2;++i){
            DynamicTypeSupport support;
            check(DynamicTypeSupport::create(TypeRef(arena,i),{p,p,{1,0,0,1024*1024}},budget,support)==Status::Ok);
            NativeData src,dst;
            check(support.create_sample(budget,src)==Status::Ok);
            check(support.create_sample(budget,dst)==Status::Ok);
            const ValueInput v=i==0?ValueInput{Kind::String8,std::string(70000,'x')}:
                ValueInput{Kind::String16,std::u16string{char16_t{0xd83d},char16_t{0xde00}}};
            check(src.write({},v,budget)==Status::Ok);
            std::vector<std::uint8_t> wire;
            check(support.serialize(src,budget,wire)==Status::Ok);
            check(wire.size()==(i==0?70005u:8u));
            check(support.deserialize_bare_exact({wire.data(),wire.size()},p,dst,budget)==Status::Ok);
            ValueInput out{};check(dst.read({},out,budget)==Status::Ok);
            if(i==0) check(std::get<std::string>(out.scalar)==std::get<std::string>(v.scalar));
            else check(std::get<std::u16string>(out.scalar)==std::get<std::u16string>(v.scalar));
            auto malformed=wire;malformed.push_back(0);
            check(support.deserialize_bare_exact({malformed.data(),malformed.size()},p,dst,budget)==Status::Malformed);
            if(i==0){
                malformed=wire;malformed[4]=0xc0;
                check(support.deserialize_bare_exact({malformed.data(),malformed.size()},p,dst,budget)==Status::Malformed);
            }
            std::uint8_t small[2]={0x55,0x55};std::size_t written=7;
            check(support.serialize_into(src,{small,2},budget,written)==Status::LimitExceeded);
            check(written==0 && small[0]==0x55 && small[1]==0x55);
        }
    }
}
