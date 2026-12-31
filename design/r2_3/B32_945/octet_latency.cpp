// Local XTypes-only stress companion to native_octet_stress_test.cpp.
// Time only framed codec calls. Validate both directions outside the clock.
#include "DynamicTypeSupport.hpp"
#include "test_check.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <numeric>
#include <vector>
namespace {
using namespace dds::xtypes::detail;
using Clock=std::chrono::steady_clock;
using Version=dds::cdr::CdrVersion;
using Order=dds::cdr::Endianness;
constexpr std::uint32_t mib=1024U*1024U;
constexpr Limits work{128U*mib,128U*mib,64,512U*mib};
constexpr unsigned warm=8,runs=128;
using Times=std::array<double,runs>;
void stats(Times& values,std::uint32_t bytes){
    std::sort(values.begin(),values.end());
    const double mean=std::accumulate(values.begin(),values.end(),0.0)/runs;
    auto pct=[&](unsigned p){return values[(runs*p+99)/100-1];};
    check(mean>0);
    std::printf(",%.2f,%.2f,%.2f,%.2f,%.2f",mean,pct(50),pct(95),pct(99),bytes*1e9/mib/mean);
}
void exercise(const TypeRef& type,std::uint32_t n,Version v,Order order,SampleFraming framing){
    const BarePrimitiveProfile profile{order,n+8U,n,v};
    DynamicSupportOptions options{profile,profile,{32,32,16,64U*mib},true};
    options.tx_frame=options.rx_frame=framing;
    DynamicTypeSupport codec;
    NativeData source,target;
    OperationBudget setup(work);
    check(DynamicTypeSupport::create(type,options,setup,codec)==Status::Ok);
    check(codec.create_sample(setup,source)==Status::Ok);
    check(codec.create_sample(setup,target)==Status::Ok);
    DataStorageUsage before{},after{};
    check(target.storage_usage(before)==Status::Ok);
    std::vector<std::uint8_t> body(n),frame,readback;
    Times tx{},rx{};
    for(unsigned k=0;k<warm+runs;++k){
        for(std::size_t i=0;i<n;++i)body[i]=static_cast<std::uint8_t>(i*29U+(i>>8)+k*113U);
        OperationBudget load(work),send(work),receive(work),verify(work);
        check(codec.deserialize_bare_exact({body.data(),body.size()},profile,source,load)==Status::Ok);
        const auto a=Clock::now();
        const auto sent=codec.serialize_framed(source,send,frame);
        const auto b=Clock::now();
        check(sent==Status::Ok && frame.size()==n+4 && std::equal(body.begin(),body.end(),frame.begin()+4));
        const auto c=Clock::now();
        const auto received=codec.deserialize_framed_exact({frame.data(),frame.size()},target,receive);
        const auto d=Clock::now();
        check(received==Status::Ok);
        if(k>=warm){
            tx[k-warm]=std::chrono::duration<double,std::nano>(b-a).count();
            rx[k-warm]=std::chrono::duration<double,std::nano>(d-c).count();
        }
        frame[4]^=0xff;
        check(codec.serialize(target,verify,readback)==Status::Ok && readback==body);
        check(target.storage_usage(after)==Status::Ok && !after.live_loans && !after.lookup_tokens &&
              before.live_instances==after.live_instances && before.charged_bytes==after.charged_bytes &&
              after.peak_charged_bytes<=64U*mib);
    }
    std::printf("%u,%s,%s,%d,%u,%u,%zu,%zu",n,v==Version::XCDR1?"XCDR1":"XCDR2",
        order==Order::BIG?"BE":"LE",framing==SampleFraming::CoreTable60?60:39,warm,runs,
        after.charged_bytes,after.peak_charged_bytes);
    stats(tx,n);stats(rx,n);std::puts("");std::fflush(stdout);
}
}
int main(){
    std::puts("bytes,version,order,table,warmup,runs,charged,peak,tx_mean_ns,tx_p50_ns,tx_p95_ns,tx_p99_ns,tx_MiB_s,rx_mean_ns,rx_p50_ns,rx_p95_ns,rx_p99_ns,rx_MiB_s");
    for(auto n:{64U*1024U,mib,10U*mib}){
        TypeArenaBuilder builder({{3,4},10000});
        for(unsigned i=0;i<3;++i)builder.reserve_node();
        builder.define_node(0,PrimitiveSpec{Kind::Byte});
        builder.define_node(1,ArraySpec{0,{n}});
        builder.define_node(2,StructSpec{"Octets",AggregateExt::Final,{},{{17,"payload",1}}});
        const TypeRef type(builder.freeze(),2);
        for(auto v:{Version::XCDR1,Version::XCDR2})
            for(auto order:{Order::BIG,Order::LITTLE})
                for(auto f:{SampleFraming::CoreTable39FourOctet,SampleFraming::CoreTable60})
                    exercise(type,n,v,order,f);
    }
}
