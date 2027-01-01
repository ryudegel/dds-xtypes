// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include "DynamicTypeSupport.hpp"
#include "DynamicExecutionTypeSupport.hpp"
#include "CanonicalKeyProjection.hpp"
#include "StaticScalarCodec.hpp"
#include "StaticTextCodec.hpp"
#include "StaticFinalStructCodec.hpp"
#include <dds/xtypes/detail/SerializationIR.hpp>
#include <cstdlib>
#include "../../tests/allocation_failure_fixture.hpp"
using namespace dds::xtypes::detail;

static ValueSelector member(MemberId id){return ValueSelector{{MemberSelector{id}}};}
static ValueSelector nested(MemberId a,MemberId b){return ValueSelector{{MemberSelector{a},MemberSelector{b}}};}
static ValueSelector at(ValueSelector s,std::uint64_t n){s.path.emplace_back(IndexSelector{n});return s;}
// RFA-003g1: 실제 same-owner headroom에서 이전 문자열 clone 없이 exact RX.
static void exact_aggregate_replacement_cost(){
    TypeArenaBuilder b({{4,5},1000});
    for(unsigned i=0;i<4;++i)b.reserve_node();
    b.define_node(0,PrimitiveSpec{Kind::Int32});
    b.define_node(1,StringSpec{Kind::String8,0});
    b.define_node(2,StructSpec{"Leaf",AggregateExt::Final,{},{{1,"text",1},{2,"num",0}}});
    b.define_node(3,StructSpec{"Outer",AggregateExt::Final,{},{{1,"child",2}}});
    const auto arena=b.freeze();
    for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2})
    for(auto endian:{dds::cdr::Endianness::BIG,dds::cdr::Endianness::LITTLE})
    for(bool graph:{false,true})
    for(const std::size_t length:{1U,256U}){
        OperationBudget budget({20000000,20000000,64,128*1024*1024});
        const BarePrimitiveProfile p{endian,1024*1024,100000,version};
        const DataAccessLimits ample{4,0,0,1024*1024};
        DynamicTypeSupport support;
        check(DynamicTypeSupport::create(TypeRef(arena,3),{p,p,ample,graph},budget,support)==Status::Ok);
        const auto layout=support.layout();
        const auto text=nested(1,1),num=nested(1,2);
        const std::string replacement(length,'a');
        const ValueInput large{Kind::String8,std::string(70000,'x')},small{Kind::String8,replacement};
        NativeData probe;check(support.create_sample(budget,probe)==Status::Ok);
        DataStorageUsage baseline{},during{},large_usage{};
        check(probe.storage_usage(baseline)==Status::Ok);
        StagedWrite stage;check(probe.begin_write(layout,stage,budget)==Status::Ok);
        check(stage.clear(ClearMode::All,{},budget)==Status::Ok);
        check(probe.storage_usage(during)==Status::Ok && during.charged_bytes>baseline.charged_bytes);
        stage.abort();
        const auto headroom=during.charged_bytes-baseline.charged_bytes+4096;
        check(headroom<70000);
        check(probe.write(text,large,budget)==Status::Ok);
        check(probe.storage_usage(large_usage)==Status::Ok);
        // Flat/graph 구조체 문자열 size는 owning export 없이 길이만 읽는다.
        std::size_t measured=17;
        OperationBudget sizing({128,128,64,16});
        {FailAllocation fail(0);check(support.size(probe,sizing,measured)==Status::Ok);}
        check(measured==70012);
        NativeData dst,src;
        const DataAccessLimits cap{4,0,0,large_usage.charged_bytes+headroom};
        check(NativeData::create(layout,{{text,large}},cap,budget,dst)==Status::Ok);
        check(support.create_sample(budget,src)==Status::Ok);
        check(src.write(text,small,budget)==Status::Ok);
        check(src.write(num,{Kind::Int32,std::int64_t{7}},budget)==Status::Ok);
        check(dst.begin_write(layout,stage,budget)==Status::Ok);
        check(stage.clear(ClearMode::All,{},budget)==Status::LimitExceeded);
        stage.abort();
        ConstBoundAccess stable;check(dst.bind_read(layout,stable)==Status::Ok);
        DataStorageUsage before{},after{};check(dst.storage_usage(before)==Status::Ok);
        std::vector<std::uint8_t> wire;check(support.serialize(src,budget,wire)==Status::Ok);
        auto trailing=wire;trailing.push_back(0);
        check(support.deserialize_bare_exact({trailing.data(),trailing.size()},p,dst,budget)==Status::Malformed);
        std::uint64_t root=0;check(stable.root_instance(root)==Status::Ok);
        check(dst.storage_usage(after)==Status::Ok && before.charged_bytes==after.charged_bytes);
        const auto replace=[&](std::size_t n){
            OperationBudget attempt({200000,200000,64,1024*1024});
            Status status;
            {FailAllocation fail(n);status=support.deserialize_bare_exact({wire.data(),wire.size()},p,dst,attempt);}
            if(status==Status::Ok)return false;
            check(status==Status::NoMemory || status==Status::Error || status==Status::Malformed ||
                status==Status::LimitExceeded);
            check(stable.root_instance(root)==Status::Ok);
            check(dst.storage_usage(after)==Status::Ok && before.charged_bytes==after.charged_bytes);
            ValueInput v{};check(dst.read(text,v,budget)==Status::Ok && std::get<std::string>(v.scalar)==std::get<std::string>(large.scalar));
            return true;
        };
        if(graph && length==1){
            // The exact graph patch keeps this string inline. A first-allocation
            // trap must stay armed, not merely be caught and retried.
            OperationBudget attempt({200000,200000,64,1024*1024});
            FailAllocation fail(0);
            check(support.deserialize_bare_exact({wire.data(),wire.size()},p,dst,attempt)==Status::Ok);
            check(injecting);
        }else{
            // Both codecs must also replace a heap-backed string atomically.
            check(sweep(replace)>0);
        }
        check(stable.root_instance(root)==Status::Precondition);
        check(dst.storage_usage(after)==Status::Ok && after.charged_bytes<before.charged_bytes);
        ValueInput out{};check(dst.read(text,out,budget)==Status::Ok && std::get<std::string>(out.scalar)==replacement);
        check(dst.read(num,out,budget)==Status::Ok && std::get<std::int64_t>(out.scalar)==7);
    }
}
// RFA-003g2: scalar/text-only Union의 같은 branch 교체 및 다른 branch/no-match.
static void exact_union_replacement_cost(){
    for(auto ext:{AggregateExt::Final,AggregateExt::Appendable,AggregateExt::Mutable}){
        TypeArenaBuilder b({{3,4},1000});
        for(unsigned i=0;i<3;++i)b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});
        b.define_node(1,StringSpec{Kind::String8,0});
        UnionSpec u{"ReplacementUnion",ext,0,{{1,"number",0,{{std::int64_t{0}}}},
            {2,"text",1,{{std::int64_t{1}}}}}};
        u.id_policy=UnionIdPolicy::ReserveZero;b.define_node(2,std::move(u));
        const auto arena=b.freeze();
        for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2})
        for(auto endian:{dds::cdr::Endianness::BIG,dds::cdr::Endianness::LITTLE}){
            OperationBudget budget({20000000,20000000,64,128*1024*1024});
            const BarePrimitiveProfile p{endian,1024*1024,100000,version};
            const DataAccessLimits ample{4,0,0,1024*1024};
            DynamicTypeSupport support;check(DynamicTypeSupport::create(TypeRef(arena,2),
                {p,p,ample,true},budget,support)==Status::Ok);
            const auto layout=support.layout();
            const ValueInput disc{Kind::Int32,std::int64_t{1}};
            const ValueInput large{Kind::String8,std::string(70000,'x')},small{Kind::String8,std::string("a")};
            NativeData probe;check(support.create_sample(budget,probe)==Status::Ok);
            DataStorageUsage baseline{},during{},large_usage{};
            check(probe.storage_usage(baseline)==Status::Ok);
            StagedWrite stage;check(probe.begin_write(layout,stage,budget)==Status::Ok);
            check(stage.clear(ClearMode::All,{},budget)==Status::Ok);
            check(probe.storage_usage(during)==Status::Ok && during.charged_bytes>baseline.charged_bytes);
            stage.abort();const auto headroom=during.charged_bytes-baseline.charged_bytes+4096;
            check(headroom<70000);
            check(probe.write_union_branch({},2,disc,large,budget)==Status::Ok);
            check(probe.storage_usage(large_usage)==Status::Ok);
            std::size_t measured=0;
            OperationBudget sizing({128,128,64,16});
            {FailAllocation fail(0);check(support.size(probe,sizing,measured)==Status::Ok);}
            check(measured>=70005);
            NativeData dst,src;
            const DataAccessLimits cap{4,0,0,large_usage.charged_bytes+headroom};
            check(NativeData::create(layout,{},cap,budget,dst)==Status::Ok);
            check(dst.write_union_branch({},2,disc,large,budget)==Status::Ok);
            check(support.create_sample(budget,src)==Status::Ok);
            check(src.write_union_branch({},2,disc,small,budget)==Status::Ok);
            check(dst.begin_write(layout,stage,budget)==Status::Ok);
            check(stage.clear(ClearMode::All,{},budget)==Status::LimitExceeded);
            stage.abort();
            ConstBoundAccess stable;check(dst.bind_read(layout,stable)==Status::Ok);
            DataStorageUsage before{},after{};check(dst.storage_usage(before)==Status::Ok);
            std::vector<std::uint8_t> wire;check(support.serialize(src,budget,wire)==Status::Ok);
            check(support.deserialize_bare_exact({wire.data(),wire.size()-1},p,dst,budget)==Status::Malformed);
            check(dst.storage_usage(after)==Status::Ok && before.charged_bytes==after.charged_bytes);
            std::optional<MemberId> active;check(stable.union_active_member(1,active,budget)==Status::Ok && active==2u);
            const auto faults=sweep([&](std::size_t n){
                OperationBudget attempt({200000,200000,64,1024*1024});Status status;
                {FailAllocation fail(n);status=support.deserialize_bare_exact({wire.data(),wire.size()},p,dst,attempt);}
                if(status==Status::Ok)return false;
                check(status==Status::NoMemory || status==Status::Error || status==Status::Malformed ||
                    status==Status::LimitExceeded);
                check(stable.union_active_member(1,active,budget)==Status::Ok && active==2u);
                check(dst.storage_usage(after)==Status::Ok && before.charged_bytes==after.charged_bytes);
                ValueInput v{};check(dst.read(member(2),v,budget)==Status::Ok &&
                    std::get<std::string>(v.scalar)==std::get<std::string>(large.scalar));
                return true;
            });
            check(faults>0 && stable.union_active_member(1,active,budget)==Status::Precondition);
            check(dst.storage_usage(after)==Status::Ok && after.charged_bytes<before.charged_bytes);
            ValueInput out{};check(dst.read(member(2),out,budget)==Status::Ok && std::get<std::string>(out.scalar)=="a");
            check(src.write_union_branch({},1,{Kind::Int32,std::int64_t{0}},
                {Kind::Int32,std::int64_t{17}},budget)==Status::Ok);
            check(support.serialize(src,budget,wire)==Status::Ok);
            check(support.deserialize_bare_exact({wire.data(),wire.size()},p,dst,budget)==Status::Ok);
            check(dst.read(member(1),out,budget)==Status::Ok && std::get<std::int64_t>(out.scalar)==17);
            check(src.select_union({},{Kind::Int32,std::int64_t{9}},budget)==Status::Ok);
            check(support.serialize(src,budget,wire)==Status::Ok);
            check(support.deserialize_bare_exact({wire.data(),wire.size()},p,dst,budget)==Status::Ok);
            check(dst.union_active_member({},active,budget)==Status::Ok && !active);
        }
    }
}
// @non_serialized는 wire에 없는 기존 native 값이다. fresh shape 금지.
static void exact_aggregate_nonserialized(){
    TypeArenaBuilder b({{2,3},1000});b.reserve_node();b.reserve_node();
    b.define_node(0,PrimitiveSpec{Kind::Int32});
    StructMember hidden{2,"local",0};hidden.non_serialized=true;
    b.define_node(1,StructSpec{"LocalField",AggregateExt::Final,{},{{1,"wire",0},hidden}});
    const auto arena=b.freeze();
    for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2}){
        OperationBudget budget({100000,100000,64,1024*1024});
        const BarePrimitiveProfile p{dds::cdr::Endianness::LITTLE,1024,32,version};
        DynamicTypeSupport support;check(DynamicTypeSupport::create(TypeRef(arena,1),
            {p,p,{4,0,0,65536},true},budget,support)==Status::Ok);
        NativeData src,dst;
        check(support.create_sample(budget,src)==Status::Ok && support.create_sample(budget,dst)==Status::Ok);
        check(src.write(member(1),{Kind::Int32,std::int64_t{7}},budget)==Status::Ok);
        check(dst.write(member(2),{Kind::Int32,std::int64_t{91}},budget)==Status::Ok);
        std::vector<std::uint8_t> wire;check(support.serialize(src,budget,wire)==Status::Ok && wire.size()==4);
        check(support.deserialize_bare_exact({wire.data(),wire.size()},p,dst,budget)==Status::Ok);
        ValueInput v{};check(dst.read(member(1),v,budget)==Status::Ok && std::get<std::int64_t>(v.scalar)==7);
        check(dst.read(member(2),v,budget)==Status::Ok && std::get<std::int64_t>(v.scalar)==91);
    }
}
// RFA-003h1: root text/compound collection 전체 교체와 실제 owner cap.
static void exact_collection_replacement_cost(){
    TypeArenaBuilder b({{11,16},1000});
    for(unsigned i=0;i<11;++i)b.reserve_node();
    b.define_node(0,PrimitiveSpec{Kind::Int32});
    b.define_node(1,StringSpec{Kind::String8,0});
    b.define_node(2,StructSpec{"CollectionLeaf",AggregateExt::Final,{},{{1,"text",1}}});
    b.define_node(3,ArraySpec{1,{1}});
    b.define_node(4,SequenceSpec{1,4});
    b.define_node(5,ArraySpec{2,{1}});
    b.define_node(6,SequenceSpec{2,4});
    b.define_node(7,MapSpec{0,1,4});
    b.define_node(8,MapSpec{0,2,4});
    b.define_node(9,StructSpec{"CollectionOwner",AggregateExt::Final,{},{{1,"items",6},{2,"words",10}}});
    b.define_node(10,ArraySpec{0,{2}});
    const auto arena=b.freeze();
    for(NodeId id:{3u,4u,5u,6u,7u,8u,9u})
    for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2})
    for(auto endian:{dds::cdr::Endianness::BIG,dds::cdr::Endianness::LITTLE})
    for(auto map_profile:{dds::cdr::Xcdr2MapProfile::XTYPES_1_3_PRINTED,dds::cdr::Xcdr2MapProfile::COUNTED}){
        const bool map=id==7u || id==8u;
        if(!map && map_profile==dds::cdr::Xcdr2MapProfile::COUNTED) continue;
        OperationBudget budget({20000000,20000000,64,128*1024*1024});
        const BarePrimitiveProfile p{endian,1024*1024,100000,version};
        const DataAccessLimits ample{16,0,0,1024*1024};
        DynamicTypeSupport support;
        check(DynamicTypeSupport::create(TypeRef(arena,id),
            {p,p,ample,true,map_profile,map_profile},budget,support)==Status::Ok);
        const auto layout=support.layout();
        const MapKey old_key{Kind::Int32,std::int64_t{2}},new_key{Kind::Int32,std::int64_t{1}};
        const ValueInput large{Kind::String8,std::string(70000,'x')},small{Kind::String8,std::string("a")};
        const auto selector=[&](const MapKey& key){
            ValueSelector value=map?ValueSelector{{key}}:at(id==9u?member(1):ValueSelector{},0);
            if(id==5u || id==6u || id==8u || id==9u)value.path.emplace_back(MemberSelector{1});
            return value;
        };
        const auto populate=[&](NativeData& data,const MapKey& key,const ValueInput& value){
            if(id==7u) return data.insert_map({},key,value,budget);
            if(id==8u){const auto st=data.insert_map_child({},key,budget);if(st!=Status::Ok)return st;}
            if(id==4u || id==6u){const auto st=data.resize({},1,budget);if(st!=Status::Ok)return st;}
            if(id==9u){
                auto st=data.resize(member(1),1,budget);if(st!=Status::Ok)return st;
                st=data.write(at(member(2),1),{Kind::Int32,std::int64_t{42}},budget);
                if(st!=Status::Ok)return st;
            }
            return data.write(selector(key),value,budget);
        };
        NativeData probe;check(support.create_sample(budget,probe)==Status::Ok);
        check(populate(probe,old_key,large)==Status::Ok);
        DataStorageUsage old_usage{};check(probe.storage_usage(old_usage)==Status::Ok);
        std::vector<std::uint8_t> old_wire;check(support.serialize(probe,budget,old_wire)==Status::Ok);
        std::size_t measured=0;OperationBudget sizing({1024,1024,64,16});
        {FailAllocation fail(0);check(support.size(probe,sizing,measured)==Status::Ok);}
        check(measured==old_wire.size());
        NativeData src,dst;
        const DataAccessLimits cap{16,0,0,old_usage.charged_bytes+16384};
        check(NativeData::create(layout,{},cap,budget,dst)==Status::Ok);
        check(populate(dst,old_key,large)==Status::Ok);
        check(support.create_sample(budget,src)==Status::Ok);
        check(populate(src,new_key,small)==Status::Ok);
        StagedWrite edit;check(dst.begin_write(layout,edit,budget)==Status::Ok);
        check(edit.clear(ClearMode::All,{},budget)==Status::LimitExceeded);
        edit.abort();
        ConstBoundAccess stable;check(dst.bind_read(layout,stable)==Status::Ok);
        DataStorageUsage before{},after{};check(dst.storage_usage(before)==Status::Ok);
        std::vector<std::uint8_t> wire;check(support.serialize(src,budget,wire)==Status::Ok);
        auto trailing=wire;trailing.push_back(0);
        check(support.deserialize_bare_exact({trailing.data(),trailing.size()},p,dst,budget)==Status::Malformed);
        std::uint64_t root=0;check(stable.root_instance(root)==Status::Ok);
        check(dst.storage_usage(after)==Status::Ok && before.charged_bytes==after.charged_bytes);
        const auto faults=sweep([&](std::size_t n){
            OperationBudget attempt({200000,200000,64,1024*1024});Status status;
            {FailAllocation fail(n);status=support.deserialize_bare_exact({wire.data(),wire.size()},p,dst,attempt);}
            if(status==Status::Ok)return false;
            check(status==Status::NoMemory || status==Status::Error || status==Status::Malformed ||
                status==Status::LimitExceeded);
            check(stable.root_instance(root)==Status::Ok);
            check(dst.storage_usage(after)==Status::Ok && before.charged_bytes==after.charged_bytes);
            ValueInput v{};check(dst.read(selector(old_key),v,budget)==Status::Ok &&
                std::get<std::string>(v.scalar)==std::get<std::string>(large.scalar));
            return true;
        });
        check(faults>0 && stable.root_instance(root)==Status::Precondition);
        check(dst.storage_usage(after)==Status::Ok && after.charged_bytes<before.charged_bytes);
        ValueInput v{};check(dst.read(selector(new_key),v,budget)==Status::Ok && std::get<std::string>(v.scalar)=="a");
        if(map)check(dst.read(selector(old_key),v,budget)==Status::NotFound);
        if(id==9u)check(dst.read(at(member(2),1),v,budget)==Status::Ok && std::get<std::int64_t>(v.scalar)==42);
    }
}
// Unknown alias default가 있어도 wire가 모든 text 원소를 제공하는 exact RX는 성공한다.
// String8/16 및 fixed array/sequence에서 기본값을 합성하지 않는다.
static void exact_collection_unknown_text(){
    for(auto kind:{Kind::String8,Kind::String16}){
        TypeArenaBuilder b({{4,4},1000});
        for(unsigned i=0;i<4;++i)b.reserve_node();
        b.define_node(0,StringSpec{kind,0});
        b.define_node(1,AliasSpec{"UnknownCollectionText",0});
        b.define_node(2,ArraySpec{1,{1}});
        b.define_node(3,SequenceSpec{1,4});
        const auto arena=b.freeze();
        MemberDefaultBuilder defaults(arena);defaults.mark_unknown_alias(1);
        DeclarationMetadataParts parts;parts.defaults=defaults.freeze();
        const auto meta=std::make_shared<const DeclarationMetadata>(arena,parts);
        for(NodeId id:{2u,3u})
        for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2})
        for(auto endian:{dds::cdr::Endianness::BIG,dds::cdr::Endianness::LITTLE}){
            OperationBudget budget({20000000,20000000,64,128*1024*1024});
            const BarePrimitiveProfile p{endian,1024*1024,100000,version};
            const DataAccessLimits cap{4,0,0,1024*1024};
            DynamicTypeSupport support;
            check(DynamicTypeSupport::create(TypeRef(arena,id,meta),{p,p,cap,true},budget,support)==Status::Ok);
            const auto layout=support.layout();
            const auto make=[&](std::size_t n,char c)->ValueInput{
                if(kind==Kind::String8)return {kind,std::string(n,c)};
                return {kind,std::u16string(n,static_cast<char16_t>(c))};
            };
            const auto large=make(70000,'x'),small=make(1,'a');
            NativeData dst,src;
            check(NativeData::create(layout,{{at({},0),large}},cap,budget,dst)==Status::Ok);
            check(NativeData::create(layout,{{at({},0),small}},cap,budget,src)==Status::Ok);
            std::vector<std::uint8_t> wire;
            check(support.serialize(src,budget,wire)==Status::Ok);
            check(support.deserialize_bare_exact({wire.data(),wire.size()},p,dst,budget)==Status::Ok);
            ValueInput v{};check(dst.read(at({},0),v,budget)==Status::Ok && v.kind==kind);
            check(kind==Kind::String8?
                std::get<std::string>(v.scalar)==std::get<std::string>(small.scalar):
                std::get<std::u16string>(v.scalar)==std::get<std::u16string>(small.scalar));
        }
    }
}
// Map sizing: string key/value 모두 owning copy 없이 기존 Core size와 일치한다.
static void map_string_sizing(){
    TypeArenaBuilder b({{2,2},1000});b.reserve_node();b.reserve_node();
    b.define_node(0,StringSpec{Kind::String8,0});b.define_node(1,MapSpec{0,0,4});
    const auto arena=b.freeze();
    for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2})
    for(auto profile:{dds::cdr::Xcdr2MapProfile::XTYPES_1_3_PRINTED,dds::cdr::Xcdr2MapProfile::COUNTED}){
        OperationBudget budget({20000000,20000000,64,128*1024*1024});
        const BarePrimitiveProfile p{dds::cdr::Endianness::LITTLE,1024*1024,100000,version};
        DynamicTypeSupport support;
        check(DynamicTypeSupport::create(TypeRef(arena,1),{p,p,{4,0,0,1024*1024},true,profile,profile},budget,support)==Status::Ok);
        NativeData sample;check(support.create_sample(budget,sample)==Status::Ok);
        check(sample.insert_map({},MapKey{Kind::String8,std::string(70000,'k')},
            {Kind::String8,std::string(70000,'v')},budget)==Status::Ok);
        std::vector<std::uint8_t> wire;check(support.serialize(sample,budget,wire)==Status::Ok);
        std::size_t measured=0;OperationBudget sizing({1024,1024,64,0});
        {FailAllocation fail(0);check(support.size(sample,sizing,measured)==Status::Ok);}
        check(measured==wire.size());
    }
}
// Collection element의 nonserialized field는 이전 값 유지: schema admission fallback.
static void exact_collection_local_field(){
    TypeArenaBuilder b({{3,4},1000});for(unsigned i=0;i<3;++i)b.reserve_node();
    b.define_node(0,PrimitiveSpec{Kind::Int32});
    StructMember hidden{2,"local",0};hidden.non_serialized=true;
    b.define_node(1,StructSpec{"LocalElement",AggregateExt::Final,{},{{1,"wire",0},hidden}});
    b.define_node(2,SequenceSpec{1,4});const auto arena=b.freeze();
    OperationBudget budget({100000,100000,64,1024*1024});
    const BarePrimitiveProfile p{dds::cdr::Endianness::LITTLE,1024,32,dds::cdr::CdrVersion::XCDR2};
    DynamicTypeSupport support;
    check(DynamicTypeSupport::create(TypeRef(arena,2),{p,p,{8,0,0,65536},true},budget,support)==Status::Ok);
    NativeData src,dst;check(support.create_sample(budget,src)==Status::Ok && support.create_sample(budget,dst)==Status::Ok);
    check(src.resize({},1,budget)==Status::Ok && dst.resize({},1,budget)==Status::Ok);
    ValueSelector wire_field{{IndexSelector{0},MemberSelector{1}}},local_field{{IndexSelector{0},MemberSelector{2}}};
    check(src.write(wire_field,{Kind::Int32,std::int64_t{7}},budget)==Status::Ok);
    check(dst.write(local_field,{Kind::Int32,std::int64_t{91}},budget)==Status::Ok);
    std::vector<std::uint8_t> wire;check(support.serialize(src,budget,wire)==Status::Ok);
    check(support.deserialize_bare_exact({wire.data(),wire.size()},p,dst,budget)==Status::Ok);
    ValueInput v{};check(dst.read(wire_field,v,budget)==Status::Ok && std::get<std::int64_t>(v.scalar)==7);
    check(dst.read(local_field,v,budget)==Status::Ok && std::get<std::int64_t>(v.scalar)==91);
}
// RFA-003i4: primitive graph sequence의 count는 한 번 읽고 다음 member로 진행.
static void graph_primitive_extent(){
    TypeArenaBuilder b({{3,4},1000});for(unsigned i=0;i<3;++i)b.reserve_node();
    b.define_node(0,PrimitiveSpec{Kind::Int32});
    b.define_node(1,SequenceSpec{0,4});
    b.define_node(2,StructSpec{"ExtentOwner",AggregateExt::Final,{},{{1,"seq",1},{2,"tail",0}}});
    const auto arena=b.freeze();
    for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2})
    for(auto endian:{dds::cdr::Endianness::BIG,dds::cdr::Endianness::LITTLE}){
        OperationBudget work({1000000,1000000,64,1024*1024});
        const BarePrimitiveProfile p{endian,1024,32,version};
        DynamicTypeSupport support;
        check(DynamicTypeSupport::create(TypeRef(arena,2),{p,p,{4,0,0,65536},true},work,support)==Status::Ok);
        NativeData src,dst;
        check(support.create_sample(work,src)==Status::Ok && support.create_sample(work,dst)==Status::Ok);
        check(src.resize(member(1),2,work)==Status::Ok);
        check(src.write(at(member(1),0),{Kind::Int32,std::int64_t{-7}},work)==Status::Ok);
        check(src.write(at(member(1),1),{Kind::Int32,std::int64_t{42}},work)==Status::Ok);
        check(src.write(member(2),{Kind::Int32,std::int64_t{91}},work)==Status::Ok);
        std::vector<std::uint8_t> wire;check(support.serialize(src,work,wire)==Status::Ok && wire.size()==16);
        check(support.deserialize_bare_exact({wire.data(),wire.size()},p,dst,work)==Status::Ok);
        ValueInput v{};
        check(dst.read(at(member(1),0),v,work)==Status::Ok && std::get<std::int64_t>(v.scalar)==-7);
        check(dst.read(at(member(1),1),v,work)==Status::Ok && std::get<std::int64_t>(v.scalar)==42);
        check(dst.read(member(2),v,work)==Status::Ok && std::get<std::int64_t>(v.scalar)==91);
        ConstBoundAccess stable;check(dst.bind_read(support.layout(),stable)==Status::Ok);
        DataStorageUsage before{},after{};check(dst.storage_usage(before)==Status::Ok);
        auto invalid=wire;invalid[endian==dds::cdr::Endianness::LITTLE?0:3]=5;
        check(support.deserialize_bare_exact({invalid.data(),invalid.size()},p,dst,work)==Status::LimitExceeded);
        check(support.deserialize_bare_exact({wire.data(),wire.size()-1},p,dst,work)==Status::Malformed);
        std::uint64_t root=0;check(stable.root_instance(root)==Status::Ok);
        check(dst.storage_usage(after)==Status::Ok && before.charged_bytes==after.charged_bytes);
        check(dst.read(member(2),v,work)==Status::Ok && std::get<std::int64_t>(v.scalar)==91);
        check(src.resize(member(1),0,work)==Status::Ok);
        check(src.write(member(2),{Kind::Int32,std::int64_t{123}},work)==Status::Ok);
        check(support.serialize(src,work,wire)==Status::Ok && wire.size()==8);
        check(support.deserialize_bare_exact({wire.data(),wire.size()},p,dst,work)==Status::Ok);
        std::size_t count=99;check(dst.item_count(member(1),count,work)==Status::Ok && count==0);
        check(dst.read(member(2),v,work)==Status::Ok && std::get<std::int64_t>(v.scalar)==123);
        check(stable.root_instance(root)==Status::Precondition);
    }
}
// AR-P0-02: MUTABLE은 ID로 대응하고 APPENDABLE은 XCDR2 표현 근거를 요구한다.
static void exact_receive_nested_structure(AggregateExt extensibility,bool optional=false){
    TypeArenaBuilder b({{5,8},1000});
    for(unsigned i=0;i<5;++i)b.reserve_node();
    b.define_node(0,PrimitiveSpec{Kind::Int32});
    const std::vector<StructMember> fields{{7,"first",0},{8,"second",0}};
    b.define_node(1,StructSpec{"WriterChild",extensibility,{},fields});
    b.define_node(2,StructSpec{"ReaderChild",extensibility,{},
        extensibility==AggregateExt::Mutable?std::vector<StructMember>{fields[1],fields[0]}:fields});
    b.define_node(3,StructSpec{"Writer",AggregateExt::Final,{},{{2,"child",1,false,optional}}});
    b.define_node(4,StructSpec{"Reader",AggregateExt::Final,{},{{2,"child",2,false,optional}}});
    const auto arena=b.freeze();
    OperationBudget budget({200000,200000,64,8*1024*1024});
    const BarePrimitiveProfile p{dds::cdr::Endianness::LITTLE,65536,100,dds::cdr::CdrVersion::XCDR2};
    const DynamicSupportOptions options{p,p,{4,0,0,65536},true};
    DynamicTypeSupport writer;
    check(DynamicTypeSupport::create(TypeRef(arena,3),options,budget,writer)==Status::Ok);
    ValueLayout reader;
    check(ValueLayout::compile(TypeRef(arena,4),budget,reader)==Status::Ok);
    if(extensibility==AggregateExt::Appendable){
        // 표현을 모르는 native 변환은 중첩 APPENDABLE의 구분 경계를 추정하지 않는다.
        NativeConversionPlan bare;
        check(NativeConversionPlan::make(reader,writer.layout(),budget,bare)==Status::Unsupported && !bare);
    }
    DynamicTypeSupport::ReceivePlan receive;
    check(DynamicTypeSupport::ReceivePlan::bind(writer.layout(),reader,options,budget,receive)==Status::Ok);
    // 실패한 재바인딩은 기존 진화 계획을 변경하지 않는다. 아래 decode가 그 계획을 사용한다.
    auto denied_rx=options;
    denied_rx.rx.reset();
    check(DynamicTypeSupport::ReceivePlan::bind(writer.layout(),reader,denied_rx,budget,receive)==Status::Unsupported);
    auto invalid_map=options;
    invalid_map.rx_map=static_cast<dds::cdr::Xcdr2MapProfile>(99);
    check(DynamicTypeSupport::ReceivePlan::bind(writer.layout(),reader,invalid_map,budget,receive)==Status::InvalidArgument);
    NativeData input,output;
    check(writer.create_sample(budget,input)==Status::Ok);
    check(NativeData::create(reader,{},options.limits,budget,output)==Status::Ok);
    if(optional){
        check(input.ensure_optional(member(2),budget)==Status::Ok);
        check(output.ensure_optional(member(2),budget)==Status::Ok);
    }
    check(input.write(nested(2,7),{Kind::Int32,std::int64_t{17}},budget)==Status::Ok);
    check(input.write(nested(2,8),{Kind::Int32,std::int64_t{28}},budget)==Status::Ok);
    check(output.write(nested(2,7),{Kind::Int32,std::int64_t{39}},budget)==Status::Ok);
    std::vector<std::uint8_t> wire;
    check(writer.serialize(input,budget,wire)==Status::Ok && !wire.empty());
    const auto read_value=[&](MemberId id){
        ValueInput value{};
        check(output.read(nested(2,id),value,budget)==Status::Ok);
        return std::get<std::int64_t>(value.scalar);
    };
    DataStorageUsage before_rx{},after_failure{};
    check(output.storage_usage(before_rx)==Status::Ok);
    check(receive.decode_exact({wire.data(),wire.size()-1},output,budget)==Status::Malformed);
    check(output.storage_usage(after_failure)==Status::Ok);
    check(after_failure.charged_bytes==before_rx.charged_bytes &&
          after_failure.peak_charged_bytes>before_rx.charged_bytes);
    check(read_value(7)==39 && read_value(8)==0);
    check(receive.decode_exact({wire.data(),wire.size()},output,budget)==Status::Ok);
    check(read_value(7)==17 && read_value(8)==28);
    if(optional){
        // 부재 수신 후 present를 다시 받으면 reader owner가 새 자식을 만든다.
        NativeData absent;
        check(writer.create_sample(budget,absent)==Status::Ok);
        std::vector<std::uint8_t> empty_child;
        check(writer.serialize(absent,budget,empty_child)==Status::Ok);
        check(receive.decode_exact({empty_child.data(),empty_child.size()},output,budget)==Status::Ok);
        bool present=true;
        check(output.optional_present(member(2),present,budget)==Status::Ok && !present);
        check(receive.decode_exact({wire.data(),wire.size()},output,budget)==Status::Ok);
        check(output.optional_present(member(2),present,budget)==Status::Ok && present);
        check(read_value(7)==17 && read_value(8)==28);
    }
}
// AR-P0-02: writer에 선언되지 않은 reader-only optional도 수신 후 부재다.
static void exact_receive_reader_only_optional_structure(){
    TypeArenaBuilder b({{4,5},1000});
    for(unsigned i=0;i<4;++i)b.reserve_node();
    b.define_node(0,PrimitiveSpec{Kind::Int32});
    b.define_node(1,StructSpec{"Child",AggregateExt::Final,{},{{7,"value",0}}});
    b.define_node(2,StructSpec{"Writer",AggregateExt::Mutable,{},{{1,"shared",0}}});
    b.define_node(3,StructSpec{"Reader",AggregateExt::Mutable,{},{{1,"shared",0},{2,"child",1,false,true}}});
    const auto arena=b.freeze();
    OperationBudget budget({200000,200000,64,8*1024*1024});
    const BarePrimitiveProfile p{dds::cdr::Endianness::LITTLE,65536,100,dds::cdr::CdrVersion::XCDR2};
    const DynamicSupportOptions options{p,p,{4,0,0,65536},true};
    DynamicTypeSupport writer;
    check(DynamicTypeSupport::create(TypeRef(arena,2),options,budget,writer)==Status::Ok);
    ValueLayout reader;
    check(ValueLayout::compile(TypeRef(arena,3),budget,reader)==Status::Ok);
    DynamicTypeSupport::ReceivePlan receive;
    check(DynamicTypeSupport::ReceivePlan::bind(writer.layout(),reader,options,budget,receive)==Status::Ok);

    NativeData input,output;
    check(writer.create_sample(budget,input)==Status::Ok);
    check(NativeData::create(reader,{},options.limits,budget,output)==Status::Ok);
    check(input.write(member(1),{Kind::Int32,std::int64_t{17}},budget)==Status::Ok);
    check(output.ensure_optional(member(2),budget)==Status::Ok);
    check(output.write(nested(2,7),{Kind::Int32,std::int64_t{39}},budget)==Status::Ok);
    std::vector<std::uint8_t> wire;
    check(writer.serialize(input,budget,wire)==Status::Ok && !wire.empty());
    bool present=false;
    check(receive.decode_exact({wire.data(),wire.size()-1},output,budget)==Status::Malformed);
    check(output.optional_present(member(2),present,budget)==Status::Ok && present);
    check(receive.decode_exact({wire.data(),wire.size()},output,budget)==Status::Ok);
    ValueInput value{};
    check(output.read(member(1),value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==17);
    check(output.optional_present(member(2),present,budget)==Status::Ok && !present);
}
// AR-P0-02: reader에 없는 중첩 필드라도 RX는 writer payload 전체를 검증한다.
static void exact_receive_nested_writer_extra(){
    for(bool must_understand:{false,true}){
        TypeArenaBuilder b({{5,8},1000});
        for(unsigned i=0;i<5;++i)b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});
        b.define_node(1,StructSpec{"WriterChild",AggregateExt::Mutable,{},
            {{7,"shared",0},{8,"extra",0,false,false,must_understand}}});
        b.define_node(2,StructSpec{"ReaderChild",AggregateExt::Mutable,{},{{7,"shared",0}}});
        b.define_node(3,StructSpec{"Writer",AggregateExt::Final,{},{{2,"child",1}}});
        b.define_node(4,StructSpec{"Reader",AggregateExt::Final,{},{{2,"child",2}}});
        const auto arena=b.freeze();
        OperationBudget budget({200000,200000,64,8*1024*1024});
        const BarePrimitiveProfile p{dds::cdr::Endianness::LITTLE,65536,100,dds::cdr::CdrVersion::XCDR2};
        const DynamicSupportOptions options{p,p,{4,0,0,65536},true};
        DynamicTypeSupport writer;
        check(DynamicTypeSupport::create(TypeRef(arena,3),options,budget,writer)==Status::Ok);
        ValueLayout reader;
        check(ValueLayout::compile(TypeRef(arena,4),budget,reader)==Status::Ok);
        NativeConversionPlan native;
        check(NativeConversionPlan::make(reader,writer.layout(),budget,native)==Status::Unsupported && !native);
        DynamicTypeSupport::ReceivePlan receive;
        const auto bind=DynamicTypeSupport::ReceivePlan::bind(writer.layout(),reader,options,budget,receive);
        if(must_understand){
            check(bind==Status::Unsupported);
            continue;
        }
        check(bind==Status::Ok);

        NativeData input,output;
        check(writer.create_sample(budget,input)==Status::Ok);
        check(NativeData::create(reader,{},options.limits,budget,output)==Status::Ok);
        check(input.write(nested(2,7),{Kind::Int32,std::int64_t{17}},budget)==Status::Ok);
        check(input.write(nested(2,8),{Kind::Int32,std::int64_t{28}},budget)==Status::Ok);
        check(output.write(nested(2,7),{Kind::Int32,std::int64_t{39}},budget)==Status::Ok);
        std::vector<std::uint8_t> wire;
        check(writer.serialize(input,budget,wire)==Status::Ok && !wire.empty());
        check(receive.decode_exact({wire.data(),wire.size()-1},output,budget)==Status::Malformed);
        ValueInput value{};
        check(output.read(nested(2,7),value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==39);
        check(receive.decode_exact({wire.data(),wire.size()},output,budget)==Status::Ok);
        check(output.read(nested(2,7),value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==17);
    }
}
// AR-P0-02: 필수 자식 안에서 optional 기본형 값과 부재를 구분한다.
static void exact_receive_nested_optional_scalar(){
    TypeArenaBuilder b({{5,8},1000});
    for(unsigned i=0;i<5;++i)b.reserve_node();
    b.define_node(0,PrimitiveSpec{Kind::Int32});
    b.define_node(1,StructSpec{"WriterChild",AggregateExt::Mutable,{},{{7,"value",0,false,true},{8,"shared",0}}});
    b.define_node(2,StructSpec{"ReaderChild",AggregateExt::Mutable,{},{{8,"shared",0},{7,"value",0,false,true}}});
    b.define_node(3,StructSpec{"Writer",AggregateExt::Final,{},{{2,"child",1}}});
    b.define_node(4,StructSpec{"Reader",AggregateExt::Final,{},{{2,"child",2}}});
    const auto arena=b.freeze();
    OperationBudget budget({200000,200000,64,8*1024*1024});
    const BarePrimitiveProfile p{dds::cdr::Endianness::LITTLE,65536,100,dds::cdr::CdrVersion::XCDR2};
    const DynamicSupportOptions options{p,p,{4,0,0,65536},true};
    DynamicTypeSupport writer;
    check(DynamicTypeSupport::create(TypeRef(arena,3),options,budget,writer)==Status::Ok);
    ValueLayout reader;
    check(ValueLayout::compile(TypeRef(arena,4),budget,reader)==Status::Ok);
    DynamicTypeSupport::ReceivePlan receive;
    check(DynamicTypeSupport::ReceivePlan::bind(writer.layout(),reader,options,budget,receive)==Status::Ok);
    NativeData input,output;
    check(writer.create_sample(budget,input)==Status::Ok);
    check(NativeData::create(reader,{},options.limits,budget,output)==Status::Ok);
    const auto path=nested(2,7);
    check(input.write(nested(2,8),{Kind::Int32,std::int64_t{17}},budget)==Status::Ok);
    check(output.write(path,{Kind::Int32,std::int64_t{39}},budget)==Status::Ok);
    std::vector<std::uint8_t> wire;
    check(writer.serialize(input,budget,wire)==Status::Ok && !wire.empty());
    bool present=false;
    check(receive.decode_exact({wire.data(),wire.size()-1},output,budget)==Status::Malformed);
    check(output.optional_present(path,present,budget)==Status::Ok && present);
    check(receive.decode_exact({wire.data(),wire.size()},output,budget)==Status::Ok);
    check(output.optional_present(path,present,budget)==Status::Ok && !present);
    ValueInput value{};
    check(output.read(nested(2,8),value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==17);
    check(input.write(path,{Kind::Int32,std::int64_t{28}},budget)==Status::Ok);
    check(writer.serialize(input,budget,wire)==Status::Ok);
    check(receive.decode_exact({wire.data(),wire.size()},output,budget)==Status::Ok);
    check(output.optional_present(path,present,budget)==Status::Ok && present);
    check(output.read(path,value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==28);
}
// AR-P0-02: writer 선언에 없는 optional 기본형은 자식 인스턴스 안에서 지운다.
static void exact_receive_nested_reader_only_scalar(){
    TypeArenaBuilder b({{5,8},1000});
    for(unsigned i=0;i<5;++i)b.reserve_node();
    b.define_node(0,PrimitiveSpec{Kind::Int32});
    b.define_node(1,StructSpec{"WriterChild",AggregateExt::Mutable,{},{{7,"shared",0}}});
    b.define_node(2,StructSpec{"ReaderChild",AggregateExt::Mutable,{},{{7,"shared",0},{8,"value",0,false,true}}});
    b.define_node(3,StructSpec{"Writer",AggregateExt::Final,{},{{2,"child",1}}});
    b.define_node(4,StructSpec{"Reader",AggregateExt::Final,{},{{2,"child",2}}});
    const auto arena=b.freeze();
    OperationBudget budget({200000,200000,64,8*1024*1024});
    const BarePrimitiveProfile p{dds::cdr::Endianness::LITTLE,65536,100,dds::cdr::CdrVersion::XCDR2};
    const DynamicSupportOptions options{p,p,{4,0,0,65536},true};
    DynamicTypeSupport writer;
    check(DynamicTypeSupport::create(TypeRef(arena,3),options,budget,writer)==Status::Ok);
    ValueLayout reader;
    check(ValueLayout::compile(TypeRef(arena,4),budget,reader)==Status::Ok);
    NativeConversionPlan native;
    check(NativeConversionPlan::make(reader,writer.layout(),budget,native)==Status::Unsupported && !native);
    DynamicTypeSupport::ReceivePlan receive;
    check(DynamicTypeSupport::ReceivePlan::bind(writer.layout(),reader,options,budget,receive)==Status::Ok);

    NativeData input,output;
    check(writer.create_sample(budget,input)==Status::Ok);
    check(NativeData::create(reader,{},options.limits,budget,output)==Status::Ok);
    const auto shared=nested(2,7),extra=nested(2,8);
    check(input.write(shared,{Kind::Int32,std::int64_t{17}},budget)==Status::Ok);
    check(output.write(extra,{Kind::Int32,std::int64_t{39}},budget)==Status::Ok);
    std::vector<std::uint8_t> wire;
    check(writer.serialize(input,budget,wire)==Status::Ok && !wire.empty());
    bool present=false;
    check(receive.decode_exact({wire.data(),wire.size()-1},output,budget)==Status::Malformed);
    check(output.optional_present(extra,present,budget)==Status::Ok && present);
    check(receive.decode_exact({wire.data(),wire.size()},output,budget)==Status::Ok);
    check(output.optional_present(extra,present,budget)==Status::Ok && !present);
    ValueInput value{};
    check(output.read(shared,value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==17);
}
// AR-P0-02: 중첩 문자열의 길이 정책과 USE_DEFAULT의 optional 부재를 검증한다.
static void exact_receive_nested_text(bool deep=false){
    struct Case {std::uint32_t bound;TryConstruct policy;bool optional;};
    const Case cases[]{{8,TryConstruct::Discard,false},{2,TryConstruct::Discard,false},
        {2,TryConstruct::Trim,false},{2,TryConstruct::UseDefault,false},{2,TryConstruct::UseDefault,true}};
    for(auto kind:{Kind::String8,Kind::String16})
    for(const auto& [bound,policy,optional]:cases){
        TypeArenaBuilder b({{8,10},1000});
        for(unsigned i=0;i<8;++i)b.reserve_node();
        b.define_node(0,StringSpec{kind,4});
        b.define_node(1,StringSpec{kind,bound});
        b.define_node(2,StructSpec{"WriterChild",AggregateExt::Mutable,{},{{7,"text",0,false,optional}}});
        b.define_node(3,StructSpec{"ReaderChild",AggregateExt::Mutable,{},
            {{7,"text",1,false,optional,false,false,policy}}});
        b.define_node(6,StructSpec{"WriterMiddle",AggregateExt::Mutable,{},{{6,"inner",2}}});
        b.define_node(7,StructSpec{"ReaderMiddle",AggregateExt::Mutable,{},{{6,"inner",3}}});
        b.define_node(4,StructSpec{"Writer",AggregateExt::Final,{},{{2,"child",deep?6u:2u}}});
        b.define_node(5,StructSpec{"Reader",AggregateExt::Final,{},{{2,"child",deep?7u:3u}}});
        const auto arena=b.freeze();
        OperationBudget budget({200000,200000,64,8*1024*1024});
        const BarePrimitiveProfile p{dds::cdr::Endianness::LITTLE,65536,100,dds::cdr::CdrVersion::XCDR2};
        const DynamicSupportOptions options{p,p,{4,0,0,65536},true};
        DynamicTypeSupport writer;
        check(DynamicTypeSupport::create(TypeRef(arena,4),options,budget,writer)==Status::Ok);
        ValueLayout reader;
        check(ValueLayout::compile(TypeRef(arena,5),budget,reader)==Status::Ok);
        DynamicTypeSupport::ReceivePlan receive;
        check(DynamicTypeSupport::ReceivePlan::bind(writer.layout(),reader,options,budget,receive)==Status::Ok);
        NativeData input,output;
        check(writer.create_sample(budget,input)==Status::Ok);
        check(NativeData::create(reader,{},options.limits,budget,output)==Status::Ok);
        const auto path=deep?ValueSelector{{MemberSelector{2},MemberSelector{6},MemberSelector{7}}}:nested(2,7);
        const ValueInput source{kind,kind==Kind::String8?ScalarValue{std::string("A\xc2\xb5" "Z")}:
            ScalarValue{std::u16string(u"A\U0001F642Z")}};
        const ValueInput previous{kind,kind==Kind::String8?ScalarValue{std::string("Q")}:
            ScalarValue{std::u16string(u"Q")}};
        check(input.write(path,source,budget)==Status::Ok);
        check(output.write(path,previous,budget)==Status::Ok);
        std::vector<std::uint8_t> wire;
        check(writer.serialize(input,budget,wire)==Status::Ok);
        const bool discard=bound==2u && policy==TryConstruct::Discard;
        const auto status=receive.decode_exact({wire.data(),wire.size()},output,budget);
        check(status==(discard?Status::LimitExceeded:Status::Ok));
        if(optional){
            bool present=true;
            check(output.optional_present(path,present,budget)==Status::Ok && !present);
            continue;
        }
        ValueInput value{};
        check(output.read(path,value,budget)==Status::Ok && value.kind==kind);
        if(kind==Kind::String8){
            auto expected=std::get<std::string>(source.scalar);
            if(policy==TryConstruct::UseDefault)expected.clear();
            else if(bound==2u)expected=discard?"Q":"A";
            check(std::get<std::string>(value.scalar)==expected);
        }else{
            auto expected=std::get<std::u16string>(source.scalar);
            if(policy==TryConstruct::UseDefault)expected.clear();
            else if(bound==2u)expected=discard?u"Q":u"A";
            check(std::get<std::u16string>(value.scalar)==expected);
        }
    }
}
static void mixed_scalar_receive(){
    struct Reading {std::uint8_t tag;double time;float voltage;std::int16_t count;bool valid;};
    using Codec=StaticFinalStructCodec<Reading,StaticField<1,&Reading::tag>,StaticField<2,&Reading::time>,
        StaticField<3,&Reading::voltage>,StaticField<4,&Reading::count>,StaticField<5,&Reading::valid>>;
    const Reading sample{254,1024.125,-1.25f,-123,true};
    for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2}){
        for(auto endian:{dds::cdr::Endianness::LITTLE,dds::cdr::Endianness::BIG}){
            StaticScalarProfile p{version,endian,64};
            OperationBudget work({10000,10000,16,65536});
            std::vector<std::uint8_t> bytes;
            check(Codec::encode_atomic(sample,p,work,bytes)==Status::Ok);
            const auto n=bytes.size();
            check(n==(version==dds::cdr::CdrVersion::XCDR1?23u:19u));
            bytes.insert(bytes.begin(),0);
            Reading value{};
            check(Codec::decode_bare_exact({bytes.data()+1,n},p,value,work)==Status::Ok);
            check(value.tag==254 && value.time==sample.time && value.voltage==sample.voltage &&
                  value.count==-123 && value.valid);
            value.tag=9;
            bytes.back()=2;
            check(Codec::decode_bare_exact({bytes.data()+1,n},p,value,work)==Status::Malformed);
            check(Codec::decode_bare_exact({bytes.data()+1,n-1},p,value,work)==Status::Malformed);
            check(value.tag==9 && value.valid);
        }
    }
}

static void fixed_scalar_wire_equivalence(){
    struct Sample {std::int32_t id;std::int64_t ticks;bool active;};
    using Codec=StaticFinalStructCodec<Sample,StaticField<1,&Sample::id>,
        StaticField<2,&Sample::ticks>,StaticField<3,&Sample::active>>;
    using Version=dds::cdr::CdrVersion;
    for(auto version:{Version::XCDR1,Version::XCDR2}){
        for(auto order:{dds::cdr::Endianness::BIG,dds::cdr::Endianness::LITTLE}){
            const std::size_t n=version==Version::XCDR1?17:13;
            StaticScalarProfile p{version,order,n};
            Codec::ReusableEncoder writer(p);
            std::vector<std::uint8_t> cached(n,0xff),fresh;
            const bool little=order==dds::cdr::Endianness::LITTLE;
            for(int i=0;i<4096;++i){
                const Sample sample{i*17231-30000000,12345678912345LL*i-24000000000000000LL,(i&1)!=0};
                std::vector<std::uint8_t> expected(n,0);
                const auto put=[&](std::size_t start,unsigned width,std::uint64_t bits){
                    for(unsigned j=0;j<width;++j)
                        expected[start+(little?j:width-1-j)]=static_cast<std::uint8_t>(bits>>(8*j));
                };
                put(0,4,static_cast<std::uint32_t>(sample.id));
                put(n-9,8,static_cast<std::uint64_t>(sample.ticks));
                expected.back()=sample.active?1:0;
                std::fill(cached.begin(),cached.end(),std::uint8_t{0xff});
                OperationBudget a({6,6,1,n}),b({6,6,1,n});
                check(Codec::encode_atomic(sample,p,a,fresh)==Status::Ok && fresh==expected);
                check(writer.encode_atomic(sample,b,cached)==Status::Ok && cached==expected);
                for(auto left:{a.remaining(),b.remaining()})
                    check(!left.steps && !left.items && !left.bytes && left.depth==1);
                OperationBudget work({100,100,8,4096});
                Sample out{};
                check(Codec::decode_bare_exact({cached.data(),n},p,out,work)==Status::Ok);
                check(out.id==sample.id && out.ticks==sample.ticks && out.active==sample.active);
            }
        }
    }
}

static void fixed_scalar_extent_contract(){
    fixed_scalar_wire_equivalence();
    mixed_scalar_receive();
    struct Sample {std::int32_t id;std::int64_t ticks;bool active;};
    using Codec=StaticFinalStructCodec<Sample,StaticField<1,&Sample::id>,
        StaticField<2,&Sample::ticks>,StaticField<3,&Sample::active>>;
    using Version=dds::cdr::CdrVersion;
    const Sample sample{7,10000000007LL,true};
    for(auto version:{Version::XCDR2,Version::XCDR1,Version::XCDR2}){
        for(auto order:{dds::cdr::Endianness::BIG,dds::cdr::Endianness::LITTLE}){
            const std::size_t n=version==Version::XCDR1?17:13;
            StaticScalarProfile p{version,order,n-1};
            std::size_t measured=99;
            OperationBudget small({3,3,1,0});
            check(Codec::size(sample,p,small,measured)==Status::LimitExceeded && measured==99);
            check(!small.remaining().steps && !small.remaining().items && small.remaining().depth==1);
            p.max_bytes=n;
            OperationBudget exact({3,3,1,0});
            check(Codec::size(sample,p,exact,measured)==Status::Ok && measured==n);
            OperationBudget denied({2,3,1,0});
            check(Codec::size(sample,p,denied,measured)==Status::BudgetExceeded && measured==n);
            std::vector<std::uint8_t> wire{42};
            OperationBudget limited({5,6,1,n});
            check(Codec::encode_atomic(sample,p,limited,wire)==Status::BudgetExceeded &&
                  wire.size()==1 && wire.front()==42);
            OperationBudget work({100,100,8,4096});
            check(Codec::encode_atomic(sample,p,work,wire)==Status::Ok && wire.size()==n);
            Codec::ReusableEncoder writer(p);
            std::vector<std::uint8_t> cached;
            check(writer.encode_atomic(sample,work,cached)==Status::Ok && cached==wire);
            auto* first=cached.data();
            check(writer.encode_atomic(sample,work,cached)==Status::Ok && cached==wire);
            OperationBudget short_work({5,6,1,n});
            check(writer.encode_atomic(sample,short_work,cached)==Status::BudgetExceeded && cached==wire);
            check(writer.encode_atomic(sample,work,cached)==Status::Ok && cached.data()==first && cached==wire);
            Sample out{};
            check(Codec::decode_bare_exact({wire.data(),wire.size()},p,out,work)==Status::Ok &&
                  out.id==sample.id && out.ticks==sample.ticks && out.active);
            wire.back()=2;
            out.id=91;
            check(Codec::decode_bare_exact({wire.data(),wire.size()},p,out,work)==Status::Malformed &&
                  out.id==91);
        }
    }
}

int main(){
    fixed_scalar_extent_contract();
    exact_receive_nested_text();
    exact_receive_nested_text(true);
    exact_receive_nested_reader_only_scalar();
    exact_receive_nested_optional_scalar();
    exact_receive_nested_writer_extra();
    exact_receive_reader_only_optional_structure();
    exact_receive_nested_structure(AggregateExt::Mutable);
    exact_receive_nested_structure(AggregateExt::Appendable);
    exact_receive_nested_structure(AggregateExt::Mutable,true);
    graph_primitive_extent();
    exact_collection_replacement_cost();
    exact_collection_unknown_text();
    map_string_sizing();
    exact_collection_local_field();
    exact_aggregate_replacement_cost();
    exact_union_replacement_cost();
    exact_aggregate_nonserialized();
    TypeArenaBuilder b({{10,18},10000});
    for(unsigned i=0;i<10;++i)b.reserve_node();
    b.define_node(0,PrimitiveSpec{Kind::Boolean});
    b.define_node(1,PrimitiveSpec{Kind::Int64});
    b.define_node(2,StringSpec{Kind::String8,0});
    b.define_node(3,PrimitiveSpec{Kind::UInt16});
    b.define_node(4,ArraySpec{3,{2}});
    b.define_node(5,SequenceSpec{1,10});
    b.define_node(6,StructSpec{"Inner",AggregateExt::Final,{},{{1,"items",5},{2,"flag",0}}});
    b.define_node(7,StructSpec{"Root",AggregateExt::Final,{},{
        {1,"flag",0},{9,"number",1},{5,"name",2},{3,"array",4},{11,"inner",6}}});
    b.define_node(8,StructSpec{"Optional",AggregateExt::Final,{},{{1,"value",1,false,true,false}}});
    b.define_node(9,StructSpec{"Mutable",AggregateExt::Mutable,{},{{1,"value",1}}});
    const auto arena=b.freeze();
    OperationBudget budget({1000000,1000000,64,16*1024*1024});
    for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2})
    for(auto endian:{dds::cdr::Endianness::BIG,dds::cdr::Endianness::LITTLE}){
        const BarePrimitiveProfile p{endian,1024*1024,100,version};
        const DynamicSupportOptions options{p,p,{4,0,2,1024*1024}};
        DynamicTypeSupport support;
        check(DynamicTypeSupport::create(TypeRef(arena,8),options,budget,support)==Status::Unsupported);
        check(DynamicTypeSupport::create(TypeRef(arena,9),options,budget,support)==Status::Unsupported);
        check(DynamicTypeSupport::create(TypeRef(arena,7),options,budget,support)==Status::Ok);
        NativeData src,dst;
        check(support.create_sample(budget,src)==Status::Ok);
        check(support.create_sample(budget,dst)==Status::Ok);
        check(src.write(member(1),{Kind::Boolean,true},budget)==Status::Ok);
        check(src.write(member(9),{Kind::Int64,std::int64_t{-7}},budget)==Status::Ok);
        check(src.write(member(5),{Kind::String8,std::string("abc")},budget)==Status::Ok);
        check(src.write(at(member(3),0),{Kind::UInt16,std::uint64_t{0x1234}},budget)==Status::Ok);
        check(src.write(at(member(3),1),{Kind::UInt16,std::uint64_t{0xabcd}},budget)==Status::Ok);
        const auto seq=nested(11,1);
        check(src.resize(seq,2,budget)==Status::Ok);
        check(src.write(at(seq,0),{Kind::Int64,std::int64_t{11}},budget)==Status::Ok);
        check(src.write(at(seq,1),{Kind::Int64,std::int64_t{-12}},budget)==Status::Ok);
        check(src.write(nested(11,2),{Kind::Boolean,true},budget)==Status::Ok);
        std::vector<std::uint8_t> wire;
        check(support.serialize(src,budget,wire)==Status::Ok);
        std::size_t size=0;check(support.size(src,budget,size)==Status::Ok && size==wire.size());
        // 독립 hand-authored field order fixture with same pinned Core alignment.
        dds::cdr::CdrBuffer expected(version,endian,p.max_bytes);
        const std::int64_t number=-7,items[]{11,-12};
        const std::uint16_t arr[]{0x1234,0xabcd};
        check(dds::cdr::ValueCodec::write_bool(expected,true));
        check(expected.write_scalar(&number,8));
        check(dds::cdr::ValueCodec::write_string(expected,"abc",100));
        check(dds::cdr::ValueCodec::write_primitive_array(expected,arr,2,2));
        check(dds::cdr::ValueCodec::write_primitive_sequence(expected,items,2,8,10));
        check(dds::cdr::ValueCodec::write_bool(expected,true));
        std::vector<std::uint8_t> golden;check(expected.exchange_output(golden) && golden==wire);
        // 같은 객체에서 graph → FINAL → primitive 전환. 실패한 재바인딩은 원래 계획을 보존한다.
        {
            OperationBudget work({1000000,1000000,64,16*1024*1024});
            const auto layout=support.layout();
            constexpr auto map=dds::cdr::Xcdr2MapProfile::XTYPES_1_3_PRINTED;
            WirePlan graph;
            FinalAggregatePlan flat;
            check(WirePlan::compile(layout,p,map,work,graph)==Status::Ok);
            check(FinalAggregatePlan::compile(layout,p,work,flat)==Status::Ok);
            DynamicEncoder encoder;
            DynamicDecoder decoder;
            check(DynamicEncoder::bind(graph,layout,work,encoder)==Status::Ok);
            check(PrimitiveDynamicSupport::bind_decoder(graph,layout,options.rx,map,work,decoder)==Status::Ok);
            OperationBudget none({0,0,0,0});
            check(DynamicEncoder::bind(flat,layout,none,encoder)==Status::BudgetExceeded);
            check(PrimitiveDynamicSupport::bind_decoder(flat,layout,std::nullopt,work,decoder)==Status::Unsupported);
            check(encoder.semantic_ir().same_snapshot(graph.ir()));
            NativeData copy;
            check(support.create_sample(work,copy)==Status::Ok);
            std::size_t used=0;
            check(decoder.decode_bare_prefix({wire.data(),wire.size()},copy,work,used)==Status::Ok && used==wire.size());
            check(DynamicEncoder::bind(flat,layout,work,encoder)==Status::Ok && !encoder.semantic_ir());
            check(PrimitiveDynamicSupport::bind_decoder(flat,layout,options.rx,work,decoder)==Status::Ok);
            check(decoder.decode_bare_prefix({wire.data(),wire.size()},copy,work,used)==Status::Unsupported);
            std::vector<std::uint8_t> result;
            check(encoder.encode_atomic(copy,work,result)==Status::Ok && result==wire);
            ValueLayout scalar;
            check(ValueLayout::compile(TypeRef(arena,0),work,scalar)==Status::Ok);
            PrimitiveWirePlan primitive;
            check(PrimitiveWirePlan::compile(scalar,p,work,primitive)==Status::Ok);
            check(DynamicEncoder::bind(primitive,scalar,work,encoder)==Status::Ok);
            check(PrimitiveDynamicSupport::bind_decoder(primitive,scalar,options.rx,work,decoder)==Status::Ok);
            NativeData flag;
            check(NativeData::create(scalar,{},options.limits,work,flag)==Status::Ok);
            const std::uint8_t one=1;
            check(decoder.decode_exact({&one,1},flag,work)==Status::Ok);
            check(encoder.encode_atomic(flag,work,result)==Status::Ok && result==std::vector<std::uint8_t>{1});
        }
        // 같은 layout의 FINAL과 graph는 각자 독립 예산에서 동일한 본문을 교환한다.
        {
            OperationBudget work({1000000,1000000,64,16*1024*1024});
            auto graph_options=options;
            graph_options.graph=true;
            DynamicTypeSupport graph;
            check(DynamicTypeSupport::create(support.layout(),graph_options,work,graph)==Status::Ok);
            std::size_t measured=0;
            check(graph.size(src,work,measured)==Status::Ok && measured==wire.size());
            NativeData copy;
            check(graph.create_sample(work,copy)==Status::Ok);
            check(graph.deserialize_bare_exact({wire.data(),wire.size()},p,copy,work)==Status::Ok);
            std::vector<std::uint8_t> actual;
            check(graph.serialize(copy,work,actual)==Status::Ok && actual==wire);
            for(const auto* codec:{&support,&graph}){
                OperationBudget denied({0,0,0,0});
                std::vector<std::uint8_t> prior{0xa5};
                check(codec->serialize(src,denied,prior)==Status::BudgetExceeded &&
                      prior==std::vector<std::uint8_t>{0xa5});
            }
        }
        ConstBoundAccess bound;check(dst.bind_read(support.layout(),bound)==Status::Ok);
        auto bad=wire;bad.push_back(0);
        check(support.deserialize_bare_exact({bad.data(),bad.size()},p,dst,budget)==Status::Malformed);
        check(support.deserialize_bare_exact({wire.data(),wire.size()-1},p,dst,budget)==Status::Malformed);
        std::uint64_t root=0;check(bound.root_instance(root)==Status::Ok);
        // RFA-003b: 공통 DAT의 실제 strict descendant collection loan 동안
        // 같은 layout의 exact decode를 거부하고 기존 loan 및 revision을 보존한다.
        LoanLease loan;
        check(dst.loan(member(3),LoanMode::ReadOnly,loan,budget)==Status::Ok);
        ValueInput pinned{};
        check(loan.read(at({},1),pinned,budget)==Status::Ok &&
            std::get<std::uint64_t>(pinned.scalar)==0);
        check(support.deserialize_bare_exact({wire.data(),wire.size()},p,dst,budget)==Status::Precondition);
        check(loan.phase()==LoanPhase::Active);
        check(loan.read(at({},1),pinned,budget)==Status::Ok &&
            std::get<std::uint64_t>(pinned.scalar)==0);
        check(dst.return_loan(loan)==Status::Ok);
        check(bound.root_instance(root)==Status::Ok);
        check(support.deserialize_bare_exact({wire.data(),wire.size()},p,dst,budget)==Status::Ok);
        check(bound.root_instance(root)==Status::Precondition);
        ValueInput value{};check(dst.read(at(seq,1),value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==-12);
        check(dst.read(member(5),value,budget)==Status::Ok && std::get<std::string>(value.scalar)=="abc");
        check(dst.read(nested(11,2),value,budget)==Status::Ok && std::get<bool>(value.scalar));
    }
    // Graph TX: 동일 FINAL fixture를 기존 flat 경로와 비교하고
    // nonprimitive sequence<string> DHEADER를 Core golden과 대조.
    {
        OperationBudget gb({1000000,1000000,64,16*1024*1024});
        TypeArenaBuilder builder({{2,2},1000});
        builder.reserve_node();builder.reserve_node();
        builder.define_node(0,StringSpec{Kind::String8,8});
        builder.define_node(1,SequenceSpec{0,4});
        auto a=builder.freeze();ValueLayout l;
        check(ValueLayout::compile(TypeRef(a,1),gb,l)==Status::Ok);
        BarePrimitiveProfile profile{dds::cdr::Endianness::LITTLE,1024,4,dds::cdr::CdrVersion::XCDR2};
        WirePlan plan;check(WirePlan::compile(l,profile,dds::cdr::Xcdr2MapProfile::XTYPES_1_3_PRINTED,gb,plan)==Status::Ok);
        DynamicEncoder encoder;check(DynamicEncoder::bind(plan,l,gb,encoder)==Status::Ok);
        NativeData sample;
        check(NativeData::create(l,{{at({},0),{Kind::String8,std::string("abc")}}},{4,0,0,1024*1024},gb,sample)==Status::Ok);
        std::vector<std::uint8_t> bytes;
        check(encoder.encode_atomic(sample,gb,bytes)==Status::Ok);
        // DHEADER=12, count=1, string length=4, abc + NUL.
        check(bytes==std::vector<std::uint8_t>({12,0,0,0,1,0,0,0,4,0,0,0,97,98,99,0}));
        DynamicTypeSupport graph_support;
        DynamicSupportOptions opts{profile,profile,{4,0,0,1024*1024},true};
        check(DynamicTypeSupport::create(l,opts,gb,graph_support)==Status::Ok);
        NativeData target;check(graph_support.create_sample(gb,target)==Status::Ok);
        check(graph_support.deserialize_bare_exact({bytes.data(),bytes.size()},profile,target,gb)==Status::Ok);
        ValueInput value{};check(target.read(at({},0),value,gb)==Status::Ok && std::get<std::string>(value.scalar)=="abc");
        auto malformed=bytes;malformed[4]=5;
        check(graph_support.deserialize_bare_exact({malformed.data(),malformed.size()},profile,target,gb)!=Status::Ok);
        check(target.read(at({},0),value,gb)==Status::Ok && std::get<std::string>(value.scalar)=="abc");
    }
    // 선언 bound로 채운 복합 sequence의 최대와 실제 wire 크기를 비교한다.
    {
        TypeArenaBuilder sb({{2,2},1000});sb.reserve_node();sb.reserve_node();
        sb.define_node(0,StringSpec{Kind::String8,8});
        sb.define_node(1,SequenceSpec{0,4});
        const auto sa=sb.freeze();
        for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2}){
            OperationBudget gb({100000,100000,64,1024*1024});
            // The profile also bounds each string's code units.
            BarePrimitiveProfile p{dds::cdr::Endianness::LITTLE,1024,8,version};
            DynamicTypeSupport support;
            check(DynamicTypeSupport::create(TypeRef(sa,1),{p,p,{4,0,0,65536},true},gb,support)==Status::Ok);
            NativeData sample;check(support.create_sample(gb,sample)==Status::Ok);
            check(sample.resize({},4,gb)==Status::Ok);
            for(std::uint64_t i=0;i<4;++i)
                check(sample.write(at({},i),{Kind::String8,std::string("abcdefgh")},gb)==Status::Ok);
            std::vector<std::uint8_t> bytes;
            check(support.serialize(sample,gb,bytes)==Status::Ok);
            GraphSizeBound max;check(support.maximum_size(gb,max)==Status::Ok);
            const auto expected=version==dds::cdr::CdrVersion::XCDR1?65u:69u;
            check(max.knowledge==GraphSizeBound::Knowledge::Exact && max.bytes==expected && bytes.size()==expected);
            p.max_elements=1;p.max_bytes=32;
            DynamicTypeSupport capped;
            check(DynamicTypeSupport::create(TypeRef(sa,1),{p,p,{4,0,0,65536},true},gb,capped)==Status::Ok);
            check(capped.maximum_size(gb,max)==Status::Ok &&
                max.knowledge==GraphSizeBound::Knowledge::Exact && max.bytes==expected);
        }
    }
    // APPENDABLE: XCDR1은 PLAIN, XCDR2는 DHEADER.
    {
        TypeArenaBuilder recordBuilder({{2,2},1000});recordBuilder.reserve_node();recordBuilder.reserve_node();
        recordBuilder.define_node(0,PrimitiveSpec{Kind::Int32});
        recordBuilder.define_node(1,StructSpec{"Append",AggregateExt::Appendable,{},{{1,"value",0}}});
        const auto a=recordBuilder.freeze();
        for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2}) {
            OperationBudget ab({100000,100000,64,1024*1024});
            const BarePrimitiveProfile p{dds::cdr::Endianness::LITTLE,1024,32,version};
            DynamicTypeSupport support;
            check(DynamicTypeSupport::create(TypeRef(a,1),{p,p,{4,0,0,65536},true},ab,support)==Status::Ok);
            NativeData src,dst;
            check(support.create_sample(ab,src)==Status::Ok && support.create_sample(ab,dst)==Status::Ok);
            check(src.write(member(1),{Kind::Int32,std::int64_t{42}},ab)==Status::Ok);
            std::vector<std::uint8_t> bytes;
            check(support.serialize(src,ab,bytes)==Status::Ok);
            const std::vector<std::uint8_t> expected=version==dds::cdr::CdrVersion::XCDR1?
                std::vector<std::uint8_t>{42,0,0,0}:std::vector<std::uint8_t>{4,0,0,0,42,0,0,0};
            check(bytes==expected);
            check(support.deserialize_bare_exact({bytes.data(),bytes.size()},p,dst,ab)==Status::Ok);
            if(version==dds::cdr::CdrVersion::XCDR2) {
                auto bad=bytes;bad[0]=5;bad.push_back(0);
                check(support.deserialize_bare_exact({bad.data(),bad.size()},p,dst,ab)==Status::Malformed);
            }
            ValueInput v{};check(dst.read(member(1),v,ab)==Status::Ok && std::get<std::int64_t>(v.scalar)==42);
        }
    }
    // Optional absent/present 왕복과 기존 target optional 제거.
    for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2}) {
        OperationBudget ob({100000,100000,64,1024*1024});
        BarePrimitiveProfile p{dds::cdr::Endianness::LITTLE,1024,32,version};
        DynamicTypeSupport support;
        check(DynamicTypeSupport::create(TypeRef(arena,8),{p,p,{4,0,0,65536},true},ob,support)==Status::Ok);
        NativeData src,dst;check(support.create_sample(ob,src)==Status::Ok && support.create_sample(ob,dst)==Status::Ok);
        check(dst.write(member(1),{Kind::Int64,std::int64_t{71}},ob)==Status::Ok);
        std::vector<std::uint8_t> absent,present;
        std::size_t measured=0;
        check(support.size(src,ob,measured)==Status::Ok);
        check(support.serialize(src,ob,absent)==Status::Ok && measured==absent.size());
        check(measured==(version==dds::cdr::CdrVersion::XCDR1?4u:1u));
        check(support.deserialize_bare_exact({absent.data(),absent.size()},p,dst,ob)==Status::Ok);
        bool has=true;check(dst.optional_present(member(1),has,ob)==Status::Ok && !has);
        check(src.write(member(1),{Kind::Int64,std::int64_t{19}},ob)==Status::Ok);
        check(support.size(src,ob,measured)==Status::Ok);
        check(support.serialize(src,ob,present)==Status::Ok && measured==present.size());
        // XCDR1: 로컬 원점 parameter header. XCDR2: presence + 4-byte 정렬.
        GraphSizeBound maximum;
        check(support.maximum_size(ob,maximum)==Status::Ok &&
            maximum.knowledge==GraphSizeBound::Knowledge::Exact && maximum.bytes==12 &&
            maximum.bytes==present.size() && absent.size()<present.size());
        check(support.deserialize_bare_exact({present.data(),present.size()},p,dst,ob)==Status::Ok);
        ValueInput v{};check(dst.read(member(1),v,ob)==Status::Ok && std::get<std::int64_t>(v.scalar)==19);
        check(support.deserialize_bare_exact({present.data(),present.size()-1},p,dst,ob)==Status::Malformed);
        check(dst.read(member(1),v,ob)==Status::Ok && std::get<std::int64_t>(v.scalar)==19);
    }
    // MUTABLE required/optional omission, LC compact 및 XCDR1 sentinel.
    {
        TypeArenaBuilder recordBuilder({{2,3},1000});recordBuilder.reserve_node();recordBuilder.reserve_node();
        recordBuilder.define_node(0,PrimitiveSpec{Kind::Int32});
        recordBuilder.define_node(1,StructSpec{"MutableGraph",AggregateExt::Mutable,{},{{1,"value",0},{2,"optional",0,false,true,false}}});
        const auto a=recordBuilder.freeze();
        for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2}) {
            OperationBudget mb({100000,100000,64,1024*1024});
            BarePrimitiveProfile p{dds::cdr::Endianness::LITTLE,1024,32,version};
            DynamicTypeSupport support;
            check(DynamicTypeSupport::create(TypeRef(a,1),{p,p,{4,0,0,65536},true},mb,support)==Status::Ok);
            NativeData src,dst;
            check(support.create_sample(mb,src)==Status::Ok && support.create_sample(mb,dst)==Status::Ok);
            check(src.write(member(1),{Kind::Int32,std::int64_t{7}},mb)==Status::Ok);
            check(dst.write(member(2),{Kind::Int32,std::int64_t{9}},mb)==Status::Ok);
            std::vector<std::uint8_t> bytes;
            check(support.serialize(src,mb,bytes)==Status::Ok);
            std::size_t measured=0;check(support.size(src,mb,measured)==Status::Ok && measured==bytes.size());
            if(version==dds::cdr::CdrVersion::XCDR2)
                check(bytes==std::vector<std::uint8_t>({8,0,0,0,1,0,0,0x20,7,0,0,0}));
            check(support.deserialize_bare_exact({bytes.data(),bytes.size()},p,dst,mb)==Status::Ok);
            bool present=true;check(dst.optional_present(member(2),present,mb)==Status::Ok && !present);
            check(support.deserialize_bare_exact({bytes.data(),bytes.size()-1},p,dst,mb)==Status::Malformed);
            ValueInput v{};check(dst.read(member(1),v,mb)==Status::Ok && std::get<std::int64_t>(v.scalar)==7);
            const auto omitted=bytes.size();
            check(src.write(member(2),{Kind::Int32,std::int64_t{9}},mb)==Status::Ok);
            check(support.serialize(src,mb,bytes)==Status::Ok);
            GraphSizeBound maximum;
            check(support.maximum_size(mb,maximum)==Status::Ok &&
                maximum.knowledge==GraphSizeBound::Knowledge::Exact && maximum.bytes==20 &&
                maximum.bytes==bytes.size() && omitted<bytes.size());
        }
    }
    // Union의 선택 branch/no-match 및 명시 discriminator ID0 정책.
    for(auto ext:{AggregateExt::Final,AggregateExt::Appendable,AggregateExt::Mutable}) {
        TypeArenaBuilder ub({{3,4},1000});
        for(unsigned i=0;i<3;++i) ub.reserve_node();
        ub.define_node(0,PrimitiveSpec{Kind::Int32});ub.define_node(1,StringSpec{Kind::String8,8});
        UnionSpec u{"WireUnion",ext,0,{{1,"number",0,{{std::int64_t{0}}}},
            {2,"text",1,{{std::int64_t{1}}}}}};
        u.id_policy=UnionIdPolicy::ReserveZero;
        ub.define_node(2,std::move(u));auto a=ub.freeze();
        for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2}) {
            OperationBudget gb({100000,100000,64,1024*1024});
            BarePrimitiveProfile p{dds::cdr::Endianness::BIG,1024,32,version};
            DynamicTypeSupport support;
            check(DynamicTypeSupport::create(TypeRef(a,2),{p,p,{8,0,0,65536},true},gb,support)==Status::Ok);
            NativeData src,dst;
            check(support.create_sample(gb,src)==Status::Ok && support.create_sample(gb,dst)==Status::Ok);
            check(src.write_union_branch({},2,{Kind::Int32,std::int64_t{1}},{Kind::String8,std::string("abc")},gb)==Status::Ok);
            std::vector<std::uint8_t> wire;
            check(support.serialize(src,gb,wire)==Status::Ok);
            check(support.deserialize_bare_exact({wire.data(),wire.size()},p,dst,gb)==Status::Ok);
            ValueInput v{};check(dst.read(member(2),v,gb)==Status::Ok && std::get<std::string>(v.scalar)=="abc");
            check(src.write_union_branch({},2,{Kind::Int32,std::int64_t{1}},
                {Kind::String8,std::string("abcdefgh")},gb)==Status::Ok);
            check(support.serialize(src,gb,wire)==Status::Ok);
            const bool v1=version==dds::cdr::CdrVersion::XCDR1;
            const auto expected=ext==AggregateExt::Mutable?(v1?40u:33u):
                (ext==AggregateExt::Appendable&&!v1?21u:17u);
            GraphSizeBound maximum;
            check(support.maximum_size(gb,maximum)==Status::Ok &&
                maximum.knowledge==GraphSizeBound::Knowledge::Exact && maximum.bytes==expected &&
                maximum.bytes==wire.size());
            check(src.select_union({},{Kind::Int32,std::int64_t{9}},gb)==Status::Ok);
            check(support.serialize(src,gb,wire)==Status::Ok && wire.size()<maximum.bytes);
            check(support.deserialize_bare_exact({wire.data(),wire.size()},p,dst,gb)==Status::Ok);
            std::optional<MemberId> active;check(dst.union_active_member({},active,gb)==Status::Ok && !active);
        }
    }
    // 명시 Boolean 라벨이 domain을 덮으면 default-only의 unbounded 값은 제외한다.
    {
        TypeArenaBuilder ub({{3,4},1000});
        for(unsigned i=0;i<3;++i)ub.reserve_node();
        ub.define_node(0,PrimitiveSpec{Kind::Boolean});ub.define_node(1,StringSpec{Kind::String8,0});
        ub.define_node(2,UnionSpec{"Covered",AggregateExt::Final,0,{
            {1,"small",0,{{std::uint64_t{0},std::uint64_t{1}},false}},
            {2,"unreachable",1,{{},true}}}});
        const auto a=ub.freeze();
        OperationBudget gb({100000,100000,64,1024*1024});
        BarePrimitiveProfile p{dds::cdr::Endianness::LITTLE,1024,32,dds::cdr::CdrVersion::XCDR2};
        DynamicTypeSupport support;
        check(support.create(TypeRef(a,2),{p,p,{4,0,0,65536},true},gb,support)==Status::Ok);
        GraphSizeBound bound;
        check(support.maximum_size(gb,bound)==Status::Ok &&
            bound.knowledge==GraphSizeBound::Knowledge::Exact && bound.bytes==2);
    }
    // Map: printed/count 프로파일은 명시적으로 분리하고, 이전 target key 및
    // 중복 wire key는 각각 제거/거부한다.
    {
        TypeArenaBuilder mb({{3,3},1000});
        for(unsigned i=0;i<3;++i) mb.reserve_node();
        mb.define_node(0,PrimitiveSpec{Kind::Int32});mb.define_node(1,StringSpec{Kind::String8,8});
        mb.define_node(2,MapSpec{0,1,4});
        auto a=mb.freeze();
        for(auto map_profile:{dds::cdr::Xcdr2MapProfile::XTYPES_1_3_PRINTED,dds::cdr::Xcdr2MapProfile::COUNTED}) {
            OperationBudget gb({100000,100000,64,1024*1024});
            BarePrimitiveProfile p{dds::cdr::Endianness::LITTLE,1024,32,dds::cdr::CdrVersion::XCDR2};
            DynamicSupportOptions options{p,p,{8,0,0,65536},true,map_profile,map_profile};
            DynamicTypeSupport support;
            check(DynamicTypeSupport::create(TypeRef(a,2),options,gb,support)==Status::Ok);
            NativeData src,dst;
            check(support.create_sample(gb,src)==Status::Ok && support.create_sample(gb,dst)==Status::Ok);
            MapKey key{Kind::Int32,std::int64_t{1}},old{Kind::Int32,std::int64_t{2}};
            check(src.insert_map({},key,{Kind::String8,std::string("abc")},gb)==Status::Ok);
            check(dst.insert_map({},old,{Kind::String8,std::string("old")},gb)==Status::Ok);
            std::vector<std::uint8_t> wire;
            check(support.serialize(src,gb,wire)==Status::Ok);
            const auto counted=map_profile==dds::cdr::Xcdr2MapProfile::COUNTED;
            check(wire.size()==(counted?20u:16u));
            check(support.deserialize_bare_exact({wire.data(),wire.size()},p,dst,gb)==Status::Ok);
            ValueInput value{};check(dst.read({{key}},value,gb)==Status::Ok && std::get<std::string>(value.scalar)=="abc");
            check(dst.read({{old}},value,gb)==Status::NotFound);
            auto duplicate=wire;
            const auto offset=counted?8u:4u;
            duplicate.insert(duplicate.end(),wire.begin()+offset,wire.end());
            duplicate[0]=static_cast<std::uint8_t>(duplicate.size()-4);
            if(counted) duplicate[4]=2;
            check(support.deserialize_bare_exact({duplicate.data(),duplicate.size()},p,dst,gb)==Status::Malformed);
            check(dst.read({{key}},value,gb)==Status::Ok && std::get<std::string>(value.scalar)=="abc");

            // 선언 count와 각 value 최대를 동시에 달성하는 서로 다른 정수 키를 쓴다.
            NativeData full;check(support.create_sample(gb,full)==Status::Ok);
            for(std::int64_t i=0;i<4;++i)
                check(full.insert_map({},MapKey{Kind::Int32,i},{Kind::String8,std::string("abcdefgh")},gb)==Status::Ok);
            check(support.serialize(full,gb,wire)==Status::Ok);
            GraphSizeBound max;
            check(support.maximum_size(gb,max)==Status::Ok && max.knowledge==GraphSizeBound::Knowledge::Exact &&
                max.bytes==(counted?85u:81u) && max.bytes==wire.size());
        }
    }
    // UInt8 map은 선언 bound 300이어도 서로 다른 key가 256개뿐이다.
    {
        TypeArenaBuilder mb({{2,2},1000});mb.reserve_node();mb.reserve_node();
        mb.define_node(0,PrimitiveSpec{Kind::UInt8});mb.define_node(1,MapSpec{0,0,300});
        const auto a=mb.freeze();
        OperationBudget gb({100000,100000,64,1024*1024});
        for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2}){
            BarePrimitiveProfile p{dds::cdr::Endianness::LITTLE,32,4,version};
            DynamicTypeSupport support;
            check(support.create(TypeRef(a,1),{p,p,{4,0,0,65536},true},gb,support)==Status::Ok);
            GraphSizeBound max;
            check(support.maximum_size(gb,max)==Status::Ok &&
                max.knowledge==GraphSizeBound::Knowledge::Exact && max.bytes==516);
        }
    }
    // Graph primitive bulk와 기존 FINAL fast path의 byte parity.
    for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2}) {
        OperationBudget gb({1000000,1000000,64,16*1024*1024});
        BarePrimitiveProfile p{dds::cdr::Endianness::BIG,1024*1024,30000,version};
        ValueLayout l;check(ValueLayout::compile(TypeRef(arena,5),gb,l)==Status::Ok);
        DynamicTypeSupport fast,graph;
        check(DynamicTypeSupport::create(l,{p,p,{4,0,0,1024*1024}},gb,fast)==Status::Ok);
        check(DynamicTypeSupport::create(l,{p,p,{4,0,0,1024*1024},true},gb,graph)==Status::Ok);
        NativeData src,dst;check(fast.create_sample(gb,src)==Status::Ok && graph.create_sample(gb,dst)==Status::Ok);
        check(src.resize({},10,gb)==Status::Ok);
        check(src.write(at({},9),{Kind::Int64,std::int64_t{-71}},gb)==Status::Ok);
        std::vector<std::uint8_t> x,y;
        check(fast.serialize(src,gb,x)==Status::Ok && graph.serialize(src,gb,y)==Status::Ok && x==y);
        // 잘린 exact 입력은 기존 값을 발행하지 않으며 fast prefix는 계속 미지원이다.
        check(fast.deserialize_bare_exact({y.data(),y.size()},p,dst,gb)==Status::Ok);
        std::size_t consumed=73;
        check(fast.deserialize_bare_prefix({y.data(),y.size()},p,dst,gb,consumed)==Status::Unsupported &&
              consumed==73);
        for(const auto* codec:{&fast,&graph}){
            check(codec->deserialize_bare_exact({y.data(),y.size()-1},p,dst,gb)==Status::Malformed);
            std::vector<std::uint8_t> after;
            check(codec->serialize(dst,gb,after)==Status::Ok && after==x);
        }
        check(graph.deserialize_bare_exact({y.data(),y.size()},p,dst,gb)==Status::Ok);
        ValueInput v{};check(dst.read(at({},9),v,gb)==Status::Ok && std::get<std::int64_t>(v.scalar)==-71);
    }
    // Explicit prefix and framed transport extent: success-only consumed publication.
    {
        OperationBudget gb({1000000,1000000,64,16*1024*1024});
        BarePrimitiveProfile p{dds::cdr::Endianness::LITTLE,1024,32,dds::cdr::CdrVersion::XCDR2};
        DynamicSupportOptions options{p,p,{4,0,0,65536},true};
        options.tx_frame=SampleFraming::CoreTable60;options.rx_frame=SampleFraming::CoreTable60;
        DynamicTypeSupport support;check(DynamicTypeSupport::create(TypeRef(arena,5),options,gb,support)==Status::Ok);
        NativeData src,dst;check(support.create_sample(gb,src)==Status::Ok && support.create_sample(gb,dst)==Status::Ok);
        check(src.resize({},1,gb)==Status::Ok);
        check(src.write(at({},0),{Kind::Int64,std::int64_t{42}},gb)==Status::Ok);
        std::vector<std::uint8_t> wire;check(support.serialize(src,gb,wire)==Status::Ok);
        // RX 재바인딩 실패 시 이미 발행한 support와 prefix 출력은 보존된다.
        auto invalid=options;
        invalid.rx->max_bytes=0;
        check(DynamicTypeSupport::create(TypeRef(arena,5),invalid,gb,support)==Status::InvalidArgument);
        auto different=p;
        --different.max_elements;
        std::size_t untouched=71;
        check(support.deserialize_bare_prefix({wire.data(),wire.size()},different,dst,gb,untouched)==Status::Unsupported &&
              untouched==71);
        check(support.deserialize_bare_exact({wire.data(),wire.size()},different,dst,gb)==Status::Unsupported);
        // 반대 endian의 RX 본문은 TX와 독립적으로 컴파일해야 한다.
        auto split=options;
        split.rx->endian=dds::cdr::Endianness::BIG;
        DynamicTypeSupport mixed;
        check(DynamicTypeSupport::create(TypeRef(arena,5),split,gb,mixed)==Status::Ok);
        NativeData other;
        check(mixed.create_sample(gb,other)==Status::Ok);
        const std::uint8_t big[]{0,0,0,1,0,0,0,0,0,0,0,42};
        check(mixed.deserialize_bare_exact({big,sizeof(big)},*split.rx,other,gb)==Status::Ok);
        std::vector<std::uint8_t> little;
        check(mixed.serialize(other,gb,little)==Status::Ok && little==wire);
        auto joined=wire;joined.insert(joined.end(),wire.begin(),wire.end());
        std::size_t used=99;check(support.deserialize_bare_prefix({joined.data(),joined.size()},p,dst,gb,used)==Status::Ok && used==wire.size());
        used=99;check(support.deserialize_bare_prefix({wire.data(),wire.size()-1},p,dst,gb,used)!=Status::Ok && used==99);
        check(support.serialize_framed(src,gb,wire)==Status::Ok);
        joined=wire;joined.insert(joined.end(),wire.begin(),wire.end());
        check(support.deserialize_framed_prefix({joined.data(),joined.size()},wire.size(),dst,gb,used)==Status::Ok && used==wire.size());
        used=99;check(support.deserialize_framed_prefix({joined.data(),joined.size()},3,dst,gb,used)!=Status::Ok && used==99);
    }
    // 같은 Boolean 본문도 Table 60/39의 ID와 후행 정렬 계약은 서로 다르다.
    {
        OperationBudget gb({100000,100000,64,1024*1024});
        BarePrimitiveProfile p{dds::cdr::Endianness::LITTLE,1024,32,dds::cdr::CdrVersion::XCDR2};
        for(auto frame:{SampleFraming::CoreTable60,SampleFraming::CoreTable39FourOctet}){
            DynamicSupportOptions options{p,p,{4,0,0,65536},true};
            options.tx_frame=frame;options.rx_frame=frame;
            DynamicTypeSupport support;
            check(support.create(TypeRef(arena,0),options,gb,support)==Status::Ok);
            NativeData src,dst;check(support.create_sample(gb,src)==Status::Ok && support.create_sample(gb,dst)==Status::Ok);
            check(src.write({},{Kind::Boolean,true},gb)==Status::Ok);
            std::vector<std::uint8_t> bytes;
            check(support.serialize_framed(src,gb,bytes)==Status::Ok);
            const bool rtps=frame==SampleFraming::CoreTable60;
            const auto expected=rtps?std::vector<std::uint8_t>{0,7,0,3,1,0,0,0}:
                std::vector<std::uint8_t>{0,17,0,0,1};
            check(bytes==expected);
            // The body fits, but the final frame debit must fail atomically.
            OperationBudget body_work({10000,10000,64,65536});
            std::vector<std::uint8_t> prior{99};
            check(support.serialize(src,body_work,prior)==Status::Ok);
            OperationBudget short_frame({10000,10000,64,65536-body_work.remaining().bytes+expected.size()-1});
            prior.assign(1,99);
            check(support.serialize_framed(src,short_frame,prior)==Status::BudgetExceeded &&
                  prior.size()==1 && prior.front()==99);
            std::size_t size=0;GraphSizeBound maximum;
            check(support.framed_size(src,gb,size)==Status::Ok && size==bytes.size());
            check(support.framed_maximum_size(gb,maximum)==Status::Ok &&
                maximum.knowledge==GraphSizeBound::Knowledge::Exact && maximum.bytes==size);
            check(support.deserialize_framed_exact({bytes.data(),bytes.size()},dst,gb)==Status::Ok);
            if(rtps){
                bytes.resize(5);bytes[3]=0;
                std::size_t consumed=99;
                check(support.deserialize_framed_prefix({bytes.data(),bytes.size()},bytes.size(),dst,gb,consumed)==
                    Status::Malformed && consumed==99);
            }
        }
    }
    // aggregate body의 깊이 실패는 모든 외부 출력을 보존한다.
    {
        struct Record {std::int32_t value;};
        using Codec=StaticFinalStructCodec<Record,StaticField<1,&Record::value>>;
        const StaticScalarProfile profile{dds::cdr::CdrVersion::XCDR2,dds::cdr::Endianness::LITTLE,64};
        OperationBudget shallow({1000,1000,0,65536});
        std::size_t size=99;
        std::vector<std::uint8_t> bytes{9};
        Record record{7};
        const std::uint8_t wire[]{1,0,0,0};
        check(Codec::size(record,profile,shallow,size)==Status::BudgetExceeded && size==99);
        check(Codec::max_bare_size(profile,shallow,size)==Status::BudgetExceeded && size==99);
        check(Codec::encode_atomic(record,profile,shallow,bytes)==Status::BudgetExceeded && bytes==std::vector<std::uint8_t>{9});
        check(Codec::decode_bare_exact({wire,4},profile,record,shallow)==Status::BudgetExceeded && record.value==7);
        check(shallow.remaining().depth==0);
    }
    // required nested FINAL의 정렬 원점은 상위 body의 시작이다.
    {
        struct Inner {std::uint16_t value;std::uint64_t wide;};
        struct Outer {std::uint8_t prefix;Inner child;std::uint16_t suffix;};
        using Codec=StaticFinalStructCodec<Outer,StaticField<1,&Outer::prefix>,
            StaticStructField<2,&Outer::child,StaticField<1,&Inner::value>,StaticField<2,&Inner::wide>>,
            StaticField<3,&Outer::suffix>>;
        static_assert(Codec::reviewed);
        using Undescribed=StaticFinalStructCodec<Outer,StaticField<2,&Outer::child>>;
        static_assert(!Undescribed::reviewed);
        const Outer sample{0x7a,{0x1234,0x0102030405060708ULL},0x5678};
        for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2}){
            OperationBudget gb({1000,1000,16,65536});
            const StaticScalarProfile profile{version,dds::cdr::Endianness::BIG,64};
            std::vector<std::uint8_t> expected{0x7a,0,0x12,0x34};
            if(version==dds::cdr::CdrVersion::XCDR1)expected.insert(expected.end(),4,0);
            expected.insert(expected.end(),{1,2,3,4,5,6,7,8,0x56,0x78});
            std::size_t maximum=0,actual=0;
            check(Codec::max_bare_size(profile,gb,maximum)==Status::Ok && maximum==expected.size());
            check(Codec::size(sample,profile,gb,actual)==Status::Ok && actual==maximum);
            std::vector<std::uint8_t> wire;
            check(Codec::encode_atomic(sample,profile,gb,wire)==Status::Ok && wire==expected);
            Outer decoded{};
            check(Codec::decode_bare_exact({wire.data(),wire.size()},profile,decoded,gb)==Status::Ok &&
                decoded.child.wide==sample.child.wide && decoded.child.value==0x1234 && decoded.suffix==0x5678);
            wire.pop_back();
            check(Codec::decode_bare_exact({wire.data(),wire.size()},profile,decoded,gb)==Status::Malformed &&
                decoded.child.wide==sample.child.wide);
            OperationBudget shallow({1000,1000,1,65536});
            check(Codec::size(sample,profile,shallow,actual)==Status::BudgetExceeded && actual==maximum);
            check(shallow.remaining().depth==1);
        }
    }
    // Static external storage has no pointer representation in the sample.
    {
        struct Child {std::int32_t value;};
        using Key=StaticExternal<std::int32_t>;
        using Box=StaticExternal<Child,true>;
        struct Outside {Key id;Box child;};
        struct Inside {std::int32_t id;std::optional<Child> child;};
        using External=StaticFinalStructCodec<Outside,StaticKeyField<1,&Outside::id>,
            StaticStructField<2,&Outside::child,StaticField<1,&Child::value>>>;
        using Inline=StaticFinalStructCodec<Inside,StaticKeyField<1,&Inside::id>,
            StaticStructField<2,&Inside::child,StaticField<1,&Child::value>>>;
        static_assert(External::reviewed && External::has_external_fields && External::has_optional_fields);
        const StaticScalarProfile p{dds::cdr::CdrVersion::XCDR2,dds::cdr::Endianness::BIG,64};
        OperationBudget gb({4000,4000,16,65536});
        Outside sample{Key{42},Box{Child{19}}},target{Key{1},Box{Child{2}}};
        const Outside old=target;
        std::vector<std::uint8_t> a,inlineBytes;
        check(External::encode_atomic(sample,p,gb,a)==Status::Ok);
        check(Inline::encode_atomic(Inside{42,Child{19}},p,gb,inlineBytes)==Status::Ok && a==inlineBytes);
        KeyHash kh{},ki{};
        check(External::calculate_key_hash(sample,4,gb,kh)==Status::Ok);
        check(Inline::calculate_key_hash(Inside{42,{}},4,gb,ki)==Status::Ok && kh==ki);
        check(External::decode_bare_exact({a.data(),a.size()-1},p,target,gb)==Status::Malformed);
        check(target.id.get()==1 && target.child.get().value==2);
        check(External::decode_bare_exact({a.data(),a.size()},p,target,gb)==Status::Ok);
        check(target.id.get()==42 && target.child.get().value==19 && old.id.get()==1 && old.child.get().value==2);
        check(External::encode_atomic(Outside{},p,gb,a)==Status::Ok);
        check(External::decode_bare_exact({a.data(),a.size()},p,target,gb)==Status::Ok);
        check(!target.child.has_value() && target.id.get()==0);
    }
    // Optional nested FINAL의 presence와 inner optional의 크기를 함께 처리한다.
    {
        struct Inner {std::uint16_t value;std::optional<std::int32_t> extra;};
        struct Outer {std::uint8_t prefix;std::optional<Inner> child;std::uint8_t suffix;};
        using Codec=StaticFinalStructCodec<Outer,StaticField<1,&Outer::prefix>,
            StaticStructField<2,&Outer::child,StaticField<1,&Inner::value>,StaticField<2,&Inner::extra>>,
            StaticField<3,&Outer::suffix>>;
        struct Required {Inner child;};
        using RequiredCodec=StaticFinalStructCodec<Required,
            StaticStructField<1,&Required::child,StaticField<1,&Inner::value>,StaticField<2,&Inner::extra>>>;
        static_assert(Codec::reviewed && Codec::has_optional_fields && RequiredCodec::has_optional_fields);
        const StaticScalarProfile profile{dds::cdr::CdrVersion::XCDR2,dds::cdr::Endianness::BIG,64};
        const StaticScalarProfile old{dds::cdr::CdrVersion::XCDR1,dds::cdr::Endianness::BIG,64};
        OperationBudget gb({4000,4000,16,65536});
        std::size_t maximum=0;
        check(Codec::max_bare_size(profile,gb,maximum)==Status::Ok && maximum==13);
        check(RequiredCodec::max_bare_size(old,gb,maximum)==Status::Unsupported && maximum==13);
        Outer sample{7,std::nullopt,9};
        std::vector<std::uint8_t> wire;
        check(Codec::encode_atomic(sample,profile,gb,wire)==Status::Ok &&
            wire==std::vector<std::uint8_t>({7,0,9}));
        Outer decoded{8,Inner{1,2},3};
        check(Codec::decode_bare_exact({wire.data(),wire.size()},profile,decoded,gb)==Status::Ok &&
            !decoded.child && decoded.prefix==7 && decoded.suffix==9);
        sample.child=Inner{0x1234,std::nullopt};
        check(Codec::encode_atomic(sample,profile,gb,wire)==Status::Ok &&
            wire==std::vector<std::uint8_t>({7,1,0x12,0x34,0,9}));
        check(Codec::decode_bare_exact({wire.data(),wire.size()},profile,decoded,gb)==Status::Ok &&
            decoded.child && decoded.child->value==0x1234 && !decoded.child->extra);
        sample.child->extra=0x01020304;
        check(Codec::encode_atomic(sample,profile,gb,wire)==Status::Ok &&
            wire==std::vector<std::uint8_t>({7,1,0x12,0x34,1,0,0,0,1,2,3,4,9}));
        check(Codec::decode_bare_exact({wire.data(),wire.size()},profile,decoded,gb)==Status::Ok &&
            decoded.child && decoded.child->extra==0x01020304);
        wire[4]=2;
        check(Codec::decode_bare_exact({wire.data(),wire.size()},profile,decoded,gb)==Status::Malformed &&
            decoded.child && decoded.child->extra==0x01020304);
        std::string rendered;
        check(Codec::print_data(decoded,128,gb,rendered)==Status::Ok);
        check(rendered.find("4660")!=std::string::npos && rendered.find("16909060")!=std::string::npos);
        const auto saved=rendered;
        check(Codec::print_data(decoded,1,gb,rendered)==Status::LimitExceeded && rendered==saved);
        OperationBudget shallow({1000,1000,1,65536});
        check(Codec::print_data(decoded,128,shallow,rendered)==Status::BudgetExceeded && rendered==saved);
        decoded.child.reset();
        check(Codec::print_data(decoded,128,gb,rendered)==Status::Ok && rendered.find("null")!=std::string::npos);
    }
    // 선택된 nested key에 explicit child key가 없을 때 전체 child field를 선택한다.
    {
        struct Inner {std::int32_t number;bool flag;};
        struct Outer {Inner child;std::uint16_t first;std::int32_t ignored;};
        using Fallback=StaticFinalStructCodec<Outer,
            StaticKeyStructField<8,&Outer::child,StaticField<7,&Inner::number>,StaticField<2,&Inner::flag>>,
            StaticKeyField<1,&Outer::first>,StaticField<9,&Outer::ignored>>;
        using Explicit=StaticFinalStructCodec<Outer,
            StaticKeyStructField<8,&Outer::child,StaticField<7,&Inner::number>,StaticKeyField<2,&Inner::flag>>,
            StaticKeyField<1,&Outer::first>,StaticField<9,&Outer::ignored>>;
        using Keyless=StaticFinalStructCodec<Outer,
            StaticStructField<8,&Outer::child,StaticKeyField<7,&Inner::number>,StaticField<2,&Inner::flag>>,
            StaticField<1,&Outer::first>,StaticField<9,&Outer::ignored>>;
        struct OptionalInner {std::optional<std::int32_t> value;};
        struct OptionalOuter {OptionalInner child;};
        using Unsupported=StaticFinalStructCodec<OptionalOuter,
            StaticKeyStructField<1,&OptionalOuter::child,StaticField<1,&OptionalInner::value>>>;
        static_assert(Fallback::reviewed && Explicit::reviewed && Keyless::reviewed && Unsupported::reviewed);
        OperationBudget gb({2000,2000,16,65536});
        std::size_t maximum=99;
        check(Fallback::key_maximum_size(gb,maximum)==Status::Ok && maximum==8);
        check(Explicit::key_maximum_size(gb,maximum)==Status::Ok && maximum==3);
        check(Keyless::key_maximum_size(gb,maximum)==Status::Precondition && maximum==3);
        check(Unsupported::key_maximum_size(gb,maximum)==Status::Unsupported && maximum==3);
        OperationBudget shallow({1000,1000,1,65536});
        check(Fallback::key_maximum_size(shallow,maximum)==Status::BudgetExceeded && maximum==3);
        Outer sample{{0x01020304,true},0x1234,99};
        const std::string fallback_bytes("\x12\x34\x01\x00\x01\x02\x03\x04",8);
        const std::string explicit_bytes("\x12\x34\x01",3);
        const auto fallback_hash=finish_key_hash(fallback_bytes,8);
        const auto explicit_hash=finish_key_hash(explicit_bytes,3);
        KeyHash hash{};
        check(Fallback::calculate_key_hash(sample,8,gb,hash)==Status::Ok && hash==fallback_hash);
        check(Explicit::calculate_key_hash(sample,3,gb,hash)==Status::Ok && hash==explicit_hash);
        sample.child.number=77;sample.ignored=-1;
        check(Explicit::calculate_key_hash(sample,3,gb,hash)==Status::Ok && hash==explicit_hash);
        check(Fallback::calculate_key_hash(sample,7,gb,hash)==Status::LimitExceeded && hash==explicit_hash);
        check(Fallback::calculate_key_hash(sample,8,shallow,hash)==Status::BudgetExceeded && hash==explicit_hash);
        check(Keyless::calculate_key_hash(sample,8,gb,hash)==Status::Precondition && hash==explicit_hash);
        check(Unsupported::calculate_key_hash(OptionalOuter{},8,gb,hash)==Status::Unsupported && hash==explicit_hash);
    }
    // 정적 field descriptor의 canonical 최대는 non-key와 선언 순서에 무관하다.
    {
        struct KeySample {std::int64_t b,a;bool flag;std::int32_t ignored;};
        using Key16=StaticFinalStructCodec<KeySample,StaticKeyField<9,&KeySample::b>,
            StaticKeyField<1,&KeySample::a>,StaticField<10,&KeySample::flag>,StaticField<11,&KeySample::ignored>>;
        using Key17=StaticFinalStructCodec<KeySample,StaticKeyField<9,&KeySample::b>,
            StaticKeyField<1,&KeySample::a>,StaticKeyField<10,&KeySample::flag>,StaticField<11,&KeySample::ignored>>;
        using Keyless=StaticFinalStructCodec<KeySample,StaticField<9,&KeySample::b>>;
        struct FloatKey {float value;};
        using FloatCodec=StaticFinalStructCodec<FloatKey,StaticKeyField<1,&FloatKey::value>>;
        OperationBudget gb({1000,1000,16,65536});
        std::size_t maximum=99;
        check(Key16::key_maximum_size(gb,maximum)==Status::Ok && maximum==16);
        check(Key17::key_maximum_size(gb,maximum)==Status::Ok && maximum==17);
        check(Keyless::key_maximum_size(gb,maximum)==Status::Precondition && maximum==17);
        std::size_t float_size=0;
        check(FloatCodec::key_maximum_size(gb,float_size)==Status::Ok && float_size==4);
        OperationBudget none({0,0,0,0});
        check(Key16::key_maximum_size(none,maximum)==Status::BudgetExceeded && maximum==17);
        KeySample sample{2,1,true,99};
        std::string canonical(16,'\0');canonical[7]=1;canonical[15]=2;
        const auto inline_hash=finish_key_hash(canonical,16);
        KeyHash hash{};
        check(Key16::calculate_key_hash(sample,16,gb,hash)==Status::Ok && hash==inline_hash);
        canonical.push_back('\1');
        const auto digest=finish_key_hash(canonical,17);
        check(Key17::calculate_key_hash(sample,17,gb,hash)==Status::Ok && hash==digest);
        sample.ignored=-123;
        check(Key17::calculate_key_hash(sample,17,gb,hash)==Status::Ok && hash==digest);
        check(Key17::calculate_key_hash(sample,16,gb,hash)==Status::LimitExceeded && hash==digest);
        check(Key17::calculate_key_hash(sample,17,none,hash)==Status::BudgetExceeded && hash==digest);
        check(Keyless::calculate_key_hash(sample,16,gb,hash)==Status::Precondition && hash==digest);
        check(FloatCodec::calculate_key_hash(FloatKey{1.0f},3,gb,hash)==Status::LimitExceeded && hash==digest);
        const std::string float_bytes("\x3f\x80\0\0",4);
        check(FloatCodec::calculate_key_hash(FloatKey{1.0f},4,gb,hash)==Status::Ok &&
              hash==finish_key_hash(float_bytes,4));
    }
    // Owning @external key and inline key have the same canonical projection.
    {
        TypeArenaBuilder kb({{4,8},1000});
        for(unsigned i=0;i<3;++i)kb.reserve_node();
        kb.define_node(0,PrimitiveSpec{Kind::Int32});
        kb.define_node(1,StructSpec{"InlineKey",AggregateExt::Final,{},{{1,"id",0,true,false,true,false}}});
        kb.define_node(2,StructSpec{"ExternalKey",AggregateExt::Final,{},{{1,"id",0,true,false,true,true}}});
        auto keyArena=kb.freeze();
        for(NodeId id:{1u,2u}){
            OperationBudget gb({100000,100000,64,1024*1024});
            ValueLayout layout;check(ValueLayout::compile(TypeRef(keyArena,id),gb,layout)==Status::Ok);
            NativeData sample;check(NativeData::create(layout,{}, {4,0,0,65536},gb,sample)==Status::Ok);
            check(sample.write(member(1),{Kind::Int32,std::int64_t{42}},gb)==Status::Ok);
            CanonicalKeyProjection projection;check(CanonicalKeyProjection::lower(layout,1024,gb,projection)==Status::Ok);
            BoundKeyHash hash;check(BoundKeyHash::bind(projection,layout,gb,hash)==Status::Ok);
            KeyHash result{};check(hash.calculate(sample,gb,result)==Status::Ok);
            std::string expected(4,'\0');expected[3]=42;
            check(hash.maximum_size()==4 && result==finish_key_hash(expected,4));
        }
    }
    // Declaration order differs from canonical MemberId order. 16/17 boundary
    // must select hash mode from schema maximum, not runtime input length.
    {
        TypeArenaBuilder kb({{4,8},1000});
        for(unsigned i=0;i<4;++i)kb.reserve_node();
        kb.define_node(0,PrimitiveSpec{Kind::Int64});kb.define_node(1,PrimitiveSpec{Kind::Boolean});
        kb.define_node(2,StructSpec{"Key16",AggregateExt::Final,{},{{9,"b",0,true,false,true},{1,"a",0,true,false,true}}});
        kb.define_node(3,StructSpec{"Key17",AggregateExt::Final,{},{{9,"b",0,true,false,true},{1,"a",0,true,false,true},{10,"flag",1,true,false,true}}});
        auto a=kb.freeze();
        for(NodeId id:{2u,3u}){
            OperationBudget gb({100000,100000,64,1024*1024});
            ValueLayout l;check(ValueLayout::compile(TypeRef(a,id),gb,l)==Status::Ok);
            NativeData sample;check(NativeData::create(l,{}, {4,0,0,65536},gb,sample)==Status::Ok);
            check(sample.write(member(1),{Kind::Int64,std::int64_t{1}},gb)==Status::Ok);
            check(sample.write(member(9),{Kind::Int64,std::int64_t{2}},gb)==Status::Ok);
            CanonicalKeyProjection projection;check(CanonicalKeyProjection::lower(l,1024,gb,projection)==Status::Ok);
            BoundKeyHash hash;check(BoundKeyHash::bind(projection,l,gb,hash)==Status::Ok);
            check(hash.maximum_size()==(id==2u?16u:17u) && hash.uses_md5()==(id==3u));
            std::string expected(16,'\0');expected[7]=1;expected[15]=2;
            if(id==3u)expected.push_back('\0');
            KeyHash result{};check(hash.calculate(sample,gb,result)==Status::Ok);
            check(result==finish_key_hash(expected,expected.size()));
        }
    }
    // root와 nested MemberId 정렬, nested key 없음의 전체 멤버 선택, 4-byte 최대 정렬.
    {
        TypeArenaBuilder kb({{5,6},1000});
        for(unsigned i=0;i<5;++i)kb.reserve_node();
        kb.define_node(0,PrimitiveSpec{Kind::UInt16});kb.define_node(1,PrimitiveSpec{Kind::Boolean});
        kb.define_node(2,PrimitiveSpec{Kind::Int32});
        kb.define_node(3,StructSpec{"KeyFields",AggregateExt::Appendable,{},{{7,"number",2},{2,"flag",1}}});
        kb.define_node(4,StructSpec{"NestedKey",AggregateExt::Final,{},
            {{8,"fields",3,true,false,true},{9,"ignored",2},{1,"first",0,true,false,true}}});
        const auto a=kb.freeze();
        OperationBudget gb({100000,100000,64,1024*1024});
        ValueLayout l;check(ValueLayout::compile(TypeRef(a,4),gb,l)==Status::Ok);
        NativeData sample;check(NativeData::create(l,{}, {4,0,0,65536},gb,sample)==Status::Ok);
        check(sample.write(nested(8,2),{Kind::Boolean,true},gb)==Status::Ok);
        check(sample.write(nested(8,7),{Kind::Int32,std::int64_t{0x01020304}},gb)==Status::Ok);
        check(sample.write(member(1),{Kind::UInt16,std::uint64_t{0x1234}},gb)==Status::Ok);
        CanonicalKeyProjection projection;
        check(CanonicalKeyProjection::lower(l,1024,gb,projection)==Status::Ok);
        SerializationIR shared_ir;
        check(SerializationIR::lower_native(l,gb,shared_ir)==Status::Ok);
        CanonicalKeyProjection shared_projection;
        check(CanonicalKeyProjection::lower(shared_ir,1024,gb,shared_projection)==Status::Ok &&
              shared_projection.maximum_size()==projection.maximum_size());
        OperationBudget denied({0,0,0,0});
        check(CanonicalKeyProjection::lower(shared_ir,1024,denied,shared_projection)==Status::BudgetExceeded &&
              shared_projection.layout().identity()==l.identity());
        BoundKeyHash hash;check(BoundKeyHash::bind(shared_projection,l,gb,hash)==Status::Ok);
        check(hash.maximum_size()==8 && !hash.uses_md5());
        KeyHash observed{};check(hash.calculate(sample,gb,observed)==Status::Ok);
        const std::string expected("\x12\x34\x01\x00\x01\x02\x03\x04",8);
        check(observed==finish_key_hash(expected,8));
        // non-key 변화와 잘못된 layout/예산은 기존 hash 결과를 훼손하지 않는다.
        check(sample.write(member(9),{Kind::Int32,std::int64_t{99}},gb)==Status::Ok);
        check(hash.calculate(sample,gb,observed)==Status::Ok && observed==finish_key_hash(expected,8));
        ValueLayout foreign_layout;
        check(ValueLayout::compile(TypeRef(a,4),gb,foreign_layout)==Status::Ok);
        NativeData foreign;
        check(NativeData::create(foreign_layout,{}, {4,0,0,65536},gb,foreign)==Status::Ok);
        check(hash.calculate(foreign,gb,observed)!=Status::Ok && observed==finish_key_hash(expected,8));
        OperationBudget no_work({0,0,0,0});
        check(hash.calculate(sample,no_work,observed)==Status::BudgetExceeded && observed==finish_key_hash(expected,8));

        // 공통 실행 support는 같은 layout에 prebind한 canonical key만 표본에서 계산한다.
        const BarePrimitiveProfile profile{dds::cdr::Endianness::LITTLE,1024,16};
        const DynamicSupportOptions opts{profile,profile,{4,0,0,65536},true};
        std::shared_ptr<const DynamicExecutionTypeSupport> support,other;
        check(DynamicExecutionTypeSupport::create("NestedKey",TypeRef(a,4),opts,gb,support)==Status::Ok);
        check(DynamicExecutionTypeSupport::create("NestedKey",TypeRef(a,4),opts,gb,other)==Status::Ok);
        OwnedSample owned;
        SampleRef write;ConstSampleRef read;
        check(support->create_data(gb,owned)==Status::Ok && support->borrow_data(owned,write)==Status::Ok &&
              support->borrow_data(owned,read)==Status::Ok);
        check(support->set(write,nested(8,2),{Kind::Boolean,true},gb)==Status::Ok);
        check(support->set(write,nested(8,7),{Kind::Int32,std::int64_t{0x01020304}},gb)==Status::Ok);
        check(support->set(write,member(1),{Kind::UInt16,std::uint64_t{0x1234}},gb)==Status::Ok);
        BoundKeyHash binding,foreign_binding,unbound;
        check(support->bind_key_hash(1024,gb,binding)==Status::Ok && binding.maximum_size()==8);
        check(other->bind_key_hash(1024,gb,foreign_binding)==Status::Ok);
        check(support->calculate_key_hash(binding,read,gb,observed)==Status::Ok && observed==finish_key_hash(expected,8));
        check(support->calculate_key_hash(foreign_binding,read,gb,observed)==Status::InvalidArgument &&
              observed==finish_key_hash(expected,8));
        check(other->calculate_key_hash(binding,read,gb,observed)==Status::Precondition);
        check(support->calculate_key_hash(unbound,read,gb,observed)==Status::Precondition);
        check(support->set(write,member(9),{Kind::Int32,std::int64_t{100}},gb)==Status::Ok);
        check(support->calculate_key_hash(binding,read,gb,observed)==Status::Ok && observed==finish_key_hash(expected,8));
        check(support->bind_key_hash(4,gb,binding)==Status::Ok && binding.maximum_size()==8);
        check(support->calculate_key_hash(binding,read,gb,observed)==Status::LimitExceeded &&
              observed==finish_key_hash(expected,8));
    }
    // §7.6.8 bounded UTF-8 key는 현재 작은 값이어도 선언 최대가 16보다 크면 MD5.
    {
        TypeArenaBuilder kb({{3,3},1000});for(unsigned i=0;i<3;++i)kb.reserve_node();
        kb.define_node(0,StringSpec{Kind::String8,12});
        kb.define_node(1,PrimitiveSpec{Kind::Int64});
        kb.define_node(2,StructSpec{"TextKey",AggregateExt::Final,{},{{2,"id",1,true,false,true},{1,"label",0,true,false,true}}});
        const auto a=kb.freeze();
        OperationBudget gb({100000,100000,64,1024*1024});
        ValueLayout l;check(ValueLayout::compile(TypeRef(a,2),gb,l)==Status::Ok);
        NativeData sample;check(NativeData::create(l,{}, {4,0,0,65536},gb,sample)==Status::Ok);
        check(sample.write(member(1),{Kind::String8,std::string("A")},gb)==Status::Ok);
        check(sample.write(member(2),{Kind::Int64,std::int64_t{1}},gb)==Status::Ok);
        CanonicalKeyProjection projection;check(CanonicalKeyProjection::lower(l,1024,gb,projection)==Status::Ok);
        BoundKeyHash hash;check(BoundKeyHash::bind(projection,l,gb,hash)==Status::Ok);
        check(hash.maximum_size()==28 && hash.uses_md5());
        KeyHash observed{};check(hash.calculate(sample,gb,observed)==Status::Ok);
        std::string expected(16,'\0');expected[3]=2;expected[4]='A';expected[15]=1;
        check(observed==finish_key_hash(expected,28));
        // 실행 cap이 schema 최대 28보다 작아도 실제 16-byte 키는 처리한다.
        check(CanonicalKeyProjection::lower(l,16,gb,projection)==Status::Ok);
        check(BoundKeyHash::bind(projection,l,gb,hash)==Status::Ok &&
            hash.maximum_size()==28 && hash.uses_md5());
        check(hash.calculate(sample,gb,observed)==Status::Ok && observed==finish_key_hash(expected,28));
        check(sample.write(member(1),{Kind::String8,std::string("abcdefghijkl")},gb)==Status::Ok);
        check(hash.calculate(sample,gb,observed)==Status::LimitExceeded && observed==finish_key_hash(expected,28));
    }
    // Static execution has no NativeData dependency; explicit candidates only.
    {
        OperationBudget gb({10000,10000,64,65536});
        StaticScalarProfile p{dds::cdr::CdrVersion::XCDR1,dds::cdr::Endianness::BIG,64};
        std::vector<std::uint8_t> bytes;
        check(StaticScalarCodec<std::int32_t>::encode_atomic(0x01020304,p,gb,bytes)==Status::Ok);
        check(bytes==std::vector<std::uint8_t>({1,2,3,4}));
        std::int32_t dst=7;
        check(StaticScalarCodec<std::int32_t>::decode_bare_exact({bytes.data(),3},p,dst,gb)==Status::Malformed && dst==7);
        check(StaticScalarCodec<std::int32_t>::decode_bare_exact({bytes.data(),4},p,dst,gb)==Status::Ok && dst==0x01020304);
        bool flag=true;const std::uint8_t bad=2;
        check(StaticScalarCodec<bool>::decode_bare_exact({&bad,1},p,flag,gb)==Status::Malformed && flag);
        std::string arbitrary;check(StaticScalarCodec<std::string>::encode_atomic(arbitrary,p,gb,bytes)==Status::Unsupported);
    }
    // 정적 기본 타입은 Core 직접 CDR 경로로 endian, 폭과 transactional decode를 유지한다.
    for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2})
    for(auto endian:{dds::cdr::Endianness::BIG,dds::cdr::Endianness::LITTLE}){
        OperationBudget gb({10000,10000,64,65536});
        StaticScalarProfile p{version,endian,64};
        const bool big=endian==dds::cdr::Endianness::BIG;
        std::vector<std::uint8_t> bytes;
        check(StaticScalarCodec<std::int64_t>::encode_atomic(std::int64_t{-2},p,gb,bytes)==Status::Ok);
        check(bytes.size()==8 && bytes[big?7:0]==0xfe && bytes[big?0:7]==0xff);
        std::int64_t n=0;
        check(StaticScalarCodec<std::int64_t>::decode_bare_exact({bytes.data(),8},p,n,gb)==Status::Ok && n==-2);
        check(StaticScalarCodec<float>::encode_atomic(1.0f,p,gb,bytes)==Status::Ok);
        const auto expected=big?std::vector<std::uint8_t>{0x3f,0x80,0,0}:
            std::vector<std::uint8_t>{0,0,0x80,0x3f};
        check(bytes==expected);
        float value=2.0f;
        check(StaticScalarCodec<float>::decode_bare_exact({bytes.data(),3},p,value,gb)==Status::Malformed && value==2.0f);
        check(StaticScalarCodec<float>::decode_bare_exact({bytes.data(),4},p,value,gb)==Status::Ok && value==1.0f);
        check(StaticScalarCodec<char16_t>::encode_atomic(u'a',p,gb,bytes)==Status::Unsupported);
    }
    // 기본 할당자 정적 text는 엄격 UTF와 exact decode 후에만 발행한다.
    {
        OperationBudget gb({10000,10000,64,65536});
        StaticScalarProfile p{dds::cdr::CdrVersion::XCDR2,dds::cdr::Endianness::BIG,64};
        std::vector<std::uint8_t> bytes;
        check(StaticTextCodec<char>::encode_atomic(std::string("A"),1,p,gb,bytes)==Status::Ok &&
            bytes==std::vector<std::uint8_t>({0,0,0,2,65,0}));
        std::string text="old";
        bytes[4]=0xff;
        check(StaticTextCodec<char>::decode_bare_exact({bytes.data(),bytes.size()},1,p,text,gb)==Status::Malformed &&
            text=="old");
        check(StaticTextCodec<char16_t>::encode_atomic(std::u16string(u"A"),1,p,gb,bytes)==Status::Ok &&
            bytes==std::vector<std::uint8_t>({0,0,0,2,0,65}));
        std::u16string wide;
        check(StaticTextCodec<char16_t>::decode_bare_exact({bytes.data(),bytes.size()},1,p,wide,gb)==Status::Ok &&
            wide==u"A");
        check(StaticTextCodec<char16_t>::decode_bare_exact({bytes.data(),bytes.size()},0,p,wide,gb)==Status::Malformed &&
            wide==u"A");
    }
    // 정적 FINAL은 native object padding 대신 Core가 연속 필드 정렬을 수행한다.
    {
        struct Sample {bool flag;std::int64_t value;std::int32_t untouched;};
        using Codec=StaticFinalStructCodec<Sample,StaticField<5,&Sample::flag>,StaticField<1,&Sample::value>>;
        OperationBudget gb({10000,10000,64,65536});
        for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2}){
            StaticScalarProfile p{version,dds::cdr::Endianness::BIG,64};
            std::vector<std::uint8_t> wire;
            check(Codec::encode_atomic({true,42,99},p,gb,wire)==Status::Ok);
            std::vector<std::uint8_t> expected(version==dds::cdr::CdrVersion::XCDR1?16u:12u,0);
            expected.front()=1;expected.back()=42;
            check(wire==expected);
            Sample target{false,8,13};
            wire.front()=2;
            check(Codec::decode_bare_exact({wire.data(),wire.size()},p,target,gb)==Status::Malformed &&
                !target.flag && target.value==8 && target.untouched==13);
            wire.front()=1;
            check(Codec::decode_bare_exact({wire.data(),wire.size()},p,target,gb)==Status::Ok &&
                target.flag && target.value==42 && target.untouched==13);
        }
    }
    // 고정 primitive 배열은 count/DHEADER 없이 부모의 정렬 원점을 공유한다.
    // wire 끝의 Boolean이 비정규이면 이미 읽은 배열도 원래 표본에 발행하지 않는다.
    {
        struct Sample {bool flag;std::array<std::int64_t,2> values;bool tail;};
        using Codec=StaticFinalStructCodec<Sample,StaticField<1,&Sample::flag>,
            StaticArrayField<2,&Sample::values>,StaticField<3,&Sample::tail>>;
        using Implicit=StaticFinalStructCodec<Sample,StaticField<2,&Sample::values>>;
        using Wrong=StaticFinalStructCodec<Sample,StaticArrayField<1,&Sample::flag>>;
        static_assert(Codec::reviewed && !Implicit::reviewed && !Wrong::reviewed);
        struct Empty {std::array<std::int64_t,0> values;};
        using EmptyCodec=StaticFinalStructCodec<Empty,StaticArrayField<1,&Empty::values>>;
        static_assert(!EmptyCodec::reviewed);
        for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2}){
            OperationBudget gb({10000,10000,64,65536});
            StaticScalarProfile p{version,dds::cdr::Endianness::BIG,64};
            const Sample src{true,{42,43},true};
            const std::size_t offset=version==dds::cdr::CdrVersion::XCDR1?8u:4u;
            std::vector<std::uint8_t> expected(offset+17,0),wire;
            expected.front()=1;expected[offset+7]=42;expected[offset+15]=43;expected.back()=1;
            std::size_t size=0,maximum=0;
            check(Codec::size(src,p,gb,size)==Status::Ok && size==expected.size());
            check(Codec::max_bare_size(p,gb,maximum)==Status::Ok && maximum==size);
            check(Codec::encode_atomic(src,p,gb,wire)==Status::Ok && wire==expected);
            Sample target{false,{7,8},false};
            wire.back()=2;
            check(Codec::decode_bare_exact({wire.data(),wire.size()},p,target,gb)==Status::Malformed &&
                !target.flag && target.values[0]==7 && target.values[1]==8 && !target.tail);
            wire.back()=1;
            check(Codec::decode_bare_exact({wire.data(),wire.size()},p,target,gb)==Status::Ok &&
                target.flag && target.values==src.values && target.tail);
            OperationBudget exhausted({4,4,64,65536});
            const auto prior=wire;
            check(Codec::encode_atomic(src,p,exhausted,wire)==Status::BudgetExceeded && wire==prior);
        }
    }
    // Boolean 배열은 정수 메모리 복사 대신 Core의 엄격한 Boolean 경로를 사용한다.
    {
        struct Sample {std::array<bool,2> flags;};
        using Codec=StaticFinalStructCodec<Sample,StaticArrayField<1,&Sample::flags>>;
        OperationBudget gb({10000,10000,64,65536});
        StaticScalarProfile p{dds::cdr::CdrVersion::XCDR2,dds::cdr::Endianness::BIG,64};
        std::vector<std::uint8_t> wire;
        check(Codec::encode_atomic({{true,false}},p,gb,wire)==Status::Ok &&
            wire==std::vector<std::uint8_t>({1,0}));
        Sample target{{false,true}};wire[1]=2;
        check(Codec::decode_bare_exact({wire.data(),wire.size()},p,target,gb)==Status::Malformed &&
            !target.flags[0] && target.flags[1]);
    }
    // XCDR2 optional 유무와 이후 필드까지 유효한 경우에만 전체 대상을 발행한다.
    {
        struct Sample {std::optional<std::int32_t> id;bool tail;};
        using Codec=StaticFinalStructCodec<Sample,StaticField<1,&Sample::id>,StaticField<2,&Sample::tail>>;
        OperationBudget gb({10000,10000,64,65536});
        StaticScalarProfile p{dds::cdr::CdrVersion::XCDR2,dds::cdr::Endianness::BIG,64};
        std::vector<std::uint8_t> bytes;
        check(Codec::encode_atomic({7,true},p,gb,bytes)==Status::Ok &&
            bytes==std::vector<std::uint8_t>({1,0,0,0,0,0,0,7,1}));
        Sample target{3,false};bytes.back()=2;
        check(Codec::decode_bare_exact({bytes.data(),bytes.size()},p,target,gb)==Status::Malformed &&
            target.id==3 && !target.tail);
        check(Codec::encode_atomic({std::nullopt,true},p,gb,bytes)==Status::Ok &&
            bytes==std::vector<std::uint8_t>({0,1}));
        check(Codec::decode_bare_exact({bytes.data(),bytes.size()},p,target,gb)==Status::Ok &&
            !target.id && target.tail);
        p.version=dds::cdr::CdrVersion::XCDR1;
        check(Codec::encode_atomic({7,true},p,gb,bytes)==Status::Unsupported &&
            bytes==std::vector<std::uint8_t>({0,1}));
    }
    // 동일 scalar의 정적·동적 크기, wire bytes 및 print_data를 대조한다.
    {
        OperationBudget gb({10000,10000,64,65536});
        BarePrimitiveProfile p{dds::cdr::Endianness::BIG,64,4,dds::cdr::CdrVersion::XCDR2};
        DynamicTypeSupport support;check(support.create(TypeRef(arena,1),{p,p,{4,0,0,65536},true},gb,support)==Status::Ok);
        NativeData sample;check(support.create_sample(gb,sample)==Status::Ok);
        const auto value=(std::numeric_limits<std::int64_t>::min)();
        check(sample.write({},{Kind::Int64,value},gb)==Status::Ok);
        StaticScalarProfile sp{p.version,p.endian,p.max_bytes};
        std::size_t ss=0,ds=0;
        check(StaticScalarCodec<std::int64_t>::size(value,sp,gb,ss)==Status::Ok &&
            support.size(sample,gb,ds)==Status::Ok && ss==ds && ds==8);
        std::vector<std::uint8_t> a,dynamicBytes;
        check(StaticScalarCodec<std::int64_t>::encode_atomic(value,sp,gb,a)==Status::Ok &&
            support.serialize(sample,gb,dynamicBytes)==Status::Ok && a==dynamicBytes);
        std::string x,y;
        check(StaticScalarCodec<std::int64_t>::print_data(value,20,gb,x)==Status::Ok &&
            support.print_data(sample,20,gb,y)==Status::Ok && x==y && y=="-9223372036854775808");
        check(support.print_data(sample,19,gb,y)==Status::LimitExceeded && y==x);
    }
    // 선언상 최대 길이와 실행 제한을 구분한다. Int64 sequence<10>은
    // XCDR1: count 4 + padding 4 + 80, XCDR2: count 4 + 80.
    // 실행 cap(32 bytes, 3 elements)보다 큰 schema 최대도 그대로 증명한다.
    {
        OperationBudget gb({100000,100000,64,1024*1024});
        for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2}){
            BarePrimitiveProfile p{dds::cdr::Endianness::LITTLE,32,3,version};
            for(NodeId id:{1u,2u,5u}){
                DynamicTypeSupport support;check(DynamicTypeSupport::create(TypeRef(arena,id),{p,p,{4,0,0,65536},true},gb,support)==Status::Ok);
                GraphSizeBound bound;check(support.maximum_size(gb,bound)==Status::Ok);
                if(id==1u)check(bound.knowledge==GraphSizeBound::Knowledge::Exact && bound.bytes==8);
                else if(id==2u)check(bound.knowledge==GraphSizeBound::Knowledge::Unknown);
                else check(bound.knowledge==GraphSizeBound::Knowledge::Exact &&
                    bound.bytes==(version==dds::cdr::CdrVersion::XCDR1?88u:84u));
            }
        }
    }
    // external의 저장 위치는 bare sample에 포함되지 않는다.
    {
        TypeArenaBuilder eb({{2,2},1000});eb.reserve_node();eb.reserve_node();
        eb.define_node(0,PrimitiveSpec{Kind::Int32});
        eb.define_node(1,StructSpec{"ExternalValue",AggregateExt::Final,{},
            {{1,"value",0,false,false,false,true}}});
        const auto ea=eb.freeze();
        for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2}){
            OperationBudget gb({100000,100000,64,1024*1024});
            BarePrimitiveProfile p{dds::cdr::Endianness::LITTLE,1024,8,version};
            DynamicTypeSupport support;
            check(support.create(TypeRef(ea,1),{p,p,{4,0,0,65536},true},gb,support)==Status::Ok);
            NativeData src,dst;
            check(support.create_sample(gb,src)==Status::Ok && support.create_sample(gb,dst)==Status::Ok);
            check(src.write(member(1),{Kind::Int32,std::int64_t{42}},gb)==Status::Ok);
            std::vector<std::uint8_t> bytes;
            check(support.serialize(src,gb,bytes)==Status::Ok && bytes==std::vector<std::uint8_t>({42,0,0,0}));
            check(support.deserialize_bare_exact({bytes.data(),bytes.size()},p,dst,gb)==Status::Ok);
            ValueInput value{};
            check(dst.read(member(1),value,gb)==Status::Ok && std::get<std::int64_t>(value.scalar)==42);
        }
    }
    // external 복합 값은 동일 NativeData 소유 트리와 기존 CDR framing을 사용한다.
    {
        TypeArenaBuilder eb({{3,3},1000});for(unsigned i=0;i<3;++i)eb.reserve_node();
        eb.define_node(0,PrimitiveSpec{Kind::Int32});
        eb.define_node(1,StructSpec{"ExternalChild",AggregateExt::Final,{},{{7,"number",0}}});
        eb.define_node(2,StructSpec{"ExternalOwner",AggregateExt::Final,{},{{2,"child",1,false,false,false,true}}});
        const auto ea=eb.freeze();
        for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2}){
            OperationBudget gb({100000,100000,64,1024*1024});
            BarePrimitiveProfile p{dds::cdr::Endianness::LITTLE,1024,8,version};
            DynamicTypeSupport support;
            check(support.create(TypeRef(ea,2),{p,p,{4,0,0,65536},true},gb,support)==Status::Ok);
            NativeData src,dst;
            check(support.create_sample(gb,src)==Status::Ok && support.create_sample(gb,dst)==Status::Ok);
            const auto path=nested(2,7);
            check(src.write(path,{Kind::Int32,std::int64_t{42}},gb)==Status::Ok);
            std::vector<std::uint8_t> bytes;
            check(support.serialize(src,gb,bytes)==Status::Ok && bytes==std::vector<std::uint8_t>({42,0,0,0}));
            check(support.deserialize_bare_exact({bytes.data(),bytes.size()},p,dst,gb)==Status::Ok);
            ValueInput value{};
            check(dst.read(path,value,gb)==Status::Ok && std::get<std::int64_t>(value.scalar)==42);
        }
    }
    // Boolean holder bitset은 native metadata로 보존하되 wire로 승격하지 않는다.
    {
        TypeArenaBuilder bb({{2,2},1000});bb.reserve_node();bb.reserve_node();
        bb.define_node(0,BitsetSpec{"Flags",1,{{"ready",0,1,Kind::Boolean}}});
        bb.define_node(1,StructSpec{"Envelope",AggregateExt::Final,{},{{1,"flags",0}}});
        const auto ba=bb.freeze();
        OperationBudget gb({100000,100000,64,1024*1024});
        for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2}){
            BarePrimitiveProfile p{dds::cdr::Endianness::LITTLE,1024,8,version};
            DynamicTypeSupport support;
            check(support.create(TypeRef(arena,1),{p,p,{4,0,0,65536},true},gb,support)==Status::Ok);
            const auto old=support.layout().identity();
            for(NodeId id:{0u,1u})
                check(support.create(TypeRef(ba,id),{p,p,{4,0,0,65536},true},gb,support)==Status::Unsupported &&
                    support.layout().identity()==old);
        }
    }
    // IR은 같은 layout의 선언 alias와 해소 index를 함께 보존한다.
    {
        TypeArenaBuilder ib({{3,2},1000});
        for(unsigned i=0;i<3;++i)ib.reserve_node();
        ib.define_node(0,PrimitiveSpec{Kind::Int32});
        ib.define_node(1,AliasSpec{"First",0});
        ib.define_node(2,AliasSpec{"Second",1});
        const auto ia=ib.freeze();
        OperationBudget gb({10000,10000,64,65536});
        ValueLayout layout;check(ValueLayout::compile(TypeRef(ia,2),gb,layout)==Status::Ok);
        SerializationIR ir;check(SerializationIR::lower_native(layout,gb,ir)==Status::Ok);
        check(ir.layout().identity()==layout.identity() && ir.entry_count()==3);
        const auto alias=ir.entry(layout.root()), primitive=ir.entry(ir.root());
        check(alias && alias->op==SerializationIR::Op::Alias && alias->resolved==ir.root());
        check(primitive && primitive->op==SerializationIR::Op::Primitive && primitive->resolved==ir.root());
        BarePrimitiveProfile p{dds::cdr::Endianness::BIG,32,4,dds::cdr::CdrVersion::XCDR1};
        WirePlan wire;
        check(WirePlan::compile(ir,p,dds::cdr::Xcdr2MapProfile::XTYPES_1_3_PRINTED,gb,wire)==Status::Ok);
        check(wire.layout().identity()==layout.identity() && wire.root()==ir.root() &&
            wire.entry(wire.root()).kind==Kind::Int32);
        DynamicTypeSupport support;
        check(support.create(layout,{p,p,{4,0,0,65536},true},gb,support)==Status::Ok);
        NativeData src,dst;check(support.create_sample(gb,src)==Status::Ok && support.create_sample(gb,dst)==Status::Ok);
        check(src.write({},{Kind::Int32,std::int64_t{0x01020304}},gb)==Status::Ok);
        std::vector<std::uint8_t> bytes;
        check(support.serialize(src,gb,bytes)==Status::Ok && bytes==std::vector<std::uint8_t>({1,2,3,4}));
        check(support.deserialize_bare_exact({bytes.data(),bytes.size()},p,dst,gb)==Status::Ok);
        OperationBudget exhausted({0,0,64,65536});
        check(SerializationIR::lower_native(layout,exhausted,ir)==Status::BudgetExceeded &&
            ir.layout().identity()==layout.identity() && ir.entry_count()==3);
    }
    // sequence<Node,1>으로 닫힌 순환은 수심별 count=1, 마지막 count=0.
    // XCDR1과 다른 XCDR2 DHEADER의 전체 길이 상한 때문에 같은 결론을 내리지 않는다.
    {
        TypeArenaBuilder rb({{2,2},1000});rb.reserve_node();rb.reserve_node();
        rb.define_node(0,StructSpec{"Node",AggregateExt::Final,{},{{1,"next",1}}});
        rb.define_node(1,SequenceSpec{0,1});
        const auto ra=rb.freeze();
        for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2}){
            OperationBudget gb({100000,100000,64,1024*1024});
            BarePrimitiveProfile p{dds::cdr::Endianness::LITTLE,16,1,version};
            DynamicTypeSupport support;
            check(support.create(TypeRef(ra,0),{p,p,{4,0,0,65536},true},gb,support)==Status::Ok);
            GraphSizeBound bound;
            check(support.maximum_size(gb,bound)==Status::Ok);
            check(bound.knowledge==(version==dds::cdr::CdrVersion::XCDR1?
                GraphSizeBound::Knowledge::Unbounded:GraphSizeBound::Knowledge::Unknown));
        }
    }
    // String8의 terminator와 String16의 UTF-16 byte length를 Core 크기 규칙과 대조.
    {
        TypeArenaBuilder sb({{2,0},10000});
        sb.reserve_node();sb.reserve_node();
        sb.define_node(0,StringSpec{Kind::String8,8});
        sb.define_node(1,StringSpec{Kind::String16,8});
        const auto sa=sb.freeze();
        OperationBudget gb({100000,100000,64,1024*1024});
        for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2}){
            BarePrimitiveProfile p{dds::cdr::Endianness::LITTLE,32,3,version};
            for(NodeId id:{0u,1u}){
                DynamicTypeSupport support;check(DynamicTypeSupport::create(TypeRef(sa,id),{p,p,{4,0,0,65536},true},gb,support)==Status::Ok);
                GraphSizeBound bound;check(support.maximum_size(gb,bound)==Status::Ok);
                check(bound.knowledge==GraphSizeBound::Knowledge::Exact && bound.bytes==(id==0u?13u:20u));
            }
        }
    }
}
