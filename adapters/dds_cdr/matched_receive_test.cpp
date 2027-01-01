// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/NativeConversion.hpp>
#include "DynamicTypeSupport.hpp"
#include "../../tests/allocation_failure_fixture.hpp"
using namespace dds::xtypes::detail;
static OperationBudget enough(){return OperationBudget({100000000,100000000,64,1000000000});}
constexpr DataAccessLimits cap{1,0,0,1024*1024};
static void profile_failures(){
    using V=dds::cdr::CdrVersion;
    using E=dds::cdr::Endianness;
    TypeArenaBuilder b({{2,2},1000});
    b.reserve_node();b.reserve_node();
    b.define_node(0,PrimitiveSpec{Kind::Int32});
    b.define_node(1,StructSpec{"Single",AggregateExt::Final,{},{{1,"value",0}}});
    const auto arena=b.freeze();
    // Primitive, FinalAggregate and WirePlan. Each header is produced by
    // the corresponding writer rather than assumed to have a fixed wire ID.
    for(unsigned mode:{0u,1u,2u})for(auto version:{V::XCDR1,V::XCDR2}){
        auto work=enough();
        const TypeRef type(arena,mode?1:0);
        ValueSelector field;
        if(mode)field.path.push_back(MemberSelector{1});
        const BarePrimitiveProfile profile{E::LITTLE,1024,32,version};
        DynamicSupportOptions options{profile,profile,cap,mode==2};
        options.tx_frame=options.rx_frame=SampleFraming::CoreTable60;
        DynamicTypeSupport rx;
        check(DynamicTypeSupport::create(type,options,work,rx)==Status::Ok);
        NativeData target;
        check(rx.create_sample(work,target)==Status::Ok);
        check(target.write(field,{Kind::Int32,std::int64_t{31}},work)==Status::Ok);
        std::vector<std::uint8_t> valid;
        for(unsigned variant:{0u,1u,2u}){
            auto writer=options;
            if(variant==1)writer.tx.endian=E::BIG;
            if(variant==2)writer.tx.version=version==V::XCDR1?V::XCDR2:V::XCDR1;
            DynamicTypeSupport tx;
            NativeData sample;
            check(DynamicTypeSupport::create(type,writer,work,tx)==Status::Ok);
            check(tx.create_sample(work,sample)==Status::Ok);
            check(sample.write(field,{Kind::Int32,std::int64_t{72}},work)==Status::Ok);
            std::vector<std::uint8_t> bytes;
            check(tx.serialize_framed(sample,work,bytes)==Status::Ok);
            if(!variant)valid=bytes;
            const ByteView input{bytes.data(),variant?bytes.size():3u};
            std::size_t consumed=123;
            check(rx.deserialize_framed_prefix(input,input.size,target,work,consumed)!=Status::Ok && consumed==123);
            check(rx.deserialize_framed_exact(input,target,work)!=Status::Ok);
        }
        OperationBudget denied({0,0,0,0});
        const ByteView packet{valid.data(),valid.size()};
        check(rx.deserialize_framed_exact(packet,target,denied)==Status::BudgetExceeded);
        std::vector<std::uint8_t> output{77};
        check(rx.serialize_framed(target,denied,output)==Status::BudgetExceeded);
        check(output.size()==1 && output.front()==77);
        ValueInput actual{};
        check(target.read(field,actual,work)==Status::Ok && std::get<std::int64_t>(actual.scalar)==31);
        check(rx.deserialize_framed_exact(packet,target,work)==Status::Ok);
        check(target.read(field,actual,work)==Status::Ok && std::get<std::int64_t>(actual.scalar)==72);
    }
}
static void explicit_map_editions(){
    using Edition=dds::cdr::Xcdr2MapProfile;
    using Profile=DynamicTypeSupport::ReceiveProfile;
    auto budget=enough();
    TypeArenaBuilder b({{3,3},1000});
    for(unsigned i=0;i<3;++i)b.reserve_node();
    b.define_node(0,PrimitiveSpec{Kind::Int32});
    b.define_node(1,StringSpec{Kind::String8,8});
    b.define_node(2,MapSpec{0,1,4});
    const TypeRef type(b.freeze(),2);
    const BarePrimitiveProfile p{dds::cdr::Endianness::LITTLE,1024,32};
    const Profile printed{p},counted{p,Edition::COUNTED};
    for(const auto& hint:{printed,counted}){
        const DynamicSupportOptions options{p,p,{8,0,0,65536},true,hint.map,hint.map};
        DynamicTypeSupport support;
        check(DynamicTypeSupport::create(type,options,budget,support)==Status::Ok);
        DynamicTypeSupport::DecodePolicy policy;
        check(DynamicTypeSupport::DecodePolicy::bind(support.layout(),support.layout(),options.limits,
              {printed,counted},{},SampleFraming::CoreTable60,budget,policy)==Status::Ok);
        check(policy.validate_decode_policy(support.profile())==Status::Ok);
        NativeData input,output;
        check(support.create_sample(budget,input)==Status::Ok);
        check(support.create_sample(budget,output)==Status::Ok);
        const MapKey key{Kind::Int32,std::int64_t{1}};
        check(input.insert_map({},key,{Kind::String8,std::string("abc")},budget)==Status::Ok);
        std::vector<std::uint8_t> wire;
        check(support.serialize(input,budget,wire)==Status::Ok);
        check(wire.size()==(hint.map==Edition::COUNTED?20u:16u));
        check(policy.decode_bare_exact({wire.data(),wire.size()},hint,output,budget)==Status::Ok);
        ValueInput value{};
        check(output.read({{key}},value,budget)==Status::Ok && std::get<std::string>(value.scalar)=="abc");
    }
}
// Reader recovery must not hide an unknown must-understand member
// in a discarded element. Absent optional fields remain admissible.
static void skipped_wire_must_understand(){
    for(auto policy:{TryConstruct::Trim,TryConstruct::UseDefault}){
        auto budget=enough();
        TypeArenaBuilder b({{7,12},10000});
        for(int i=0;i<7;++i)b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});
        b.define_node(1,StructSpec{"Item",AggregateExt::Mutable,{},{
            {1,"number",0},{2,"extra",0,false,true,true}}});
        b.define_node(2,StructSpec{"Item",AggregateExt::Mutable,{},{{1,"number",0}}});
        b.define_node(3,SequenceSpec{1,4});
        b.define_node(4,SequenceSpec{2,1});
        b.define_node(5,StructSpec{"Packet",AggregateExt::Final,{},{{1,"items",3}}});
        b.define_node(6,StructSpec{"Packet",AggregateExt::Final,{},{
            {1,"items",4,false,false,false,false,policy}}});
        const auto arena=b.freeze();
        for(auto encoding:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2}){
            const BarePrimitiveProfile profile{dds::cdr::Endianness::LITTLE,65536,100,encoding};
            DynamicSupportOptions options{profile,profile,{100,100,64,1048576},true};
            DynamicTypeSupport writer,reader;
            check(DynamicTypeSupport::create(TypeRef(arena,5),options,budget,writer)==Status::Ok);
            check(DynamicTypeSupport::create(TypeRef(arena,6),options,budget,reader)==Status::Ok);
            DynamicTypeSupport::ReceivePlan plan;
            check(DynamicTypeSupport::ReceivePlan::bind(writer.layout(),reader.layout(),options,budget,plan)==Status::Ok);
            NativeData from,to;
            check(writer.create_sample(budget,from)==Status::Ok);
            check(reader.create_sample(budget,to)==Status::Ok);
            const auto transfer=[&](){
                std::vector<std::uint8_t> bytes;
                check(writer.serialize(from,budget,bytes)==Status::Ok);
                return plan.decode_exact({bytes.data(),bytes.size()},to,budget);
            };
            const ValueSelector items{{MemberSelector{1}}};
            const ValueSelector extra{{MemberSelector{1},IndexSelector{1},MemberSelector{2}}};
            const ValueSelector number{{MemberSelector{1},IndexSelector{0},MemberSelector{1}}};
            check(from.resize(items,2,budget)==Status::Ok);
            check(transfer()==Status::Ok);
            std::size_t count=0;
            check(to.item_count(items,count,budget)==Status::Ok && count==(policy==TryConstruct::Trim?1u:0u));
            check(to.resize(items,1,budget)==Status::Ok);
            check(to.write(number,{Kind::Int32,std::int64_t{42}},budget)==Status::Ok);
            check(from.write(extra,{Kind::Int32,std::int64_t{7}},budget)==Status::Ok);
            check(transfer()==Status::Unsupported);
            ValueInput value{};
            check(to.read(number,value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==42);
            check(from.resize(items,1,budget)==Status::Ok);
            check(transfer()==Status::Ok);
        }
    }
}
static void deep_conversion(){
    constexpr unsigned levels=40;
    TypeArenaBuilder builder({{levels+1,levels},100000});
    for(unsigned i=0;i<=levels;++i)builder.reserve_node();
    ValueSelector path;
    for(unsigned i=0;i<levels;++i){
        builder.define_node(i,StructSpec{"Layer"+std::to_string(i),AggregateExt::Mutable,{},{{1,"child",i+1}}});
        path.path.push_back(MemberSelector{1});
    }
    builder.define_node(levels,PrimitiveSpec{Kind::Int32});
    auto work=enough();
    const TypeRef type(builder.freeze(),0);
    ValueLayout reader,writer;
    check(ValueLayout::compile(type,work,writer)==Status::Ok);
    check(ValueLayout::compile(type,work,reader)==Status::Ok);
    NativeConversionPlan plan;
    OperationBudget shallow({10000000,100000,8,10000000});
    check(NativeConversionPlan::make(reader,writer,shallow,plan)!=Status::Ok && !plan);
    check(NativeConversionPlan::make(reader,writer,work,plan)==Status::Ok);
    NativeData source,target;
    const DataAccessLimits limits{128,128,128,1024*1024};
    check(NativeData::create(writer,{},limits,work,source)==Status::Ok);
    check(NativeData::create(reader,{},limits,work,target)==Status::Ok);
    check(source.write(path,{Kind::Int32,std::int64_t{73}},work)==Status::Ok);
    check(NativeConversion::execute(plan,target,source,work)==Status::Ok);
    ValueInput value{};
    check(target.read(path,value,work)==Status::Ok && std::get<std::int64_t>(value.scalar)==73);
}

