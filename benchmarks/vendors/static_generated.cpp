// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
// Each executable owns its generator's namespace. Compare bare LE bodies only.
#include <algorithm>
#ifdef _MSC_VER
#include "msvc_observe.hpp"
#endif
#ifdef BENCH_UMAA
#include "umaa_values.hpp"
#include "probe.hpp"
#include "measurement_count.hpp"
#ifdef BENCH_CYCLONE
#include "Telemetry.h"
using PowerReport=UMAA_CO_CommsChannelPowerReport_CommsChannelPowerReportType;
using DateReport=UMAA_SA_DateTimeStatus_DateTimeReportType;
using PulseReport=UMAA_SO_HeartbeatPulseStatus_HeartbeatPulseReportType;
using ClockReport=UMAA_CO_CommsChannelSystemTimeReport_CommsChannelSystemTimeReportType;
#define UMAA_RUN(type,label,cname,size) measure<type>(umaa_bench::label,0,v,size,&cname##_desc)
#else
#define UMAA_RUN(type,label,cname,size) measure<type>(umaa_bench::label,0,v,size)
#endif
#endif
#include <chrono>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>
#include <type_traits>

#if defined(BENCH_XTYPES)
#include "XTelemetry.hpp"
#ifdef BENCH_TRADITIONAL
constexpr auto vendor="Traditional";
#else
constexpr auto vendor="XTypes";
#endif
#elif defined(BENCH_FAST)
#include "TelemetryCdrAux.ipp"
namespace fc=eprosima::fastcdr;
constexpr auto vendor="FastDDS";
#else
#include "Telemetry.h"
extern "C" {
const unsigned char* bench_write(const dds_topic_descriptor_t*,uint32_t,const void*,uint32_t);
const unsigned char* bench_rewrite(const dds_topic_descriptor_t*,const void*,uint32_t);
bool bench_read(const dds_topic_descriptor_t*,uint32_t,void*);
void bench_track_fini(Bench_TrackData*);
void bench_cyclone_close(void);
}
constexpr auto vendor="Cyclone";
#endif

#if defined(BENCH_UMAA) && !defined(BENCH_CYCLONE)
using PowerReport=UMAA::CO::CommsChannelPowerReport::CommsChannelPowerReportType;
using DateReport=UMAA::SA::DateTimeStatus::DateTimeReportType;
using PulseReport=UMAA::SO::HeartbeatPulseStatus::HeartbeatPulseReportType;
using ClockReport=UMAA::CO::CommsChannelSystemTimeReport::CommsChannelSystemTimeReportType;
#endif
#ifdef BENCH_CYCLONE
#define FIELD(x,m) ((x).m)
#define RUN(t,n,len) measure<Bench_##t>(#t,n,v,len,&Bench_##t##_desc)
#else
#ifdef BENCH_TRADITIONAL
#define FIELD(x,m) ((x).m)
#else
#define FIELD(x,m) ((x).m())
#endif
#define RUN(t,n,len) measure<Bench::t>(#t,n,v,len)
#endif

using Bytes=std::vector<unsigned char>;
void require_at(bool result,int line){
    if(!result)throw std::runtime_error(std::string(vendor)+" static_generated.cpp:"+std::to_string(line));
}
#define require(...) require_at((__VA_ARGS__),__LINE__)

template<class Fn>
double timing(int loops,Fn action){
    for(int i=0;i<8;++i)action();
    auto start=std::chrono::steady_clock::now();
    for(int i=0;i<loops;++i)action();
    return std::chrono::duration<double,std::nano>(
        std::chrono::steady_clock::now()-start).count()/loops;
}

