// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include "../../tests/test_check.hpp"
#include "DynamicCodec.hpp"
#include <dds/xtypes/detail/SerializationIR.hpp>
#include "StaticTypeSupport.hpp"
#include "DynamicExecutionTypeSupport.hpp"
#include "TextTypeSupportConversion.hpp"
#include "CollectionTypeSupportConversion.hpp"
#include "StructureTypeSupportConversion.hpp"
#include "ScalarTypeSupportConversion.hpp"
#include "PrimitiveArrayXcdr2.hpp"
#include "PrimitiveSequenceXcdr2.hpp"
#include <cmath>
#include <cstdlib>
#include <array>

using namespace dds::xtypes::detail;
namespace {
OperationBudget enough(){return OperationBudget({4000000,4000000,64,64*1024*1024});}
constexpr DataAccessLimits cap{1,0,0,4*1024*1024};
// Native control blocks and staged replacements have their own storage quota.
constexpr std::size_t sample_storage_bytes=64*1024;
ValueSelector at(std::uint64_t i){return ValueSelector{{IndexSelector{i}}};}
}
template<std::size_t N> static void array_candidate(){
    struct Record {std::array<std::uint8_t,N> values;bool valid;};
    using Codec=StaticFinalStructCodec<Record,StaticArrayField<1,&Record::values>,StaticField<2,&Record::valid>>;
    const StaticScalarProfile profile{dds::cdr::CdrVersion::XCDR2,dds::cdr::Endianness::BIG,N+1};
    Record target{};
    target.values.fill(7);
    std::vector<std::uint8_t> wire(N+1,9);
    wire.back()=2;
    auto budget=enough();
    const ByteView bytes{wire.data(),wire.size()};
    check(Codec::decode_bare_exact(bytes,profile,target,budget)==Status::Malformed);
    check(!target.valid && std::all_of(target.values.begin(),target.values.end(),[](auto v){return v==7;}));
    wire.back()=1;
    OperationBudget tiny({100000,100000,64,N});
    check(Codec::decode_bare_exact(bytes,profile,target,tiny)==Status::BudgetExceeded);
    check(!target.valid && target.values.front()==7 && target.values.back()==7);
    check(Codec::decode_bare_exact(bytes,profile,target,budget)==Status::Ok);
    check(target.valid && std::all_of(target.values.begin(),target.values.end(),[](auto v){return v==9;}));
}
int main(){
    array_candidate<1023>();
    array_candidate<1024>();
    // Verify lookup cost at powers of two and across byte boundaries.
    for(std::size_t n=0;;n=n*2+1){
        std::size_t expected=1;
        for(auto remaining=n;remaining;remaining/=2)++expected;
        check(binary_lookup_steps(n)==expected);
        if(n==(std::numeric_limits<std::size_t>::max)())break;
        check(binary_lookup_steps(n+1)==expected+1);
    }
    // Dense slots, sparse reversed IDs. Exercise both sides of the old
    // staging threshold and the new bounded bulk path in either byte order.
    for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2})
    for(auto order:{dds::cdr::Endianness::BIG,dds::cdr::Endianness::LITTLE})
    for(unsigned count:{8u,9u,128u,129u}){
        auto work=enough();
        TypeArenaBuilder builder({{2,512},1000000});
        builder.reserve_node();builder.reserve_node();
        builder.define_node(0,PrimitiveSpec{Kind::Int32});
        StructSpec spec{"Boundary",AggregateExt::Final,{},{}};
        for(unsigned i=0;i<count;++i)
            spec.members.push_back({3*(count-i),"v"+std::to_string(i),0});
        builder.define_node(1,std::move(spec));
        const BarePrimitiveProfile profile{order,1024,512,version};
        DynamicTypeSupport support;
        check(DynamicTypeSupport::create(TypeRef(builder.freeze(),1),{profile,profile,cap,true},work,support)==Status::Ok);
        NativeData src,dst;
        check(support.create_sample(work,src)==Status::Ok && support.create_sample(work,dst)==Status::Ok);
        const ValueInput one{Kind::Int32,std::int64_t{1}};
        OperationBudget denied({100,100,0,1024});
        check(src.write({{MemberSelector{3}}},one,denied)==Status::BudgetExceeded);
        check(src.write({{MemberSelector{4}}},one,work)==Status::NotFound);
        for(unsigned i=0;i<count;++i)
            check(src.write({{MemberSelector{3*(count-i)}}},{Kind::Int32,std::int64_t{i+1}},work)==Status::Ok);
        std::vector<std::uint8_t> wire{99};
        OperationBudget short_work({1+2*count,1+2*count,4,4096});
        check(support.serialize(src,short_work,wire)==Status::BudgetExceeded && wire.size()==1 && wire[0]==99);
        check(support.serialize(src,work,wire)==Status::Ok && wire.size()==4*count);
        const ValueSelector first{{MemberSelector{3*count}}};
        check(dst.write(first,{Kind::Int32,std::int64_t{-17}},work)==Status::Ok);
        ConstBoundAccess snapshot;
        const auto layout=dst.layout();
        check(dst.bind_read(layout,snapshot)==Status::Ok);
        const LayoutAddress address{layout.identity(),layout.root(),0};
        ValueInput saved{};
        check(dst.write(first,{Kind::Int32,std::int64_t{2147483648LL}},work)==Status::InvalidArgument);
        std::size_t used=73;
        check(support.deserialize_bare_prefix({wire.data(),wire.size()-1},profile,dst,work,used)==Status::Malformed);
        check(used==73);
        if(count<=128){
            OperationBudget limited({100000,100000,64,count*(sizeof(ValueInput)+sizeof(FixedScalarValue))});
            check(support.deserialize_bare_exact({wire.data(),wire.size()},profile,dst,limited)==Status::BudgetExceeded);
        }
        check(snapshot.read_slot(1,address,saved,work)==Status::Ok && std::get<std::int64_t>(saved.scalar)==-17);
        check(support.deserialize_bare_exact({wire.data(),wire.size()},profile,dst,work)==Status::Ok);
        check(snapshot.read_slot(1,address,saved,work)==Status::Precondition);
        for(unsigned i=0;i<count;++i){
            ValueInput v{};
            const auto offset=order==dds::cdr::Endianness::BIG?3u:0u;
            check(wire[4*i+offset]==i+1 && dst.read({{MemberSelector{3*(count-i)}}},v,work)==Status::Ok);
            check(std::get<std::int64_t>(v.scalar)==i+1);
        }
    }
    // Required FINAL scalar roots reuse their storage. A bad last member must
    // leave the earlier fields and prefix progress unchanged.
    for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2})
    for(auto order:{dds::cdr::Endianness::BIG,dds::cdr::Endianness::LITTLE}){
        auto work=enough();
        TypeArenaBuilder builder({{4,8},10000});
        for(unsigned i=0;i<4;++i)builder.reserve_node();
        builder.define_node(0,PrimitiveSpec{Kind::Int32});
        builder.define_node(1,PrimitiveSpec{Kind::Int64});
        builder.define_node(2,PrimitiveSpec{Kind::Boolean});
        builder.define_node(3,StructSpec{"Fixed",AggregateExt::Final,{},
            {{5,"id",0},{8,"ticks",1},{13,"active",2}}});
        const BarePrimitiveProfile profile{order,1024,32,version};
        DynamicTypeSupport support;
        check(DynamicTypeSupport::create(TypeRef(builder.freeze(),3),{profile,profile,cap,true},work,support)==Status::Ok);
        NativeData sample;
        check(support.create_sample(work,sample)==Status::Ok);
        const ValueSelector key{{MemberSelector{5}}},flag{{MemberSelector{13}}};
        check(sample.write(key,{Kind::Int32,std::int64_t{23}},work)==Status::Ok);
        check(sample.write(flag,{Kind::Boolean,true},work)==Status::Ok);
        std::vector<std::uint8_t> bytes;
        check(support.serialize(sample,work,bytes)==Status::Ok);
        const auto extent=bytes.size();
        check(extent==(version==dds::cdr::CdrVersion::XCDR1?17u:13u));
        // Two visits of 13 logical bytes plus the double output debit.
        std::vector<std::uint8_t> marker{0xa5};
        OperationBudget tx_short({100,100,4,26+2*extent-1});
        check(support.serialize(sample,tx_short,marker)==Status::BudgetExceeded);
        check(marker.size()==1 && marker.front()==0xa5);
        OperationBudget tx_exact({100,100,4,26+2*extent});
        check(support.serialize(sample,tx_exact,marker)==Status::Ok && marker==bytes);
        check(tx_exact.remaining().bytes==0);
        check(sample.write(key,{Kind::Int32,std::int64_t{42}},work)==Status::Ok);
        bytes.back()=2;
        std::size_t used=99;
        check(support.deserialize_bare_prefix({bytes.data(),extent},profile,sample,work,used)==Status::Malformed && used==99);
        bytes.back()=1;
        const auto rx_bytes=2*extent+3*(sizeof(ValueInput)+sizeof(FixedScalarValue))+13;
        OperationBudget rx_short({100,100,4,rx_bytes-1});
        check(support.deserialize_bare_prefix({bytes.data(),extent},profile,sample,rx_short,used)==Status::BudgetExceeded);
        check(used==99);
        bytes.push_back(0);
        check(support.deserialize_bare_exact({bytes.data(),bytes.size()},profile,sample,work)==Status::Malformed);
        check(support.deserialize_bare_exact({bytes.data(),extent-1},profile,sample,work)==Status::Malformed);
        ValueInput v{};
        check(sample.read(key,v,work)==Status::Ok && std::get<std::int64_t>(v.scalar)==42);
        DataStorageUsage before{},after{};
        check(sample.storage_usage(before)==Status::Ok);
        check(support.deserialize_bare_prefix({bytes.data(),bytes.size()},profile,sample,work,used)==Status::Ok && used==extent);
        for(int i=0;i<10000;++i){
            auto single=enough();
            check(support.deserialize_bare_exact({bytes.data(),extent},profile,sample,single)==Status::Ok);
        }
        check(sample.storage_usage(after)==Status::Ok && before.charged_bytes==after.charged_bytes &&
              before.peak_charged_bytes==after.peak_charged_bytes);
        check(sample.read(key,v,work)==Status::Ok && std::get<std::int64_t>(v.scalar)==23);
    }
    // Independently stream each value through the cursor codec. Cover
    // alignment, signed widening, a late invalid Boolean and the fallback.
    for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2})
    for(auto order:{dds::cdr::Endianness::BIG,dds::cdr::Endianness::LITTLE})
    for(unsigned count:{9u,32u,33u}){
        auto work=enough();
        TypeArenaBuilder builder({{6,128},100000});
        for(unsigned i=0;i<6;++i)builder.reserve_node();
        builder.define_node(0,PrimitiveSpec{Kind::Int8});
        builder.define_node(1,PrimitiveSpec{Kind::Float64});
        builder.define_node(2,PrimitiveSpec{Kind::UInt16});
        builder.define_node(3,PrimitiveSpec{Kind::Float32});
        builder.define_node(4,PrimitiveSpec{Kind::Boolean});
        StructSpec spec{"MixedSensor",AggregateExt::Final,{},{}};
        for(unsigned i=0;i<count;++i)
            spec.members.push_back({2*i+1,"channel"+std::to_string(i),i+1==count?4u:i%4});
        builder.define_node(5,std::move(spec));
        const BarePrimitiveProfile profile{order,1024,128,version};
        DynamicTypeSupport support;
        check(DynamicTypeSupport::create(TypeRef(builder.freeze(),5),{profile,profile,cap,true},work,support)==Status::Ok);
        NativeData src,dst;
        check(support.create_sample(work,src)==Status::Ok && support.create_sample(work,dst)==Status::Ok);
        dds::cdr::CdrBuffer ref(version,order,1024);
        const std::int8_t signed_byte=-126;
        const double position=-42.125;
        const std::uint16_t pressure=65530;
        const float velocity=0.25f;
        for(unsigned i=0;i<count;++i){
            const ValueSelector field{{MemberSelector{2*i+1}}};
            if(i+1==count){
                check(src.write(field,{Kind::Boolean,true},work)==Status::Ok);
                check(dds::cdr::ValueCodec::write_bool(ref,true));
            }else if(i%4==0){
                check(src.write(field,{Kind::Int8,std::int64_t{signed_byte}},work)==Status::Ok);
                check(ref.write_scalar(&signed_byte,1));
            }else if(i%4==1){
                check(src.write(field,{Kind::Float64,position},work)==Status::Ok);
                check(ref.write_scalar(&position,8));
            }else if(i%4==2){
                check(src.write(field,{Kind::UInt16,std::uint64_t{pressure}},work)==Status::Ok);
                check(ref.write_scalar(&pressure,2));
            }else{
                check(src.write(field,{Kind::Float32,velocity},work)==Status::Ok);
                check(ref.write_scalar(&velocity,4));
            }
        }
        std::vector<std::uint8_t> wire;
        check(support.serialize(src,work,wire)==Status::Ok && wire==ref.bytes());
        ConstBoundAccess snapshot;
        const auto layout=dst.layout();
        check(dst.bind_read(layout,snapshot)==Status::Ok);
        const LayoutAddress first{layout.identity(),layout.root(),0};
        std::size_t used=71;
        wire.back()=2;
        check(support.deserialize_bare_prefix({wire.data(),wire.size()},profile,dst,work,used)==Status::Malformed);
        check(used==71);
        wire.back()=1;
        ValueInput v{};
        check(snapshot.read_slot(1,first,v,work)==Status::Ok && std::get<std::int64_t>(v.scalar)==0);
        check(support.deserialize_bare_exact({wire.data(),wire.size()},profile,dst,work)==Status::Ok);
        check(snapshot.read_slot(1,first,v,work)==Status::Precondition);
        check(dst.read({{MemberSelector{1}}},v,work)==Status::Ok && std::get<std::int64_t>(v.scalar)==signed_byte);
        check(dst.read({{MemberSelector{3}}},v,work)==Status::Ok && std::get<double>(v.scalar)==position);
        check(dst.read({{MemberSelector{5}}},v,work)==Status::Ok && std::get<std::uint64_t>(v.scalar)==pressure);
        check(dst.read({{MemberSelector{7}}},v,work)==Status::Ok && std::get<float>(v.scalar)==velocity);
        check(support.serialize(dst,work,wire)==Status::Ok && wire==ref.bytes());
    }
    // Widened carriers must not truncate or overwrite a previously stored value.
    {
        auto work=enough();
        FixedScalarValue result{false};
        const auto put=[&](Kind k,const ScalarValue& value){
            return FixedScalarStorage::prepare(PrimitiveSpec{k},k,value,work,result);
        };
        OperationBudget exact({1,1,4,4});
        check(FixedScalarStorage::prepare(PrimitiveSpec{Kind::Int32},Kind::Int64,
              std::int64_t{123},exact,result)==Status::InvalidArgument);
        check(!std::get<bool>(result) && exact.remaining().steps==1);
        check(FixedScalarStorage::prepare(PrimitiveSpec{Kind::Int32},Kind::Int32,
              std::int64_t{123},exact,result)==Status::Ok);
        check(!exact.remaining().steps && !exact.remaining().items && !exact.remaining().bytes);
        check(put(Kind::Int32,std::int64_t{-2147483648LL})==Status::Ok);
        check(put(Kind::Int32,std::int64_t{-2147483649LL})==Status::InvalidArgument);
        check(put(Kind::Int32,std::int64_t{2147483648LL})==Status::InvalidArgument);
        check(put(Kind::Int32,std::uint64_t{1})==Status::InvalidArgument);
        check(std::get<std::int64_t>(result)==-2147483648LL);
        check(put(Kind::Byte,std::uint64_t{255})==Status::Ok);
        check(put(Kind::Byte,std::uint64_t{256})==Status::InvalidArgument);
        check(put(Kind::Char16,std::uint64_t{0xd800})==Status::InvalidArgument);
        check(std::get<std::uint64_t>(result)==255);
        check(put(Kind::Boolean,true)==Status::Ok);
        check(put(Kind::Boolean,std::int64_t{1})==Status::InvalidArgument);
        check(std::get<bool>(result));
    }
    // The writer layout owns the tail. Reader policy applies only after
    // successful exact decoding, including validation of the omitted field.
    for(auto ext:{AggregateExt::Appendable,AggregateExt::Mutable}){
        auto work=enough();
        TypeArenaBuilder wb({{3,4},10000}),rb({{2,4},10000});
        for(unsigned i=0;i<3;++i)wb.reserve_node();
        for(unsigned i=0;i<2;++i)rb.reserve_node();
        wb.define_node(0,StringSpec{Kind::String8,16});
        wb.define_node(1,PrimitiveSpec{Kind::Int32});
        wb.define_node(2,StructSpec{"Packet",ext,{},{
            {1,"text",0,false,false,false,true},{2,"tail",1}}});
        rb.define_node(0,StringSpec{Kind::String8,3});
        rb.define_node(1,StructSpec{"Packet",ext,{},{
            {1,"text",0,false,false,false,false,TryConstruct::Trim}}});
        ValueLayout writer,reader;
        check(ValueLayout::compile(TypeRef(wb.freeze(),2),work,writer)==Status::Ok);
        check(ValueLayout::compile(TypeRef(rb.freeze(),1),work,reader)==Status::Ok);
        const BarePrimitiveProfile profile{dds::cdr::Endianness::LITTLE,1024,32,dds::cdr::CdrVersion::XCDR2};
        const DynamicSupportOptions options{profile,profile,cap,true};
        DynamicTypeSupport tx;
        check(DynamicTypeSupport::create(writer,options,work,tx)==Status::Ok);
        DynamicTypeSupport::ReceivePlan rx;
        check(DynamicTypeSupport::ReceivePlan::bind(writer,reader,options,work,rx)==Status::Ok);
        NativeData src,dst;
        check(tx.create_sample(work,src)==Status::Ok);
        check(NativeData::create(reader,{},cap,work,dst)==Status::Ok);
        const ValueSelector text_path{{MemberSelector{1}}};
        check(src.write(text_path,{Kind::String8,std::string("abcdef")},work)==Status::Ok);
        check(dst.write(text_path,{Kind::String8,std::string("old")},work)==Status::Ok);
        std::vector<std::uint8_t> bytes;
        check(tx.serialize(src,work,bytes)==Status::Ok && !bytes.empty());
        ValueInput value{};
        check(rx.decode_exact({bytes.data(),bytes.size()-1},dst,work)!=Status::Ok);
        check(dst.read(text_path,value,work)==Status::Ok && std::get<std::string>(value.scalar)=="old");
        check(rx.decode_exact({bytes.data(),bytes.size()},dst,work)==Status::Ok);
        check(dst.read(text_path,value,work)==Status::Ok && std::get<std::string>(value.scalar)=="abc");
    }
    {
        auto budget=enough();
        const StaticScalarProfile profile{dds::cdr::CdrVersion::XCDR2,dds::cdr::Endianness::LITTLE,64};
        std::shared_ptr<const StaticTypeSupport<std::int32_t>> support,other;
        check(StaticTypeSupport<std::int32_t>::create("I32",profile,budget,support)==Status::Ok);
        check(StaticTypeSupport<std::int32_t>::create("I32",profile,budget,other)==Status::Ok);
        {
            const TypeSupport& base_support=*support;
            auto shared_value=std::make_shared<std::int32_t>(13);
            ConstSampleRef weak_value;
            check(support->borrow_sample(shared_value,weak_value)==Status::Ok);
            std::int32_t observed_value=0;
            check(support->get(weak_value,budget,observed_value)==Status::Ok && observed_value==13);
            shared_value.reset();
            check(support->get(weak_value,budget,observed_value)==Status::Precondition);
            ValidatedProfile bound_profile;
            check(base_support.get_profile(bound_profile)==Status::Ok && bound_profile &&
                  bound_profile.body().version==profile.version && bound_profile.body().endian==profile.endian &&
                  bound_profile.body().max_bytes==profile.max_bytes && !bound_profile.framing());
            std::uint16_t header_id=77;
            check(resolve_header_id(bound_profile,header_id)==Status::Unsupported && header_id==77);
            auto requested_profile=bound_profile.value();
            ValidatedProfile confirmed;
            check(ValidatedProfile::validate(requested_profile,bound_profile,confirmed)==Status::Ok);
            requested_profile.body.max_bytes=0;
            check(ValidatedProfile::validate(requested_profile,bound_profile,confirmed)==Status::InvalidArgument);
            check(support->validate_decode_policy(confirmed)==Status::Ok &&
                  other->validate_decode_policy(confirmed)==Status::Unsupported);
            const std::uint8_t zero_body[5]{};
            std::int32_t decoded=42,scratch=3;
            std::uint8_t output_bytes[4]{};
            std::size_t output_count=77;
            check(support->encode_direct(decoded,{output_bytes,3},budget,output_count)==Status::LimitExceeded &&
                  output_count==0);
            check(support->encode_direct(decoded,{output_bytes,4},budget,output_count)==Status::Ok && output_count==4);
            std::size_t used=77;
            check(support->deserialize_bare_prefix({zero_body,5},4,decoded,budget,used)==Status::Ok &&
                  decoded==0 && used==4);
            check(support->decode_with_staging({zero_body,3},decoded,scratch,budget)!=Status::Ok && decoded==0);
            check(support->decode_with_staging({zero_body,4},decoded,decoded,budget)==Status::InvalidArgument);
        }
        OwnedSample sample;
        check(support->create_data(budget,sample)==Status::Ok && other->delete_data(sample)==Status::Precondition);
        SampleRef writable;
        ConstSampleRef readable;
        check(support->borrow_data(sample,writable)==Status::Ok);
        check(support->borrow_data(sample,readable)==Status::Ok);
        const std::vector<std::uint8_t> bytes{7,0,0,0};
        check(support->deserialize({bytes.data(),bytes.size()},writable,budget)==Status::Ok);
        std::vector<std::uint8_t> actual;
        check(support->serialize(readable,budget,actual)==Status::Ok && actual==bytes);
        check(other->serialize(readable,budget,actual)==Status::Precondition && actual==bytes);
        std::int32_t scalar=0;
        check(support->get(readable,budget,scalar)==Status::Ok && scalar==7);
        auto no_work=OperationBudget({0,0,0,0});
        check(support->set(writable,19,no_work)==Status::BudgetExceeded);
        check(support->get(readable,budget,scalar)==Status::Ok && scalar==7);
        check(support->set(writable,8,budget)==Status::Ok);
        check(support->get(readable,budget,scalar)==Status::Ok && scalar==8);
        std::string text="saved";
        const TypeSupport& abstract=*support;
        check(abstract.data_to_string(readable,0,budget,text)==Status::LimitExceeded && text=="saved");
        check(abstract.data_to_string(readable,1,budget,text)==Status::Ok && text=="8");
        check(other->data_to_string(readable,1,budget,text)==Status::Precondition && text=="8");
        writable={};readable={};
        const std::vector<std::uint8_t> next{11,0,0,0};
        check(from_cdr_buffer(*support,{next.data(),next.size()},budget,sample)==Status::Ok);
        check(to_cdr_buffer(*support,sample,budget,actual)==Status::Ok && actual==next);
        check(from_cdr_buffer(*support,{bytes.data(),bytes.size()-1},budget,sample)==Status::Malformed);
        check(to_cdr_buffer(*support,sample,budget,actual)==Status::Ok && actual==next);
        check(support->borrow_data(sample,readable)==Status::Ok);
        check(support->delete_data(sample)==Status::Ok && !sample);
        check(support->serialize(readable,budget,actual)==Status::Precondition && actual==next);
    }
    {
        auto budget=enough();
        const StaticTextSupportProfile profile{{dds::cdr::CdrVersion::XCDR2,dds::cdr::Endianness::LITTLE,64},3};
        std::shared_ptr<const StaticTypeSupport<std::string>> support;
        check(StaticTypeSupport<std::string>::create("Text",profile,budget,support)==Status::Ok);
        const std::vector<std::uint8_t> bytes{4,0,0,0,'d','d','s',0};
        OwnedSample sample;
        check(from_cdr_buffer(*support,{bytes.data(),bytes.size()},budget,sample)==Status::Ok);
        auto invalid=bytes;invalid[4]=0xff;
        check(from_cdr_buffer(*support,{invalid.data(),invalid.size()},budget,sample)==Status::Malformed);
        std::vector<std::uint8_t> actual;
        check(to_cdr_buffer(*support,sample,budget,actual)==Status::Ok && actual==bytes);
        OwnedSample other;
        check(support->create_data(budget,other)==Status::Ok);
        SampleRef write;ConstSampleRef read;
        check(support->borrow_data(other,write)==Status::Ok && support->borrow_data(sample,read)==Status::Ok);
        check(support->copy_data(read,write,budget)==Status::Ok);
        check(to_cdr_buffer(*support,other,budget,actual)==Status::Ok && actual==bytes);
        // typed 값 접근도 같은 소유권·wire cap·UTF 검사를 사용하며 실패 시 기존 값을 유지한다.
        std::string text="saved";
        auto denied=OperationBudget({0,0,0,0});
        check(support->get_text(read,denied,text)==Status::BudgetExceeded && text=="saved");
        check(support->get_text(read,budget,text)==Status::Ok && text=="dds");
        check(support->data_to_string(read,4,budget,text)==Status::LimitExceeded && text=="dds");
        check(support->data_to_string(read,5,budget,text)==Status::Ok && text=="\"dds\"");
        check(support->set_text(write,"\"\\\n",budget)==Status::Ok);
        ConstSampleRef readable_other;
        check(support->borrow_data(other,readable_other)==Status::Ok);
        check(support->data_to_string(readable_other,12,budget,text)==Status::Ok &&
            text=="\"\\\"\\\\\\u000a\"");
        check(support->copy_data(read,write,budget)==Status::Ok);
        check(support->set_text(write,"long",budget)==Status::LimitExceeded);
        check(support->set_text(write,std::string(1,static_cast<char>(0xff)),budget)==Status::InvalidArgument);
        check(to_cdr_buffer(*support,other,budget,actual)==Status::Ok && actual==bytes);
        check(support->set_text(write,"new",budget)==Status::Ok);
        const std::vector<std::uint8_t> updated{4,0,0,0,'n','e','w',0};
        check(to_cdr_buffer(*support,other,budget,actual)==Status::Ok && actual==updated);
    }
    {
        // UTF-16 pair는 두 code unit이며 단독 surrogate 또는 초과 bound는 발행하지 않는다.
        auto budget=enough();
        using Text=std::u16string;
        const StaticTextSupportProfile profile{{dds::cdr::CdrVersion::XCDR2,dds::cdr::Endianness::BIG,64},2};
        std::shared_ptr<const StaticTypeSupport<Text>> support;
        check(StaticTypeSupport<Text>::create("Wide",profile,budget,support)==Status::Ok);
        OwnedSample sample;
        SampleRef write;ConstSampleRef read;
        check(support->create_data(budget,sample)==Status::Ok && support->borrow_data(sample,write)==Status::Ok);
        check(support->borrow_data(sample,read)==Status::Ok);
        const Text pair{char16_t{0xd83d},char16_t{0xde00}};
        check(support->set_text(write,pair,budget)==Status::Ok);
        check(support->set_text(write,Text(1,char16_t{0xd83d}),budget)==Status::InvalidArgument);
        check(support->set_text(write,u"abc",budget)==Status::LimitExceeded);
        Text actual;
        check(support->get_text(read,budget,actual)==Status::Ok && actual==pair);
        std::string diagnostic="saved";
        check(support->data_to_string(read,13,budget,diagnostic)==Status::LimitExceeded && diagnostic=="saved");
        check(support->data_to_string(read,14,budget,diagnostic)==Status::Ok && diagnostic=="\"\\ud83d\\ude00\"");
        // 공통 TypeSupport 진입점에서 동일 UTF-16의 static/dynamic 진단과 실패 보존을 대조한다.
        TypeArenaBuilder builder({{1,1},1000});
        builder.reserve_node();builder.define_node(0,StringSpec{Kind::String16,2});
        const BarePrimitiveProfile dynamic_wire{profile.wire.endian,64,2,profile.wire.version};
        std::shared_ptr<const DynamicExecutionTypeSupport> dynamic;
        check(DynamicExecutionTypeSupport::create("Wide",TypeRef(builder.freeze(),0),
            {dynamic_wire,dynamic_wire,cap},budget,dynamic)==Status::Ok);
        OwnedSample dyn_sample;
        SampleRef dyn_write;ConstSampleRef dyn_read;
        check(dynamic->create_data(budget,dyn_sample)==Status::Ok &&
            dynamic->borrow_data(dyn_sample,dyn_write)==Status::Ok &&
            dynamic->borrow_data(dyn_sample,dyn_read)==Status::Ok);
        // view 입력은 dynamic binding owner의 UTF와 code-unit bound를 공유한다.
        check(dynamic->set_text(dyn_write,std::u16string_view(pair),budget)==Status::Ok);
        check(dynamic->set_text(dyn_write,std::u16string_view(u"abc"),budget)==Status::LimitExceeded);
        check(dynamic->set_text(dyn_write,std::u16string_view(pair.data(),1),budget)==Status::InvalidArgument);
        check(dynamic->set_text(dyn_write,std::string_view("wrong kind"),budget)==Status::InvalidArgument);
        check(dynamic->set_text(write,std::u16string_view(pair),budget)==Status::Precondition);
        auto no_work=OperationBudget({0,0,0,0});
        Text dyn_value=u"saved";
        check(dynamic->get_text(dyn_read,no_work,dyn_value)==Status::BudgetExceeded && dyn_value==u"saved");
        check(dynamic->get_text(dyn_read,budget,dyn_value)==Status::Ok && dyn_value==pair);
        const TypeSupport& common=*dynamic;
        std::string dyn_diagnostic="saved";
        check(common.data_to_string(dyn_read,13,budget,dyn_diagnostic)==Status::LimitExceeded && dyn_diagnostic=="saved");
        check(common.data_to_string(dyn_read,14,budget,dyn_diagnostic)==Status::Ok && dyn_diagnostic==diagnostic);
        // SUP_CONVERT는 서로 다른 binding을 각 소유자로 확인하고 exact String16 값만 발행한다.
        check(dynamic->set_text(dyn_write,std::u16string_view(u"A"),budget)==Status::Ok);
        check(copy_text_to_dynamic(*support,read,*dynamic,dyn_write,budget)==Status::Ok);
        {
            NativeData text_sample;
            Text text_result;
            check(TextTypeSupportConversion::create_dynamic_sample(*support,Text(u"A"),*dynamic,
                  text_sample,budget)==Status::Ok);
            check(TextTypeSupportConversion::create_sample(*dynamic,text_sample,*support,text_result,budget)
                  ==Status::Ok && text_result==u"A");
            std::string encoded_text;
            check(read_text(DataSyntax::Json,"\"\\ud83d\\ude00\"",text_sample,budget)==Status::Ok);
            check(read_text(DataSyntax::Json,"\"\\ud83d\"",text_sample,budget)==Status::Malformed);
            check(TextTypeSupportConversion::create_sample(*dynamic,text_sample,*support,text_result,budget)
                  ==Status::Ok && text_result==pair);
            check(write_text(DataSyntax::Json,text_sample,budget,encoded_text)==Status::Ok &&
                  encoded_text=="\"\xf0\x9f\x98\x80\"");
            check(read_text(DataSyntax::Xml," &amp;",text_sample,budget)==Status::Ok);
            check(read_text(DataSyntax::Xml,"&unknown;",text_sample,budget)==Status::Malformed);
            check(write_text(DataSyntax::Xml,text_sample,budget,encoded_text)==Status::Ok && encoded_text==" &amp;");
            check(read_text(DataSyntax::Xml,"<![CDATA[<]]>&amp;",text_sample,budget)==Status::Ok);
            check(read_text(DataSyntax::Xml,"<![CDATA[abc",text_sample,budget)==Status::Malformed);
            check(read_text(DataSyntax::Xml,"]]>",text_sample,budget)==Status::Malformed);
            check(write_text(DataSyntax::Xml,text_sample,budget,encoded_text)==Status::Ok &&
                  encoded_text=="&lt;&amp;");
            check(read_text(DataSyntax::Xml,"&#x1F600;",text_sample,budget)==Status::Ok);
            check(read_text(DataSyntax::Json,"\"\\u0000\"",text_sample,budget)==Status::Malformed);
        }
        check(dynamic->get_text(dyn_read,budget,dyn_value)==Status::Ok && dyn_value==pair);
        check(support->set_text(write,u"A",budget)==Status::Ok);
        check(copy_text_from_dynamic(*dynamic,dyn_read,*support,write,budget)==Status::Ok);
        check(support->get_text(read,budget,actual)==Status::Ok && actual==pair);
        check(copy_text_to_dynamic(*support,read,*dynamic,write,budget)==Status::Precondition);
        check(copy_text_from_dynamic(*dynamic,dyn_read,*support,dyn_write,budget)==Status::Precondition);
        std::shared_ptr<const StaticTypeSupport<Text>> narrow;
        check(StaticTypeSupport<Text>::create("NarrowWide",{profile.wire,1},budget,narrow)==Status::Ok);
        OwnedSample narrow_sample;
        SampleRef narrow_write;ConstSampleRef narrow_read;
        check(narrow->create_data(budget,narrow_sample)==Status::Ok &&
            narrow->borrow_data(narrow_sample,narrow_write)==Status::Ok &&
            narrow->borrow_data(narrow_sample,narrow_read)==Status::Ok);
        check(narrow->set_text(narrow_write,u"A",budget)==Status::Ok);
        check(copy_text_from_dynamic(*dynamic,dyn_read,*narrow,narrow_write,budget)==Status::LimitExceeded);
        check(narrow->get_text(narrow_read,budget,actual)==Status::Ok && actual==u"A");
        // owned candidate는 cap 실패 시 caller 값도 유지하고 성공 후에만 소비한다.
        Text candidate=pair;
        check(narrow->set_text_candidate(narrow_write,std::move(candidate),budget)==Status::LimitExceeded &&
            candidate==pair);
        check(support->set_text_candidate(write,std::move(candidate),budget)==Status::Ok &&
            candidate.empty());
        check(support->get_text(read,budget,actual)==Status::Ok && actual==pair);
    }
    {
        // 64KiB를 넘는 String8에서 중간 source 사본 없이 양방향 checked transfer와 Core byte를 대조한다.
        constexpr std::size_t units=70000;
        auto budget=enough();
        TypeArenaBuilder builder({{1,1},1000});
        builder.reserve_node();builder.define_node(0,StringSpec{Kind::String8,static_cast<std::uint32_t>(units)});
        const auto arena=builder.freeze();
        for(auto endian:{dds::cdr::Endianness::LITTLE,dds::cdr::Endianness::BIG}){
            const StaticTextSupportProfile static_profile{{dds::cdr::CdrVersion::XCDR2,endian,units+5},units};
            const BarePrimitiveProfile dynamic_profile{endian,units+5,units,dds::cdr::CdrVersion::XCDR2};
            std::shared_ptr<const StaticTypeSupport<std::string>> stat;
            std::shared_ptr<const DynamicExecutionTypeSupport> dyn;
            check(StaticTypeSupport<std::string>::create("String",static_profile,budget,stat)==Status::Ok);
            check(DynamicExecutionTypeSupport::create("String",TypeRef(arena,0),
                {dynamic_profile,dynamic_profile,{1,0,0,1024*1024}},budget,dyn)==Status::Ok);
            OwnedSample static_sample,dynamic_sample;
            SampleRef static_write,dynamic_write;
            ConstSampleRef static_read,dynamic_read;
            check(stat->create_data(budget,static_sample)==Status::Ok && dyn->create_data(budget,dynamic_sample)==Status::Ok);
            check(stat->borrow_data(static_sample,static_write)==Status::Ok &&
                stat->borrow_data(static_sample,static_read)==Status::Ok &&
                dyn->borrow_data(dynamic_sample,dynamic_write)==Status::Ok &&
                dyn->borrow_data(dynamic_sample,dynamic_read)==Status::Ok);
            check(stat->set_text(static_write,std::string(units,'x'),budget)==Status::Ok);
            OperationBudget transfer({3*units+2,units,32,2*units});
            check(copy_text_to_dynamic(*stat,static_read,*dyn,dynamic_write,transfer)==Status::Ok &&
                transfer.remaining().bytes==0);
            std::vector<std::uint8_t> static_wire,dynamic_wire;
            check(to_cdr_buffer(*stat,static_sample,budget,static_wire)==Status::Ok && static_wire.size()==units+5);
            check(to_cdr_buffer(*dyn,dynamic_sample,budget,dynamic_wire)==Status::Ok && dynamic_wire==static_wire);
            check(stat->set_text(static_write,"saved",budget)==Status::Ok);
            check(copy_text_from_dynamic(*dyn,dynamic_read,*stat,static_write,budget)==Status::Ok);
            check(to_cdr_buffer(*stat,static_sample,budget,static_wire)==Status::Ok && static_wire==dynamic_wire);
        }
    }
    {
        // 실제 dynamic execution TX profile의 최대값을 기존 Core encapsulation과 대조한다.
        TypeArenaBuilder builder({{3,3},1000});
        builder.reserve_node();builder.reserve_node();builder.reserve_node();
        builder.define_node(0,PrimitiveSpec{Kind::Boolean});
        builder.define_node(1,StringSpec{Kind::String8,32});
        builder.define_node(2,StringSpec{Kind::String8,0});
        const auto arena=builder.freeze();
        auto budget=enough();
        const BarePrimitiveProfile profile{dds::cdr::Endianness::LITTLE,8,2};
        DynamicSupportOptions options{profile,profile,cap,true};
        std::shared_ptr<const DynamicExecutionTypeSupport> bare,framed,bounded,unbounded,legacy;
        check(DynamicExecutionTypeSupport::create("Bare",TypeRef(arena,0),options,budget,bare)==Status::Ok);
        check(DynamicExecutionTypeSupport::create("Bounded",TypeRef(arena,1),options,budget,bounded)==Status::Ok);
        check(DynamicExecutionTypeSupport::create("Unknown",TypeRef(arena,2),options,budget,unbounded)==Status::Ok);
        options.tx_frame=SampleFraming::CoreTable60;
        check(DynamicExecutionTypeSupport::create("Framed",TypeRef(arena,0),options,budget,framed)==Status::Ok);
        options.graph=false;options.tx_frame.reset();
        check(DynamicExecutionTypeSupport::create("Legacy",TypeRef(arena,0),options,budget,legacy)==Status::Ok);
        GraphSizeBound bound{GraphSizeBound::Knowledge::Unbounded,77};
        auto denied=OperationBudget({0,0,0,0});
        check(bare->maximum_serialized_size(denied,bound)==Status::BudgetExceeded &&
            bound.knowledge==GraphSizeBound::Knowledge::Unbounded && bound.bytes==77);
        check(bare->maximum_serialized_size(budget,bound)==Status::Ok &&
            bound.knowledge==GraphSizeBound::Knowledge::Exact && bound.bytes==1);
        check(framed->maximum_serialized_size(budget,bound)==Status::Ok &&
            bound.knowledge==GraphSizeBound::Knowledge::Exact && bound.bytes==8);
        OwnedSample sample;
        std::vector<std::uint8_t> frame;
        check(framed->create_data(budget,sample)==Status::Ok &&
            to_cdr_buffer(*framed,sample,budget,frame)==Status::Ok && frame.size()==bound.bytes);
        {
            using Policy=DynamicTypeSupport::DecodePolicy;
            std::shared_ptr<PublicDynamicTypeSupport> facade;
            auto facade_options=options;
            facade_options.graph=true;
            check(PublicDynamicTypeSupport::create_type_support("Facade",TypeRef(arena,0),facade_options,
                  budget,facade)==Status::Ok);
            TypeRef facade_type;
            check(facade->get_type(budget,facade_type)==Status::Ok && facade_type.same_snapshot(TypeRef(arena,0)));
            const auto execution_pin=facade->execution();
            check(PublicDynamicTypeSupport::delete_type_support(facade)==Status::Ok && !facade &&
                  execution_pin->get_type_name()=="Facade");
            NativeData converted_value;
            bool extracted=false;
            check(ScalarTypeSupportConversion::create_dynamic_sample(*framed,true,budget,converted_value)==Status::Ok);
            check(ScalarTypeSupportConversion::create_sample(converted_value,budget,extracted)==Status::Ok && extracted);
            std::string token_text;
            check(read_text(DataSyntax::Json,"1",converted_value,budget)==Status::Malformed);
            check(write_text(DataSyntax::Json,converted_value,budget,token_text)==Status::Ok && token_text=="true");
            check(read_text(DataSyntax::Xml,"<![CDATA[tr]]>&#117;e",converted_value,budget)==Status::Ok);
            check(read_text(DataSyntax::Xml,"&amp;#49;",converted_value,budget)==Status::Malformed);
            check(read_text(DataSyntax::Xml,"&#x30;",converted_value,budget)==Status::Ok);
            check(write_text(DataSyntax::Xml,converted_value,budget,token_text)==Status::Ok && token_text=="false");
            check(read_text(DataSyntax::Xml," 0 ",converted_value,budget)==Status::Ok);
            check(write_text(DataSyntax::Xml,converted_value,budget,token_text)==Status::Ok && token_text=="false");
            const DynamicTypeSupport::ReceiveProfile little{profile};
            auto big=little;
            big.body.endian=dds::cdr::Endianness::BIG;
            const auto rx_layout=framed->layout();
            Policy policy;
            NativeData received;
            check(framed->create_sample(budget,received)==Status::Ok);
            const ByteView packet{frame.data(),frame.size()};
            check(policy.decode_framed_exact(packet,received,budget)==Status::Unsupported);
            check(Policy::bind(rx_layout,rx_layout,options.limits,{little},{big,little},
                  SampleFraming::CoreTable60,budget,policy)==Status::Ok);
            check(Policy::bind(rx_layout,rx_layout,options.limits,{},{little,little},
                  SampleFraming::CoreTable60,budget,policy)==Status::InvalidArgument);
            check(policy.decode_framed_exact(packet,received,budget)==Status::Ok);
            check(policy.validate_decode_policy(framed->profile())==Status::Ok);
            {
                auto short_rx=little;
                short_rx.body.max_bytes=3;
                for(auto context:{SampleFraming::CoreTable60,SampleFraming::CoreTable39FourOctet}){
                    auto small=options;
                    small.graph=true;
                    small.tx=short_rx.body;
                    small.tx_frame=context;
                    auto unchanged=framed;
                    check(DynamicExecutionTypeSupport::create("ShortTx",TypeRef(arena,0),small,budget,unchanged)
                          ==Status::LimitExceeded && unchanged==framed);
                    small.tx_frame.reset();
                    small.rx=short_rx.body;
                    small.rx_frame=context;
                    check(DynamicExecutionTypeSupport::create("ShortRx",TypeRef(arena,0),small,budget,unchanged)
                          ==Status::LimitExceeded && unchanged==framed);
                    check(Policy::bind(rx_layout,rx_layout,options.limits,{little},{short_rx},context,budget,policy)
                          ==Status::LimitExceeded);
                    check(policy.decode_framed_exact(packet,received,budget)==Status::Ok);
                }
                Policy short_bare;
                check(Policy::bind(rx_layout,rx_layout,options.limits,{short_rx},{},
                      SampleFraming::CoreTable60,budget,short_bare)==Status::Ok);
                const std::uint8_t octet[]{1};
                check(short_bare.decode_bare_exact({octet,1},short_rx,received,budget)==Status::Ok);
            }
            {
                auto v1=little;
                v1.body.version=dds::cdr::CdrVersion::XCDR1;
                v1.map=dds::cdr::Xcdr2MapProfile::COUNTED;
                auto counted=big;
                counted.map=dds::cdr::Xcdr2MapProfile::COUNTED;
                Policy mixed;
                check(Policy::bind(rx_layout,rx_layout,options.limits,{v1,little},{v1,little},
                      SampleFraming::CoreTable60,budget,mixed)==Status::Ok);
                check(Policy::bind(rx_layout,rx_layout,options.limits,{},{v1,little,counted},
                      SampleFraming::CoreTable60,budget,mixed)==Status::InvalidArgument);
                check(mixed.validate_decode_policy(framed->profile())==Status::Ok);
                check(mixed.decode_framed_exact(packet,received,budget)==Status::Ok);
                const std::uint8_t one[]{1};
                auto hint=v1;
                hint.map=little.map;
                check(mixed.decode_bare_exact({one,1},hint,received,budget)==Status::Ok);
                hint=little;hint.map=counted.map;
                check(mixed.decode_bare_exact({one,1},hint,received,budget)==Status::Unsupported);
                check(Policy::bind(rx_layout,rx_layout,options.limits,{hint,little},{},
                      SampleFraming::CoreTable60,budget,mixed)==Status::Ok);
                ValidatedProfile bare_rx;
                check(framed->get_receive_profile(bare_rx)==Status::Ok);
                check(mixed.validate_decode_policy(bare_rx)==Status::Ok);
                check(mixed.validate_decode_policy(bare->profile())==Status::Unsupported);
                auto duplicate_v1=v1;duplicate_v1.map=little.map;
                check(Policy::bind(rx_layout,rx_layout,options.limits,{v1,duplicate_v1},{},
                      SampleFraming::CoreTable60,budget,mixed)==Status::InvalidArgument);
                check(Policy::bind(rx_layout,rx_layout,options.limits,{},{little,hint},
                      SampleFraming::CoreTable60,budget,mixed)==Status::InvalidArgument);
                check(mixed.decode_bare_exact({one,1},hint,received,budget)==Status::Ok);
                check(mixed.decode_bare_exact({one,1},little,received,budget)==Status::Ok);
                check(Policy::bind(rx_layout,rx_layout,options.limits,{},{little,v1},
                      SampleFraming::CoreTable60,budget,mixed)==Status::Ok);
            }
            CdrSampleAttachment attachment;
            CdrBufferLease held;
            check(CdrSampleAttachment::create({16,2},budget,attachment)==Status::Ok);
            check(attachment.set_cdr_buffer(packet,framed->profile(),budget)==Status::Ok);
            check(attachment.get_cdr_buffer(held)==Status::Ok && held.view().data!=packet.data);
            check(attachment.set_cdr_buffer(packet,framed->profile(),budget)==Status::Ok);
            check(attachment.set_cdr_buffer(packet,framed->profile(),budget)==Status::LimitExceeded);
            attachment.clear();
            check(attachment.get_cdr_buffer(held)==Status::NotFound && held.view().size==packet.size);
            ValidatedProfile captured;
            check(held.get_profile(captured)==Status::Ok && captured.framing()==SampleFraming::CoreTable60);
            check(attachment.set_cdr_buffer(held.view(),captured,budget)==Status::Ok);
            check(attachment.set_cdr_buffer(packet,captured,budget)==Status::LimitExceeded);
            held={};
            check(attachment.set_cdr_buffer({packet.data,3},captured,budget)==Status::Malformed);
            check(attachment.set_cdr_buffer(packet,captured,budget)==Status::Ok);
            std::uint16_t header_id=0;
            check(resolve_header_id(framed->profile(),header_id)==Status::Ok &&
                  header_id==static_cast<std::uint16_t>((unsigned(frame[0])<<8)|frame[1]));
            check(policy.decode_framed_exact({frame.data(),3},received,budget)==Status::Malformed);
            const std::uint8_t boolean_value=1;
            check(policy.decode_bare_exact({&boolean_value,1},big,received,budget)==Status::Unsupported);
            check(policy.decode_bare_exact({&boolean_value,1},little,received,budget)==Status::Ok);
            check(Policy::bind(rx_layout,rx_layout,options.limits,{},{big},
                  SampleFraming::CoreTable60,budget,policy)==Status::Ok);
            check(policy.decode_framed_exact(packet,received,budget)==Status::Unsupported);
            check(policy.decode_bare_exact({&boolean_value,1},little,received,budget)==Status::Unsupported);
        }
        check(bounded->maximum_serialized_size(budget,bound)==Status::Ok &&
            bound.knowledge==GraphSizeBound::Knowledge::Exact && bound.bytes==37);
        check(legacy->maximum_serialized_size(budget,bound)==Status::Unsupported && bound.bytes==37);
        check(unbounded->maximum_serialized_size(budget,bound)==Status::Ok &&
            bound.knowledge==GraphSizeBound::Knowledge::Unknown && bound.bytes==0);

        SizeProof proof;
        check(!proof && framed->prove_size(budget,proof)==Status::Ok && proof);
        check(proof.ir().same_snapshot(framed->semantic_ir()) &&
              proof.profile().framing()==SampleFraming::CoreTable60 && proof.maximum().bytes==8);
        check(bare->prove_size(denied,proof)==Status::BudgetExceeded && proof.maximum().bytes==8);
        check(legacy->prove_size(budget,proof)==Status::Unsupported && proof.maximum().bytes==8);
        const TypeSupport& bounded_base=*bounded;
        check(bounded_base.get_serialized_sample_max_size(budget,bound)==Status::Ok &&
              bound.knowledge==GraphSizeBound::Knowledge::Exact && bound.bytes==37);
        // 같은 실행 옵션 소유자에서 TX framing과 RX framing을 독립적으로 선택한다.
        // 호출자가 options를 재사용/변경해도 기존 immutable support의 admission은 바뀌지 않는다.
        std::shared_ptr<const DynamicExecutionTypeSupport> receive_framed,receive_disabled;
        options.graph=true;
        options.rx_frame=SampleFraming::CoreTable60;
        check(DynamicExecutionTypeSupport::create("ReceiveFramed",TypeRef(arena,0),options,budget,receive_framed)==Status::Ok);
        options.rx_frame.reset();options.rx.reset();
        check(DynamicExecutionTypeSupport::create("ReceiveDisabled",TypeRef(arena,0),options,budget,receive_disabled)==Status::Ok);
        ValidatedProfile rx_profile;
        check(receive_framed->get_receive_profile(rx_profile)==Status::Ok &&
              rx_profile.framing()==SampleFraming::CoreTable60);
        check(receive_disabled->get_receive_profile(rx_profile)==Status::Unsupported &&
              rx_profile.layout().identity()==receive_framed->layout().identity());
        OwnedSample received;
        check(from_cdr_buffer(*receive_framed,{frame.data(),frame.size()},budget,received)==Status::Ok);
        std::vector<std::uint8_t> actual;
        check(to_cdr_buffer(*receive_framed,received,budget,actual)==Status::Ok && actual==std::vector<std::uint8_t>{0});
        ConstSampleRef read;
        check(receive_framed->borrow_data(received,read)==Status::Ok);
        std::size_t measured=0;
        check(receive_framed->serialized_size(read,budget,measured)==Status::Ok && measured==1);
        const std::uint8_t one=1;
        SampleRef write;
        check(receive_framed->borrow_data(received,write)==Status::Ok);
        check(receive_framed->deserialize({&one,1},write,budget)==Status::Malformed);
        check(to_cdr_buffer(*receive_framed,received,budget,actual)==Status::Ok && actual==std::vector<std::uint8_t>{0});
        // TX framed + RX bare support는 caller의 rx reset 뒤에도 원래 bare RX를 사용한다.
        check(from_cdr_buffer(*framed,{&one,1},budget,sample)==Status::Ok);
        check(to_cdr_buffer(*framed,sample,budget,actual)==Status::Ok && actual.size()==8 && actual!=frame);
        check(receive_disabled->create_data(budget,received)==Status::Ok);
        check(receive_disabled->borrow_data(received,write)==Status::Ok);
        check(receive_disabled->deserialize({&one,1},write,budget)==Status::Unsupported);
        check(to_cdr_buffer(*receive_disabled,received,budget,actual)==Status::Ok && actual==std::vector<std::uint8_t>{0});
    }
    {
        // 정적 Int32 sequence의 기존 XCDR2 codec, 공통 TypeSupport 및 atomic 실패 경계를 확인한다.
        auto budget=enough();
        using Sequence=std::vector<std::int32_t>;
        const StaticXcdr2SequenceSupportProfile profile{dds::cdr::Endianness::LITTLE,3,64};
        std::shared_ptr<const StaticTypeSupport<Sequence>> support;
        check(StaticTypeSupport<Sequence>::create("Numbers",profile,budget,support)==Status::Ok);
        const std::vector<std::uint8_t> bytes{2,0,0,0,7,0,0,0,8,0,0,0};
        OwnedSample sample;
        check(from_cdr_buffer(*support,{bytes.data(),bytes.size()},budget,sample)==Status::Ok);
        std::vector<std::uint8_t> actual;
        check(to_cdr_buffer(*support,sample,budget,actual)==Status::Ok && actual==bytes);
        OwnedSample target;
        check(support->create_data(budget,target)==Status::Ok);
        SampleRef write;ConstSampleRef read;
        check(support->borrow_data(target,write)==Status::Ok && support->borrow_data(sample,read)==Status::Ok);
        check(support->copy_data(read,write,budget)==Status::Ok);
        auto truncated=bytes;truncated.pop_back();
        check(support->deserialize({truncated.data(),truncated.size()},write,budget)==Status::Malformed);
        check(to_cdr_buffer(*support,target,budget,actual)==Status::Ok && actual==bytes);
        auto no_work=OperationBudget({0,0,0,0});
        check(support->deserialize({bytes.data(),bytes.size()},write,no_work)==Status::BudgetExceeded);
        check(to_cdr_buffer(*support,target,budget,actual)==Status::Ok && actual==bytes);
        const std::vector<std::uint8_t> empty{0,0,0,0};
        check(support->deserialize({empty.data(),empty.size()},write,budget)==Status::Ok);
        check(to_cdr_buffer(*support,target,budget,actual)==Status::Ok && actual==empty);
    }
    {
        // 고정 extent, 양 endian, 동일 binding copy, 실패 시 표본 보존.
        using Array=std::array<std::int32_t,3>;
        for(auto endian:{dds::cdr::Endianness::LITTLE,dds::cdr::Endianness::BIG}){
            auto budget=enough();
            std::shared_ptr<const StaticTypeSupport<Array>> support,other;
            const StaticXcdr2ArraySupportProfile profile{endian,12};
            check(StaticTypeSupport<Array>::create("Fixed",profile,budget,support)==Status::Ok);
            const auto saved=support;
            check(StaticTypeSupport<Array>::create("Fixed",{endian,11},budget,support)==Status::LimitExceeded && support==saved);
            check(StaticTypeSupport<Array>::create("Fixed",profile,budget,other)==Status::Ok);
            const std::vector<std::uint8_t> bytes=endian==dds::cdr::Endianness::LITTLE?
                std::vector<std::uint8_t>{7,0,0,0,255,255,255,255,8,0,0,0}:
                std::vector<std::uint8_t>{0,0,0,7,255,255,255,255,0,0,0,8};
            OwnedSample sample,target;
            check(support->create_data(budget,sample)==Status::Ok);
            std::vector<std::uint8_t> actual;
            check(to_cdr_buffer(*support,sample,budget,actual)==Status::Ok && actual==std::vector<std::uint8_t>(12,0));
            check(from_cdr_buffer(*support,{bytes.data(),bytes.size()},budget,sample)==Status::Ok);
            SampleRef write;ConstSampleRef read;
            check(support->create_data(budget,target)==Status::Ok);
            check(support->borrow_data(target,write)==Status::Ok && support->borrow_data(sample,read)==Status::Ok);
            std::size_t size=0;
            check(support->serialized_size(read,budget,size)==Status::Ok && size==12);
            check(other->serialize(read,budget,actual)==Status::Precondition);
            check(support->copy_data(read,write,budget)==Status::Ok);
            check(to_cdr_buffer(*support,target,budget,actual)==Status::Ok && actual==bytes);
            check(support->deserialize({bytes.data(),bytes.size()-1},write,budget)==Status::Malformed);
            auto trailing=bytes;trailing.push_back(0);
            check(support->deserialize({trailing.data(),trailing.size()},write,budget)==Status::Malformed);
            auto denied=OperationBudget({0,0,0,0});
            check(support->deserialize({bytes.data(),bytes.size()},write,denied)==Status::BudgetExceeded);
            check(to_cdr_buffer(*support,target,budget,actual)==Status::Ok && actual==bytes);
        }
    }
    {
        // 명시 Boolean profile에 한해 0/1 octet collection을 기존 strict codec으로 연결한다.
        auto budget=enough();
        using Seq=std::vector<std::uint8_t>;
        using Arr=std::array<std::uint8_t,2>;
        std::shared_ptr<const StaticTypeSupport<Seq>> seq;
        std::shared_ptr<const StaticTypeSupport<Arr>> arr;
        check(StaticTypeSupport<Seq>::create("Flags",{dds::cdr::Endianness::LITTLE,2,16},budget,seq)==Status::Ok);
        check(StaticTypeSupport<Arr>::create("FixedFlags",{dds::cdr::Endianness::LITTLE,2},budget,arr)==Status::Ok);
        const std::vector<std::uint8_t> seq_bytes{2,0,0,0,1,0},arr_bytes{1,0};
        OwnedSample seq_sample,arr_sample;
        check(from_cdr_buffer(*seq,{seq_bytes.data(),seq_bytes.size()},budget,seq_sample)==Status::Ok);
        check(from_cdr_buffer(*arr,{arr_bytes.data(),arr_bytes.size()},budget,arr_sample)==Status::Ok);
        std::vector<std::uint8_t> actual;
        auto bad_seq=seq_bytes;bad_seq.back()=2;
        auto bad_arr=arr_bytes;bad_arr.back()=2;
        SampleRef sw,aw;
        check(seq->borrow_data(seq_sample,sw)==Status::Ok && arr->borrow_data(arr_sample,aw)==Status::Ok);
        check(seq->deserialize({bad_seq.data(),bad_seq.size()},sw,budget)==Status::Malformed);
        check(arr->deserialize({bad_arr.data(),bad_arr.size()},aw,budget)==Status::Malformed);
        check(to_cdr_buffer(*seq,seq_sample,budget,actual)==Status::Ok && actual==seq_bytes);
        check(to_cdr_buffer(*arr,arr_sample,budget,actual)==Status::Ok && actual==arr_bytes);
    }
    {
        // typed sequence get/set는 cap, Boolean domain, owner 및 실패 시 원본을 검증한다.
        auto budget=enough();
        using Seq=std::vector<std::int32_t>;
        using BoolSeq=std::vector<std::uint8_t>;
        std::shared_ptr<const StaticTypeSupport<Seq>> support;
        check(StaticTypeSupport<Seq>::create("Typed",{dds::cdr::Endianness::LITTLE,2,12},budget,support)==Status::Ok);
        OwnedSample sample;SampleRef write;ConstSampleRef read;
        check(support->create_data(budget,sample)==Status::Ok);
        check(support->borrow_data(sample,write)==Status::Ok && support->borrow_data(sample,read)==Status::Ok);
        check(support->set_sequence(write,Seq{7,8},budget)==Status::Ok);
        Seq out{1};
        check(support->get_sequence(read,budget,out)==Status::Ok && out==Seq({7,8}));
        check(support->set_sequence(write,Seq{1,2,3},budget)==Status::LimitExceeded);
        auto denied=OperationBudget({0,0,0,0});
        check(support->get_sequence(read,denied,out)==Status::BudgetExceeded && out==Seq({7,8}));
        check(support->get_sequence(read,budget,out)==Status::Ok && out==Seq({7,8}));
        std::shared_ptr<const StaticTypeSupport<BoolSeq>> flags;
        check(StaticTypeSupport<BoolSeq>::create("Flags",{dds::cdr::Endianness::LITTLE,2,8},budget,flags)==Status::Ok);
        OwnedSample bool_sample;SampleRef bw;ConstSampleRef br;
        check(flags->create_data(budget,bool_sample)==Status::Ok);
        check(flags->borrow_data(bool_sample,bw)==Status::Ok && flags->borrow_data(bool_sample,br)==Status::Ok);
        check(flags->set_sequence(bw,BoolSeq{1,0},budget)==Status::Ok);
        check(flags->set_sequence(bw,BoolSeq{1,2},budget)==Status::InvalidArgument);
        BoolSeq actual;
        check(flags->get_sequence(br,budget,actual)==Status::Ok && actual==BoolSeq({1,0}));
    }
    {
        // typed array 접근: 고정 extent, foreign owner, Boolean 값과 budget 실패 보존.
        auto budget=enough();
        using Arr=std::array<std::int32_t,2>;
        using Flags=std::array<std::uint8_t,2>;
        std::shared_ptr<const StaticTypeSupport<Arr>> support,foreign;
        check(StaticTypeSupport<Arr>::create("Fixed",{dds::cdr::Endianness::BIG,8},budget,support)==Status::Ok);
        check(StaticTypeSupport<Arr>::create("Other",{dds::cdr::Endianness::BIG,8},budget,foreign)==Status::Ok);
        OwnedSample sample;SampleRef write;ConstSampleRef read;
        check(support->create_data(budget,sample)==Status::Ok);
        check(support->borrow_data(sample,write)==Status::Ok && support->borrow_data(sample,read)==Status::Ok);
        const Arr desired{{-1,9}},initial{{1,2}};
        Arr result=initial;
        check(support->set_array(write,desired,budget)==Status::Ok);
        check(foreign->get_array(read,budget,result)==Status::Precondition && result==initial);
        auto denied=OperationBudget({0,0,0,0});
        check(support->get_array(read,denied,result)==Status::BudgetExceeded && result==initial);
        check(support->set_array(write,initial,denied)==Status::BudgetExceeded);
        check(support->get_array(read,budget,result)==Status::Ok && result==desired);
        std::shared_ptr<const StaticTypeSupport<Flags>> flags;
        check(StaticTypeSupport<Flags>::create("Flags",{dds::cdr::Endianness::LITTLE,2},budget,flags)==Status::Ok);
        OwnedSample fs;SampleRef fw;ConstSampleRef fr;
        check(flags->create_data(budget,fs)==Status::Ok);
        check(flags->borrow_data(fs,fw)==Status::Ok && flags->borrow_data(fs,fr)==Status::Ok);
        const Flags yes{{1,0}},bad{{1,2}};
        check(flags->set_array(fw,yes,budget)==Status::Ok);
        check(flags->set_array(fw,bad,budget)==Status::InvalidArgument);
        Flags actual{};
        check(flags->get_array(fr,budget,actual)==Status::Ok && actual==yes);
    }
    {
        // 검토된 FINAL field pack만 지원: 공유 정렬 원점, 공통 소유권, exact decode 및 copy.
        struct Record {bool flag;std::int32_t value;};
        using Support=StaticTypeSupport<Record,StaticField<0,&Record::flag>,StaticField<1,&Record::value>>;
        for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2}){
            auto budget=enough();
            std::shared_ptr<const Support> support;
            const StaticScalarProfile profile{version,dds::cdr::Endianness::LITTLE,16};
            check(Support::create("FinalRecord",profile,budget,support)==Status::Ok);
            const std::vector<std::uint8_t> bytes{1,0,0,0,7,0,0,0};
            OwnedSample source,target;
            check(from_cdr_buffer(*support,{bytes.data(),bytes.size()},budget,source)==Status::Ok);
            check(support->create_data(budget,target)==Status::Ok);
            ConstSampleRef read;SampleRef write;
            check(support->borrow_data(source,read)==Status::Ok && support->borrow_data(target,write)==Status::Ok);
            check(support->copy_data(read,write,budget)==Status::Ok);
            std::vector<std::uint8_t> actual;
            check(to_cdr_buffer(*support,target,budget,actual)==Status::Ok && actual==bytes);
            auto bad=bytes;bad[0]=2;
            check(support->deserialize({bad.data(),bad.size()},write,budget)==Status::Malformed);
            check(support->deserialize({bytes.data(),bytes.size()-1},write,budget)==Status::Malformed);
            check(to_cdr_buffer(*support,target,budget,actual)==Status::Ok && actual==bytes);
        }
    }
    {
        // 두 representation 및 양 endian의 Int32/Boolean bare collection 독립 golden body.
        using Seq=std::vector<std::int32_t>;
        using Arr=std::array<std::int32_t,2>;
        using BoolSeq=std::vector<std::uint8_t>;
        using BoolArr=std::array<std::uint8_t,2>;
        for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2}){
            for(auto endian:{dds::cdr::Endianness::LITTLE,dds::cdr::Endianness::BIG}){
                auto budget=enough();
                std::shared_ptr<const StaticTypeSupport<Seq>> seq;
                std::shared_ptr<const StaticTypeSupport<Arr>> arr;
                std::shared_ptr<const StaticTypeSupport<BoolSeq>> bseq;
                std::shared_ptr<const StaticTypeSupport<BoolArr>> barr;
                check(StaticTypeSupport<Seq>::create("Seq",{endian,2,12,version},budget,seq)==Status::Ok);
                check(StaticTypeSupport<Arr>::create("Arr",{endian,8,version},budget,arr)==Status::Ok);
                check(StaticTypeSupport<BoolSeq>::create("BSeq",{endian,2,6,version},budget,bseq)==Status::Ok);
                check(StaticTypeSupport<BoolArr>::create("BArr",{endian,2,version},budget,barr)==Status::Ok);
                const auto little=endian==dds::cdr::Endianness::LITTLE;
                const std::vector<std::uint8_t> numbers=little?
                    std::vector<std::uint8_t>{2,0,0,0,7,0,0,0,255,255,255,255}:
                    std::vector<std::uint8_t>{0,0,0,2,0,0,0,7,255,255,255,255};
                const std::vector<std::uint8_t> fixed(numbers.begin()+4,numbers.end());
                std::vector<std::uint8_t> flags(numbers.begin(),numbers.begin()+4);
                flags.push_back(1);flags.push_back(0);
                const std::vector<std::uint8_t> fixed_flags{1,0};
                const auto roundtrip=[&](const TypeSupport& support,const std::vector<std::uint8_t>& expected){
                    OwnedSample sample;std::vector<std::uint8_t> actual;
                    check(from_cdr_buffer(support,{expected.data(),expected.size()},budget,sample)==Status::Ok);
                    check(to_cdr_buffer(support,sample,budget,actual)==Status::Ok && actual==expected);
                    check(from_cdr_buffer(support,{expected.data(),expected.size()-1},budget,sample)==Status::Malformed);
                    check(to_cdr_buffer(support,sample,budget,actual)==Status::Ok && actual==expected);
                };
                roundtrip(*seq,numbers);roundtrip(*arr,fixed);
                roundtrip(*bseq,flags);roundtrip(*barr,fixed_flags);
                auto saved=seq;
                check(StaticTypeSupport<Seq>::create("Invalid",{endian,2,12,static_cast<dds::cdr::CdrVersion>(255)},budget,seq)
                    ==Status::InvalidArgument && seq==saved);
            }
        }
    }
    {
        // FINAL XCDR2 optional: presence, 정렬, 실제 extent, cap 및 실패 시 이전 값 보존.
        struct Record {bool flag;std::optional<std::int32_t> value;};
        using Support=StaticTypeSupport<Record,StaticField<0,&Record::flag>,StaticField<1,&Record::value>>;
        for(auto endian:{dds::cdr::Endianness::LITTLE,dds::cdr::Endianness::BIG}){
            auto budget=enough();
            std::shared_ptr<const Support> support,narrow;
            check(Support::create("Optional",{dds::cdr::CdrVersion::XCDR2,endian,8},budget,support)==Status::Ok);
            const auto saved=support;
            check(Support::create("Unsupported",{dds::cdr::CdrVersion::XCDR1,endian,8},budget,support)
                ==Status::Unsupported && support==saved);
            check(Support::create("Narrow",{dds::cdr::CdrVersion::XCDR2,endian,2},budget,narrow)==Status::Ok);
            const std::vector<std::uint8_t> absent{1,0};
            const std::vector<std::uint8_t> present=endian==dds::cdr::Endianness::LITTLE?
                std::vector<std::uint8_t>{1,1,0,0,7,0,0,0}:
                std::vector<std::uint8_t>{1,1,0,0,0,0,0,7};
            OwnedSample sample,limited;std::vector<std::uint8_t> actual;
            check(from_cdr_buffer(*support,{absent.data(),absent.size()},budget,sample)==Status::Ok);
            check(to_cdr_buffer(*support,sample,budget,actual)==Status::Ok && actual==absent);
            check(from_cdr_buffer(*support,{present.data(),present.size()},budget,sample)==Status::Ok);
            check(to_cdr_buffer(*support,sample,budget,actual)==Status::Ok && actual==present);
            SampleRef write;
            check(support->borrow_data(sample,write)==Status::Ok);
            auto invalid=present;invalid[1]=2;
            check(support->deserialize({invalid.data(),invalid.size()},write,budget)==Status::Malformed);
            check(support->deserialize({present.data(),1},write,budget)==Status::Malformed);
            check(support->deserialize({present.data(),present.size()-1},write,budget)==Status::Malformed);
            auto denied=OperationBudget({0,0,0,0});
            check(support->deserialize({absent.data(),absent.size()},write,denied)==Status::BudgetExceeded);
            check(to_cdr_buffer(*support,sample,budget,actual)==Status::Ok && actual==present);
            check(support->deserialize({absent.data(),absent.size()},write,budget)==Status::Ok);
            check(to_cdr_buffer(*support,sample,budget,actual)==Status::Ok && actual==absent);
            check(from_cdr_buffer(*narrow,{absent.data(),absent.size()},budget,limited)==Status::Ok);
            check(from_cdr_buffer(*narrow,{present.data(),present.size()},budget,limited)==Status::LimitExceeded);
            check(to_cdr_buffer(*narrow,limited,budget,actual)==Status::Ok && actual==absent);
            // typed FINAL access는 cap과 owner 및 optional 상태를 같은 경로에서 확인한다.
            SampleRef limited_write;ConstSampleRef read;
            check(narrow->borrow_data(limited,limited_write)==Status::Ok && support->borrow_data(sample,read)==Status::Ok);
            Record value{false,9};
            check(support->get_final(read,denied,value)==Status::BudgetExceeded && !value.flag && value.value==9);
            check(support->get_final(read,budget,value)==Status::Ok && value.flag && !value.value);
            check(support->set_final(write,{true,7},budget)==Status::Ok);
            check(to_cdr_buffer(*support,sample,budget,actual)==Status::Ok && actual==present);
            check(narrow->set_final(limited_write,{false,7},budget)==Status::LimitExceeded);
            check(support->set_final(limited_write,{false,7},budget)==Status::Precondition);
            check(to_cdr_buffer(*narrow,limited,budget,actual)==Status::Ok && actual==absent);
        }
    }
    {
        // 서로 다른 정렬의 optional 조합을 모두 비교해 선언 최대와 runtime cap을 분리한다.
        struct MaxRecord {
            std::optional<std::int32_t> first;std::uint16_t middle;
            std::optional<std::uint64_t> second;bool last;
        };
        using A=StaticField<0,&MaxRecord::first>;
        using B=StaticField<1,&MaxRecord::middle>;
        using C=StaticField<2,&MaxRecord::second>;
        using D=StaticField<3,&MaxRecord::last>;
        using Codec=StaticFinalStructCodec<MaxRecord,A,B,C,D>;
        using Support=StaticTypeSupport<MaxRecord,A,B,C,D>;
        auto budget=enough();
        const StaticScalarProfile wire{dds::cdr::CdrVersion::XCDR2,dds::cdr::Endianness::BIG,21};
        std::shared_ptr<const Support> narrow;
        check(Support::create("NarrowMax",{wire.version,wire.endian,6},budget,narrow)==Status::Ok);
        std::size_t maximum=99;
        auto denied=OperationBudget({0,0,0,0});
        check(narrow->max_final_serialized_size(denied,maximum)==Status::BudgetExceeded && maximum==99);
        check(narrow->max_final_serialized_size(budget,maximum)==Status::Ok && maximum==21);
        for(unsigned mask=0;mask<4;++mask){
            MaxRecord value{};
            if(mask&1u)value.first=1;
            if(mask&2u)value.second=2;
            std::size_t measured=0;
            std::vector<std::uint8_t> frame;
            check(Codec::size(value,wire,budget,measured)==Status::Ok && measured<=maximum);
            check(Codec::encode_atomic(value,wire,budget,frame)==Status::Ok && frame.size()==measured);
            if(mask==3)check(measured==maximum);
        }
        check(Codec::max_bare_size({dds::cdr::CdrVersion::XCDR1,wire.endian,21},budget,maximum)
            ==Status::Unsupported && maximum==21);
    }
    {
        // 동일 검토 schema의 APPENDABLE XCDR2: Core DHEADER, 양 endian 및 exact extent.
        struct Record {bool flag;std::optional<std::int32_t> value;};
        using Support=StaticTypeSupport<Record,StaticField<0,&Record::flag>,StaticField<1,&Record::value>>;
        for(auto endian:{dds::cdr::Endianness::LITTLE,dds::cdr::Endianness::BIG}){
            auto budget=enough();
            std::shared_ptr<const Support> support;
            check(Support::create_delimited_exact("Appendable",{dds::cdr::CdrVersion::XCDR2,endian,12},
                budget,support)==Status::Ok);
            const bool little=endian==dds::cdr::Endianness::LITTLE;
            const std::vector<std::uint8_t> frame=little?
                std::vector<std::uint8_t>{8,0,0,0,1,1,0,0,7,0,0,0}:
                std::vector<std::uint8_t>{0,0,0,8,1,1,0,0,0,0,0,7};
            OwnedSample sample;
            check(from_cdr_buffer(*support,{frame.data(),frame.size()},budget,sample)==Status::Ok);
            std::size_t maximum=0;
            check(support->max_final_serialized_size(budget,maximum)==Status::Unsupported && maximum==0);
            check(support->max_delimited_serialized_size(budget,maximum)==Status::Ok && maximum==12);
            check(support->maximum_serialized_size(budget,maximum)==Status::Ok && maximum==12);
            auto bad=frame;
            bad[little?0:3]=7;
            check(from_cdr_buffer(*support,{bad.data(),bad.size()},budget,sample)==Status::Malformed);
            auto suffix=frame;
            suffix[little?0:3]=9;
            suffix.push_back(0);
            const auto saved=support;
            check(Support::create_delimited_exact("Wider",{dds::cdr::CdrVersion::XCDR2,endian,16},
                budget,support)==Status::Ok);
            OwnedSample other;
            check(from_cdr_buffer(*support,{suffix.data(),suffix.size()},budget,other)==Status::Malformed && !other);
            std::vector<std::uint8_t> actual;
            check(to_cdr_buffer(*saved,sample,budget,actual)==Status::Ok && actual==frame);
            check(Support::create_delimited_exact("Invalid",{dds::cdr::CdrVersion::XCDR1,endian,12},
                budget,support)==Status::Unsupported);
        }
    }
    {
        // XCDR1 APPENDABLE PLAIN_CDR에는 DHEADER가 없고 uint64 field는 8바이트 정렬한다.
        struct Plain {bool flag;std::uint64_t value;};
        using Support=StaticTypeSupport<Plain,StaticField<0,&Plain::flag>,StaticField<1,&Plain::value>>;
        for(auto endian:{dds::cdr::Endianness::LITTLE,dds::cdr::Endianness::BIG}){
            auto budget=enough();
            const StaticScalarProfile profile{dds::cdr::CdrVersion::XCDR1,endian,20};
            std::shared_ptr<const Support> support;
            check(Support::create_plain_appendable_exact("Plain",profile,budget,support)==Status::Ok);
            const bool little=endian==dds::cdr::Endianness::LITTLE;
            std::vector<std::uint8_t> frame(16,0);
            frame[0]=1;frame[little?8:15]=7;
            OwnedSample sample;
            check(from_cdr_buffer(*support,{frame.data(),frame.size()},budget,sample)==Status::Ok);
            std::size_t maximum=0;
            check(support->max_appendable_serialized_size(budget,maximum)==Status::Ok && maximum==16);
            check(support->max_final_serialized_size(budget,maximum)==Status::Unsupported && maximum==16);
            auto extra=frame;extra.push_back(0);
            check(from_cdr_buffer(*support,{extra.data(),extra.size()},budget,sample)==Status::Malformed);
            std::vector<std::uint8_t> actual;
            check(to_cdr_buffer(*support,sample,budget,actual)==Status::Ok && actual==frame);
            const auto saved=support;
            check(Support::create_plain_appendable_exact("Wrong",{dds::cdr::CdrVersion::XCDR2,endian,20},budget,support)
                ==Status::Unsupported && support==saved);
            struct HasOptional {std::optional<std::uint64_t> value;};
            using OptionalSupport=StaticTypeSupport<HasOptional,StaticField<0,&HasOptional::value>>;
            std::shared_ptr<const OptionalSupport> optional;
            check(OptionalSupport::create_plain_appendable_exact("Optional",profile,budget,optional)
                ==Status::Unsupported && !optional);
        }
    }
    {
        // C++17 descriptor의 중복 member ID/pointer와 잘못된 ID, inherited pointer를 거부한다.
        struct Record {std::int32_t a,b;};
        using Good=StaticFinalStructCodec<Record,StaticField<7,&Record::a>,StaticField<2,&Record::b>>;
        using DuplicateId=StaticFinalStructCodec<Record,StaticField<7,&Record::a>,StaticField<7,&Record::b>>;
        using DuplicatePointer=StaticFinalStructCodec<Record,StaticField<1,&Record::a>,StaticField<2,&Record::a>>;
        using InvalidId=StaticFinalStructCodec<Record,StaticField<0xffffffffu,&Record::a>>;
        using NullPointer=StaticFinalStructCodec<Record,StaticField<1,static_cast<std::int32_t Record::*>(nullptr)>>;
        struct Base {std::int32_t value;};
        struct Derived:Base {std::int32_t extra;};
        using Inherited=StaticFinalStructCodec<Derived,StaticField<1,&Base::value>>;
        struct GeneratedDerived:Base {using XTypesDirectBase=Base;std::int32_t extra;};
        using OptedIn=StaticFinalStructCodec<GeneratedDerived,StaticField<1,&Base::value>,
            StaticField<2,&GeneratedDerived::extra>>;
        static_assert(OptedIn::reviewed);
        static_assert(Good::reviewed && Good::member_ids[0]==7 && Good::member_ids[1]==2);
        static_assert(!DuplicateId::reviewed && !DuplicatePointer::reviewed && !InvalidId::reviewed &&
            !NullPointer::reviewed && !Inherited::reviewed);
        auto budget=enough();
        Record data{7,2};
        std::size_t measured=99;
        check(DuplicateId::size(data,{dds::cdr::CdrVersion::XCDR2,dds::cdr::Endianness::LITTLE,8},
            budget,measured)==Status::Unsupported && measured==99);
        std::vector<std::uint8_t> actual;
        check(Good::encode_atomic(data,{dds::cdr::CdrVersion::XCDR2,dds::cdr::Endianness::LITTLE,8},
            budget,actual)==Status::Ok && actual==std::vector<std::uint8_t>({7,0,0,0,2,0,0,0}));
    }
    {
        // 진단은 동일 bounded scalar formatter를 재사용한다. 실패 시 이전 문자열 보존.
        auto budget=enough();
        using Seq=std::vector<std::int32_t>;
        using Flags=std::array<std::uint8_t,2>;
        std::shared_ptr<const StaticTypeSupport<Seq>> seq;
        std::shared_ptr<const StaticTypeSupport<Flags>> flags;
        check(StaticTypeSupport<Seq>::create("Seq",{dds::cdr::Endianness::LITTLE,2,12},budget,seq)==Status::Ok);
        check(StaticTypeSupport<Flags>::create("Flags",{dds::cdr::Endianness::LITTLE,2},budget,flags)==Status::Ok);
        OwnedSample numbers,booleans;SampleRef nw,fw;ConstSampleRef nr,fr;
        check(seq->create_data(budget,numbers)==Status::Ok && flags->create_data(budget,booleans)==Status::Ok);
        check(seq->borrow_data(numbers,nw)==Status::Ok && seq->borrow_data(numbers,nr)==Status::Ok);
        check(flags->borrow_data(booleans,fw)==Status::Ok && flags->borrow_data(booleans,fr)==Status::Ok);
        check(seq->set_sequence(nw,Seq{1,-2},budget)==Status::Ok);
        check(flags->set_array(fw,Flags{{1,0}},budget)==Status::Ok);
        std::string output="saved";
        struct Capture final : PrintSink {
            unsigned calls=0;
            Status write(std::string_view text) noexcept override {
                ++calls;
                return text=="[1, -2]"?Status::Ok:Status::Error;
            }
        } sink;
        const auto original_depth=budget.remaining().depth;
        check(seq->print_data(nr,{7,1,1},sink,budget)==Status::LimitExceeded && !sink.calls);
        check(seq->print_data(nr,{7,2,0},sink,budget)==Status::BudgetExceeded && !sink.calls);
        check(seq->print_data(nr,{7,2,1},sink,budget)==Status::Ok && sink.calls==1);
        check(budget.remaining().depth==original_depth);
        check(seq->data_to_string(nr,7,budget,output)==Status::Ok && output=="[1, -2]");
        check(seq->data_to_string(nr,6,budget,output)==Status::LimitExceeded && output=="[1, -2]");
        check(flags->data_to_string(fr,13,budget,output)==Status::Ok && output=="[true, false]");
        // 생성된 입력과 별개로 확정된 array extent를 반환하고 sequence 실행 cap은 사용하지 않는다.
        std::size_t maximum=99;
        auto no_work=OperationBudget({0,0,0,0});
        check(flags->maximum_serialized_size(no_work,maximum)==Status::BudgetExceeded && maximum==99);
        check(flags->maximum_serialized_size(budget,maximum)==Status::Ok && maximum==2);
        check(seq->maximum_serialized_size(budget,maximum)==Status::Unsupported && maximum==2);
        SampleSizeBound typed_bound{};
        check(flags->get_serialized_sample_max_size(budget,typed_bound)==Status::Ok &&
              typed_bound.knowledge==SampleSizeBound::Knowledge::Exact && typed_bound.bytes==2);
        check(seq->get_serialized_sample_max_size(budget,typed_bound)==Status::Ok &&
              typed_bound.knowledge==SampleSizeBound::Knowledge::Unknown && typed_bound.bytes==0);
        // 같은 진입점에서 동적 typed array와 정적 array의 결과 및 cap 실패를 대조한다.
        TypeArenaBuilder diagnostic_builder({{2,2},1000});
        diagnostic_builder.reserve_node();diagnostic_builder.reserve_node();
        diagnostic_builder.define_node(0,PrimitiveSpec{Kind::Boolean});
        diagnostic_builder.define_node(1,ArraySpec{0,{2}});
        const BarePrimitiveProfile diagnostic_wire{dds::cdr::Endianness::LITTLE,2,2};
        std::shared_ptr<const DynamicExecutionTypeSupport> dynamic_array;
        check(DynamicExecutionTypeSupport::create("Flags",TypeRef(diagnostic_builder.freeze(),1),
            {diagnostic_wire,diagnostic_wire,{4,2,0,sample_storage_bytes}},budget,dynamic_array)==Status::Ok);
        std::vector<std::uint8_t> frame;
        check(to_cdr_buffer(*flags,booleans,budget,frame)==Status::Ok);
        NativeData undersized_flags;
        check(NativeData::create(dynamic_array->layout(),{},{4,2,0,128},budget,undersized_flags)==Status::LimitExceeded &&
              !undersized_flags);
        OwnedSample dynamic_flags;ConstSampleRef dynamic_read;
        check(from_cdr_buffer(*dynamic_array,{frame.data(),frame.size()},budget,dynamic_flags)==Status::Ok);
        check(dynamic_array->borrow_data(dynamic_flags,dynamic_read)==Status::Ok);
        const TypeSupport& common=*dynamic_array;
        std::string dyn_output="saved";
        check(common.data_to_string(dynamic_read,12,budget,dyn_output)==Status::LimitExceeded && dyn_output=="saved");
        check(common.data_to_string(dynamic_read,13,budget,dyn_output)==Status::Ok && dyn_output==output);
        auto denied=OperationBudget({0,0,0,0});
        check(flags->data_to_string(fr,13,denied,output)==Status::BudgetExceeded && output=="[true, false]");
        check(seq->set_sequence(nw,Seq{},budget)==Status::Ok);
        check(seq->data_to_string(nr,2,budget,output)==Status::Ok && output=="[]");
        struct Record {bool flag;std::optional<std::int32_t> value;};
        using Support=StaticTypeSupport<Record,StaticField<7,&Record::flag>,StaticField<2,&Record::value>>;
        std::shared_ptr<const Support> support;
        check(Support::create("Final",{dds::cdr::CdrVersion::XCDR2,dds::cdr::Endianness::LITTLE,8},budget,support)==Status::Ok);
        const std::vector<std::uint8_t> absent{1,0},present{1,1,0,0,9,0,0,0};
        OwnedSample sample;
        check(from_cdr_buffer(*support,{absent.data(),absent.size()},budget,sample)==Status::Ok);
        SampleRef write;ConstSampleRef read;
        check(support->borrow_data(sample,write)==Status::Ok && support->borrow_data(sample,read)==Status::Ok);
        check(support->data_to_string(read,32,budget,output)==Status::Ok && output=="{7: true, 2: null}");
        check(support->deserialize({present.data(),present.size()},write,budget)==Status::Ok);
        check(support->data_to_string(read,32,budget,output)==Status::Ok && output=="{7: true, 2: 9}");
        check(support->data_to_string(read,4,budget,output)==Status::LimitExceeded && output=="{7: true, 2: 9}");
        // 동적 root structure에서도 선언 순서와 optional presence가 같은 진단을 만든다.
        TypeArenaBuilder record_builder({{3,8},1000});
        record_builder.reserve_node();record_builder.reserve_node();record_builder.reserve_node();
        record_builder.define_node(0,PrimitiveSpec{Kind::Boolean});
        record_builder.define_node(1,PrimitiveSpec{Kind::Int32});
        record_builder.define_node(2,StructSpec{"Final",AggregateExt::Final,std::nullopt,
            {{7,"flag",0,false,false},{2,"value",1,false,true}}});
        const BarePrimitiveProfile record_wire{dds::cdr::Endianness::LITTLE,8,2};
        std::shared_ptr<const DynamicExecutionTypeSupport> dynamic_record;
        check(DynamicExecutionTypeSupport::create("Final",TypeRef(record_builder.freeze(),2),
            {record_wire,record_wire,{4,2,0,sample_storage_bytes},true},budget,dynamic_record)==Status::Ok);
        OwnedSample dynamic_struct;
        ConstSampleRef structure_read;
        check(from_cdr_buffer(*dynamic_record,{present.data(),present.size()},budget,dynamic_struct)==Status::Ok &&
            dynamic_record->borrow_data(dynamic_struct,structure_read)==Status::Ok);
        const TypeSupport& structure_common=*dynamic_record;
        std::string dyn_struct="saved";
        check(structure_common.data_to_string(structure_read,32,budget,dyn_struct)==Status::Ok &&
            dyn_struct==output);
        check(structure_common.data_to_string(structure_read,4,budget,dyn_struct)==Status::LimitExceeded &&
            dyn_struct==output);
        check(from_cdr_buffer(*dynamic_record,{absent.data(),absent.size()},budget,dynamic_struct)==Status::Ok &&
            dynamic_record->borrow_data(dynamic_struct,structure_read)==Status::Ok);
        check(structure_common.data_to_string(structure_read,32,budget,dyn_struct)==Status::Ok &&
            dyn_struct=="{7: true, 2: null}");
        // exact optional mapping은 값/부재를 양방향으로 전달한다.
        SampleRef structure_write;
        check(dynamic_record->borrow_data(dynamic_struct,structure_write)==Status::Ok);
        Record converted{};
        {
            using Reversed=StaticTypeSupport<Record,StaticField<2,&Record::value>,StaticField<7,&Record::flag>>;
            std::shared_ptr<const Reversed> reversed;
            check(Reversed::create("Final",{dds::cdr::CdrVersion::XCDR2,dds::cdr::Endianness::LITTLE,16},
                  budget,reversed)==Status::Ok);
            check(StructureTypeSupportConversion::validate_registration(*reversed,dynamic_record->layout(),budget)
                  ==Status::InvalidArgument);
        }
        check(StructureTypeSupportConversion::validate_registration(*support,dynamic_record->layout(),budget)
              ==Status::Ok);
        {
            NativeData created;
            const Record initial{true,19};
            Record created_result{};
            check(StructureTypeSupportConversion::create_dynamic_sample(*support,initial,*dynamic_record,created,budget)==Status::Ok);
            check(StructureTypeSupportConversion::create_sample(*dynamic_record,created,*support,created_result,budget)==Status::Ok &&
                  created_result.flag && created_result.value==19);
            std::string json_output;
            check(read_text(DataSyntax::Xml,"<Final><flag>1</flag><value>19</value></Final>",created,budget)==Status::Ok);
            check(read_text(DataSyntax::Xml,"<Final><flag>0</flag><flag>1</flag></Final>",created,budget)
                  ==Status::Malformed);
            check(write_text(DataSyntax::Json,created,budget,json_output)==Status::Ok &&
                  json_output=="{\"flag\":true,\"value\":19}");
            check(read_text(DataSyntax::Json,"{\"flag\":false,\"\\u0066lag\":true}",created,budget)
                  ==Status::Malformed);
            check(write_text(DataSyntax::Json,created,budget,json_output)==Status::Ok &&
                  json_output=="{\"flag\":true,\"value\":19}");
            check(read_text(DataSyntax::Json,"{\"value\":null,\"flag\":false}",created,budget)==Status::Ok);
            check(read_text(DataSyntax::Json,"{\"value\":1}",created,budget)==Status::Malformed);
            check(write_text(DataSyntax::Json,created,budget,json_output)==Status::Ok &&
                  json_output=="{\"flag\":false,\"value\":null}");
            check(StructureTypeSupportConversion::create_dynamic_sample(*support,initial,*dynamic_record,created,budget)
                  ==Status::Precondition);
        }
        check(StructureTypeSupportConversion::from_dynamic(*dynamic_record,structure_read,*support,write,budget)==Status::Ok);
        check(support->get_final(read,budget,converted)==Status::Ok && converted.flag && !converted.value);
        check(support->set_final(write,{true,19},budget)==Status::Ok);
        check(StructureTypeSupportConversion::to_dynamic(*support,read,*dynamic_record,structure_write,budget)==Status::Ok);
        ValueInput stored{};
        check(dynamic_record->get(structure_read,{{MemberSelector{2}}},budget,stored)==Status::Ok &&
            std::get<std::int64_t>(stored.scalar)==19);
        check(support->set_final(write,{true,std::nullopt},budget)==Status::Ok);
        check(StructureTypeSupportConversion::to_dynamic(*support,read,*dynamic_record,structure_write,budget)==Status::Ok);
        check(dynamic_record->get(structure_read,{{MemberSelector{2}}},budget,stored)==Status::NotFound);
    }
    {
        // 구조체의 String8/16 필드는 root와 같은 escape, cap 및 optional 의미를 사용한다.
        TypeArenaBuilder builder({{3,8},1000});
        builder.reserve_node();builder.reserve_node();builder.reserve_node();
        builder.define_node(0,StringSpec{Kind::String8,8});
        builder.define_node(1,StringSpec{Kind::String16,4});
        builder.define_node(2,StructSpec{"TextRecord",AggregateExt::Final,{},
            {{7,"narrow",0},{3,"wide",1,false,true}}});
        auto budget=enough();
        const BarePrimitiveProfile profile{dds::cdr::Endianness::LITTLE,64,8};
        std::shared_ptr<const DynamicExecutionTypeSupport> support;
        check(DynamicExecutionTypeSupport::create("TextRecord",TypeRef(builder.freeze(),2),
            {profile,profile,{4,8,0,sample_storage_bytes},true},budget,support)==Status::Ok);
        OwnedSample sample;
        SampleRef write;ConstSampleRef read;
        check(support->create_data(budget,sample)==Status::Ok && support->borrow_data(sample,write)==Status::Ok &&
            support->borrow_data(sample,read)==Status::Ok);
        check(support->set(write,{{MemberSelector{7}}},ValueInput{Kind::String8,std::string("a\n")},budget)==Status::Ok);
        std::string out="saved";
        check(support->data_to_string(read,40,budget,out)==Status::Ok && out=="{7: \"a\\u000a\", 3: null}");
        check(support->set(write,{{MemberSelector{3}}},ValueInput{Kind::String16,std::u16string{char16_t{0x03bb}}},
            budget)==Status::Ok);
        check(support->data_to_string(read,40,budget,out)==Status::Ok && out=="{7: \"a\\u000a\", 3: \"\\u03bb\"}");
        check(support->data_to_string(read,out.size()-1,budget,out)==Status::LimitExceeded &&
            out=="{7: \"a\\u000a\", 3: \"\\u03bb\"}");
    }
    {
        // 실제 nested child와 optional absence를 읽되 depth 실패 시 외부 출력을 교체하지 않는다.
        TypeArenaBuilder builder({{3,8},1000});
        builder.reserve_node();builder.reserve_node();builder.reserve_node();
        builder.define_node(0,PrimitiveSpec{Kind::Int32});
        builder.define_node(1,StructSpec{"Child",AggregateExt::Final,{},{{7,"count",0}}});
        builder.define_node(2,StructSpec{"Parent",AggregateExt::Final,{},
            {{11,"required",1},{10,"missing",1,false,true}}});
        auto budget=enough();
        const BarePrimitiveProfile profile{dds::cdr::Endianness::LITTLE,64,8};
        std::shared_ptr<const DynamicExecutionTypeSupport> support;
        check(DynamicExecutionTypeSupport::create("Parent",TypeRef(builder.freeze(),2),
            {profile,profile,{4,8,0,sample_storage_bytes},true},budget,support)==Status::Ok);
        {
            NativeData document;
            check(NativeData::create(support->layout(),{},{8,8,0,sample_storage_bytes},budget,document)==Status::Ok);
            const std::string json=R"({"required":{"count":5},"missing":{"count":7}})";
            check(read_text(DataSyntax::Json,json,document,budget)==Status::Ok);
            check(read_text(DataSyntax::Json,R"({"required":{"count":0},"missing":{"count":2}}x)",document,budget)==Status::Malformed);
            std::string encoded;
            check(write_text(DataSyntax::Json,document,budget,encoded)==Status::Ok && encoded==json);
            const std::string xml="<Parent><required><count>5</count></required><missing><count>7</count></missing></Parent>";
            check(write_text(DataSyntax::Xml,document,budget,encoded)==Status::Ok && encoded==xml);
            check(read_text(DataSyntax::Xml,xml,document,budget)==Status::Ok);
            check(read_text(DataSyntax::Xml,"<Parent><required><count>9</count></required></Wrong>",document,budget)==Status::Malformed);
            check(read_text(DataSyntax::Xml,"<!DOCTYPE Parent>"+xml,document,budget)==Status::Malformed);
            check(read_text(DataSyntax::Xml,xml+xml,document,budget)==Status::Malformed);
            check(write_text(DataSyntax::Xml,document,budget,encoded)==Status::Ok && encoded==xml);
        }
        OwnedSample sample;
        SampleRef write;ConstSampleRef read;
        check(support->create_data(budget,sample)==Status::Ok && support->borrow_data(sample,write)==Status::Ok &&
            support->borrow_data(sample,read)==Status::Ok);
        check(support->set(write,{{MemberSelector{11},MemberSelector{7}}},
            ValueInput{Kind::Int32,std::int64_t{9}},budget)==Status::Ok);
        std::string out="saved";
        auto shallow=OperationBudget({1000,1000,1,1000});
        check(support->data_to_string(read,40,shallow,out)==Status::BudgetExceeded && out=="saved");
        check(support->data_to_string(read,40,budget,out)==Status::Ok && out=="{11: {7: 9}, 10: null}");
    }
    {
        // 실제 child array와 빈 sequence를 bound DAT에서 읽어 바깥 구조체 후보에 붙인다.
        TypeArenaBuilder builder({{5,10},1000});
        for(NodeId i=0;i<5;++i)builder.reserve_node();
        builder.define_node(0,PrimitiveSpec{Kind::Boolean});
        builder.define_node(1,PrimitiveSpec{Kind::Int32});
        builder.define_node(2,ArraySpec{0,{2}});
        builder.define_node(3,SequenceSpec{1,4});
        builder.define_node(4,StructSpec{"Collections",AggregateExt::Final,{},
            {{9,"flags",2},{3,"numbers",3},{5,"missing",3,false,true}}});
        const BarePrimitiveProfile profile{dds::cdr::Endianness::LITTLE,64,8};
        auto budget=enough();
        std::shared_ptr<const DynamicExecutionTypeSupport> support;
        check(DynamicExecutionTypeSupport::create("Collections",TypeRef(builder.freeze(),4),
            {profile,profile,{8,8,0,sample_storage_bytes},true},budget,support)==Status::Ok);
        {
            NativeData document;
            check(NativeData::create(support->layout(),{},{8,8,0,sample_storage_bytes},budget,document)==Status::Ok);
            const std::string json=R"({"flags":[true,false],"numbers":[1,-2],"missing":null})";
            check(read_text(DataSyntax::Json,json,document,budget)==Status::Ok);
            check(read_text(DataSyntax::Json,R"({"flags":[false,false],"numbers":[3,]})",document,budget)==Status::Malformed);
            std::string encoded;
            check(write_text(DataSyntax::Json,document,budget,encoded)==Status::Ok && encoded==json);
            const std::string xml="<Collections><flags><item>true</item><item>false</item></flags><numbers><item>1</item><item>-2</item></numbers></Collections>";
            check(write_text(DataSyntax::Xml,document,budget,encoded)==Status::Ok && encoded==xml);
            check(read_text(DataSyntax::Xml,xml,document,budget)==Status::Ok);
            check(read_text(DataSyntax::Xml,"<Collections><flags><item>0</item></flags><numbers/></Collections>",document,budget)==Status::Malformed);
            check(read_text(DataSyntax::Xml,"<!DOCTYPE Collections>"+xml,document,budget)==Status::Malformed);
            check(read_text(DataSyntax::Xml,xml+xml,document,budget)==Status::Malformed);
            check(write_text(DataSyntax::Xml,document,budget,encoded)==Status::Ok && encoded==xml);
        }
        OwnedSample sample;
        SampleRef write;ConstSampleRef read;
        check(support->create_data(budget,sample)==Status::Ok && support->borrow_data(sample,write)==Status::Ok &&
            support->borrow_data(sample,read)==Status::Ok);
        check(support->set(write,{{MemberSelector{9},IndexSelector{0}}},ValueInput{Kind::Boolean,true},budget)==Status::Ok);
        std::string out;
        struct FailingSink final : PrintSink {
            unsigned calls=0;
            Status write(std::string_view) noexcept override {++calls;return Status::Error;}
        } sink;
        check(support->print_data(read,{48,2,1},sink,budget)==Status::BudgetExceeded && !sink.calls);
        check(support->print_data(read,{48,2,2},sink,budget)==Status::Error && sink.calls==1);
        check(support->data_to_string(read,48,budget,out)==Status::Ok && out=="{9: [true, false], 3: [], 5: null}");
        check(support->data_to_string(read,12,budget,out)==Status::LimitExceeded &&
            out=="{9: [true, false], 3: [], 5: null}");
    }
    {
        // native Int32 배열은 endian이 달라도 같은 값이며 declared rank와 extent가 다르면 거부한다.
        TypeArenaBuilder builder({{3,8},1000});
        builder.reserve_node();builder.reserve_node();builder.reserve_node();
        builder.define_node(0,PrimitiveSpec{Kind::Int32});
        builder.define_node(1,ArraySpec{0,{2}});
        builder.define_node(2,ArraySpec{0,{1,2}});
        const auto arena=builder.freeze();
        auto budget=enough();
        using Array=std::array<std::int32_t,2>;
        std::shared_ptr<const StaticTypeSupport<Array>> stat;
        check(StaticTypeSupport<Array>::create("Array",{dds::cdr::Endianness::BIG,8},budget,stat)==Status::Ok);
        const BarePrimitiveProfile profile{dds::cdr::Endianness::LITTLE,8,2};
        std::shared_ptr<const DynamicExecutionTypeSupport> dyn,rank_two;
        check(DynamicExecutionTypeSupport::create("Array",TypeRef(arena,1),{profile,profile,{4,4,0,sample_storage_bytes}},
            budget,dyn)==Status::Ok);
        check(DynamicExecutionTypeSupport::create("Matrix",TypeRef(arena,2),{profile,profile,{4,4,0,sample_storage_bytes}},
            budget,rank_two)==Status::Ok);
        // Python owns generation. Keep the native profile admission check here.
        {
            ValidatedProfile bound;
            check(dyn->get_profile(bound)==Status::Ok);
        }
        OwnedSample static_sample,dynamic_sample,matrix;
        SampleRef static_write,dynamic_write,matrix_write;
        ConstSampleRef static_read,dynamic_read;
        check(stat->create_data(budget,static_sample)==Status::Ok && dyn->create_data(budget,dynamic_sample)==Status::Ok &&
            rank_two->create_data(budget,matrix)==Status::Ok && stat->borrow_data(static_sample,static_write)==Status::Ok &&
            stat->borrow_data(static_sample,static_read)==Status::Ok && dyn->borrow_data(dynamic_sample,dynamic_write)==Status::Ok &&
            dyn->borrow_data(dynamic_sample,dynamic_read)==Status::Ok && rank_two->borrow_data(matrix,matrix_write)==Status::Ok);
        const Array original{{-2,9}},empty{{0,0}};
        {
            NativeData created;
            Array created_result=empty;
            check(CollectionTypeSupportConversion::create_dynamic_sample(*stat,original,*dyn,created,budget)==Status::Ok);
            std::string json;
            check(read_text(DataSyntax::Json,"[ -2, 9 ]",created,budget)==Status::Ok);
            check(read_text(DataSyntax::Json,"[0]",created,budget)==Status::Malformed);
            check(read_text(DataSyntax::Json,"[1,]",created,budget)==Status::Malformed);
            check(write_text(DataSyntax::Json,created,budget,json)==Status::Ok && json=="[-2,9]");
            check(CollectionTypeSupportConversion::create_sample(*rank_two,created,*stat,created_result,budget)
                  ==Status::Precondition && created_result==empty);
            check(CollectionTypeSupportConversion::create_sample(*dyn,created,*stat,created_result,budget)==Status::Ok &&
                  created_result==original);
        }
        check(stat->set_array(static_write,original,budget)==Status::Ok);
        check(CollectionTypeSupportConversion::to_dynamic(*stat,static_read,*rank_two,matrix_write,budget)==Status::InvalidArgument);
        check(CollectionTypeSupportConversion::to_dynamic(*stat,static_read,*dyn,dynamic_write,budget)==Status::Ok);
        check(stat->set_array(static_write,empty,budget)==Status::Ok);
        auto denied=OperationBudget({0,0,0,0});
        check(CollectionTypeSupportConversion::from_dynamic(*dyn,dynamic_read,*stat,static_write,denied)==Status::BudgetExceeded);
        Array actual;
        check(stat->get_array(static_read,budget,actual)==Status::Ok && actual==empty);
        check(CollectionTypeSupportConversion::from_dynamic(*dyn,dynamic_read,*stat,static_write,budget)==Status::Ok);
        check(stat->get_array(static_read,budget,actual)==Status::Ok && actual==original);
    }
    {
        // Boolean sequence의 checked full replacement, 원소 수 불일치 및 static cap 실패를 비교한다.
        TypeArenaBuilder builder({{3,8},1000});
        for(NodeId i=0;i<3;++i)builder.reserve_node();
        builder.define_node(0,PrimitiveSpec{Kind::Boolean});
        builder.define_node(1,SequenceSpec{0,3});
        builder.define_node(2,SequenceSpec{0,1});
        const auto arena=builder.freeze();
        auto budget=enough();
        using Sequence=std::vector<std::uint8_t>;
        std::shared_ptr<const StaticTypeSupport<Sequence>> stat,limited;
        check(StaticTypeSupport<Sequence>::create("Flags",{dds::cdr::Endianness::BIG,3,8},budget,stat)==Status::Ok);
        check(StaticTypeSupport<Sequence>::create("Short",{dds::cdr::Endianness::BIG,1,8},budget,limited)==Status::Ok);
        const BarePrimitiveProfile profile{dds::cdr::Endianness::LITTLE,8,3};
        std::shared_ptr<const DynamicExecutionTypeSupport> dyn,bounded;
        check(DynamicExecutionTypeSupport::create("Flags",TypeRef(arena,1),{profile,profile,{4,4,0,sample_storage_bytes}},
            budget,dyn)==Status::Ok);
        check(DynamicExecutionTypeSupport::create("Short",TypeRef(arena,2),{profile,profile,{4,4,0,sample_storage_bytes}},
            budget,bounded)==Status::Ok);
        OwnedSample s,d,l,b;
        SampleRef sw,dw,lw,bw;
        ConstSampleRef sr,dr,lr;
        check(stat->create_data(budget,s)==Status::Ok && stat->borrow_data(s,sw)==Status::Ok &&
            stat->borrow_data(s,sr)==Status::Ok && dyn->create_data(budget,d)==Status::Ok &&
            dyn->borrow_data(d,dw)==Status::Ok && dyn->borrow_data(d,dr)==Status::Ok &&
            limited->create_data(budget,l)==Status::Ok && limited->borrow_data(l,lw)==Status::Ok &&
            limited->borrow_data(l,lr)==Status::Ok && bounded->create_data(budget,b)==Status::Ok &&
            bounded->borrow_data(b,bw)==Status::Ok);
        const Sequence original{1,0};
        {
            NativeData created;
            Sequence created_result{0};
            check(CollectionTypeSupportConversion::create_dynamic_sample(*stat,original,*bounded,created,budget)
                  ==Status::LimitExceeded && !created);
            check(CollectionTypeSupportConversion::create_dynamic_sample(*stat,original,*dyn,created,budget)==Status::Ok);
            check(CollectionTypeSupportConversion::create_sample(*dyn,created,*limited,created_result,budget)
                  ==Status::LimitExceeded && created_result==Sequence{0});
            check(CollectionTypeSupportConversion::create_sample(*dyn,created,*stat,created_result,budget)==Status::Ok &&
                  created_result==original);
        }
        check(stat->set_sequence(sw,original,budget)==Status::Ok &&
            limited->set_sequence(lw,Sequence{1},budget)==Status::Ok);
        check(CollectionTypeSupportConversion::to_dynamic(*stat,sr,*bounded,bw,budget)==Status::LimitExceeded);
        check(CollectionTypeSupportConversion::to_dynamic(*stat,sr,*dyn,dw,budget)==Status::Ok);
        check(CollectionTypeSupportConversion::from_dynamic(*dyn,dr,*limited,lw,budget)==Status::LimitExceeded);
        Sequence actual;
        check(limited->get_sequence(lr,budget,actual)==Status::Ok && actual==Sequence{1});
        check(stat->set_sequence(sw,{},budget)==Status::Ok);
        check(CollectionTypeSupportConversion::from_dynamic(*dyn,dr,*stat,sw,budget)==Status::Ok);
        check(stat->get_sequence(sr,budget,actual)==Status::Ok && actual==original);
        check(stat->set_sequence(sw,{},budget)==Status::Ok);
        check(CollectionTypeSupportConversion::to_dynamic(*stat,sr,*dyn,dw,budget)==Status::Ok);
        std::vector<std::uint8_t> empty;
        check(to_cdr_buffer(*dyn,d,budget,empty)==Status::Ok && empty==std::vector<std::uint8_t>(4,0));
    }
    {
        // B07: optional external array copies through one staged sample.
        TypeArenaBuilder builder({{69,70},1000});
        for(NodeId i=0;i<3;++i)builder.reserve_node();
        builder.define_node(0,PrimitiveSpec{Kind::Int32});
        builder.define_node(1,ArraySpec{0,{2}});
        builder.define_node(2,StructSpec{"ArrayHolder",AggregateExt::Final,{},
            {{3,"items",1,false,true,false,true}}});
        auto budget=enough();
        using Items=std::array<std::int32_t,2>;
        using Holder=StaticExternal<Items,true>;
        struct Record {Holder items;};
        using Support=StaticTypeSupport<Record,StaticArrayField<3,&Record::items>>;
        std::shared_ptr<const Support> stat;
        check(Support::create("ArrayHolder",{dds::cdr::CdrVersion::XCDR2,dds::cdr::Endianness::LITTLE,64},
            budget,stat)==Status::Ok);
        const BarePrimitiveProfile profile{dds::cdr::Endianness::LITTLE,64,8};
        std::shared_ptr<const DynamicExecutionTypeSupport> dyn;
        check(DynamicExecutionTypeSupport::create("ArrayHolder",TypeRef(builder.freeze(),2),
            {profile,profile,{8,4,0,65536},true},budget,dyn)==Status::Ok);
        OwnedSample s,d;
        SampleRef sw,dw;ConstSampleRef sr,dr;
        check(stat->create_data(budget,s)==Status::Ok && stat->borrow_data(s,sw)==Status::Ok &&
            stat->borrow_data(s,sr)==Status::Ok && dyn->create_data(budget,d)==Status::Ok &&
            dyn->borrow_data(d,dw)==Status::Ok && dyn->borrow_data(d,dr)==Status::Ok);
        const Items values{{7,-9}};
        check(stat->set_final(sw,Record{Holder{values}},budget)==Status::Ok);
        check(StructureTypeSupportConversion::to_dynamic(*stat,sr,*dyn,dw,budget)==Status::Ok);
        check(stat->set_final(sw,Record{},budget)==Status::Ok);
        check(StructureTypeSupportConversion::from_dynamic(*dyn,dr,*stat,sw,budget)==Status::Ok);
        Record actual{};
        check(stat->get_final(sr,budget,actual)==Status::Ok &&
              actual.items.has_value() && actual.items.get()==values);
        check(stat->set_final(sw,Record{},budget)==Status::Ok);
        check(StructureTypeSupportConversion::to_dynamic(*stat,sr,*dyn,dw,budget)==Status::Ok);
        check(stat->set_final(sw,actual,budget)==Status::Ok);
        check(StructureTypeSupportConversion::from_dynamic(*dyn,dr,*stat,sw,budget)==Status::Ok);
        check(stat->get_final(sr,budget,actual)==Status::Ok && !actual.items.has_value());
    }
    {
        // 검토한 static field 순서와 dynamic 선언 순서가 달라도 동일 MemberId만 교환한다.
        TypeArenaBuilder builder({{4,12},1000});
        for(NodeId i=0;i<4;++i)builder.reserve_node();
        builder.define_node(0,PrimitiveSpec{Kind::Boolean});
        builder.define_node(1,PrimitiveSpec{Kind::Int32});
        builder.define_node(2,StructSpec{"Reordered",AggregateExt::Final,{},{{2,"amount",1},{7,"is_set",0}}});
        builder.define_node(3,StructSpec{"Wrong",AggregateExt::Final,{},{{2,"amount",0},{7,"is_set",1}}});
        const auto arena=builder.freeze();
        auto budget=enough();
        struct Record {bool flag;std::int32_t count;std::uint32_t local;};
        using Support=StaticTypeSupport<Record,StaticField<7,&Record::flag>,StaticField<2,&Record::count>>;
        std::shared_ptr<const Support> stat;
        check(Support::create("Record",{dds::cdr::CdrVersion::XCDR2,dds::cdr::Endianness::LITTLE,16},
            budget,stat)==Status::Ok);
        const BarePrimitiveProfile profile{dds::cdr::Endianness::LITTLE,16,8};
        std::shared_ptr<const DynamicExecutionTypeSupport> dyn,wrong;
        check(DynamicExecutionTypeSupport::create("Reordered",TypeRef(arena,2),{profile,profile,{4,8,0,sample_storage_bytes},true},
            budget,dyn)==Status::Ok);
        check(DynamicExecutionTypeSupport::create("Wrong",TypeRef(arena,3),{profile,profile,{4,8,0,sample_storage_bytes},true},
            budget,wrong)==Status::Ok);
        OwnedSample s,d,w;
        SampleRef sw,dw,ww;ConstSampleRef sr,dr;
        check(stat->create_data(budget,s)==Status::Ok && stat->borrow_data(s,sw)==Status::Ok &&
            stat->borrow_data(s,sr)==Status::Ok && dyn->create_data(budget,d)==Status::Ok &&
            dyn->borrow_data(d,dw)==Status::Ok && dyn->borrow_data(d,dr)==Status::Ok &&
            wrong->create_data(budget,w)==Status::Ok && wrong->borrow_data(w,ww)==Status::Ok);
        check(stat->set_final(sw,{true,-42,17},budget)==Status::Ok);
        check(StructureTypeSupportConversion::to_dynamic(*stat,sr,*wrong,ww,budget)==Status::InvalidArgument);
        check(StructureTypeSupportConversion::to_dynamic(*stat,sr,*dyn,ww,budget)==Status::Precondition);
        check(StructureTypeSupportConversion::to_dynamic(*stat,sr,*dyn,dw,budget)==Status::Ok);
        ValueInput value{};
        check(dyn->get(dr,{{MemberSelector{7}}},budget,value)==Status::Ok && std::get<bool>(value.scalar));
        check(dyn->get(dr,{{MemberSelector{2}}},budget,value)==Status::Ok && std::get<std::int64_t>(value.scalar)==-42);
        // 반대 방향에서는 검토 field pack 밖의 static 상태와 실패 출력이 그대로 남는다.
        check(stat->set_final(sw,{false,77,99},budget)==Status::Ok);
        auto denied=OperationBudget({0,0,0,0});
        check(StructureTypeSupportConversion::from_dynamic(*dyn,dr,*stat,sw,denied)==Status::BudgetExceeded);
        Record actual{};
        check(stat->get_final(sr,budget,actual)==Status::Ok && !actual.flag && actual.count==77 && actual.local==99);
        check(StructureTypeSupportConversion::from_dynamic(*dyn,dr,*stat,sw,budget)==Status::Ok);
        check(stat->get_final(sr,budget,actual)==Status::Ok && actual.flag && actual.count==-42 && actual.local==99);
    }
    {
        // 검토 scalar width/부호의 바깥 값을 host narrowing으로 바꾸지 않고 exact Kind만 왕복한다.
        TypeArenaBuilder builder({{5,12},1000});
        for(NodeId i=0;i<5;++i)builder.reserve_node();
        builder.define_node(0,PrimitiveSpec{Kind::Int8});
        builder.define_node(1,PrimitiveSpec{Kind::UInt16});
        builder.define_node(2,PrimitiveSpec{Kind::Float32});
        builder.define_node(3,PrimitiveSpec{Kind::UInt64});
        builder.define_node(4,StructSpec{"Widths",AggregateExt::Final,{},
            {{1,"small",0},{2,"medium",1},{3,"precise",2,false,true},{4,"large",3}}});
        auto budget=enough();
        struct Record {std::int8_t small;std::uint16_t medium;std::optional<float> precise;std::uint64_t large;};
        using Support=StaticTypeSupport<Record,StaticField<1,&Record::small>,StaticField<2,&Record::medium>,
            StaticField<3,&Record::precise>,StaticField<4,&Record::large>>;
        const BarePrimitiveProfile profile{dds::cdr::Endianness::LITTLE,32,8};
        std::shared_ptr<const Support> stat;
        std::shared_ptr<const DynamicExecutionTypeSupport> dyn;
        check(Support::create("Widths",{profile.version,profile.endian,profile.max_bytes},budget,stat)==Status::Ok);
        check(DynamicExecutionTypeSupport::create("Widths",TypeRef(builder.freeze(),4),
            {profile,profile,{8,8,0,sample_storage_bytes},true},budget,dyn)==Status::Ok);
        OwnedSample s,d;
        SampleRef sw,dw;ConstSampleRef sr,dr;
        check(stat->create_data(budget,s)==Status::Ok && stat->borrow_data(s,sw)==Status::Ok &&
            stat->borrow_data(s,sr)==Status::Ok && dyn->create_data(budget,d)==Status::Ok &&
            dyn->borrow_data(d,dw)==Status::Ok && dyn->borrow_data(d,dr)==Status::Ok);
        const auto largest=(std::numeric_limits<std::uint64_t>::max)();
        check(stat->set_final(sw,{-128,65535,-0.0f,largest},budget)==Status::Ok);
        check(StructureTypeSupportConversion::to_dynamic(*stat,sr,*dyn,dw,budget)==Status::Ok);
        check(stat->set_final(sw,{},budget)==Status::Ok);
        check(StructureTypeSupportConversion::from_dynamic(*dyn,dr,*stat,sw,budget)==Status::Ok);
        Record actual{};
        check(stat->get_final(sr,budget,actual)==Status::Ok && actual.small==-128 && actual.medium==65535 &&
            actual.precise && std::signbit(*actual.precise) && actual.large==largest);
    }
    {
        // 같은 reviewed APPENDABLE field 집합만 교환하고 실제 두 representation 바이트를 대조한다.
        TypeArenaBuilder builder({{3,8},1000});
        for(NodeId i=0;i<3;++i)builder.reserve_node();
        builder.define_node(0,PrimitiveSpec{Kind::Boolean});
        builder.define_node(1,PrimitiveSpec{Kind::Int32});
        builder.define_node(2,StructSpec{"Appendable",AggregateExt::Appendable,{},
            {{7,"flag",0},{2,"count",1}}});
        const auto model=TypeRef(builder.freeze(),2);
        struct Record {bool flag;std::int32_t count;};
        using Support=StaticTypeSupport<Record,StaticField<7,&Record::flag>,StaticField<2,&Record::count>>;
        for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2}){
            auto budget=enough();
            const BarePrimitiveProfile profile{dds::cdr::Endianness::BIG,16,8,version};
            const StaticScalarProfile stat_profile{version,profile.endian,profile.max_bytes};
            std::shared_ptr<const Support> stat,wrong_final;
            const auto created=version==dds::cdr::CdrVersion::XCDR1?
                Support::create_plain_appendable_exact("Appendable",stat_profile,budget,stat):
                Support::create_delimited_exact("Appendable",stat_profile,budget,stat);
            check(created==Status::Ok && Support::create("Final",stat_profile,budget,wrong_final)==Status::Ok);
            std::shared_ptr<const DynamicExecutionTypeSupport> dyn;
            check(DynamicExecutionTypeSupport::create("Appendable",model,{profile,profile,{4,8,0,sample_storage_bytes},true},
                budget,dyn)==Status::Ok);
            OwnedSample s,d,wrong;
            SampleRef sw,dw;ConstSampleRef sr,dr,wrong_read;
            check(stat->create_data(budget,s)==Status::Ok && stat->borrow_data(s,sw)==Status::Ok &&
                stat->borrow_data(s,sr)==Status::Ok && dyn->create_data(budget,d)==Status::Ok &&
                dyn->borrow_data(d,dw)==Status::Ok && dyn->borrow_data(d,dr)==Status::Ok &&
                wrong_final->create_data(budget,wrong)==Status::Ok &&
                wrong_final->borrow_data(wrong,wrong_read)==Status::Ok);
            check(stat->set_final(sw,{true,-42},budget)==Status::Ok);
            check(StructureTypeSupportConversion::to_dynamic(*wrong_final,wrong_read,*dyn,dw,budget)==Status::Unsupported);
            check(StructureTypeSupportConversion::to_dynamic(*stat,sr,*dyn,dw,budget)==Status::Ok);
            std::vector<std::uint8_t> static_wire,dynamic_wire;
            check(to_cdr_buffer(*stat,s,budget,static_wire)==Status::Ok &&
                to_cdr_buffer(*dyn,d,budget,dynamic_wire)==Status::Ok && static_wire==dynamic_wire);
            check(static_wire.size()==(version==dds::cdr::CdrVersion::XCDR1?8u:12u));
            check(stat->set_final(sw,{false,0},budget)==Status::Ok);
            check(StructureTypeSupportConversion::from_dynamic(*dyn,dr,*stat,sw,budget)==Status::Ok);
            Record actual{};
            check(stat->get_final(sr,budget,actual)==Status::Ok && actual.flag && actual.count==-42);
        }
    }
    {
        // alias 체인에서 참조한 같은 구조체 선언과 기존 root layout 주소만 사용한다.
        TypeArenaBuilder builder({{5,8},1000});
        for(NodeId i=0;i<5;++i)builder.reserve_node();
        builder.define_node(0,PrimitiveSpec{Kind::Int32});
        builder.define_node(1,StructSpec{"Root",AggregateExt::Final,{},{{7,"value",0}}});
        builder.define_node(2,AliasSpec{"First",1});
        builder.define_node(3,AliasSpec{"Second",2});
        builder.define_node(4,AliasSpec{"Scalar",0});
        const auto arena=builder.freeze();
        auto budget=enough();
        struct Value {std::int32_t value;};
        using Support=StaticTypeSupport<Value,StaticField<7,&Value::value>>;
        std::shared_ptr<const Support> stat;
        const BarePrimitiveProfile profile{dds::cdr::Endianness::LITTLE,16,4};
        check(Support::create("Root",{profile.version,profile.endian,profile.max_bytes},budget,stat)==Status::Ok);
        std::shared_ptr<const DynamicExecutionTypeSupport> alias,scalar;
        check(DynamicExecutionTypeSupport::create("Second",TypeRef(arena,3),
            {profile,profile,{4,4,0,sample_storage_bytes},true},budget,alias)==Status::Ok);
        check(DynamicExecutionTypeSupport::create("Scalar",TypeRef(arena,4),
            {profile,profile,{4,4,0,sample_storage_bytes},true},budget,scalar)==Status::Ok);
        OwnedSample s,d,w;
        SampleRef sw,dw,ww;ConstSampleRef sr,dr;
        check(stat->create_data(budget,s)==Status::Ok && stat->borrow_data(s,sw)==Status::Ok &&
            stat->borrow_data(s,sr)==Status::Ok && alias->create_data(budget,d)==Status::Ok &&
            alias->borrow_data(d,dw)==Status::Ok && alias->borrow_data(d,dr)==Status::Ok &&
            scalar->create_data(budget,w)==Status::Ok && scalar->borrow_data(w,ww)==Status::Ok);
        check(stat->set_final(sw,{42},budget)==Status::Ok);
        OperationBudget tiny({1,16,8,1024});
        check(StructureTypeSupportConversion::to_dynamic(*stat,sr,*alias,dw,tiny)==Status::BudgetExceeded);
        check(StructureTypeSupportConversion::to_dynamic(*stat,sr,*scalar,ww,budget)==Status::Unsupported);
        check(StructureTypeSupportConversion::to_dynamic(*stat,sr,*alias,dw,budget)==Status::Ok);
        check(stat->set_final(sw,{0},budget)==Status::Ok);
        check(StructureTypeSupportConversion::from_dynamic(*alias,dr,*stat,sw,budget)==Status::Ok);
        Value actual{};
        check(stat->get_final(sr,budget,actual)==Status::Ok && actual.value==42);
    }
    {
        // C++ 직접 필드 pack과 native FINAL 상속의 effective base-first 필드를 정확히 교환한다.
        TypeArenaBuilder builder({{4,8},1000});
        for(NodeId i=0;i<4;++i)builder.reserve_node();
        builder.define_node(0,PrimitiveSpec{Kind::Boolean});
        builder.define_node(1,PrimitiveSpec{Kind::Int32});
        builder.define_node(2,StructSpec{"Base",AggregateExt::Final,{},{{7,"base_flag",0}}});
        builder.define_node(3,StructSpec{"Derived",AggregateExt::Final,2,{{2,"local_count",1}}});
        auto budget=enough();
        struct Flat {bool inherited;std::int32_t own;};
        using Support=StaticTypeSupport<Flat,StaticField<7,&Flat::inherited>,StaticField<2,&Flat::own>>;
        using Incomplete=StaticTypeSupport<Flat,StaticField<2,&Flat::own>>;
        const BarePrimitiveProfile profile{dds::cdr::Endianness::LITTLE,16,8};
        const StaticScalarProfile static_profile{profile.version,profile.endian,profile.max_bytes};
        std::shared_ptr<const Support> stat;
        std::shared_ptr<const Incomplete> incomplete;
        std::shared_ptr<const DynamicExecutionTypeSupport> dyn;
        check(Support::create("Derived",static_profile,budget,stat)==Status::Ok &&
            Incomplete::create("MissingBase",static_profile,budget,incomplete)==Status::Ok &&
            DynamicExecutionTypeSupport::create("Derived",TypeRef(builder.freeze(),3),
                {profile,profile,{4,8,0,sample_storage_bytes},true},budget,dyn)==Status::Ok);
        OwnedSample s,d,w;
        SampleRef sw,dw;ConstSampleRef sr,dr,wrong_read;
        check(stat->create_data(budget,s)==Status::Ok && stat->borrow_data(s,sw)==Status::Ok &&
            stat->borrow_data(s,sr)==Status::Ok && dyn->create_data(budget,d)==Status::Ok &&
            dyn->borrow_data(d,dw)==Status::Ok && dyn->borrow_data(d,dr)==Status::Ok &&
            incomplete->create_data(budget,w)==Status::Ok && incomplete->borrow_data(w,wrong_read)==Status::Ok);
        check(StructureTypeSupportConversion::to_dynamic(*incomplete,wrong_read,*dyn,dw,budget)==Status::InvalidArgument);
        check(stat->set_final(sw,{true,-24},budget)==Status::Ok);
        check(StructureTypeSupportConversion::to_dynamic(*stat,sr,*dyn,dw,budget)==Status::Ok);
        std::vector<std::uint8_t> static_wire,dynamic_wire;
        check(to_cdr_buffer(*stat,s,budget,static_wire)==Status::Ok &&
            to_cdr_buffer(*dyn,d,budget,dynamic_wire)==Status::Ok && static_wire==dynamic_wire);
        check(stat->set_final(sw,{},budget)==Status::Ok);
        check(StructureTypeSupportConversion::from_dynamic(*dyn,dr,*stat,sw,budget)==Status::Ok);
        Flat actual{};
        check(stat->get_final(sr,budget,actual)==Status::Ok && actual.inherited && actual.own==-24);
    }
    {
        // 같은 wire 폭을 가진 Byte와 UInt8은 서로 다른 Kind다.
        TypeArenaBuilder builder({{3,4},1000});
        for(NodeId i=0;i<3;++i)builder.reserve_node();
        builder.define_node(0,PrimitiveSpec{Kind::UInt8});
        builder.define_node(1,AliasSpec{"U8",0});
        builder.define_node(2,PrimitiveSpec{Kind::Byte});
        const auto arena=builder.freeze();
        const BarePrimitiveProfile profile{dds::cdr::Endianness::LITTLE,4,1};
        auto budget=enough();
        std::shared_ptr<const StaticTypeSupport<std::uint8_t>> stat;
        std::shared_ptr<const DynamicExecutionTypeSupport> dyn,wrong;
        check(StaticTypeSupport<std::uint8_t>::create("U8",{profile.version,profile.endian,profile.max_bytes},
            budget,stat)==Status::Ok);
        check(DynamicExecutionTypeSupport::create("U8",TypeRef(arena,1),{profile,profile,{1,1,0,sample_storage_bytes},true},
            budget,dyn)==Status::Ok);
        check(DynamicExecutionTypeSupport::create("Byte",TypeRef(arena,2),{profile,profile,{1,1,0,sample_storage_bytes}},
            budget,wrong)==Status::Ok);
        OwnedSample s,d,w;
        SampleRef sw,dw,ww;ConstSampleRef sr,dr;
        check(stat->create_data(budget,s)==Status::Ok && stat->borrow_data(s,sw)==Status::Ok &&
            stat->borrow_data(s,sr)==Status::Ok && dyn->create_data(budget,d)==Status::Ok &&
            dyn->borrow_data(d,dw)==Status::Ok && dyn->borrow_data(d,dr)==Status::Ok &&
            wrong->create_data(budget,w)==Status::Ok && wrong->borrow_data(w,ww)==Status::Ok);
        check(stat->set(sw,255,budget)==Status::Ok);
        const DynamicTypeSupport empty_support;
        bool unchanged_key=true;
        check(empty_support.is_keyed(unchanged_key)==Status::Precondition && unchanged_key);
        check(ScalarTypeSupportConversion::to_dynamic(*stat,sr,empty_support,dw,budget)==Status::Precondition);
        check(ScalarTypeSupportConversion::from_dynamic(empty_support,dr,*stat,sw,budget)==Status::Precondition);
        check(ScalarTypeSupportConversion::to_dynamic(*stat,sr,*wrong,ww,budget)==Status::InvalidArgument);
        check(ScalarTypeSupportConversion::to_dynamic(*stat,sr,*dyn,ww,budget)==Status::Precondition);
        check(ScalarTypeSupportConversion::to_dynamic(*stat,sr,*dyn,dw,budget)==Status::Ok);
        ValueInput actual{};
        check(dyn->get(dr,{},budget,actual)==Status::Ok && actual.kind==Kind::UInt8 &&
            std::get<std::uint64_t>(actual.scalar)==255);
        // source Kind, owner, 예산 실패는 기존 static root 값을 보존한다.
        ConstSampleRef wrong_read;
        check(wrong->borrow_data(w,wrong_read)==Status::Ok);
        check(stat->set(sw,19,budget)==Status::Ok);
        check(ScalarTypeSupportConversion::from_dynamic(*wrong,wrong_read,*stat,sw,budget)==Status::InvalidArgument);
        check(ScalarTypeSupportConversion::from_dynamic(*dyn,wrong_read,*stat,sw,budget)==Status::Precondition);
        auto denied=OperationBudget({0,0,0,0});
        check(ScalarTypeSupportConversion::from_dynamic(*dyn,dr,*stat,sw,denied)==Status::BudgetExceeded);
        std::uint8_t output=0;
        check(stat->get(sr,budget,output)==Status::Ok && output==19);
        check(ScalarTypeSupportConversion::from_dynamic(*dyn,dr,*stat,sw,budget)==Status::Ok);
        check(stat->get(sr,budget,output)==Status::Ok && output==255);
    }
    {
        // 동일 key marker만 값 변환을 허용한다. optional key pack은 검토 조건에서 제외한다.
        TypeArenaBuilder builder({{3,8},1000});
        for(NodeId i=0;i<3;++i)builder.reserve_node();
        builder.define_node(0,PrimitiveSpec{Kind::Int32});
        builder.define_node(1,PrimitiveSpec{Kind::Boolean});
        builder.define_node(2,StructSpec{"Keyed",AggregateExt::Final,{},
            {{7,"key",0,true,false,true},{2,"flag",1}}});
        struct Record {std::int32_t key;bool flag;};
        struct Optional {std::optional<std::int32_t> key;};
        static_assert(!StaticFinalStructCodec<Optional,StaticKeyField<7,&Optional::key>>::reviewed);
        using Keyed=StaticTypeSupport<Record,StaticKeyField<7,&Record::key>,StaticField<2,&Record::flag>>;
        using Unmarked=StaticTypeSupport<Record,StaticField<7,&Record::key>,StaticField<2,&Record::flag>>;
        const BarePrimitiveProfile profile{dds::cdr::Endianness::LITTLE,16,8};
        const StaticScalarProfile wire{profile.version,profile.endian,profile.max_bytes};
        auto budget=enough();
        std::shared_ptr<const Keyed> keyed;
        std::shared_ptr<const Unmarked> unmarked;
        std::shared_ptr<const DynamicExecutionTypeSupport> dyn;
        check(Keyed::create("Keyed",wire,budget,keyed)==Status::Ok && Unmarked::create("Unmarked",wire,budget,unmarked)==Status::Ok &&
            DynamicExecutionTypeSupport::create("Keyed",TypeRef(builder.freeze(),2),
                {profile,profile,{4,8,0,sample_storage_bytes},true},budget,dyn)==Status::Ok);
        const TypeSupport& static_base=*keyed;
        const TypeSupport& dynamic_base=*dyn;
        bool has_key=false;
        check(static_base.is_keyed(has_key)==Status::Ok && has_key);
        check(unmarked->is_keyed(has_key)==Status::Ok && !has_key);
        check(dynamic_base.is_keyed(has_key)==Status::Ok && has_key);
        OwnedSample key_sample,unmarked_sample,dynamic_sample;
        SampleRef kw,uw,dw;ConstSampleRef kr,ur,dr;
        check(keyed->create_data(budget,key_sample)==Status::Ok && keyed->borrow_data(key_sample,kw)==Status::Ok &&
            keyed->borrow_data(key_sample,kr)==Status::Ok && unmarked->create_data(budget,unmarked_sample)==Status::Ok &&
            unmarked->borrow_data(unmarked_sample,uw)==Status::Ok && unmarked->borrow_data(unmarked_sample,ur)==Status::Ok &&
            dyn->create_data(budget,dynamic_sample)==Status::Ok && dyn->borrow_data(dynamic_sample,dw)==Status::Ok &&
            dyn->borrow_data(dynamic_sample,dr)==Status::Ok);
        check(keyed->set_final(kw,{33,true},budget)==Status::Ok && unmarked->set_final(uw,{11,false},budget)==Status::Ok);
        check(StructureTypeSupportConversion::to_dynamic(*unmarked,ur,*dyn,dw,budget)==Status::InvalidArgument);
        check(StructureTypeSupportConversion::to_dynamic(*keyed,kr,*dyn,dw,budget)==Status::Ok);
        check(StructureTypeSupportConversion::from_dynamic(*dyn,dr,*unmarked,uw,budget)==Status::InvalidArgument);
        std::size_t static_bytes=0,dynamic_bytes=0;
        check(static_base.get_serialized_sample_size(kr,budget,static_bytes)==Status::Ok);
        check(dynamic_base.get_serialized_sample_size(dr,budget,dynamic_bytes)==Status::Ok &&
              static_bytes==dynamic_bytes && static_bytes>0);
        Record actual{};
        check(unmarked->get_final(ur,budget,actual)==Status::Ok && actual.key==11 && !actual.flag);
        check(keyed->set_final(kw,{0,false},budget)==Status::Ok &&
            StructureTypeSupportConversion::from_dynamic(*dyn,dr,*keyed,kw,budget)==Status::Ok);
        check(keyed->get_final(kr,budget,actual)==Status::Ok && actual.key==33 && actual.flag);
    }
    {
        // 동적 checked 정수 field는 static과 같은 signed/unsigned decimal token을 사용한다.
        TypeArenaBuilder builder({{3,8},1000});
        for(NodeId i=0;i<3;++i)builder.reserve_node();
        builder.define_node(0,PrimitiveSpec{Kind::Int8});
        builder.define_node(1,PrimitiveSpec{Kind::UInt64});
        builder.define_node(2,StructSpec{"Numeric",AggregateExt::Final,{},{{7,"small",0},{2,"large",1}}});
        auto budget=enough();
        const BarePrimitiveProfile profile{dds::cdr::Endianness::LITTLE,32,8};
        std::shared_ptr<const DynamicExecutionTypeSupport> dyn;
        check(DynamicExecutionTypeSupport::create("Numeric",TypeRef(builder.freeze(),2),
            {profile,profile,{4,8,0,sample_storage_bytes},true},budget,dyn)==Status::Ok);
        OwnedSample sample;
        SampleRef write;ConstSampleRef read;
        check(dyn->create_data(budget,sample)==Status::Ok && dyn->borrow_data(sample,write)==Status::Ok &&
            dyn->borrow_data(sample,read)==Status::Ok);
        check(dyn->set(write,{{MemberSelector{7}}},ValueInput{Kind::Int8,std::int64_t{-128}},budget)==Status::Ok);
        check(dyn->set(write,{{MemberSelector{2}}},ValueInput{Kind::UInt64,(std::numeric_limits<std::uint64_t>::max)()},
            budget)==Status::Ok);
        std::string output;
        check(dyn->data_to_string(read,64,budget,output)==Status::Ok &&
            output=="{7: -128, 2: 18446744073709551615}");
        check(dyn->data_to_string(read,12,budget,output)==Status::LimitExceeded &&
            output=="{7: -128, 2: 18446744073709551615}");
    }
    {
        // 동일 bound DAT 원소 읽기로 좁은 signed array와 wide unsigned sequence를 진단한다.
        TypeArenaBuilder builder({{4,8},1000});
        for(NodeId i=0;i<4;++i)builder.reserve_node();
        builder.define_node(0,PrimitiveSpec{Kind::Int16});
        builder.define_node(1,PrimitiveSpec{Kind::UInt64});
        builder.define_node(2,ArraySpec{0,{2}});
        builder.define_node(3,SequenceSpec{1,2});
        const auto arena=builder.freeze();
        auto budget=enough();
        const BarePrimitiveProfile profile{dds::cdr::Endianness::LITTLE,32,2};
        std::shared_ptr<const DynamicExecutionTypeSupport> array,sequence;
        check(DynamicExecutionTypeSupport::create("Signed",TypeRef(arena,2),
            {profile,profile,{4,4,0,sample_storage_bytes}},budget,array)==Status::Ok);
        check(DynamicExecutionTypeSupport::create("Unsigned",TypeRef(arena,3),
            {profile,profile,{4,4,0,sample_storage_bytes}},budget,sequence)==Status::Ok);
        const std::vector<std::uint8_t> array_bytes{0xff,0xff,0,0x80};
        const std::vector<std::uint8_t> seq_bytes{1,0,0,0,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff};
        OwnedSample a,s;
        ConstSampleRef ar,sr;
        check(from_cdr_buffer(*array,{array_bytes.data(),array_bytes.size()},budget,a)==Status::Ok &&
            array->borrow_data(a,ar)==Status::Ok);
        check(from_cdr_buffer(*sequence,{seq_bytes.data(),seq_bytes.size()},budget,s)==Status::Ok &&
            sequence->borrow_data(s,sr)==Status::Ok);
        std::string output;
        check(array->data_to_string(ar,16,budget,output)==Status::Ok && output=="[-1, -32768]");
        check(sequence->data_to_string(sr,22,budget,output)==Status::Ok && output=="[18446744073709551615]");
        check(sequence->data_to_string(sr,21,budget,output)==Status::LimitExceeded &&
            output=="[18446744073709551615]");
    }
    {
        // parent와 alias child의 동일 MemberId는 구분한다. 부재 optional에서 목적지 값을 보존한다.
        TypeArenaBuilder builder({{4,8},1000});
        for(NodeId i=0;i<4;++i)builder.reserve_node();
        builder.define_node(0,PrimitiveSpec{Kind::Int32});
        builder.define_node(1,StructSpec{"Child",AggregateExt::Final,{},{{7,"amount",0}}});
        builder.define_node(2,AliasSpec{"ChildAlias",1});
        builder.define_node(3,StructSpec{"Parent",AggregateExt::Final,{},{{7,"child",2},{9,"missing",2,false,true},{10,"scalar",0}}});
        auto budget=enough();
        struct Child {std::int32_t amount;};
        using Support=StaticTypeSupport<Child,StaticField<7,&Child::amount>>;
        const BarePrimitiveProfile profile{dds::cdr::Endianness::LITTLE,32,8};
        std::shared_ptr<const Support> stat;
        std::shared_ptr<const DynamicExecutionTypeSupport> dyn;
        check(Support::create("Child",{profile.version,profile.endian,profile.max_bytes},budget,stat)==Status::Ok);
        check(DynamicExecutionTypeSupport::create("Parent",TypeRef(builder.freeze(),3),
            {profile,profile,{4,8,0,sample_storage_bytes},true},budget,dyn)==Status::Ok);
        OwnedSample d,s;
        SampleRef dw,sw;ConstSampleRef dr,sr;
        check(dyn->create_data(budget,d)==Status::Ok && dyn->borrow_data(d,dw)==Status::Ok &&
            dyn->borrow_data(d,dr)==Status::Ok && stat->create_data(budget,s)==Status::Ok &&
            stat->borrow_data(s,sw)==Status::Ok && stat->borrow_data(s,sr)==Status::Ok);
        check(dyn->set(dw,{{MemberSelector{7},MemberSelector{7}}},ValueInput{Kind::Int32,std::int64_t{42}},budget)==Status::Ok);
        check(stat->set_final(sw,{19},budget)==Status::Ok);
        check(StructureTypeSupportConversion::from_dynamic_child(*dyn,dr,9,*stat,sw,budget)==Status::NotFound);
        using WrongSupport=StaticTypeSupport<Child,StaticField<6,&Child::amount>>;
        std::shared_ptr<const WrongSupport> wrong;
        check(WrongSupport::create("WrongChild",{profile.version,profile.endian,profile.max_bytes},budget,wrong)==Status::Ok);
        OwnedSample wrong_sample;
        SampleRef wrong_write;ConstSampleRef wrong_read;
        check(wrong->create_data(budget,wrong_sample)==Status::Ok &&
            wrong->borrow_data(wrong_sample,wrong_write)==Status::Ok &&
            wrong->borrow_data(wrong_sample,wrong_read)==Status::Ok);
        check(wrong->set_final(wrong_write,{77},budget)==Status::Ok);
        check(StructureTypeSupportConversion::from_dynamic_child(*dyn,dr,9,*wrong,wrong_write,budget)==Status::InvalidArgument);
        Child actual{};
        check(wrong->get_final(wrong_read,budget,actual)==Status::Ok && actual.amount==77);
        check(stat->get_final(sr,budget,actual)==Status::Ok && actual.amount==19);
        check(StructureTypeSupportConversion::from_dynamic_child(*dyn,dr,7,*stat,sw,budget)==Status::Ok);
        check(stat->get_final(sr,budget,actual)==Status::Ok && actual.amount==42);
        // 선택 대상이 scalar이거나 존재하지 않는 ID이면 static 표본을 보존한다.
        check(StructureTypeSupportConversion::from_dynamic_child(*dyn,dr,10,*stat,sw,budget)==Status::Unsupported);
        check(StructureTypeSupportConversion::from_dynamic_child(*dyn,dr,99,*stat,sw,budget)==Status::NotFound);
        check(stat->get_final(sr,budget,actual)==Status::Ok && actual.amount==42);
        // static의 값은 실제 child instance에만 적용한다.
        check(stat->set_final(sw,{51},budget)==Status::Ok);
        check(StructureTypeSupportConversion::to_dynamic_child(*stat,sr,*dyn,dw,7,budget)==Status::Ok);
        ValueInput transferred{};
        check(dyn->get(dr,{{MemberSelector{7},MemberSelector{7}}},budget,transferred)==Status::Ok &&
            std::get<std::int64_t>(transferred.scalar)==51);
        check(dyn->get(dr,{{MemberSelector{10}}},budget,transferred)==Status::Ok &&
            std::get<std::int64_t>(transferred.scalar)==0);
        // 부재 optional child를 만들고 다시 쓰더라도 다른 child는 유지된다.
        check(StructureTypeSupportConversion::to_dynamic_child(*stat,sr,*dyn,dw,9,budget)==Status::Ok);
        check(dyn->get(dr,{{MemberSelector{9},MemberSelector{7}}},budget,transferred)==Status::Ok &&
            std::get<std::int64_t>(transferred.scalar)==51);
        check(stat->set_final(sw,{63},budget)==Status::Ok);
        check(StructureTypeSupportConversion::to_dynamic_child(*stat,sr,*dyn,dw,9,budget)==Status::Ok);
        check(StructureTypeSupportConversion::from_dynamic_child(*dyn,dr,9,*stat,sw,budget)==Status::Ok);
        check(stat->get_final(sr,budget,actual)==Status::Ok && actual.amount==63);
        check(dyn->get(dr,{{MemberSelector{7},MemberSelector{7}}},budget,transferred)==Status::Ok &&
            std::get<std::int64_t>(transferred.scalar)==51);
        bool present=false;
        check(StructureTypeSupportConversion::from_dynamic_optional_child(*dyn,dr,9,*stat,sw,present,budget)==Status::Ok && present);
        check(StructureTypeSupportConversion::from_dynamic_optional_child(*dyn,dr,7,*stat,sw,present,budget)==Status::Precondition && present);
        check(StructureTypeSupportConversion::from_dynamic_optional_child(*dyn,dr,99,*stat,sw,present,budget)==Status::NotFound && present);
        check(StructureTypeSupportConversion::clear_dynamic_child(*stat,*dyn,dw,7,budget)==Status::Precondition);
        check(StructureTypeSupportConversion::clear_dynamic_child(*stat,*dyn,dw,9,budget)==Status::Ok);
        check(StructureTypeSupportConversion::clear_dynamic_child(*stat,*dyn,dw,9,budget)==Status::Ok);
        check(StructureTypeSupportConversion::from_dynamic_child(*dyn,dr,9,*stat,sw,budget)==Status::NotFound);
        check(StructureTypeSupportConversion::from_dynamic_optional_child(*dyn,dr,9,*stat,sw,present,budget)==Status::Ok && !present);
        check(stat->get_final(sr,budget,actual)==Status::Ok && actual.amount==63);
        check(dyn->get(dr,{{MemberSelector{7},MemberSelector{7}}},budget,transferred)==Status::Ok &&
            std::get<std::int64_t>(transferred.scalar)==51);
    }
    {
        // 두 단계에서 동일 MemberId가 반복되어도 직전 instance를 기준으로 해소한다.
        TypeArenaBuilder builder({{5,10},1000});
        for(NodeId i=0;i<5;++i)builder.reserve_node();
        builder.define_node(0,PrimitiveSpec{Kind::Int32});
        builder.define_node(1,StructSpec{"Leaf",AggregateExt::Final,{},{{7,"number",0}}});
        builder.define_node(2,AliasSpec{"LeafAlias",1});
        builder.define_node(3,StructSpec{"Middle",AggregateExt::Final,{},{{7,"leaf",2},{8,"optional_leaf",2,false,true}}});
        builder.define_node(4,StructSpec{"Root",AggregateExt::Final,{},{{7,"middle",3},{9,"optional_middle",3,false,true}}});
        auto budget=enough();
        struct Leaf {std::int32_t number;};
        using Support=StaticTypeSupport<Leaf,StaticField<7,&Leaf::number>>;
        const BarePrimitiveProfile profile{dds::cdr::Endianness::LITTLE,128,16};
        std::shared_ptr<const Support> stat;
        std::shared_ptr<const DynamicExecutionTypeSupport> dyn;
        check(Support::create("Leaf",{profile.version,profile.endian,profile.max_bytes},budget,stat)==Status::Ok);
        check(DynamicExecutionTypeSupport::create("Root",TypeRef(builder.freeze(),4),
            {profile,profile,{8,16,0,65536},true},budget,dyn)==Status::Ok);
        OwnedSample d,s;
        SampleRef dw,sw;ConstSampleRef dr,sr;
        check(dyn->create_data(budget,d)==Status::Ok && dyn->borrow_data(d,dw)==Status::Ok &&
            dyn->borrow_data(d,dr)==Status::Ok && stat->create_data(budget,s)==Status::Ok &&
            stat->borrow_data(s,sw)==Status::Ok && stat->borrow_data(s,sr)==Status::Ok);
        check(dyn->set(dw,{{MemberSelector{7},MemberSelector{7},MemberSelector{7}}},
            ValueInput{Kind::Int32,std::int64_t{72}},budget)==Status::Ok);
        check(StructureTypeSupportConversion::from_dynamic_path(*dyn,dr,{7,7},*stat,sw,budget)==Status::Ok);
        Leaf actual{};
        check(stat->get_final(sr,budget,actual)==Status::Ok && actual.number==72);
        check(StructureTypeSupportConversion::from_dynamic_path(*dyn,dr,{9,7},*stat,sw,budget)==Status::NotFound);
        check(StructureTypeSupportConversion::from_dynamic_path(*dyn,dr,{7,8},*stat,sw,budget)==Status::NotFound);
        bool path_present=true;
        check(StructureTypeSupportConversion::from_dynamic_optional_path(*dyn,dr,{9,8},*stat,sw,path_present,budget)==Status::NotFound && path_present);
        check(StructureTypeSupportConversion::from_dynamic_optional_path(*dyn,dr,{7,7},*stat,sw,path_present,budget)==Status::Precondition && path_present);
        check(StructureTypeSupportConversion::from_dynamic_optional_path(*dyn,dr,{7,8},*stat,sw,path_present,budget)==Status::Ok && !path_present);
        check(StructureTypeSupportConversion::from_dynamic_path(*dyn,dr,{7,7,7},*stat,sw,budget)==Status::Unsupported);
        check(StructureTypeSupportConversion::from_dynamic_path(*dyn,dr,{},*stat,sw,budget)==Status::InvalidArgument);
        OperationBudget shallow({1000,1000,1,65536});
        check(StructureTypeSupportConversion::from_dynamic_path(*dyn,dr,{7,7},*stat,sw,shallow)==Status::BudgetExceeded);
        check(stat->get_final(sr,budget,actual)==Status::Ok && actual.number==72);
        // 중간 optional은 생성하지 않으며 마지막 optional child만 명시적으로 생성한다.
        check(stat->set_final(sw,{84},budget)==Status::Ok);
        check(StructureTypeSupportConversion::to_dynamic_path(*stat,sr,*dyn,dw,{9,7},budget)==Status::NotFound);
        check(StructureTypeSupportConversion::from_dynamic_path(*dyn,dr,{9,7},*stat,sw,budget)==Status::NotFound);
        check(stat->get_final(sr,budget,actual)==Status::Ok && actual.number==84);
        check(StructureTypeSupportConversion::to_dynamic_path(*stat,sr,*dyn,dw,{7,8},budget)==Status::Ok);
        check(StructureTypeSupportConversion::from_dynamic_optional_path(*dyn,dr,{7,8},*stat,sw,path_present,budget)==Status::Ok && path_present);
        check(StructureTypeSupportConversion::from_dynamic_path(*dyn,dr,{7,8},*stat,sw,budget)==Status::Ok);
        check(stat->get_final(sr,budget,actual)==Status::Ok && actual.number==84);
        check(StructureTypeSupportConversion::from_dynamic_path(*dyn,dr,{7,7},*stat,sw,budget)==Status::Ok);
        check(stat->get_final(sr,budget,actual)==Status::Ok && actual.number==72);
        check(stat->set_final(sw,{96},budget)==Status::Ok);
        OperationBudget no_write({0,0,0,0});
        check(StructureTypeSupportConversion::to_dynamic_path(*stat,sr,*dyn,dw,{7,7},no_write)==Status::BudgetExceeded);
        ValueInput preserved{};
        check(dyn->get(dr,{{MemberSelector{7},MemberSelector{7},MemberSelector{7}}},budget,preserved)==Status::Ok &&
            std::get<std::int64_t>(preserved.scalar)==72);
        check(StructureTypeSupportConversion::to_dynamic_path(*stat,dr,*dyn,dw,{7,7},budget)==Status::Precondition);
        check(StructureTypeSupportConversion::to_dynamic_path(*stat,sr,*dyn,dw,{7,7},budget)==Status::Ok);
        check(StructureTypeSupportConversion::from_dynamic_path(*dyn,dr,{7,7},*stat,sw,budget)==Status::Ok);
        check(stat->get_final(sr,budget,actual)==Status::Ok && actual.number==96);
        // 필수 leaf와 부재 ancestor를 건드리지 않고 마지막 optional leaf만 제거한다.
        check(StructureTypeSupportConversion::clear_dynamic_path(*stat,*dyn,dw,{7,7},budget)==Status::Precondition);
        check(StructureTypeSupportConversion::clear_dynamic_path(*stat,*dyn,dw,{9,8},budget)==Status::NotFound);
        OperationBudget no_clear({0,0,0,0});
        check(StructureTypeSupportConversion::clear_dynamic_path(*stat,*dyn,dw,{7,8},no_clear)==Status::BudgetExceeded);
        check(StructureTypeSupportConversion::from_dynamic_path(*dyn,dr,{7,8},*stat,sw,budget)==Status::Ok);
        check(stat->get_final(sr,budget,actual)==Status::Ok && actual.number==84);
        check(stat->set_final(sw,{96},budget)==Status::Ok);
        check(StructureTypeSupportConversion::clear_dynamic_path(*stat,*dyn,dw,{7,8},budget)==Status::Ok);
        check(StructureTypeSupportConversion::clear_dynamic_path(*stat,*dyn,dw,{7,8},budget)==Status::Ok);
        check(StructureTypeSupportConversion::from_dynamic_path(*dyn,dr,{7,8},*stat,sw,budget)==Status::NotFound);
        check(stat->get_final(sr,budget,actual)==Status::Ok && actual.number==96);
        check(StructureTypeSupportConversion::from_dynamic_path(*dyn,dr,{7,7},*stat,sw,budget)==Status::Ok);
        check(stat->get_final(sr,budget,actual)==Status::Ok && actual.number==96);
    }
    {
        // 독립 정적/동적 실행에서 동일 flat key의 canonical bytes를 비교한다.
        // static TX는 XCDR1 LE, dynamic TX는 XCDR2 LE로 서로 달라도 key는 XCDR2 BE다.
        TypeArenaBuilder key_builder({{3,8},1000});
        for(NodeId i=0;i<3;++i)key_builder.reserve_node();
        key_builder.define_node(0,PrimitiveSpec{Kind::Int64});
        key_builder.define_node(1,PrimitiveSpec{Kind::Boolean});
        key_builder.define_node(2,StructSpec{"Keyed",AggregateExt::Final,{},
            {{9,"b",0,true,false,true},{1,"a",0,true,false,true},{10,"flag",1,true,false,true},{11,"ignored",0}}});
        auto budget=enough();
        struct Keyed {std::int64_t b,a;bool flag;std::int64_t ignored;};
        using Support=StaticTypeSupport<Keyed,StaticKeyField<9,&Keyed::b>,StaticKeyField<1,&Keyed::a>,
            StaticKeyField<10,&Keyed::flag>,StaticField<11,&Keyed::ignored>>;
        using Keyless=StaticTypeSupport<Keyed,StaticField<9,&Keyed::b>,StaticField<1,&Keyed::a>,
            StaticField<10,&Keyed::flag>,StaticField<11,&Keyed::ignored>>;
        const StaticScalarProfile sp{dds::cdr::CdrVersion::XCDR1,dds::cdr::Endianness::LITTLE,128};
        const BarePrimitiveProfile dp{dds::cdr::Endianness::LITTLE,128,16};
        std::shared_ptr<const Support> stat,foreign;
        std::shared_ptr<const Keyless> keyless;
        std::shared_ptr<const DynamicExecutionTypeSupport> dyn;
        check(Support::create("Keyed",sp,budget,stat)==Status::Ok &&
            Support::create("Keyed",sp,budget,foreign)==Status::Ok &&
            Keyless::create("Keyless",sp,budget,keyless)==Status::Ok);
        DynamicSupportOptions key_options{dp,dp,{4,0,0,65536},true};
        key_options.key_hash_byte_limit=128;
        check(DynamicExecutionTypeSupport::create("Keyed",TypeRef(key_builder.freeze(),2),
            key_options,budget,dyn)==Status::Ok);
        OwnedSample s,d,k;
        SampleRef sw,dw;ConstSampleRef sr,dr,kr;
        check(stat->create_data(budget,s)==Status::Ok && stat->borrow_data(s,sw)==Status::Ok &&
            stat->borrow_data(s,sr)==Status::Ok && dyn->create_data(budget,d)==Status::Ok &&
            dyn->borrow_data(d,dw)==Status::Ok && dyn->borrow_data(d,dr)==Status::Ok &&
            keyless->create_data(budget,k)==Status::Ok && keyless->borrow_data(k,kr)==Status::Ok);
        check(stat->set_final(sw,{2,1,true,99},budget)==Status::Ok);
        check(StructureTypeSupportConversion::to_dynamic(*stat,sr,*dyn,dw,budget)==Status::Ok);
        BoundKeyHash binding;
        check(dyn->bind_key_hash(128,budget,binding)==Status::Ok && binding.maximum_size()==17 && binding.uses_md5());
        std::size_t maximum=0;
        check(stat->key_maximum_size(budget,maximum)==Status::Ok && maximum==17);
        std::string canonical(17,'\0');canonical[7]=1;canonical[15]=2;canonical[16]=1;
        const auto expected=finish_key_hash(canonical,17);
        KeyHash stat_hash{},dyn_hash{};
        const TypeSupport& key_writer=*stat;
        const TypeSupport& key_reader=*dyn;
        check(key_writer.get_key_hash(sr,budget,stat_hash)==Status::Ok && stat_hash==expected);
        check(key_reader.get_key_hash(dr,budget,dyn_hash)==Status::Ok && dyn_hash==expected);
        check(key_reader.get_key_hash(sr,budget,dyn_hash)==Status::Precondition && dyn_hash==expected);
        check(stat->calculate_key_hash(sr,128,budget,stat_hash)==Status::Ok && stat_hash==expected);
        check(dyn->calculate_key_hash(binding,dr,budget,dyn_hash)==Status::Ok && dyn_hash==expected);
        check(stat->set_final(sw,{2,1,true,-42},budget)==Status::Ok);
        check(StructureTypeSupportConversion::to_dynamic(*stat,sr,*dyn,dw,budget)==Status::Ok);
        check(stat->calculate_key_hash(sr,128,budget,stat_hash)==Status::Ok && stat_hash==expected);
        check(dyn->calculate_key_hash(binding,dr,budget,dyn_hash)==Status::Ok && dyn_hash==expected);
        check(foreign->calculate_key_hash(sr,128,budget,stat_hash)==Status::Precondition && stat_hash==expected);
        check(stat->calculate_key_hash(sr,16,budget,stat_hash)==Status::LimitExceeded && stat_hash==expected);
        check(keyless->calculate_key_hash(kr,128,budget,stat_hash)==Status::Precondition && stat_hash==expected);
        check(keyless->key_maximum_size(budget,maximum)==Status::Precondition && maximum==17);
    }
    {
        // 명시 key child와 keyless child의 effective key fallback을 독립 static/dynamic 경로로 대조한다.
        struct Inner {std::int32_t number;bool flag;};
        struct Outer {Inner child;std::uint16_t first;std::int32_t ignored;};
        using Fallback=StaticTypeSupport<Outer,
            StaticKeyStructField<8,&Outer::child,StaticField<7,&Inner::number>,StaticField<2,&Inner::flag>>,
            StaticKeyField<1,&Outer::first>,StaticField<9,&Outer::ignored>>;
        using Explicit=StaticTypeSupport<Outer,
            StaticKeyStructField<8,&Outer::child,StaticField<7,&Inner::number>,StaticKeyField<2,&Inner::flag>>,
            StaticKeyField<1,&Outer::first>,StaticField<9,&Outer::ignored>>;
        const auto exercise=[&](auto tag,bool explicit_child){
            using Support=typename decltype(tag)::element_type;
            auto budget=enough();
            TypeArenaBuilder kb({{6,12},1000});
            for(NodeId i=0;i<6;++i)kb.reserve_node();
            kb.define_node(0,PrimitiveSpec{Kind::UInt16});
            kb.define_node(1,PrimitiveSpec{Kind::Boolean});
            kb.define_node(2,PrimitiveSpec{Kind::Int32});
            kb.define_node(3,StructSpec{"KeyFields",AggregateExt::Final,{},
                {{7,"number",2},{2,"flag",1,explicit_child,false,explicit_child}}});
            kb.define_node(4,AliasSpec{"KeyAlias",3});
            kb.define_node(5,StructSpec{"NestedKey",AggregateExt::Final,{},
                {{8,"child",4,true,false,true},{1,"first",0,true,false,true},{9,"ignored",2}}});
            const auto arena=kb.freeze();
            const StaticScalarProfile sp{dds::cdr::CdrVersion::XCDR1,dds::cdr::Endianness::LITTLE,128};
            const BarePrimitiveProfile dp{dds::cdr::Endianness::LITTLE,128,16};
            std::shared_ptr<const Support> stat;
            std::shared_ptr<const DynamicExecutionTypeSupport> dyn;
            check(Support::create("NestedKey",sp,budget,stat)==Status::Ok);
            check(DynamicExecutionTypeSupport::create("NestedKey",TypeRef(arena,5),
                {dp,dp,{4,0,0,65536},true},budget,dyn)==Status::Ok);
            ValueLayout layout;
            check(ValueLayout::compile(TypeRef(arena,5),budget,layout)==Status::Ok);
            check(layout.matches_declared_node(layout.root(),TypeRef(arena,5)));
            check(!layout.matches_declared_node(layout.root(),TypeRef(arena,3)));
            check(!layout.matches_declared_node(layout.root(),TypeRef{}));
            OwnedSample s,d;
            SampleRef sw,dw;ConstSampleRef sr,dr;
            check(stat->create_data(budget,s)==Status::Ok && stat->borrow_data(s,sw)==Status::Ok &&
                stat->borrow_data(s,sr)==Status::Ok && dyn->create_data(budget,d)==Status::Ok &&
                dyn->borrow_data(d,dw)==Status::Ok && dyn->borrow_data(d,dr)==Status::Ok);
            check(stat->set_final(sw,{{0x01020304,true},0x1234,99},budget)==Status::Ok);
            check(StructureTypeSupportConversion::to_dynamic(*stat,sr,*dyn,dw,budget)==Status::Ok);
            const std::string canonical=explicit_child?std::string("\x12\x34\x01",3):
                std::string("\x12\x34\x01\x00\x01\x02\x03\x04",8);
            const auto expected=finish_key_hash(canonical,canonical.size());
            BoundKeyHash binding;
            check(dyn->bind_key_hash(128,budget,binding)==Status::Ok &&
                binding.maximum_size()==canonical.size() && !binding.uses_md5());
            std::size_t maximum=0;
            check(stat->key_maximum_size(budget,maximum)==Status::Ok && maximum==canonical.size());
            KeyHash sh{},dh{};
            check(stat->calculate_key_hash(sr,128,budget,sh)==Status::Ok && sh==expected);
            check(dyn->calculate_key_hash(binding,dr,budget,dh)==Status::Ok && dh==expected);
            check(dyn->set(dw,{{MemberSelector{9}}},{Kind::Int32,std::int64_t{-5}},budget)==Status::Ok);
            if(explicit_child)
                check(dyn->set(dw,{{MemberSelector{8},MemberSelector{7}}},{Kind::Int32,std::int64_t{77}},budget)==Status::Ok);
            check(StructureTypeSupportConversion::from_dynamic(*dyn,dr,*stat,sw,budget)==Status::Ok);
            Outer value{};
            check(stat->get_final(sr,budget,value)==Status::Ok && value.ignored==-5 &&
                value.child.number==(explicit_child?77:0x01020304));
            check(stat->calculate_key_hash(sr,128,budget,sh)==Status::Ok && sh==expected);
            check(dyn->calculate_key_hash(binding,dr,budget,dh)==Status::Ok && dh==expected);
        };
        exercise(std::shared_ptr<Fallback>{},false);
        exercise(std::shared_ptr<Explicit>{},true);
    }
    {
        // Optional child의 부재가 하위 MemberId 불일치를 숨기면 안 된다.
        TypeArenaBuilder nb({{3,6},1000});
        for(NodeId i=0;i<3;++i)nb.reserve_node();
        nb.define_node(0,PrimitiveSpec{Kind::Int32});
        nb.define_node(1,StructSpec{"Inner",AggregateExt::Final,{},{{7,"value",0}}});
        nb.define_node(2,StructSpec{"Outer",AggregateExt::Final,{},{{1,"head",0},{2,"child",1,false,true}}});
        auto budget=enough();
        struct Inner {std::int32_t value;};
        struct Outer {std::int32_t head;std::optional<Inner> child;};
        using Wrong=StaticTypeSupport<Outer,StaticField<1,&Outer::head>,
            StaticStructField<2,&Outer::child,StaticField<8,&Inner::value>>>;
        const BarePrimitiveProfile profile{dds::cdr::Endianness::LITTLE,128,16};
        std::shared_ptr<const Wrong> wrong;
        std::shared_ptr<const DynamicExecutionTypeSupport> dyn;
        check(Wrong::create("Wrong",{profile.version,profile.endian,profile.max_bytes},budget,wrong)==Status::Ok);
        check(DynamicExecutionTypeSupport::create("Outer",TypeRef(nb.freeze(),2),
            {profile,profile,{4,8,0,65536},true},budget,dyn)==Status::Ok);
        OwnedSample s,d;
        SampleRef sw,dw;ConstSampleRef sr,dr;
        check(wrong->create_data(budget,s)==Status::Ok && wrong->borrow_data(s,sw)==Status::Ok &&
              wrong->borrow_data(s,sr)==Status::Ok && dyn->create_data(budget,d)==Status::Ok &&
              dyn->borrow_data(d,dw)==Status::Ok && dyn->borrow_data(d,dr)==Status::Ok);
        check(wrong->set_final(sw,{42,std::nullopt},budget)==Status::Ok);
        check(StructureTypeSupportConversion::from_dynamic(*dyn,dr,*wrong,sw,budget)==Status::InvalidArgument);
        check(StructureTypeSupportConversion::to_dynamic(*wrong,sr,*dyn,dw,budget)==Status::InvalidArgument);
        Outer saved{};
        check(wrong->get_final(sr,budget,saved)==Status::Ok && saved.head==42 && !saved.child);
        ValueInput value{};
        check(dyn->get(dr,{{MemberSelector{1}}},budget,value)==Status::Ok && std::get<std::int64_t>(value.scalar)==0);
        using Good=StaticTypeSupport<Outer,StaticField<1,&Outer::head>,
            StaticStructField<2,&Outer::child,StaticField<7,&Inner::value>>>;
        std::shared_ptr<const Good> good;
        check(Good::create("Outer",{profile.version,profile.endian,profile.max_bytes},budget,good)==Status::Ok);
        OwnedSample g;SampleRef gw;ConstSampleRef gr;
        check(good->create_data(budget,g)==Status::Ok && good->borrow_data(g,gw)==Status::Ok &&
              good->borrow_data(g,gr)==Status::Ok);
        check(good->set_final(gw,{9,Inner{11}},budget)==Status::Ok);
        check(StructureTypeSupportConversion::from_dynamic(*dyn,dr,*good,gw,budget)==Status::Ok);
        check(good->get_final(gr,budget,saved)==Status::Ok && saved.head==0 && !saved.child);
        const std::vector<std::uint8_t> wire{5,0,0,0,1,0,0,0,42,0,0,0};
        check(dyn->deserialize({wire.data(),wire.size()},dw,budget)==Status::Ok);
        check(StructureTypeSupportConversion::from_dynamic(*dyn,dr,*good,gw,budget)==Status::Ok);
        check(good->get_final(gr,budget,saved)==Status::Ok && saved.head==5 && saved.child && saved.child->value==42);
        OperationBudget shallow({1000,1000,1,65536});
        check(StructureTypeSupportConversion::from_dynamic(*dyn,dr,*good,gw,shallow)==Status::BudgetExceeded);
        check(good->get_final(gr,budget,saved)==Status::Ok && saved.head==5 && saved.child->value==42);
        // 같은 정적 값의 wire와 변환 후 동적 wire가 일치해야 한다.
        check(good->set_final(gw,{17,Inner{23}},budget)==Status::Ok);
        OperationBudget no_work({0,0,0,0});
        check(StructureTypeSupportConversion::to_dynamic(*good,gr,*dyn,dw,no_work)==Status::BudgetExceeded);
        check(dyn->get(dr,{{MemberSelector{1}}},budget,value)==Status::Ok && std::get<std::int64_t>(value.scalar)==5);
        check(StructureTypeSupportConversion::to_dynamic(*good,gr,*dyn,dw,budget)==Status::Ok);
        std::vector<std::uint8_t> static_wire,dynamic_wire;
        check(good->serialize(gr,budget,static_wire)==Status::Ok &&
              dyn->serialize(dr,budget,dynamic_wire)==Status::Ok && static_wire==dynamic_wire);
        check(good->set_final(gw,{18,std::nullopt},budget)==Status::Ok);
        check(StructureTypeSupportConversion::to_dynamic(*good,gr,*dyn,dw,budget)==Status::Ok);
        check(good->serialize(gr,budget,static_wire)==Status::Ok &&
              dyn->serialize(dr,budget,dynamic_wire)==Status::Ok && static_wire==dynamic_wire);
        check(good->set_final(gw,{19,Inner{29}},budget)==Status::Ok);
        check(StructureTypeSupportConversion::to_dynamic(*good,gr,*dyn,dw,budget)==Status::Ok);
        check(good->serialize(gr,budget,static_wire)==Status::Ok &&
              dyn->serialize(dr,budget,dynamic_wire)==Status::Ok && static_wire==dynamic_wire);
        check(StructureTypeSupportConversion::from_dynamic(*dyn,dr,*good,gw,budget)==Status::Ok);
        check(good->get_final(gr,budget,saved)==Status::Ok && saved.head==19 && saved.child && saved.child->value==29);
    }
    TypeArenaBuilder builder({{7,8},10000});
    for(unsigned i=0;i<7;++i) builder.reserve_node();
    builder.define_node(0,PrimitiveSpec{Kind::Boolean});
    builder.define_node(1,PrimitiveSpec{Kind::Int32});
    builder.define_node(2,SequenceSpec{0,3});
    builder.define_node(3,SequenceSpec{1,0});
    builder.define_node(4,ArraySpec{1,{2,2}});
    builder.define_node(5,AliasSpec{"Alias",1});
    builder.define_node(6,StringSpec{Kind::String8,0});
    const auto arena=builder.freeze();
    auto budget=enough();
    {
        const BarePrimitiveProfile profile{dds::cdr::Endianness::LITTLE,128,8};
        const DynamicSupportOptions options{profile,profile,cap};
        std::shared_ptr<const DynamicExecutionTypeSupport> support;
        check(DynamicExecutionTypeSupport::create("Boolean",TypeRef(arena,0),options,budget,support)==Status::Ok);
        const TypeSupport& execution=*support;
        OwnedSample sample;
        SampleRef writable;ConstSampleRef readable;
        check(execution.create_data(budget,sample)==Status::Ok);
        check(execution.borrow_data(sample,writable)==Status::Ok && execution.borrow_data(sample,readable)==Status::Ok);
        const std::vector<std::uint8_t> bytes{1};
        check(execution.deserialize({bytes.data(),bytes.size()},writable,budget)==Status::Ok);
        std::size_t size=0;std::vector<std::uint8_t> actual;
        check(execution.serialized_size(readable,budget,size)==Status::Ok && size==1);
        check(execution.serialize(readable,budget,actual)==Status::Ok && actual==bytes);
        std::string text;
        check(execution.data_to_string(readable,4,budget,text)==Status::Ok && text=="true");
        OwnedSample copied;
        SampleRef copy_target;ConstSampleRef copy_source;
        check(execution.create_data(budget,copied)==Status::Ok);
        check(execution.borrow_data(copied,copy_target)==Status::Ok && execution.borrow_data(copied,copy_source)==Status::Ok);
        check(execution.copy_data(readable,copy_target,budget)==Status::Ok);
        check(execution.serialize(copy_source,budget,actual)==Status::Ok && actual==bytes);
        check(execution.copy_data(readable,writable,budget)==Status::InvalidArgument);
        ValueInput scalar{};
        check(support->get(readable,{},budget,scalar)==Status::Ok && std::get<bool>(scalar.scalar));
        check(support->set(writable,{},ValueInput{Kind::Int32,std::int64_t{5}},budget)!=Status::Ok);
        check(support->get(readable,{},budget,scalar)==Status::Ok && std::get<bool>(scalar.scalar));
        std::shared_ptr<const DynamicExecutionTypeSupport> target;
        check(DynamicExecutionTypeSupport::create("ReaderBoolean",TypeRef(arena,0),options,budget,target)==Status::Ok);
        OwnedSample target_sample;
        SampleRef target_write;ConstSampleRef target_read;
        check(target->create_data(budget,target_sample)==Status::Ok);
        check(target->borrow_data(target_sample,target_write)==Status::Ok && target->borrow_data(target_sample,target_read)==Status::Ok);
        check(target->convert_from(*target,readable,target_write,budget)==Status::Precondition);
        check(target->convert_from(*support,readable,target_write,budget)==Status::Ok);
        check(target->serialize(target_read,budget,actual)==Status::Ok && actual==bytes);
    }
    {
        TypeArenaBuilder maps({{4,8},1000});
        for(NodeId i=0;i<4;++i)maps.reserve_node();
        maps.define_node(0,PrimitiveSpec{Kind::Int32});
        maps.define_node(1,StructSpec{"Entry",AggregateExt::Final,{},{{1,"value",0}}});
        maps.define_node(2,MapSpec{0,0,2});
        maps.define_node(3,MapSpec{0,1,2});
        const auto graph=maps.freeze();
        for(NodeId id:{2u,3u}){
            ValueLayout layout;
            check(ValueLayout::compile(TypeRef(graph,id),budget,layout)==Status::Ok);
            NativeData sample;
            check(NativeData::create(layout,{},{16,8,0,65536},budget,sample)==Status::Ok);
            const std::string json=id==2?"[[1,9]]":R"([[1,{"value":9}]])";
            const auto duplicate=id==2?"[[0,1],[-0,2]]":R"([[1,{"value":2}],[1,{"value":3}]])";
            check(read_text(DataSyntax::Json,json,sample,budget)==Status::Ok);
            check(read_text(DataSyntax::Json,duplicate,sample,budget)==Status::Malformed);
            std::string encoded;
            check(write_text(DataSyntax::Json,sample,budget,encoded)==Status::Ok && encoded==json);
            check(read_text(DataSyntax::Json,"[]",sample,budget)==Status::Ok);
            check(write_text(DataSyntax::Json,sample,budget,encoded)==Status::Ok && encoded=="[]");
        }
    }
    {
        TypeArenaBuilder choices({{3,12},1000});
        for(NodeId i=0;i<3;++i)choices.reserve_node();
        choices.define_node(0,PrimitiveSpec{Kind::Int32});
        choices.define_node(1,StructSpec{"Payload",AggregateExt::Final,{},{{1,"n",0}}});
        choices.define_node(2,UnionSpec{"Choice",AggregateExt::Final,0,{
            {7,"number",0,{{std::int64_t{1},std::int64_t{2}},false}},
            {9,"record",1,{{std::int64_t{3}},false}}}});
        ValueLayout layout;
        check(ValueLayout::compile(TypeRef(choices.freeze(),2),budget,layout)==Status::Ok);
        NativeData sample;
        check(NativeData::create(layout,{},{16,8,0,65536},budget,sample)==Status::Ok);
        std::string encoded;
        for(const auto* json:{"[1,4]","[2,9]",R"([3,{"n":5}])","[42]"}){
            check(read_text(DataSyntax::Json,json,sample,budget)==Status::Ok);
            check(write_text(DataSyntax::Json,sample,budget,encoded)==Status::Ok && encoded==json);
        }
        for(const auto* bad:{"[3]","[42,1]","[1,2,3]","[3,{}]"}){
            check(read_text(DataSyntax::Json,bad,sample,budget)==Status::Malformed);
            check(write_text(DataSyntax::Json,sample,budget,encoded)==Status::Ok && encoded=="[42]");
        }
        for(const auto* xml:{"<Choice><discriminator>2</discriminator><number>7</number></Choice>",
                            "<Choice><discriminator>3</discriminator><record><n>9</n></record></Choice>",
                            "<Choice><discriminator>42</discriminator></Choice>"}){
            check(read_text(DataSyntax::Xml,xml,sample,budget)==Status::Ok);
            check(write_text(DataSyntax::Xml,sample,budget,encoded)==Status::Ok && encoded==xml);
        }
        check(read_text(DataSyntax::Xml,"<Choice><discriminator>3</discriminator><number>1</number></Choice>",
              sample,budget)==Status::Malformed);
        check(write_text(DataSyntax::Json,sample,budget,encoded)==Status::Ok && encoded=="[42]");
    }
    {
        TypeArenaBuilder quad({{1,1},1000});
        quad.reserve_node();
        quad.define_node(0,PrimitiveSpec{Kind::Float128});
        ValueLayout layout;
        check(ValueLayout::compile(TypeRef(quad.freeze(),0),budget,layout)==Status::Ok);
        NativeData number;
        check(NativeData::create(layout,{},cap,budget,number)==Status::Ok);
        std::string token;
        check(read_text(DataSyntax::Json,"-0",number,budget)==Status::Ok);
        check(write_text(DataSyntax::Xml,number,budget,token)==Status::Ok && token=="-0.0");
        check(read_text(DataSyntax::Xml,"1.00000000000000000000000000000000019",number,budget)==Status::Ok);
        ValueInput before{},after{};
        check(number.read({},before,budget)==Status::Ok);
        const auto bits=std::get<Binary128>(before.scalar).bits;
        check(bits[0]==0x3f && bits[1]==0xff && bits[15]==1);
        check(write_text(DataSyntax::Json,number,budget,token)==Status::Ok);
        check(read_text(DataSyntax::Json,token,number,budget)==Status::Ok);
        check(read_text(DataSyntax::Json,"1e9999",number,budget)==Status::Malformed);
        check(number.read({},after,budget)==Status::Ok && std::get<Binary128>(after.scalar).bits==bits);
    }
    {
        TypeArenaBuilder docs({{5,16},2000});
        for(NodeId i=0;i<5;++i)docs.reserve_node();
        docs.define_node(0,PrimitiveSpec{Kind::Int32});
        docs.define_node(1,StructSpec{"Row",AggregateExt::Final,{},{{1,"n",0}}});
        docs.define_node(2,SequenceSpec{1,3});
        docs.define_node(3,MapSpec{0,1,3});
        docs.define_node(4,StructSpec{"Plant::Report",AggregateExt::Final,{},{{1,"rows",2},{2,"table",3}}});
        ValueLayout layout;
        check(ValueLayout::compile(TypeRef(docs.freeze(),4),budget,layout)==Status::Ok);
        NativeData sample;
        check(NativeData::create(layout,{},{32,8,0,131072},budget,sample)==Status::Ok);
        const std::string xml="<Report><rows><item><n>1</n></item></rows>"
            "<table><key>2</key><value><n>3</n></value></table></Report>";
        check(read_text(DataSyntax::Xml,xml,sample,budget)==Status::Ok);
        check(read_text(DataSyntax::Xml,"<Report><rows/><table><key>1</key><value><n>4</n></value>"
            "<key>1</key><value><n>5</n></value></table></Report>",sample,budget)==Status::Malformed);
        std::string encoded;
        check(write_text(DataSyntax::Xml,sample,budget,encoded)==Status::Ok && encoded==xml);
        const auto qualified=std::string("<Report xmlns=\"ddstype://www.omg.org/Plant\">")+xml.substr(8);
        check(write_text(DataSyntax::XmlQualified,sample,budget,encoded)==Status::Ok && encoded==qualified);
        check(read_text(DataSyntax::XmlQualified,qualified,sample,budget)==Status::Ok);
        check(read_text(DataSyntax::XmlQualified,"<p:Report xmlns:p='ddstype://www.omg.org/Other'>"
            "<p:rows/><p:table/></p:Report>",sample,budget)==Status::Malformed);
        check(read_text(DataSyntax::XmlQualified,"<p:Report xmlns:p='ddstype://www.omg.org/Plant'>"
            "<p:rows/><p:table/></p:Report>",sample,budget)==Status::Ok);
    }
    {
        TypeArenaBuilder matrix_type({{3,8},1000});
        for(NodeId i=0;i<3;++i)matrix_type.reserve_node();
        matrix_type.define_node(0,PrimitiveSpec{Kind::Int32});
        matrix_type.define_node(1,ArraySpec{0,{2,2}});
        matrix_type.define_node(2,AliasSpec{"Matrix",1});
        ValueLayout layout;
        check(ValueLayout::compile(TypeRef(matrix_type.freeze(),2),budget,layout)==Status::Ok);
        NativeData matrix;
        check(NativeData::create(layout,{},cap,budget,matrix)==Status::Ok);
        const std::string xml="<Matrix><item><item>1</item><item>2</item></item>"
            "<item><item>3</item><item>4</item></item></Matrix>";
        check(read_text(DataSyntax::Xml,xml,matrix,budget)==Status::Ok);
        check(read_text(DataSyntax::Xml,"<Matrix><item><item>1</item></item></Matrix>",matrix,budget)
              ==Status::Malformed);
        std::string out;
        check(write_text(DataSyntax::Json,matrix,budget,out)==Status::Ok && out=="[[1,2],[3,4]]");
        check(write_text(DataSyntax::Xml,matrix,budget,out)==Status::Ok && out==xml);
    }
    ValueLayout layouts[7];
    for(NodeId i=0;i<7;++i)
        check(ValueLayout::compile(TypeRef(arena,i),budget,layouts[i])==Status::Ok);
    {
        NativeData matrix;
        check(NativeData::create(layouts[4],{},cap,budget,matrix)==Status::Ok);
        const std::string json="[[1,2],[3,4]]";
        check(read_text(DataSyntax::Json,json,matrix,budget)==Status::Ok);
        check(read_text(DataSyntax::Json,"[[9,8],[7]]",matrix,budget)==Status::Malformed);
        check(read_text(DataSyntax::Json,"[1,2,3,4]",matrix,budget)==Status::Malformed);
        std::string encoded;
        check(write_text(DataSyntax::Json,matrix,budget,encoded)==Status::Ok && encoded==json);
    }
    {
        TypeArenaBuilder records({{3,8},1000});
        for(NodeId i=0;i<3;++i)records.reserve_node();
        records.define_node(0,StringSpec{Kind::String8,16});
        records.define_node(1,StructSpec{"Entry",AggregateExt::Final,{},{{1,"label",0}}});
        records.define_node(2,SequenceSpec{1,2});
        ValueLayout layout;
        check(ValueLayout::compile(TypeRef(records.freeze(),2),budget,layout)==Status::Ok);
        NativeData list;
        check(NativeData::create(layout,{},{16,8,0,65536},budget,list)==Status::Ok);
        const std::string json=R"([{"label":"a,]},{"},{"label":"b"}])";
        check(read_text(DataSyntax::Json,json,list,budget)==Status::Ok);
        check(read_text(DataSyntax::Json,R"([{"label":"x"},{}])",list,budget)==Status::Malformed);
        check(read_text(DataSyntax::Json,"[{]}",list,budget)==Status::Malformed);
        check(read_text(DataSyntax::Json,"[{},{},{}]",list,budget)==Status::LimitExceeded);
        std::string encoded;
        check(write_text(DataSyntax::Json,list,budget,encoded)==Status::Ok && encoded==json);
        check(read_text(DataSyntax::Json,"[]",list,budget)==Status::Ok);
        check(write_text(DataSyntax::Json,list,budget,encoded)==Status::Ok && encoded=="[]");
    }
    for(auto endian:{dds::cdr::Endianness::BIG,dds::cdr::Endianness::LITTLE}){
        const BarePrimitiveProfile profile{endian,1024*1024,100000};
        PrimitiveWirePlan plan;
        DynamicEncoder encoder;DynamicDecoder decoder;
        check(PrimitiveWirePlan::compile(layouts[6],profile,budget,plan)==Status::Ok);
        check(PrimitiveWirePlan::compile(layouts[2],profile,budget,plan)==Status::Ok);
        check(DynamicEncoder::bind(plan,layouts[2],budget,encoder)==Status::Ok);
        check(PrimitiveDynamicSupport::bind_decoder(plan,layouts[2],std::nullopt,budget,decoder)==Status::Unsupported);
        check(PrimitiveDynamicSupport::bind_decoder(plan,layouts[2],profile,budget,decoder)==Status::Ok);
        NativeData root;
        check(NativeData::create(layouts[2],{},cap,budget,root)==Status::Ok);
        check(root.resize({},2,budget)==Status::Ok);
        check(root.write(at(0),{Kind::Boolean,true},budget)==Status::Ok);
        std::vector<std::uint8_t> wire;
        check(encoder.encode_atomic(root,budget,wire)==Status::Ok);
        const std::uint8_t octets[]{1,0};
        const PrimitiveSequenceXcdr2<std::uint8_t> legacy(endian,3,profile.max_bytes);
        check(wire==legacy.encode(octets,2));
        ConstBoundAccess bound;check(root.bind_read(layouts[2],bound)==Status::Ok);
        auto bad=wire;bad.back()=2;
        check(decoder.decode_exact({bad.data(),bad.size()},root,budget)==Status::Malformed);
        ValueInput value{};check(bound.collection_value(1,0,value,budget)==Status::Ok && std::get<bool>(value.scalar));
        bad=wire;bad.push_back(0);
        check(decoder.decode_exact({bad.data(),bad.size()},root,budget)==Status::Malformed);
        check(decoder.decode_exact({wire.data(),wire.size()-1},root,budget)==Status::Malformed);
        check(bound.collection_value(1,0,value,budget)==Status::Ok);
        const std::uint8_t changed[]{0,1};
        wire=legacy.encode(changed,2);
        check(decoder.decode_exact({wire.data(),wire.size()},root,budget)==Status::Ok);
        check(bound.collection_value(1,0,value,budget)==Status::Precondition);
        check(root.read(at(0),value,budget)==Status::Ok && !std::get<bool>(value.scalar));
        check(root.read(at(1),value,budget)==Status::Ok && std::get<bool>(value.scalar));

        // 80KB Int32 sequence와 static codec의 바이트 일치 검증.
        check(PrimitiveWirePlan::compile(layouts[3],profile,budget,plan)==Status::Ok);
        check(DynamicEncoder::bind(plan,layouts[3],budget,encoder)==Status::Ok);
        check(PrimitiveDynamicSupport::bind_decoder(plan,layouts[3],profile,budget,decoder)==Status::Ok);
        check(NativeData::create(layouts[3],{},cap,budget,root)==Status::Ok);
        check(root.resize({},20000,budget)==Status::Ok);
        std::vector<std::int32_t> ints(20000,-123);
        check(root.write_collection_block({}, {0,ints.size(),Kind::Int32},
            {reinterpret_cast<const std::uint8_t*>(ints.data()),ints.size()*sizeof(std::int32_t)},budget)==Status::Ok);
        check(encoder.encode_atomic(root,budget,wire)==Status::Ok);
        const PrimitiveSequenceXcdr2<std::int32_t> stat(endian,100000,profile.max_bytes);
        check(wire==stat.encode(ints.data(),ints.size()));
        std::size_t size=0;check(encoder.size(root,budget,size)==Status::Ok && size==80004);
        {
            auto common_budget=enough();
            const DynamicSupportOptions options{profile,profile,cap};
            std::shared_ptr<const DynamicExecutionTypeSupport> support;
            check(DynamicExecutionTypeSupport::create("LongSequence",TypeRef(arena,3),options,common_budget,support)==Status::Ok);
            OwnedSample sample;
            check(from_cdr_buffer(*support,{wire.data(),wire.size()},common_budget,sample)==Status::Ok);
            ConstSampleRef read;
            check(support->borrow_data(sample,read)==Status::Ok);
            std::vector<std::uint8_t> buffer(size,0x5a);
            std::size_t written=17;
            check(support->serialize_into(read,{buffer.data(),buffer.size()-1},common_budget,written)==Status::LimitExceeded &&
                written==0 && buffer.front()==0x5a && buffer.back()==0x5a);
            check(support->serialize_into(read,{buffer.data(),buffer.size()},common_budget,written)==Status::Ok &&
                written==size && buffer==wire);
            // common/direct span publication은 같은 helper에서 검증한다. 기존 root의
            // layout을 재사용하여 별도 schema 동등성이나 실행 권한을 추정하지 않는다.
            DynamicTypeSupport direct;
            check(DynamicTypeSupport::create(root.layout(),options,common_budget,direct)==Status::Ok);
            std::vector<std::uint8_t> direct_buffer(size,0x5a);
            const auto sentinel=direct_buffer;
            written=17;
            check(direct.serialize_into(root,{direct_buffer.data(),direct_buffer.size()-1},common_budget,written)==Status::LimitExceeded &&
                written==0 && direct_buffer==sentinel);
            auto denied=OperationBudget({0,0,0,0});
            written=17;
            check(direct.serialize_into(root,{direct_buffer.data(),direct_buffer.size()},denied,written)==Status::BudgetExceeded &&
                written==0 && direct_buffer==sentinel);
            written=17;
            check(direct.serialize_into(root,{reinterpret_cast<std::uint8_t*>(&written),sizeof(written)},common_budget,written)==Status::InvalidArgument &&
                written==17);
            check(support->serialize_into(read,{reinterpret_cast<std::uint8_t*>(&written),sizeof(written)},common_budget,written)==Status::InvalidArgument &&
                written==17);
            check(direct.serialize_into(root,{reinterpret_cast<std::uint8_t*>(&common_budget),sizeof(common_budget)},common_budget,written)==Status::InvalidArgument &&
                written==17);
            check(direct.serialize_into(root,{reinterpret_cast<std::uint8_t*>(&root),sizeof(root)},common_budget,written)==Status::InvalidArgument &&
                written==17);
            check(support->serialize_into(read,{reinterpret_cast<std::uint8_t*>(&read),sizeof(read)},common_budget,written)==Status::InvalidArgument &&
                written==17);
            check(direct.serialize_into(root,{direct_buffer.data(),direct_buffer.size()},common_budget,written)==Status::Ok &&
                written==size && direct_buffer==wire);
            OwnedSample copied;
            SampleRef target;
            check(support->create_data(common_budget,copied)==Status::Ok);
            check(support->borrow_data(copied,target)==Status::Ok);
            check(support->copy_data(read,target,common_budget)==Status::Ok);
            std::vector<std::uint8_t> copied_body;
            check(to_cdr_buffer(*support,copied,common_budget,copied_body)==Status::Ok && copied_body==wire);
            // 64KiB를 넘는 동일 payload를 정적/동적 공통 TypeSupport 양방향으로 교환한다.
            using Sequence=std::vector<std::int32_t>;
            std::shared_ptr<const StaticTypeSupport<Sequence>> stat_support;
            check(StaticTypeSupport<Sequence>::create("StaticLongSequence",
                {endian,20000,80004,dds::cdr::CdrVersion::XCDR2},common_budget,stat_support)==Status::Ok);
            OwnedSample static_sample;
            check(stat_support->create_data(common_budget,static_sample)==Status::Ok);
            SampleRef stat_write;ConstSampleRef stat_read;
            check(stat_support->borrow_data(static_sample,stat_write)==Status::Ok &&
                stat_support->borrow_data(static_sample,stat_read)==Status::Ok);
            check(stat_support->set_sequence(stat_write,ints,common_budget)==Status::Ok);
            std::size_t measured=0;
            const TypeSupport& generic_static=*stat_support;
            check(generic_static.serialized_size(stat_read,common_budget,measured)==Status::Ok && measured==80004);
            std::vector<std::uint8_t> static_body;
            check(to_cdr_buffer(generic_static,static_sample,common_budget,static_body)==Status::Ok && static_body==wire);
            OwnedSample dyn_from_static;
            check(from_cdr_buffer(*support,{static_body.data(),static_body.size()},common_budget,dyn_from_static)==Status::Ok);
            std::vector<std::uint8_t> dyn_body;
            check(to_cdr_buffer(*support,dyn_from_static,common_budget,dyn_body)==Status::Ok && dyn_body==static_body);
            OwnedSample static_from_dyn;
            check(from_cdr_buffer(generic_static,{dyn_body.data(),dyn_body.size()},common_budget,static_from_dyn)==Status::Ok);
            ConstSampleRef roundtrip_read;
            check(stat_support->borrow_data(static_from_dyn,roundtrip_read)==Status::Ok);
            Sequence result;
            check(stat_support->get_sequence(roundtrip_read,common_budget,result)==Status::Ok && result==ints);
            check(from_cdr_buffer(generic_static,{dyn_body.data(),dyn_body.size()-1},common_budget,static_from_dyn)==Status::Malformed);
            check(to_cdr_buffer(generic_static,static_from_dyn,common_budget,static_body)==Status::Ok && static_body==wire);
        }
        check(root.resize({},0,budget)==Status::Ok);
        check(decoder.decode_exact({wire.data(),wire.size()},root,budget)==Status::Ok);
        check(root.read(at(19999),value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==-123);
        OperationBudget denied({0,0,0,0});
        const auto saved=wire;
        check(encoder.encode_atomic(root,denied,wire)==Status::BudgetExceeded && wire==saved);
        check(decoder.decode_exact({wire.data(),wire.size()},root,denied)==Status::BudgetExceeded);

        check(PrimitiveWirePlan::compile(layouts[4],profile,budget,plan)==Status::Ok);
        check(DynamicEncoder::bind(plan,layouts[4],budget,encoder)==Status::Ok);
        check(PrimitiveDynamicSupport::bind_decoder(plan,layouts[4],profile,budget,decoder)==Status::Ok);
        check(NativeData::create(layouts[4],{},cap,budget,root)==Status::Ok);
        const std::array<std::int32_t,4> a{1,-2,3,4};
        check(root.write_collection_block({}, {0,4,Kind::Int32},
            {reinterpret_cast<const std::uint8_t*>(a.data()),sizeof(a)},budget)==Status::Ok);
        check(encoder.encode_atomic(root,budget,wire)==Status::Ok);
        check(wire==PrimitiveArrayXcdr2<std::int32_t>(endian,4,profile.max_bytes).encode(a.data(),4));
        check(decoder.decode_exact({wire.data(),wire.size()},root,budget)==Status::Ok);
        check(PrimitiveWirePlan::compile(layouts[5],profile,budget,plan)==Status::Ok);
        check(DynamicEncoder::bind(plan,layouts[5],budget,encoder)==Status::Ok);
        check(PrimitiveDynamicSupport::bind_decoder(plan,layouts[5],profile,budget,decoder)==Status::Ok);
        check(NativeData::create(layouts[5],{{{}, {Kind::Int32,std::int64_t{0x01020304}}}},cap,budget,root)==Status::Ok);
        check(encoder.encode_atomic(root,budget,wire)==Status::Ok && wire.size()==4);
        const std::vector<std::uint8_t> expected=endian==dds::cdr::Endianness::BIG?
            std::vector<std::uint8_t>{1,2,3,4}:std::vector<std::uint8_t>{4,3,2,1};
        check(wire==expected);
        check(decoder.decode_exact({wire.data(),wire.size()},root,budget)==Status::Ok);
        check(root.read({},value,budget)==Status::Ok && std::get<std::int64_t>(value.scalar)==0x01020304);
    }
}