static void recursive_union(bool keyed){
    auto work=enough();
    const auto tree_type=[](Kind leaf,bool key){
        TypeArenaBuilder b({{4,8},10000});
        for(unsigned i=0;i<4;++i)b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});
        b.define_node(1,SequenceSpec{2,4});
        b.define_node(3,PrimitiveSpec{leaf});
        UnionSpec tree{"Tree",AggregateExt::Mutable,0,{
            {7,"children",1,{{std::int64_t{1}}}},
            {8,"value",3,{{std::int64_t{0},std::int64_t{2}}}}}};
        tree.id_policy=UnionIdPolicy::ReserveZero;
        tree.discriminator_key=key;
        b.define_node(2,std::move(tree));
        return TypeRef(b.freeze(),2);
    };
    const auto type=tree_type(Kind::Int32,keyed);
    // The recursive branch cannot hide an incompatible sibling.
    ValueLayout good,bad;
    check(ValueLayout::compile(type,work,good)==Status::Ok);
    check(ValueLayout::compile(tree_type(Kind::Boolean,keyed),work,bad)==Status::Ok);
    NativeConversionPlan rejected;
    check(NativeConversionPlan::make(good,bad,work,rejected,RepresentationId::Xcdr2)==Status::Unsupported && !rejected);
    check(ValueLayout::compile(tree_type(Kind::Int32,!keyed),work,bad)==Status::Ok);
    check(NativeConversionPlan::make(good,bad,work,rejected,RepresentationId::Xcdr2)==Status::Unsupported && !rejected);
    for(auto encoding:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2}){
      for(auto endian:{dds::cdr::Endianness::LITTLE,dds::cdr::Endianness::BIG}){
        const BarePrimitiveProfile profile{endian,65536,100,encoding};
        DynamicSupportOptions options{profile,profile,{100,100,64,1048576},true};
        DynamicTypeSupport writer,reader;
        check(DynamicTypeSupport::create(type,options,work,writer)==Status::Ok);
        check(DynamicTypeSupport::create(type,options,work,reader)==Status::Ok);
        DynamicTypeSupport::ReceivePlan plan;
        check(DynamicTypeSupport::ReceivePlan::bind(writer.layout(),reader.layout(),options,work,plan)==Status::Ok);
        NativeData source,target;
        check(writer.create_sample(work,source)==Status::Ok);
        check(reader.create_sample(work,target)==Status::Ok);
        const auto transfer=[&](){
            std::vector<std::uint8_t> bytes;
            check(writer.serialize(source,work,bytes)==Status::Ok && !bytes.empty());
            check(plan.decode_exact({bytes.data(),bytes.size()-1},target,work)!=Status::Ok);
            return plan.decode_exact({bytes.data(),bytes.size()},target,work);
        };
        const auto number=[](std::int64_t n){return ValueInput{Kind::Int32,n};};
        ValueSelector path;
        for(unsigned i=0;i<3;++i){
            check(source.select_union(path,number(1),work)==Status::Ok);
            path.path.push_back(MemberSelector{7});
            check(source.resize(path,1,work)==Status::Ok);
            path.path.push_back(IndexSelector{0});
        }
        check(source.write_union_branch(path,8,number(2),number(77),work)==Status::Ok);
        check(transfer()==Status::Ok);
        auto disc=path;
        disc.path.push_back(DiscriminatorSelector{});
        ValueInput tag{};
        check(target.read(disc,tag,work)==Status::Ok && std::get<std::int64_t>(tag.scalar)==2);
        path.path.push_back(MemberSelector{8});
        ValueInput actual{};
        check(target.read(path,actual,work)==Status::Ok && std::get<std::int64_t>(actual.scalar)==77);
        check(source.write_union_branch({},8,number(0),number(31),work)==Status::Ok);
        check(transfer()==Status::Ok);
        check(target.read({{MemberSelector{8}}},actual,work)==Status::Ok && std::get<std::int64_t>(actual.scalar)==31);
      }
    }
}