template<class T>
#if defined(__GNUC__) && !defined(__clang__)
__attribute__((noinline,noclone))
#endif
void measure(std::string name,unsigned count,unsigned version,unsigned size
#ifdef BENCH_CYCLONE
    ,const dds_topic_descriptor_t* desc
#endif
){
    if(name=="TrackData")name+="-"+std::to_string(count);
#ifdef BENCH_UMAA
    const auto& plan=bench_count::plan();
    if(!plan.selected(name))return;
    const auto calls=plan.resolve(name,version,size);
#endif
    auto input=std::make_unique<T>(),output=std::make_unique<T>();
    auto& x=*input;
#ifdef BENCH_CYCLONE
    static constexpr bool track=std::is_same_v<T,Bench_TrackData>;
    Bench_PositionData points[100]{};
    if constexpr(track){
        x.history._buffer=points;
        x.history._maximum=100;
    }
#else
    static constexpr bool track=std::is_same_v<T,Bench::TrackData>;
#endif
#ifdef BENCH_UMAA
    static constexpr bool report=std::is_same_v<T,PowerReport> || std::is_same_v<T,DateReport> || std::is_same_v<T,PulseReport> || std::is_same_v<T,ClockReport>;
    const auto row=umaa_bench::values(0);
#ifdef BENCH_CYCLONE
#define BENCH_IS(t) std::is_same_v<T,Bench_##t>
#else
#define BENCH_IS(t) std::is_same_v<T,Bench::t>
#endif
    static constexpr bool shape=BENCH_IS(Shape1Final) || BENCH_IS(Shape2Final) ||
                         BENCH_IS(Shape3Final) || BENCH_IS(Shape4Final);
    static constexpr bool readings=BENCH_IS(SparseReadings) || BENCH_IS(OffsetReadings);
    static constexpr bool telemetry=BENCH_IS(Telemetry), position=BENCH_IS(PositionData);
    static constexpr unsigned width=BENCH_IS(Record1)?1:BENCH_IS(GnssFix)?4:BENCH_IS(Imu6)?6:
        BENCH_IS(Record8)?8:BENCH_IS(Record9)?9:BENCH_IS(Battery12)?12:
        BENCH_IS(Record32)?32:BENCH_IS(Record128)?128:0;
    static constexpr bool angle=BENCH_IS(Shape2Final), spatial=BENCH_IS(Shape3Final);
#undef BENCH_IS
#else
    static constexpr bool report=false,shape=false,readings=false,telemetry=false,position=false;
    static constexpr unsigned width=0;
#endif
    if(!std::getenv("XTYPES_TRACE_BLOCK64"))
        std::cerr<<vendor<<" "<<name<<" count="<<count<<" XCDR"<<version<<" bytes="<<size<<'\n';
#if defined(BENCH_CYCLONE) && defined(BENCH_UMAA)
    // Nested APPENDABLE requires XCDR2 in this pinned CDR stream implementation.
    if constexpr(report)if(version==1){
        std::cerr<<"지원 안 됨: nested APPENDABLE requires XCDR2\n";
        return;
    }
#endif
    Bytes payload(track || report?0:size);
    for(unsigned i=0;i<payload.size();++i)payload[i]=static_cast<unsigned char>((i*37u+(i>>8)+(i>>16))&255u);
    auto fill=[&]{
#ifdef BENCH_UMAA
        if constexpr(telemetry){
            FIELD(x,id)=-17;
            FIELD(x,ticks)=0x102030405060708LL;
            FIELD(x,active)=true;
        }else if constexpr(position){
            FIELD(x,latitude)=37.5;
            FIELD(x,longitude)=-126.75;
            FIELD(x,altitude)=123.25f;
        }else if constexpr(width){
            // Named fields only. Never assume a packed native structure.
#define STORE(i) if constexpr(width >= i) FIELD(x,v##i)=((i)%2 ? -(i) : (i))*1009
            STORE(1); STORE(2); STORE(3); STORE(4); STORE(5); STORE(6); STORE(7); STORE(8);
            STORE(9); STORE(10); STORE(11); STORE(12); STORE(13); STORE(14); STORE(15); STORE(16);
            STORE(17); STORE(18); STORE(19); STORE(20); STORE(21); STORE(22); STORE(23); STORE(24);
            STORE(25); STORE(26); STORE(27); STORE(28); STORE(29); STORE(30); STORE(31); STORE(32);
            STORE(33); STORE(34); STORE(35); STORE(36); STORE(37); STORE(38); STORE(39); STORE(40);
            STORE(41); STORE(42); STORE(43); STORE(44); STORE(45); STORE(46); STORE(47); STORE(48);
            STORE(49); STORE(50); STORE(51); STORE(52); STORE(53); STORE(54); STORE(55); STORE(56);
            STORE(57); STORE(58); STORE(59); STORE(60); STORE(61); STORE(62); STORE(63); STORE(64);
            STORE(65); STORE(66); STORE(67); STORE(68); STORE(69); STORE(70); STORE(71); STORE(72);
            STORE(73); STORE(74); STORE(75); STORE(76); STORE(77); STORE(78); STORE(79); STORE(80);
            STORE(81); STORE(82); STORE(83); STORE(84); STORE(85); STORE(86); STORE(87); STORE(88);
            STORE(89); STORE(90); STORE(91); STORE(92); STORE(93); STORE(94); STORE(95); STORE(96);
            STORE(97); STORE(98); STORE(99); STORE(100); STORE(101); STORE(102); STORE(103); STORE(104);
            STORE(105); STORE(106); STORE(107); STORE(108); STORE(109); STORE(110); STORE(111); STORE(112);
            STORE(113); STORE(114); STORE(115); STORE(116); STORE(117); STORE(118); STORE(119); STORE(120);
            STORE(121); STORE(122); STORE(123); STORE(124); STORE(125); STORE(126); STORE(127); STORE(128);
#undef STORE
        }else if constexpr(shape){
#ifdef BENCH_CYCLONE
            std::memcpy(x.color,"RED",4);
#else
            FIELD(x,color)="RED";
#endif
            FIELD(x,x)=17;
            FIELD(x,y)=-8;
            FIELD(x,shapesize)=12;
            if constexpr(angle)FIELD(x,angle)=2.5f;
            if constexpr(spatial)FIELD(x,z)=9;
        }else if constexpr(readings){
            FIELD(x,v1)=0;
            FIELD(x,v2)=1;
            FIELD(x,v3)=2;
            FIELD(x,v4)=3;
        }else if constexpr(report){
            auto stamp=[](auto& target,const auto& value){
                FIELD(target,seconds)=value.seconds;
                FIELD(target,nanoseconds)=value.nanos;
            };
            if constexpr(std::is_same_v<T,PowerReport>)FIELD(x,mostRecentPowerUsage)=row.watts;
            if constexpr(std::is_same_v<T,PulseReport>)FIELD(x,heartBeat)=row.beat;
            if constexpr(std::is_same_v<T,ClockReport>)stamp(FIELD(x,timeSent),row.sent);
            stamp(FIELD(x,timeStamp),row.stamp);
            auto& source=FIELD(x,source);
            std::memcpy(&FIELD(source,id)[0],row.id.data(),16);
            std::memcpy(&FIELD(source,parentID)[0],row.parent.data(),16);
        }else
#endif
        if constexpr(track){
            FIELD(x,track_id)=4000000000u;
            FIELD(x,timestamp)=1700000000000000ULL;
            FIELD(x,valid)=false;
#ifdef BENCH_CYCLONE
            std::memcpy(x.name,"TRK-0000",9);
            x.history._length=count;
            auto* history=points;
#else
#ifdef BENCH_TRADITIONAL
            x.name="TRK-0000";
#else
            x.name("TRK-0000");
#endif
            FIELD(x,history).resize(count);
            auto* history=FIELD(x,history).data();
#endif
            constexpr float velocity[]={0,-2,3},acceleration[]={0.25f,-0.5f,1};
            for(unsigned i=0;i<3;++i){
                FIELD(x,velocity)[i]=velocity[i];
                FIELD(x,acceleration)[i]=acceleration[i];
            }
            for(unsigned i=0;i<=count;++i){
                auto& p=i?history[i-1]:FIELD(x,position);
                FIELD(p,latitude)=37.5+i*0.001;
                FIELD(p,longitude)=126.9-i*0.001;
                FIELD(p,altitude)=static_cast<float>(i);
            }
        }else{
            std::memcpy(&FIELD(x,payload)[0],payload.data(),size);
        }
#ifdef _MSC_VER
        _ReadWriteBarrier();
#else
        asm volatile("" : : "m"(x) : "memory");
#endif
    };
    Bytes wire;
    const unsigned char* body=nullptr;
#ifdef BENCH_XTYPES
    using Support=typename T::TypeSupport;
    auto ver=version==1?xtypes_gen::Version::XCDR1:xtypes_gen::Version::XCDR2;
#elif defined(BENCH_FAST)
    auto ver=version==1?fc::XCDRv1:fc::XCDRv2;
    std::unique_ptr<unsigned char[]> fast_storage;
#endif
#ifdef BENCH_UMAA
    bool reuse=false;
#ifdef BENCH_XTYPES
    xtypes_gen::Buffer scratch(ver,xtypes_gen::Endian::LITTLE,xtypes_gen::byte_limit);
#endif
#endif
#ifdef _MSC_VER
    bench_msvc::expose(input.get());
    bench_msvc::expose(output.get());
    bench_msvc::expose(&body);
#endif
    auto encode=[&](const T& value){
#ifdef BENCH_XTYPES
#ifdef BENCH_UMAA
        if(reuse){
            require(Support::serialize_reusing(value,scratch,wire));
        }else{
            xtypes_gen::Buffer fresh(ver,xtypes_gen::Endian::LITTLE,xtypes_gen::byte_limit);
            require(fresh.reserve_output(size));
            require(Support::serialize_reusing(value,fresh,wire));
        }
#else
        require(Support::serialize(value,ver,xtypes_gen::Endian::LITTLE,wire));
#endif
        require(wire.size()==size);
        body=wire.data();
#elif defined(BENCH_FAST)
        std::unique_ptr<unsigned char[]> next;
#ifdef BENCH_UMAA
        if(reuse)next.swap(fast_storage);
        else
#endif
            next.reset(new unsigned char[size]);
        fc::FastBuffer buffer(reinterpret_cast<char*>(next.get()),size);
        fc::Cdr cdr(buffer,fc::Cdr::LITTLE_ENDIANNESS,ver);
        if constexpr(report)if(version==2)cdr.set_encoding_flag(fc::EncodingAlgorithmFlag::DELIMIT_CDR2);
        cdr << value;
        require(cdr.get_serialized_data_length()==size);
        fast_storage.swap(next);
        body=fast_storage.get();
#else
#ifdef BENCH_UMAA
        if(reuse)body=bench_rewrite(desc,&value,size);
        else
#endif
            body=bench_write(desc,version,&value,size);
        require(body!=nullptr);
#endif
#ifdef _MSC_VER
        _ReadWriteBarrier();
#else
        asm volatile("" : : "r"(body) : "memory");
#endif
    };
    auto decode=[&]{
#ifdef BENCH_XTYPES
        require(Support::deserialize(wire,ver,xtypes_gen::Endian::LITTLE,*output));
#elif defined(BENCH_FAST)
        fc::FastBuffer buffer(reinterpret_cast<char*>(fast_storage.get()),size);
        fc::Cdr cdr(buffer,fc::Cdr::LITTLE_ENDIANNESS,ver);
        if constexpr(report)if(version==2)cdr.set_encoding_flag(fc::EncodingAlgorithmFlag::DELIMIT_CDR2);
        cdr >> *output;
        require(cdr.get_serialized_data_length()==size);
#else
        require(bench_read(desc,version,output.get()));
#endif
#ifdef _MSC_VER
        _ReadWriteBarrier();
#else
        asm volatile("" : : "m"(*output) : "memory");
#endif
    };
    auto label=name+"-"+std::to_string(version);
    auto snapshot=[&]{
        Bytes data(body,body+size);
        // Unspecified alignment octets are not sample values.
        if(track){
            auto clear=[&](unsigned offset,unsigned n){
                std::fill_n(data.begin()+offset,n,0);
            };
            if(version==1){
                clear(4,4);
                for(unsigned i=0;i<count;++i)clear(84+24*i,4);
            }
            clear(version==1?29:25,3);
            clear(version==1?77:73,3);
        }
#ifdef BENCH_UMAA
        if(telemetry && version==1)std::fill_n(data.begin()+4,4,0);
        if(version==1 && std::is_same_v<T,PulseReport>)std::fill_n(data.begin()+4,4,0);
        if(version==1 && std::is_same_v<T,ClockReport>)std::fill_n(data.begin()+12,4,0);
#endif
        return data;
    };
    fill();
    encode(x);
    auto expected=snapshot();
    if constexpr(!track && !report && !shape && !readings && !width && !telemetry && !position){
        if(size==64){
            // Exercise every output byte with two complementary input values.
            for(int pass=0;pass<2;++pass){
                for(unsigned j=0;j<64;++j)FIELD(x,payload)[j]^=0xff;
                encode(x);
                for(unsigned j=0;j<64;++j)FIELD(*output,payload)[j]=FIELD(x,payload)[j]^0xff;
                decode();
                require(std::memcmp(&FIELD(*output,payload)[0],&FIELD(x,payload)[0],64)==0);
            }
        }
    }
    decode();
    encode(*output);
    require(snapshot()==expected);
#ifdef _WIN32
    // Colons in scoped IDL names are not legal in Windows filenames.
    std::replace(label.begin(),label.end(),':','_');
#endif
    std::ofstream file(std::string(vendor)+"-"+label+".bin",std::ios::binary);
    file.write(reinterpret_cast<const char*>(expected.data()),size);
    file.close();
    require(file.good());
#ifdef BENCH_UMAA
    if(plan.fixture){
#ifdef BENCH_CYCLONE
        if constexpr(track)bench_track_fini(output.get());
#endif
        return;
    }
    const int set_loops=calls.set_fields,tx_loops=calls.serialize,rx_loops=calls.deserialize;
#else
    const int set_loops=std::clamp(64000000u/size,64u,100000u);
    const int tx_loops=set_loops,rx_loops=set_loops;
#endif
    double set=timing(set_loops,fill);
    double tx=timing(tx_loops,[&]{encode(x);});
    // These two stores bracket (and are outside) the clocked loop. Lackey
    // observes the same optimized executable during a separate untimed audit.
    [[maybe_unused]] static volatile unsigned char markers[2];
    markers[0]=1;
    double rx=timing(rx_loops,decode);
    markers[1]=1;
#ifdef BENCH_XTYPES
    if constexpr(!track && !report && !shape && !readings && !width && !telemetry && !position){
        if(size==64 && std::getenv("XTYPES_TRACE_BLOCK64")){
            require(std::memcmp(&FIELD(*output,payload)[0],wire.data(),64)==0);
            std::cerr<<reinterpret_cast<std::uintptr_t>(&markers[0])<<' '
                     <<reinterpret_cast<std::uintptr_t>(&markers[1])<<' '
                     <<reinterpret_cast<std::uintptr_t>(wire.data())<<' '
                     <<reinterpret_cast<std::uintptr_t>(&FIELD(*output,payload)[0])<<' '
                     <<rx_loops+8<<'\n';
        }
    }
#endif
    encode(*output);
    require(snapshot()==expected);
#ifdef BENCH_UMAA
    if(!std::getenv("XTYPES_TRACE_BLOCK64")){
        auto probe=[&](const char* phase,const char* policy,auto action){
            bench_probe::record("static",name,vendor,version,phase,policy,action);
        };
        probe("set_fields","reuse",fill);
        probe("serialize","fresh",[&]{encode(x);});
        require(snapshot()==expected);
        reuse=true;
#ifdef BENCH_XTYPES
        require(scratch.reserve_output(size));
#endif
        probe("serialize","reuse",[&]{encode(x);});
        require(snapshot()==expected);
        probe("deserialize","reuse",decode);
        encode(*output);
        require(snapshot()==expected);
    }
#endif
#ifdef BENCH_CYCLONE
    if constexpr(track)bench_track_fini(output.get());
#endif
    std::cout<<vendor<<','<<name<<','<<version<<','<<size<<','<<set<<','<<tx<<','<<rx;
#ifdef BENCH_UMAA
    std::cout<<','<<set_loops;
    if(!plan.rows.empty())std::cout<<','<<tx_loops<<','<<rx_loops;
#endif
    std::cout<<'\n';
}

