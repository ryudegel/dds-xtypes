// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
// Included in application_latency.cpp's anonymous namespace. Setup, validation
// and schema construction stay outside the timed batches.
template<int Batch,class Set,class Tx,class Rx,class Check>
void record_phases(Version version,const std::string& api,unsigned bytes,
                   Set set,Tx tx,Rx rx,Check check){
    const auto round=[&](int i,OperationBudget& w){set(i,w);tx(i,w);rx(i,w);};
    SampleWork setup;
    round(7,setup.budget);
    check(7);
    measure<Batch>(version,api.c_str(),"set_fields",bytes,set);
    measure<Batch>(version,api.c_str(),"serialize",bytes,tx);
    measure<Batch>(version,api.c_str(),"deserialize",bytes,rx);
    measure<Batch>(version,api.c_str(),"round_trip",bytes,round);
    check(Batch);
}

template<class Value>
void record_profile(Version version,unsigned count,const std::string& name,Value value_at){
    const auto src_type=bench_schema::type(name);
    const auto& members=std::get<StructSpec>(src_type.spec()).members;
    verify(members.size()==count);
    std::vector<ValueSelector> fields;
    for(unsigned j=0;j<count;++j){
        verify(members[j].id==j+1 && std::get<PrimitiveSpec>(src_type.arena()->at(members[j].type)).kind==Kind::Int32);
        fields.push_back(ValueSelector{{MemberSelector{members[j].id}}});
    }
    const BarePrimitiveProfile dp{dds::cdr::Endianness::LITTLE,65536,512,version};
    DynamicSupportOptions opts{dp,dp,{4,0,0,4194304},true};
    opts.tx_frame=opts.rx_frame=SampleFraming::CoreTable60;
    DynamicTypeSupport support;
    SampleWork init;
    auto& setup=init.budget;
    ok(DynamicTypeSupport::create(src_type,opts,setup,support));
    NativeData src,dst;
    ok(support.create_sample(setup,src));
    ok(support.create_sample(setup,dst));
    std::vector<std::uint8_t> wire;
    const auto set=[&](int i,OperationBudget& w){
        for(unsigned j=0;j<count;++j)ok(src.write(fields[j],{Kind::Int32,std::int64_t{value_at(i,j)}},w));
    };
    const auto tx=[&](int,OperationBudget& w){ok(support.serialize_framed(src,w,wire));};
    const auto rx=[&](int,OperationBudget& w){ok(support.deserialize_framed_exact({wire.data(),wire.size()},dst,w));};
    const unsigned size=4+4*count;
    const auto check=[&](int i){
        verify(wire.size()==size && wire[0]==0 && wire[2]==0 && wire[3]==0 && wire[1]==(version==Version::XCDR1?1:7));
        for(unsigned j=0;j<count;++j){
            ValueInput value{};
            ok(dst.read(fields[j],value,setup));
            verify(std::get<std::int64_t>(value.scalar)==std::int64_t{value_at(i,j)});
            for(unsigned k=0;k<4;++k)verify(wire[4+4*j+k]==((static_cast<std::uint32_t>(value_at(i,j))>>(8*k))&255u));
        }
    };
    record_phases<32>(version,"dynamic_"+name,size,set,tx,rx,check);
#ifdef XTYPES_VENDOR_RUN
    comparison::FastDynamic fast(src_type);
    const unsigned ver=version==Version::XCDR1?1:2;
    record_phases<32>(version,"fastdds_"+name,size,
        [&](int i,OperationBudget&){
            for(unsigned j=0;j<count;++j)comparison::check_rc(fast.input->set_int32_value(j+1,value_at(i,j)));
        },
        [&](int,OperationBudget&){fast.encode(ver,size-4);},
        [&](int,OperationBudget&){fast.decode(ver);},
        [&](int i){
            for(unsigned j=0;j<count;++j){
                std::int32_t value=0;
                comparison::check_rc(fast.output->get_int32_value(value,j+1));
                verify(value==value_at(i,j));
                for(unsigned k=0;k<4;++k)verify(fast.wire.data[4+4*j+k]==((static_cast<std::uint32_t>(value_at(i,j))>>(8*k))&255u));
            }
        });
#endif
    // Cyclone runtime descriptors operate directly on a native layout, without a header.
    DynamicTypeSupport bare;
    ok(DynamicTypeSupport::create(src_type,{dp,dp,{4,0,0,4194304},true},setup,bare));
    NativeData left,right;
    ok(bare.create_sample(setup,left));
    ok(bare.create_sample(setup,right));
    std::vector<std::uint8_t> body;
    record_phases<32>(version,"bare_"+name,size-4,
        [&](int i,OperationBudget& w){
            for(unsigned j=0;j<count;++j)ok(left.write(fields[j],{Kind::Int32,std::int64_t{value_at(i,j)}},w));
        },
        [&](int,OperationBudget& w){ok(bare.serialize(left,w,body));},
        [&](int,OperationBudget& w){ok(bare.deserialize_bare_exact({body.data(),body.size()},dp,right,w));},
        [&](int i){
            verify(body.size()==size-4);
            for(unsigned j=0;j<count;++j){
                ValueInput val{};
                ok(right.read(fields[j],val,setup));
                verify(std::get<std::int64_t>(val.scalar)==std::int64_t{value_at(i,j)});
                for(unsigned k=0;k<4;++k)verify(body[4*j+k]==((static_cast<std::uint32_t>(value_at(i,j))>>(8*k))&255u));
            }
        });
#ifdef XTYPES_VENDOR_RUN
    const dds_topic_descriptor_t* schema=nullptr;
    if(name=="Record1")schema=&Bench_Record1_desc;
    if(name=="Record8")schema=&Bench_Record8_desc;
    if(name=="Record9")schema=&Bench_Record9_desc;
    if(name=="Record32")schema=&Bench_Record32_desc;
    if(name=="Record128")schema=&Bench_Record128_desc;
    if(name=="GnssFix")schema=&Bench_GnssFix_desc;
    if(name=="Imu6")schema=&Bench_Imu6_desc;
    if(name=="Battery12")schema=&Bench_Battery12_desc;
    verify(schema && bench_record_open(schema,count));
    const auto* desc=bench_record_descriptor();
    std::vector<std::int32_t> input(count),output(count);
    const unsigned char* data=nullptr;
    record_phases<32>(version,"runtime_"+name,size-4,
        [&](int i,OperationBudget&){
            for(unsigned j=0;j<count;++j)input[j]=value_at(i,j);
            __asm__ __volatile__("" : : "r"(input.data()) : "memory");
        },
        [&](int,OperationBudget&){data=bench_write(desc,ver,input.data(),size-4);verify(data!=nullptr);},
        [&](int,OperationBudget&){verify(bench_read(desc,ver,output.data()));},
        [&](int i){
            for(unsigned j=0;j<count;++j){
                verify(output[j]==value_at(i,j));
                for(unsigned k=0;k<4;++k)verify(data[4*j+k]==((static_cast<std::uint32_t>(value_at(i,j))>>(8*k))&255u));
            }
        });
#endif
}