static void leased_graph_policy(){
    using E=dds::cdr::Endianness;
    using V=dds::cdr::CdrVersion;
    using Policy=DynamicTypeSupport::DecodePolicy;
    auto work=enough();
    TypeArenaBuilder b({{2,2},1000});
    b.reserve_node();b.reserve_node();
    b.define_node(0,PrimitiveSpec{Kind::Int32});
    b.define_node(1,StructSpec{"Record",AggregateExt::Final,{},{{1,"n",0}}});
    const TypeRef type(b.freeze(),1);
    const BarePrimitiveProfile p{E::LITTLE,1024,32,V::XCDR2},q{E::BIG,1024,32,V::XCDR1};
    ValueLayout layout;
    check(ValueLayout::compile(type,work,layout)==Status::Ok);
    Policy policy;
    const auto context=SampleFraming::CoreTable60;
    check(Policy::bind(layout,layout,cap,{},{{p},{q}},context,work,policy)==Status::Ok);
    const ValueSelector field{{MemberSelector{1}}};
    NativeData target;
    check(NativeData::create(layout,{},cap,work,target)==Status::Ok);
    for(auto profile:{p,q}){
        CdrBufferLease held;
        {
            DynamicSupportOptions options{profile,profile,cap,true};
            options.tx_frame=options.rx_frame=context;
            DynamicTypeSupport tx;
            check(DynamicTypeSupport::create(layout,options,work,tx)==Status::Ok);
            NativeData source;
            check(tx.create_sample(work,source)==Status::Ok);
            check(source.write(field,{Kind::Int32,std::int64_t{78}},work)==Status::Ok);
            std::vector<std::uint8_t> wire;
            check(tx.serialize_framed(source,work,wire)==Status::Ok);
            CdrSampleAttachment holder;
            check(CdrSampleAttachment::create({2048,2},work,holder)==Status::Ok);
            const ByteView body{wire.data(),wire.size()};
            check(holder.set_cdr_buffer(body,tx.profile(),work)==Status::Ok);
            check(holder.get_cdr_buffer(held)==Status::Ok);
            OperationBudget header_only({1,0,1,4});
            check(holder.set_cdr_buffer(body,tx.profile(),header_only)==Status::BudgetExceeded);
            CdrBufferLease same;
            check(holder.get_cdr_buffer(same)==Status::Ok && same.view().data==held.view().data);
            holder.clear();
            check(holder.get_cdr_buffer(same)==Status::NotFound && same.view().data==held.view().data);
            std::fill(wire.begin(),wire.end(),std::uint8_t{0});
        }
        ValidatedProfile bound;
        check(held.get_profile(bound)==Status::Ok && policy.validate_decode_policy(bound)==Status::Ok);
        check(target.write(field,{Kind::Int32,std::int64_t{19}},work)==Status::Ok);
        check(Policy::bind(layout,layout,cap,{},{{p},{p}},context,work,policy)==Status::InvalidArgument);
        OperationBudget short_budget({3,0,3,4});
        check(policy.decode_framed_exact(held.view(),target,short_budget)==Status::BudgetExceeded);
        check(short_budget.remaining().steps==0 && short_budget.remaining().bytes==0 && short_budget.remaining().depth==3);
        auto invalid=std::vector<std::uint8_t>(held.view().data,held.view().data+held.view().size);
        invalid[1]^=1;
        check(policy.decode_framed_exact({invalid.data(),invalid.size()},target,work)!=Status::Ok);
        check(policy.decode_framed_exact({invalid.data(),3},target,work)==Status::Malformed);
        ValueInput value{};
        check(target.read(field,value,work)==Status::Ok && std::get<std::int64_t>(value.scalar)==19);
        check(policy.decode_framed_exact(held.view(),target,work)==Status::Ok);
        check(target.read(field,value,work)==Status::Ok && std::get<std::int64_t>(value.scalar)==78);
    }
}

