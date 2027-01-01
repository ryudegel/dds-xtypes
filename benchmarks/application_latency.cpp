// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include "PrimitiveArrayXcdr2.hpp"
#include "DynamicTypeSupport.hpp"
#include "schema.hpp"
#include "StaticFinalStructCodec.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include <type_traits>

#ifdef XTYPES_VENDOR_RUN
#include "vendors/codecs.hpp"
#endif

namespace {
using namespace dds::xtypes::detail;
using Version=dds::cdr::CdrVersion;
#ifdef XTYPES_VENDOR_RUN
using Telemetry=Bench_Telemetry;
#else
struct Telemetry {std::int32_t id; std::int64_t ticks; bool active;};
#endif
using Codec=StaticFinalStructCodec<Telemetry,StaticField<1,&Telemetry::id>,
    StaticField<2,&Telemetry::ticks>,StaticField<3,&Telemetry::active>>;

void ok(Status st){
    if(st!=Status::Ok)throw std::runtime_error("operation status "+std::to_string(static_cast<int>(st)));
}
void verify(bool valid){
    if(!valid)throw std::runtime_error("Telemetry round trip or wire mismatch");
}

// OperationBudget is non-copyable. Construct each sample's counters in place.
struct SampleWork {
    OperationBudget budget{Limits{100000000,10000000,64,512u*1024*1024}};
};

template<int batch=256,class Operation>
void measure(Version version,const char* api,const char* phase,std::size_t bytes,Operation op){
    using Clock=std::chrono::steady_clock;
    std::array<double,101> times{};
    double total=0;
    for(int run=-4;run<static_cast<int>(times.size());++run){
        // Graph decode reserves part of the remaining budget on each call.
        // Prepare independent budgets outside the timed region, including warmup.
        std::array<SampleWork,batch> work{};
        const auto start=Clock::now();
        for(int i=1;i<=batch;++i){
            auto& budget=work[i-1].budget;
            try{
                op(i,budget);
#if defined(__GNUC__)
                // Keep the intermediate wire and decoded stores observable
                // even when a reused writer is fully inlined in this loop.
                __asm__ __volatile__("" : : : "memory");
#endif
            }catch(...){
                const auto left=budget.remaining();
                std::cerr<<(version==Version::XCDR1?"XCDR1":"XCDR2")
                         <<" api="<<api<<" phase="<<phase
                         <<(run<0?" warmup_batch=":" measured_batch=")<<(run<0?run+5:run+1)
                         <<" sample="<<i<<" remaining_steps="<<left.steps
                         <<" remaining_items="<<left.items<<" remaining_depth="<<left.depth
                         <<" remaining_bytes="<<left.bytes<<'\n';
                throw;
            }
        }
        const auto elapsed=std::chrono::duration<double,std::nano>(Clock::now()-start).count();
        if(run>=0){
            times[run]=elapsed/batch;
            total+=times[run];
        }
    }
    std::sort(times.begin(),times.end());
    const double mean=total/times.size();
    verify(mean>0);
    std::cout<<(version==Version::XCDR1?"XCDR1":"XCDR2")<<','<<api<<','<<phase<<','
             <<bytes<<','<<batch*times.size()<<','<<mean<<','<<times[50]<<','<<times[95]
             <<','<<times[99]<<','<<1e9/mean<<'\n';
}

#ifdef XTYPES_VENDOR_RUN
template<class Backend>
void compare_backend(Version version,const char* name,Backend& backend,
                     const std::vector<std::uint8_t>& reference){
    const unsigned ver=version==Version::XCDR1?1:2;
    constexpr bool dynamic_api=std::is_same_v<Backend,comparison::FastDynamic>;
    const unsigned body=ver==1?17:13;
    verify(reference.size()==body);
    const unsigned extent=body+(dynamic_api?4:0);
    const auto set=[&](int i,OperationBudget&){
        if constexpr(dynamic_api)backend.set(i);
        else{
            backend.input={i,10000000000LL+i,(i&1)!=0};
            __asm__ __volatile__("" : : "m"(backend.input) : "memory");
        }
    };
    const unsigned char* wire=nullptr;
    const auto tx=[&](int,OperationBudget&){wire=backend.encode(ver,body);};
    const auto rx=[&](int,OperationBudget&){backend.decode(ver);};
    const auto both=[&](int i,OperationBudget& w){set(i,w);tx(i,w);rx(i,w);};
    const auto check_sample=[&](int i){
        if constexpr(dynamic_api)backend.validate(i);
        else verify(backend.output.id==i && backend.output.ticks==10000000000LL+i &&
                    backend.output.active==((i&1)!=0));
    };
    SampleWork setup;
    both(7,setup.budget);
    check_sample(7);
    // The XCDR1 alignment gap is not a value and may contain unspecified bytes.
    for(unsigned i=0;i<body;++i)
        if(ver!=1 || i<4 || i>=8)verify(wire[i]==reference[i]);
    measure(version,name,"set_3_fields",extent,set);
    measure(version,name,"serialize",extent,tx);
    measure(version,name,"deserialize",extent,rx);
    measure(version,name,"round_trip",extent,both);
    check_sample(256);
}
#endif

void run_profile(Version version){
    const auto endian=dds::cdr::Endianness::LITTLE;
    const StaticScalarProfile sp{version,endian,1024};
    const BarePrimitiveProfile dp{endian,1024,32,version};
    const auto telemetry=bench_schema::type("Telemetry");
    const auto& members=std::get<StructSpec>(telemetry.spec()).members;
    verify(members.size()==3 && members[0].id==1 && members[1].id==2 && members[2].id==3 &&
           members[0].name=="id" && members[1].name=="ticks" && members[2].name=="active" &&
           std::get<PrimitiveSpec>(telemetry.arena()->at(members[0].type)).kind==Kind::Int32 &&
           std::get<PrimitiveSpec>(telemetry.arena()->at(members[1].type)).kind==Kind::Int64 &&
           std::get<PrimitiveSpec>(telemetry.arena()->at(members[2].type)).kind==Kind::Boolean);
    OperationBudget setup({1000000,100000,64,4000000});
    DynamicTypeSupport support;
    ok(DynamicTypeSupport::create(telemetry,{dp,dp,{4,0,0,65536},true},setup,support));
    NativeData src,dst;
    ok(support.create_sample(setup,src));
    ok(support.create_sample(setup,dst));
    const ValueSelector id{{MemberSelector{1}}},ticks{{MemberSelector{2}}},active{{MemberSelector{3}}};
    Telemetry input{},output{};
    std::vector<std::uint8_t> a,b;
    const auto assign=[&](int i,OperationBudget&){
        input={i,10000000000LL+i,(i&1)!=0};
#if defined(__GNUC__)
        // Make each set of stores observable without a timed call on the Linux runner.
        __asm__ __volatile__("" : : "m"(input) : "memory");
#else
        static volatile std::int64_t sink;
        sink=input.id+input.ticks+input.active;
        (void)sink;
#endif
    };
    const auto write=[&](int i,OperationBudget& w){
        ok(src.write(id,{Kind::Int32,std::int64_t{i}},w));
        ok(src.write(ticks,{Kind::Int64,std::int64_t{10000000000LL+i}},w));
        ok(src.write(active,{Kind::Boolean,(i&1)!=0},w));
    };
    const auto encode=[&](int,OperationBudget& w){ok(Codec::encode_atomic(input,sp,w,a));};
    const auto decode=[&](int,OperationBudget& w){ok(Codec::decode_bare_exact({a.data(),a.size()},sp,output,w));};
    const auto serialize=[&](int,OperationBudget& w){ok(support.serialize(src,w,b));};
    const auto deserialize=[&](int,OperationBudget& w){
        ok(support.deserialize_bare_exact({b.data(),b.size()},dp,dst,w));
    };
    const auto fixed=[&](int i,OperationBudget& w){assign(i,w);encode(i,w);decode(i,w);};
    const auto dynamic=[&](int i,OperationBudget& w){write(i,w);serialize(i,w);deserialize(i,w);};
    const auto validate=[&]{
        verify(!a.empty() && a==b && output.id==input.id && output.ticks==input.ticks && output.active==input.active);
        ValueInput v{};
        ok(dst.read(id,v,setup));verify(std::get<std::int64_t>(v.scalar)==input.id);
        ok(dst.read(ticks,v,setup));verify(std::get<std::int64_t>(v.scalar)==input.ticks);
        ok(dst.read(active,v,setup));verify(std::get<bool>(v.scalar)==input.active);
    };
    fixed(7,setup);
#if defined(XTYPES_HOT_PATH_PROBE) && !defined(XTYPES_VENDOR_RUN)
    // Separate setup-only and full Core timings; these measurements overlap.
    // Keeping probes out of vendor runs preserves the original comparison.
    using dds::cdr::CdrBuffer;
    Codec::ReusableEncoder reused(sp);
    std::vector<std::uint8_t> second;
    measure(version,"probe","tx_reuse",a.size(),[&](int,OperationBudget& w){ok(reused.encode_atomic(input,w,second));});
    verify(second==a);
    const auto size=a.size();
    std::vector<std::uint8_t> tmp;
    measure(version,"probe","tx_setup",size,[&](int,OperationBudget&){
        CdrBuffer buf(version,endian,1024);
        verify(buf.reserve_output(size) && buf.exchange_output(tmp));
    });
    measure(version,"probe","rx_setup",size,[&](int,OperationBudget&){
        CdrBuffer buf(version,endian,1024);
        verify(buf.configure_decode_budgets(0,size,8) && buf.borrow_input(a.data(),size));
    });
    measure(version,"probe","tx_core",size,[&](int,OperationBudget&){
        CdrBuffer buf(version,endian,1024);
        verify(buf.reserve_output(size) && buf.write_scalar(&input.id,4) && buf.write_scalar(&input.ticks,8) &&
            dds::cdr::ValueCodec::write_bool(buf,input.active) && buf.input_size()==size && buf.exchange_output(tmp));
    });
    verify(tmp==a);
    measure(version,"probe","rx_core",size,[&](int,OperationBudget&){
        CdrBuffer buf(version,endian,1024);
        verify(buf.configure_decode_budgets(0,size,8) && buf.borrow_input(a.data(),size) &&
               buf.read_scalar(&output.id,4) && buf.read_scalar(&output.ticks,8) &&
               dds::cdr::ValueCodec::read_bool(buf,output.active) && !buf.remaining());
    });
#endif
    dynamic(7,setup);
    validate();
#ifdef XTYPES_VENDOR_RUN
    const auto reference=a;
#endif
    measure(version,"static","set_3_fields",a.size(),assign);
    measure(version,"static","serialize",a.size(),encode);
    measure(version,"static","deserialize",a.size(),decode);
    measure(version,"static","round_trip",a.size(),fixed);
    measure(version,"dynamic","set_3_fields",b.size(),write);
    measure(version,"dynamic","serialize",b.size(),serialize);
    measure(version,"dynamic","deserialize",b.size(),deserialize);
    measure(version,"dynamic","round_trip",b.size(),dynamic);
    validate();
#ifdef XTYPES_VENDOR_RUN
    // Fast DDS DynamicPubSubType always includes encapsulation. Also measure
    // the local four-byte framing path without trailing RTPS padding.
    DynamicSupportOptions opts{dp,dp,{4,0,0,65536},true};
    opts.tx_frame=opts.rx_frame=SampleFraming::CoreTable39FourOctet;
    DynamicTypeSupport framed;
    ok(DynamicTypeSupport::create(telemetry,opts,setup,framed));
    NativeData fs,ft;
    ok(framed.create_sample(setup,fs));
    ok(framed.create_sample(setup,ft));
    std::vector<std::uint8_t> frame;
    const auto fill=[&](int i,OperationBudget& w){
        ok(fs.write(id,{Kind::Int32,std::int64_t{i}},w));
        ok(fs.write(ticks,{Kind::Int64,std::int64_t{10000000000LL+i}},w));
        ok(fs.write(active,{Kind::Boolean,(i&1)!=0},w));
    };
    const auto tx=[&](int,OperationBudget& w){ok(framed.serialize_framed(fs,w,frame));};
    const auto rx=[&](int,OperationBudget& w){
        ok(framed.deserialize_framed_exact({frame.data(),frame.size()},ft,w));
    };
    const auto both=[&](int i,OperationBudget& w){fill(i,w);tx(i,w);rx(i,w);};
    both(7,setup);
    verify(frame.size()==reference.size()+4 && std::equal(reference.begin(),reference.end(),frame.begin()+4));
    measure(version,"dynamic_framed","set_3_fields",frame.size(),fill);
    measure(version,"dynamic_framed","serialize",frame.size(),tx);
    measure(version,"dynamic_framed","deserialize",frame.size(),rx);
    measure(version,"dynamic_framed","round_trip",frame.size(),both);
    std::vector<std::uint8_t> restored;
    ok(framed.serialize_framed(ft,setup,restored));
    verify(restored==frame);
    comparison::FastStatic fast;
    comparison::FastDynamic fast_data(telemetry);
    comparison::Cyclone generated{false},runtime{true};
    compare_backend(version,"fastcdr",fast,reference);
    compare_backend(version,"cyclone_static",generated,reference);
    compare_backend(version,"fastdds_dynamic",fast_data,reference);
    compare_backend(version,"cyclone_runtime",runtime,reference);
#endif
    // Additional application path. Never replace the original vendor baseline.
    Codec::ReusableEncoder writer(sp);
    std::vector<std::uint8_t> cached;
    const auto reuse_tx=[&](int,OperationBudget& w){ok(writer.encode_atomic(input,w,cached));};
    const auto reuse_round=[&](int i,OperationBudget& w){
        assign(i,w);
        reuse_tx(i,w);
        ok(Codec::decode_bare_exact({cached.data(),cached.size()},sp,output,w));
    };
    assign(256,setup);
    reuse_tx(256,setup);
    verify(cached==a);
    measure(version,"static_reuse","serialize",a.size(),reuse_tx);
    measure(version,"static_reuse","round_trip",a.size(),reuse_round);
    verify(cached==a && output.id==input.id && output.ticks==input.ticks && output.active==input.active);
}

#include "sample_matrix.hpp"
}

int main(int argc,char** argv){
    try{
        std::cout<<"version,api,phase,payload_bytes,samples,mean_ns,batch_p50_ns,batch_p95_ns,batch_p99_ns,samples_per_s\n";
#ifdef XTYPES_VENDOR_RUN
        const std::uint16_t probe=1;
        comparison::require(*reinterpret_cast<const unsigned char*>(&probe)==1,"little-endian host required");
        const bool opened=bench_cyclone_open();
        struct Cleanup {~Cleanup(){bench_cyclone_close();}} cleanup;
        comparison::require(opened,"Cyclone runtime type registration or native layout");
#endif
        if(argc==2 && std::string(argv[1])=="--matrix"){
            run_matrix(Version::XCDR1);
            run_matrix(Version::XCDR2);
            return 0;
        }
        if(argc!=1)throw std::runtime_error("expected optional --matrix");
        run_profile(Version::XCDR1);
        run_profile(Version::XCDR2);
    }catch(const std::exception& error){
        std::cerr<<error.what()<<'\n';
        return 1;
    }
    return 0;
}
