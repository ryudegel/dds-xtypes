#include "DynamicTypeSupport.hpp"
#include "StaticFinalStructCodec.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using namespace dds::xtypes::detail;
using Version=dds::cdr::CdrVersion;
struct Telemetry {std::int32_t id; std::int64_t ticks; bool active;};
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

template<class Operation>
void measure(Version version,const char* api,const char* phase,std::size_t bytes,Operation op){
    using Clock=std::chrono::steady_clock;
    constexpr int batch=256;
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

void run_profile(Version version){
    const auto endian=dds::cdr::Endianness::LITTLE;
    const StaticScalarProfile sp{version,endian,1024};
    const BarePrimitiveProfile dp{endian,1024,32,version};
    TypeArenaBuilder builder({{4,8},10000});
    for(unsigned i=0;i<4;++i)builder.reserve_node();
    builder.define_node(0,PrimitiveSpec{Kind::Int32});
    builder.define_node(1,PrimitiveSpec{Kind::Int64});
    builder.define_node(2,PrimitiveSpec{Kind::Boolean});
    builder.define_node(3,StructSpec{"Telemetry",AggregateExt::Final,{},
        {{1,"id",0},{2,"ticks",1},{3,"active",2}}});
    OperationBudget setup({1000000,100000,64,4000000});
    DynamicTypeSupport support;
    ok(DynamicTypeSupport::create(TypeRef(builder.freeze(),3),{dp,dp,{4,0,0,65536},true},setup,support));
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
    dynamic(7,setup);
    validate();
    measure(version,"static","set_3_fields",a.size(),assign);
    measure(version,"static","serialize",a.size(),encode);
    measure(version,"static","deserialize",a.size(),decode);
    measure(version,"static","round_trip",a.size(),fixed);
    measure(version,"dynamic","set_3_fields",b.size(),write);
    measure(version,"dynamic","serialize",b.size(),serialize);
    measure(version,"dynamic","deserialize",b.size(),deserialize);
    measure(version,"dynamic","round_trip",b.size(),dynamic);
    validate();
}
}

int main(){
    try{
        std::cout<<"version,api,phase,payload_bytes,samples,mean_ns,batch_p50_ns,batch_p95_ns,batch_p99_ns,samples_per_s\n";
        run_profile(Version::XCDR1);
        run_profile(Version::XCDR2);
    }catch(const std::exception& error){
        std::cerr<<error.what()<<'\n';
        return 1;
    }
    return 0;
}