static void execution_parity(){
    using E=dds::cdr::Endianness;
    using V=dds::cdr::CdrVersion;
    TypeArenaBuilder b({{2,2},1000});
    b.reserve_node();b.reserve_node();
    b.define_node(0,PrimitiveSpec{Kind::Int32});
    b.define_node(1,StructSpec{"One",AggregateExt::Final,{},{{1,"value",0}}});
    auto arena=b.freeze();
    for(auto version:{V::XCDR1,V::XCDR2})for(auto order:{E::LITTLE,E::BIG}){
        const BarePrimitiveProfile profile{order,64,32,version};
        const std::vector<std::uint8_t> expected=order==E::BIG?std::vector<std::uint8_t>{1,2,3,4}:
                                                               std::vector<std::uint8_t>{4,3,2,1};
        for(unsigned mode=0;mode<4;++mode){
            auto work=enough();
            DynamicTypeSupport codec;
            const TypeRef type(arena,mode%2);
            ValueSelector field;
            if(mode%2)field.path.emplace_back(MemberSelector{1});
            check(DynamicTypeSupport::create(type,{profile,profile,cap,mode>=2},work,codec)==Status::Ok);
            NativeData sample;
            check(codec.create_sample(work,sample)==Status::Ok);
            check(sample.write(field,{Kind::Int32,std::int64_t{0x01020304}},work)==Status::Ok);
            std::vector<std::uint8_t> bytes{9};
            OperationBudget zero({0,0,0,0});
            check(codec.serialize(sample,zero,bytes)==Status::BudgetExceeded && bytes==std::vector<std::uint8_t>{9});
            check(codec.serialize(sample,work,bytes)==Status::Ok && bytes==expected);
            check(sample.write(field,{Kind::Int32,std::int64_t{17}},work)==Status::Ok);
            bytes.insert(bytes.begin(),0xaa);
            bytes.push_back(0xbb);
            const ByteView input{bytes.data()+1,4};
            check(codec.deserialize_bare_exact(input,profile,sample,zero)==Status::BudgetExceeded);
            for(std::size_t n:{0u,1u,2u,3u,5u})
                check(codec.deserialize_bare_exact({input.data,n},profile,sample,work)!=Status::Ok);
            ValueInput actual{};
            check(sample.read(field,actual,work)==Status::Ok && std::get<std::int64_t>(actual.scalar)==17);
            check(codec.deserialize_bare_exact(input,profile,sample,work)==Status::Ok);
            check(sample.read(field,actual,work)==Status::Ok && std::get<std::int64_t>(actual.scalar)==0x01020304);
        }
    }
}