int main(){
    std::cout<<std::unitbuf;
    const bool audit=std::getenv("XTYPES_TRACE_BLOCK64")!=nullptr;
    for(unsigned v:{1u,2u}){
        if(audit && v!=2)continue;
        RUN(Block64,0,64);
        if(audit)return 0;
#ifdef BENCH_UMAA
        RUN(Record1,0,4);
        RUN(Record8,0,32);
        RUN(Record9,0,36);
        RUN(Record32,0,128);
        RUN(Record128,0,512);
        RUN(GnssFix,0,16);
        RUN(Imu6,0,24);
        RUN(Battery12,0,48);
        RUN(Telemetry,0,v==1?17:13);
        RUN(PositionData,0,20);
        RUN(Shape1Final,0,20);
        RUN(Shape2Final,0,24);
        RUN(Shape3Final,0,24);
        RUN(Shape4Final,0,20);
        RUN(SparseReadings,0,16);
        RUN(OffsetReadings,0,16);
        for(unsigned n:{1u,37u})RUN(TrackData,n,84+n*(v==1?24:20));
        UMAA_RUN(PowerReport,power,UMAA_CO_CommsChannelPowerReport_CommsChannelPowerReportType,v==1?52:64);
        UMAA_RUN(DateReport,date,UMAA_SA_DateTimeStatus_DateTimeReportType,v==1?44:56);
        UMAA_RUN(PulseReport,pulse,UMAA_SO_HeartbeatPulseStatus_HeartbeatPulseReportType,v==1?52:60);
        UMAA_RUN(ClockReport,clock_report,UMAA_CO_CommsChannelSystemTimeReport_CommsChannelSystemTimeReportType,v==1?60:72);
#endif
        RUN(Block1024,0,1024);
        RUN(Block65536,0,65536);
        RUN(Block1048576,0,1048576);
        for(unsigned n:{0u,10u,100u})RUN(TrackData,n,84+n*(v==1?24:20));
    }
#ifdef BENCH_CYCLONE
    bench_cyclone_close();
#endif
}
