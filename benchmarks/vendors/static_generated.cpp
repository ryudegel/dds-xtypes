// Each executable owns its generator's namespace. Compare bare LE bodies only.
#include <algorithm>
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
bool bench_read(const dds_topic_descriptor_t*,uint32_t,void*);
void bench_track_fini(Bench_TrackData*);
void bench_cyclone_close(void);
}
constexpr auto vendor="Cyclone";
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
void require(bool result){
    if(!result)throw std::runtime_error("invalid generated sample or body");
}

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
    auto input=std::make_unique<T>(),output=std::make_unique<T>();
    auto& x=*input;
#ifdef BENCH_CYCLONE
    constexpr bool track=std::is_same_v<T,Bench_TrackData>;
    Bench_PositionData points[100]{};
    if constexpr(track){
        x.history._buffer=points;
        x.history._maximum=100;
    }
#else
    constexpr bool track=std::is_same_v<T,Bench::TrackData>;
#endif
    Bytes payload(track?0:size);
    for(unsigned i=0;i<payload.size();++i)payload[i]=static_cast<unsigned char>(i*7+3);
    auto fill=[&]{
        if constexpr(track){
            FIELD(x,track_id)=1234;
            FIELD(x,timestamp)=1234567890123ULL;
            FIELD(x,valid)=true;
#ifdef BENCH_CYCLONE
            std::memcpy(x.name,"TRK-0001",9);
            x.history._length=count;
            auto* history=points;
#else
#ifdef BENCH_TRADITIONAL
            x.name="TRK-0001";
#else
            x.name("TRK-0001");
#endif
            FIELD(x,history).resize(count);
            auto* history=FIELD(x,history).data();
#endif
            for(unsigned i=0;i<3;++i){
                FIELD(x,velocity)[i]=i+0.25f;
                FIELD(x,acceleration)[i]=i-0.5f;
            }
            for(unsigned i=0;i<=count;++i){
                auto& p=i?history[i-1]:FIELD(x,position);
                FIELD(p,latitude)=37.5+i;
                FIELD(p,longitude)=127.25-i;
                FIELD(p,altitude)=1000.0f+i;
            }
        }else{
            std::memcpy(&FIELD(x,payload)[0],payload.data(),size);
        }
        asm volatile("" : : "m"(x) : "memory");
    };
    Bytes wire;
    const unsigned char* body=nullptr;
#ifdef BENCH_XTYPES
    using Support=typename T::TypeSupport;
    auto ver=version==1?xtypes_gen::Version::XCDR1:xtypes_gen::Version::XCDR2;
#elif defined(BENCH_FAST)
    auto ver=version==1?fc::XCDRv1:fc::XCDRv2;
#endif
    auto encode=[&](const T& value){
#ifdef BENCH_XTYPES
        require(Support::serialize(value,ver,xtypes_gen::Endian::LITTLE,wire));
        require(wire.size()==size);
        body=wire.data();
#elif defined(BENCH_FAST)
        Bytes next(size);
        fc::FastBuffer buffer(reinterpret_cast<char*>(next.data()),size);
        fc::Cdr cdr(buffer,fc::Cdr::LITTLE_ENDIANNESS,ver);
        cdr << value;
        require(cdr.get_serialized_data_length()==size);
        wire.swap(next);
        body=wire.data();
#else
        body=bench_write(desc,version,&value,size);
        require(body!=nullptr);
#endif
        asm volatile("" : : "r"(body) : "memory");
    };
    auto decode=[&]{
#ifdef BENCH_XTYPES
        require(Support::deserialize(wire,ver,xtypes_gen::Endian::LITTLE,*output));
#elif defined(BENCH_FAST)
        fc::FastBuffer buffer(reinterpret_cast<char*>(wire.data()),size);
        fc::Cdr cdr(buffer,fc::Cdr::LITTLE_ENDIANNESS,ver);
        cdr >> *output;
        require(cdr.get_serialized_data_length()==size);
#else
        require(bench_read(desc,version,output.get()));
#endif
        asm volatile("" : : "m"(*output) : "memory");
    };
    if(track)name+="-"+std::to_string(count);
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
        return data;
    };
    fill();
    encode(x);
    auto expected=snapshot();
    if constexpr(!track){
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
    std::ofstream file(std::string(vendor)+"-"+label+".bin",std::ios::binary);
    file.write(reinterpret_cast<const char*>(expected.data()),size);
    file.close();
    require(file.good());
    const int loops=std::clamp(64000000u/size,64u,100000u);
    double set=timing(loops,fill);
    double tx=timing(loops,[&]{encode(x);});
    // These two stores bracket (and are outside) the clocked loop. Lackey
    // observes the same optimized executable during a separate untimed audit.
    [[maybe_unused]] static volatile unsigned char markers[2];
    markers[0]=1;
    double rx=timing(loops,decode);
    markers[1]=1;
#ifdef BENCH_XTYPES
    if constexpr(!track){
        if(size==64 && std::getenv("XTYPES_TRACE_BLOCK64")){
            require(std::memcmp(&FIELD(*output,payload)[0],wire.data(),64)==0);
            std::cerr<<reinterpret_cast<std::uintptr_t>(&markers[0])<<' '
                     <<reinterpret_cast<std::uintptr_t>(&markers[1])<<' '
                     <<reinterpret_cast<std::uintptr_t>(wire.data())<<' '
                     <<reinterpret_cast<std::uintptr_t>(&FIELD(*output,payload)[0])<<' '
                     <<loops+8<<'\n';
        }
    }
#endif
    encode(*output);
    require(snapshot()==expected);
#ifdef BENCH_CYCLONE
    if constexpr(track)bench_track_fini(output.get());
#endif
    std::cout<<vendor<<','<<name<<','<<version<<','<<size<<','<<set<<','<<tx<<','<<rx<<'\n';
}

int main(){
    const bool audit=std::getenv("XTYPES_TRACE_BLOCK64")!=nullptr;
    for(unsigned v:{1u,2u}){
        if(audit && v!=2)continue;
        RUN(Block64,0,64);
        if(audit)return 0;
        RUN(Block1024,0,1024);
        RUN(Block65536,0,65536);
        RUN(Block1048576,0,1048576);
        for(unsigned n:{0u,10u,100u})RUN(TrackData,n,84+n*(v==1?24:20));
    }
#ifdef BENCH_CYCLONE
    bench_cyclone_close();
#endif
}