// Fixed-point device data. Prepare readings before timing, including negative
// signals. All four APIs consume the same rows and verify every wire byte.
template<std::size_t N>
void sensor_profile(Version version,const char* name,const std::array<std::int32_t,N>& base){
    std::array<std::array<std::int32_t,N>,32> readings{};
    for(unsigned row=0;row<readings.size();++row)
        for(unsigned j=0;j<N;++j)
            readings[row][j]=base[j]+static_cast<std::int32_t>((row+3*j)%7)-3;
    record_profile(version,static_cast<unsigned>(N),name,
        [&](int i,unsigned j){return readings[static_cast<unsigned>(i-1)][j];});
}

template<int Batch,class Tx,class Rx,class Check>
void block_phases(Version version,const std::string& api,unsigned bytes,Tx tx,Rx rx,Check check){
    SampleWork setup;
    tx(0,setup.budget);
    rx(0,setup.budget);
    check();
    measure<Batch>(version,api.c_str(),"serialize",bytes,tx);
    measure<Batch>(version,api.c_str(),"deserialize",bytes,rx);
    check();
}

template<int Batch>
void block_profile(Version version,unsigned size){
    const auto name="Block"+std::to_string(size);
    const auto block=bench_schema::type(name);
    const auto& members=std::get<StructSpec>(block.spec()).members;
    verify(members.size()==1 && members[0].name=="payload");
    const auto& array=std::get<ArraySpec>(block.arena()->at(members[0].type));
    verify(array.array_extent()==size && std::get<PrimitiveSpec>(block.arena()->at(array.element)).kind==Kind::Byte);
    PrimitiveArrayCodec<std::byte> codec(dds::cdr::Endianness::LITTLE,size,size,version);
    std::vector<std::byte> input(size),output(size);
    std::vector<std::uint8_t> wire;
    for(unsigned i=0;i<size;++i)input[i]=static_cast<std::byte>((i*37u+(i>>8)+(i>>16))&255u);
    block_phases<Batch>(version,"static_"+name,size,
        [&](int,OperationBudget& w){ok(codec.encode_atomic(input.data(),size,w,wire));},
        [&](int,OperationBudget& w){ok(codec.decode_exact_atomic({wire.data(),wire.size()},output.data(),size,w));},
        [&]{verify(output==input && wire.size()==size &&
                   std::equal(wire.begin(),wire.end(),reinterpret_cast<const unsigned char*>(input.data())));});
#ifdef XTYPES_VENDOR_RUN
    namespace fc=comparison::fc;
    const auto repr=version==Version::XCDR1?fc::XCDRv1:fc::XCDRv2;
    std::vector<unsigned char> fast,decoded(size);
    block_phases<Batch>(version,"fastcdr_"+name,size,
        [&](int,OperationBudget&){
            std::vector<unsigned char> next(size);
            fc::FastBuffer buffer(reinterpret_cast<char*>(next.data()),size);
            fc::Cdr cdr(buffer,fc::Cdr::LITTLE_ENDIANNESS,repr);
            cdr.serialize_array(reinterpret_cast<const unsigned char*>(input.data()),size);
            verify(cdr.get_serialized_data_length()==size);
            fast.swap(next);
        },
        [&](int,OperationBudget&){
            fc::FastBuffer buffer(reinterpret_cast<char*>(fast.data()),size);
            fc::Cdr cdr(buffer,fc::Cdr::LITTLE_ENDIANNESS,repr);
            cdr.deserialize_array(decoded.data(),size);
            verify(cdr.get_serialized_data_length()==size);
        },
        [&]{verify(fast==wire && decoded==wire);});
    const unsigned ver=version==Version::XCDR1?1:2;
    const auto cyclone=[&](auto sample,const dds_topic_descriptor_t& desc){
        using Block=std::remove_reference_t<decltype(*sample)>;
        auto result=std::make_unique<Block>();
        verify(sizeof(sample->payload)==size);
        std::copy(wire.begin(),wire.end(),sample->payload);
        const unsigned char* data=nullptr;
        block_phases<Batch>(version,"cyclone_"+name,size,
            [&](int,OperationBudget&){data=bench_write(&desc,ver,sample.get(),size);verify(data!=nullptr);},
            [&](int,OperationBudget&){verify(bench_read(&desc,ver,result.get()));},
            [&]{verify(std::equal(wire.begin(),wire.end(),data) &&
                       std::equal(wire.begin(),wire.end(),result->payload));});
    };
    switch(size){
        case 64:cyclone(std::make_unique<Bench_Block64>(),Bench_Block64_desc);break;
        case 1024:cyclone(std::make_unique<Bench_Block1024>(),Bench_Block1024_desc);break;
        case 65536:cyclone(std::make_unique<Bench_Block65536>(),Bench_Block65536_desc);break;
        case 1048576:cyclone(std::make_unique<Bench_Block1048576>(),Bench_Block1048576_desc);break;
        default:throw std::runtime_error("missing Cyclone block descriptor");
    }
#endif
}

#include "track_profile.hpp"

void run_matrix(Version version){
    for(unsigned n:{1u,8u,9u,32u,128u})
        record_profile(version,n,"Record"+std::to_string(n),
                       [](int i,unsigned j){return i+static_cast<int>(j);});
    block_profile<256>(version,64);
    block_profile<256>(version,1024);
    block_profile<8>(version,65536);
    block_profile<1>(version,1048576);
    // latitude/longitude in 1e-7 degrees, altitude in mm, speed in mm/s
    sensor_profile<4>(version,"GnssFix",{375665000,1269780000,38400,12450});
    // linear acceleration in mg and angular rate in millidegrees/s
    sensor_profile<6>(version,"Imu6",{-21,13,998,-140,83,-425});
    // twelve cell voltages in mV
    sensor_profile<12>(version,"Battery12",{3940,3931,3944,3939,3941,3925,3932,3940,3938,3945,3937,3943});
    for(unsigned count:{0u,10u,100u})track_profile(version,count);
}