int main(){
    execution_parity();
    leased_graph_policy();
    recursive_union(false);
    recursive_union(true);
    deep_conversion();
    explicit_map_editions();
    skipped_wire_must_understand();
    profile_failures();
    // A matched receive is scoped to one writer layout and one immutable
    // reader binding. Never borrow the reader TX profile or skip conversion.
    for(bool framed:{false,true}){
        auto work=enough();
        TypeArenaBuilder wb({{3,4},10000}),rb({{2,4},10000});
        for(unsigned i=0;i<3;++i)wb.reserve_node();
        for(unsigned i=0;i<2;++i)rb.reserve_node();
        wb.define_node(0,StringSpec{Kind::String8,16});
        wb.define_node(1,PrimitiveSpec{Kind::Int32});
        wb.define_node(2,StructSpec{"Packet",AggregateExt::Appendable,{},{
            {1,"text",0,false,false,false,true},{2,"tail",1}}});
        rb.define_node(0,StringSpec{Kind::String8,3});
        rb.define_node(1,StructSpec{"Packet",AggregateExt::Appendable,{},{
            {1,"text",0,false,false,false,false,TryConstruct::Trim}}});
        const TypeRef reader(rb.freeze(),1);
        const BarePrimitiveProfile profile{dds::cdr::Endianness::LITTLE,1024,32,dds::cdr::CdrVersion::XCDR2};
        DynamicSupportOptions options{profile,profile,cap,true};
        if(framed)options.tx_frame=options.rx_frame=SampleFraming::CoreTable60;
        DynamicTypeSupport tx;
        std::shared_ptr<const DynamicTypeSupport> rx,other;
        check(DynamicTypeSupport::create(TypeRef(wb.freeze(),2),options,work,tx)==Status::Ok);
        check(DynamicTypeSupport::create("Packet",reader,options,work,rx)==Status::Ok);
        auto distinct=options;
        distinct.limits={2,0,0,1024*1024};
        check(DynamicTypeSupport::create("Packet",reader,distinct,work,other)==Status::Ok);
        NativeData source;
        OwnedSample target;
        SampleRef dst;
        ConstSampleRef read;
        check(tx.create_sample(work,source)==Status::Ok);
        check(rx->create_data(work,target)==Status::Ok);
        check(rx->borrow_data(target,dst)==Status::Ok && rx->borrow_data(target,read)==Status::Ok);
        const ValueSelector path{{MemberSelector{1}}};
        const auto writer=tx.layout();
        DynamicTypeSupport::MatchedReceive match;
        check(rx->deserialize_matched(match,writer,{},dst,work)==Status::Precondition);
        check(rx->prepare_receive_from(writer,work,match)==Status::Ok);
        OperationBudget denied({0,0,0,0});
        check(rx->prepare_receive_from(writer,denied,match)==Status::BudgetExceeded);
        for(const auto& value:{std::string("abcdef"),std::string("xyz789")}){
            check(source.write(path,{Kind::String8,value},work)==Status::Ok);
            std::vector<std::uint8_t> bytes;
            check((framed?tx.serialize_framed(source,work,bytes):tx.serialize(source,work,bytes))==Status::Ok);
            const ByteView input{bytes.data(),bytes.size()};
            check(other->deserialize_matched(match,writer,input,dst,work)==Status::Precondition);
            check(rx->deserialize_matched(match,rx->layout(),input,dst,work)==Status::Precondition);
            check(rx->deserialize_matched(match,writer,input,dst,work)==Status::Ok);
            check(rx->deserialize_matched(match,writer,{bytes.data(),bytes.size()-1},dst,work)!=Status::Ok);
            check(rx->deserialize_matched(match,writer,input,dst,denied)==Status::BudgetExceeded);
            // No reference to the external writer value or the transport buffer may escape.
            std::fill(bytes.begin(),bytes.end(),std::uint8_t{0});
            check(source.write(path,{Kind::String8,std::string("new")},work)==Status::Ok);
            ValueInput actual{};
            check(rx->get(read,path,work,actual)==Status::Ok &&
                  std::get<std::string>(actual.scalar)==value.substr(0,3));
            check(source.write(path,{Kind::String8,value},work)==Status::Ok);
        }
        std::vector<std::uint8_t> payload;
        check((framed?tx.serialize_framed(source,work,payload):tx.serialize(source,work,payload))==Status::Ok);
        const ByteView packet{payload.data(),payload.size()};
        check(rx->prepare_receive_from({},work,match)==Status::InvalidArgument);
        check(rx->deserialize_matched(match,{},packet,dst,work)==Status::InvalidArgument);
        check(rx->deserialize_matched(match,writer,packet,{},work)==Status::Precondition);
        OwnedSample foreign;
        SampleRef foreign_ref;
        check(other->create_data(work,foreign)==Status::Ok);
        check(other->borrow_data(foreign,foreign_ref)==Status::Ok);
        check(rx->deserialize_matched(match,writer,packet,foreign_ref,work)==Status::Precondition);
        check(other->deserialize_matched(match,writer,packet,foreign_ref,work)==Status::Precondition);
        auto tx_only=options;
        tx_only.rx.reset();tx_only.rx_frame.reset();
        std::shared_ptr<const DynamicTypeSupport> no_rx;
        check(DynamicTypeSupport::create("Packet",reader,tx_only,work,no_rx)==Status::Ok);
        check(no_rx->prepare_receive_from(writer,work,match)==Status::Unsupported);
        check(tx.prepare_receive_from(writer,work,match)==Status::Precondition);
        check(rx->deserialize_matched(match,writer,packet,dst,work)==Status::Ok);
        auto bad=payload;
        bad.push_back(0x11);
        check(rx->deserialize_matched(match,writer,{bad.data(),bad.size()},dst,work)!=Status::Ok);
        if(framed){
            bad=payload;bad.front()=0xff;
            check(rx->deserialize_matched(match,writer,{bad.data(),bad.size()},dst,work)!=Status::Ok);
        }
        ValueInput stable{};
        check(rx->get(read,path,work,stable)==Status::Ok && std::get<std::string>(stable.scalar)=="xyz");
        DynamicTypeSupport::MatchedReceive old;
        check(other->prepare_receive_from(writer,work,old)==Status::Ok);
        foreign=OwnedSample{};
        foreign_ref=SampleRef{};
        other.reset();
        check(rx->deserialize_matched(old,writer,packet,dst,work)==Status::Precondition);
        // A named binding to an existing PSM root must keep its own identity,
        // even when that root and the original reader share a layout.
        BindingDataReference root;
        check(rx->create_sample(work,root)==Status::Ok);
        std::shared_ptr<const DynamicTypeSupport> bound;
        OwnedSample adopted;
        SampleRef ref;
        check(DynamicTypeSupport::bind("Packet",root,options,work,bound,adopted)==Status::Ok);
        check(bound->borrow_data(adopted,ref)==Status::Ok);
        check(bound->deserialize_matched(match,writer,packet,ref,work)==Status::Precondition);
        DynamicTypeSupport::MatchedReceive prepared;
        check(bound->prepare_receive_from(writer,work,prepared)==Status::Ok);
        check(bound->deserialize_matched(prepared,writer,packet,ref,work)==Status::Ok);
        // A failed replacement must leave the original writer usable.
        ValueLayout alternate;
        check(ValueLayout::compile(writer.model_type(),work,alternate)==Status::Ok);
        check(alternate.identity()!=writer.identity());
        for(unsigned k=0;k<512;++k){
            Status st;
            {FailAllocation fail(k);st=rx->prepare_receive_from(alternate,work,match);}
            if(st==Status::Ok){
                check(k>0);
                check(rx->deserialize_matched(match,writer,packet,dst,work)==Status::Precondition);
                check(rx->deserialize_matched(match,alternate,packet,dst,work)==Status::Ok);
                break;
            }
            check(rx->deserialize_matched(match,writer,packet,dst,work)==Status::Ok);
            check(k!=511);
        }
        check(rx->prepare_receive_from(rx->layout(),work,match)==Status::Ok);
        // A prepared exact-layout match delegates to the existing decoder.
        std::vector<std::uint8_t> exact;
        check(rx->serialize(read,work,exact)==Status::Ok);
        check(rx->deserialize_matched(match,rx->layout(),{exact.data(),exact.size()},dst,work)==Status::Ok);
        target=OwnedSample{};
        check(rx->deserialize_matched(match,rx->layout(),{exact.data(),exact.size()},dst,work)==Status::Precondition);
    }
}
