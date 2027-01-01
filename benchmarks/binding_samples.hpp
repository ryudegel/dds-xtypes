// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include <type_traits>
#ifdef _MSC_VER
#include "vendors/msvc_observe.hpp"
#endif

#ifdef BENCH_UMAA
#include "vendors/probe.hpp"
#include "vendors/measurement_count.hpp"
#endif
namespace access_bench {
inline void require_ok(bool b){
    if(!b)throw std::runtime_error("IDL application data access failed");
}
// Keep the original clock boundaries and warm-up batches. Only the last
// measured batch can be shorter. Budget storage is bounded by the batch width.
struct Batches {
    unsigned calls,width;
    int rounds() const{return static_cast<int>((calls+width-1)/width);}
    unsigned size(int k) const{
        return k<0?width:std::min(width,calls-static_cast<unsigned>(k)*width);
    }
};
inline Batches plan(const std::string& name,unsigned batch,const char* phase,unsigned version=0){
    require_ok(batch>0 && batch<=32);
#ifdef BENCH_UMAA
    return {bench_count::target(name,phase,version),batch};
#else
    (void)name;
    (void)phase;
    (void)version;
    return {101u*batch,batch};
#endif
}
using Row=std::vector<std::int32_t>;
inline Row readings(const std::string& name,unsigned width){
    if(name=="GnssFix")return {375665000,1269780000,38400,12450};
    if(name=="Imu6")return {-21,13,998,-140,83,-425};
    if(name=="Battery12")return {3940,3931,3944,3939,3941,3925,3932,3940,3938,3945,3937,3943};
    Row data(width);
    for(unsigned j=0;j<width;++j)data[j]=static_cast<std::int32_t>(j);
    return data;
}

// Exercise ordinary sample reuse. The compiler must materialize the sample
// or the consumer's output on every iteration, even for direct field access.
struct TypedAccess {};
template<class Sample,class Data,class Set,class Get,class Wire=TypedAccess>
void access(const std::string& name,const char* api,Sample& sample,Data first,Data second,
            unsigned batch,Set set,Get get,Wire wire={}){
    std::cerr<<api<<" "<<name<<'\n';
    Data result=first;
#ifdef _MSC_VER
    bench_msvc::expose(&sample);
    bench_msvc::expose(&result);
#endif
    for(const auto* row:{&first,&second}){
        set(sample,*row);
        get(sample,result);
        require_ok(result==*row);
    }
    const auto measure=[&](const char* phase,auto operation){
        const auto batches=plan(name,batch,phase);
        using Clock=std::chrono::steady_clock;
        double total=0;
        for(int k=-4;k<batches.rounds();++k){
            const unsigned width=batches.size(k);
            const auto start=Clock::now();
            for(unsigned i=0;i<width;++i){
                operation(i);
#if defined(_MSC_VER)
                _ReadWriteBarrier();
#elif defined(__GNUC__)
                __asm__ __volatile__("" : : "m"(sample),"m"(result) : "memory");
#endif
            }
            const auto elapsed=std::chrono::duration<double,std::nano>(Clock::now()-start);
            if(k>=0)total+=elapsed.count();
        }
        std::cout<<name<<','<<api<<','<<phase<<','<<batches.calls<<','<<total/batches.calls<<'\n';
        return batches;
    };
    const auto batches=measure("set_fields",[&](unsigned i){set(sample,i%2?second:first);});
    get(sample,result);
    require_ok(result==(batches.size(batches.rounds()-1)%2?first:second));
#ifdef BENCH_UMAA
    if constexpr(!std::is_same_v<Wire,TypedAccess>){
        bench_probe::record("dynamic",name,api,0,"set_fields","reuse",[&]{
            set(sample,first);
#ifdef _MSC_VER
            _ReadWriteBarrier();
#else
            asm volatile("" : : "m"(sample) : "memory");
#endif
        });
    }
#endif
    set(sample,first);
    if constexpr(std::is_same_v<Wire,TypedAccess>){
        measure("get_fields",[&](unsigned){get(sample,result);});
        require_ok(result==first);
    }else{
        wire(name,api,batch,[&](auto& target){
            result=second;
            get(target,result);
            require_ok(result==first);
        });
    }
}
template<class Sample,class Set,class Get,class Wire=TypedAccess>
void record(const std::string& name,const char* api,Sample& sample,unsigned width,Set set,Get get,Wire wire={}){
#ifdef BENCH_UMAA
    if constexpr(std::is_same_v<Wire,TypedAccess>)
        if(!bench_count::plan().selected(name))return;
#endif
    Row a=readings(name,width);
    require_ok(a.size()==width);
    auto b=a;
    for(auto& v:b)++v;
    access(name,api,sample,a,b,32,set,get,wire);
}
void generated_access();
}
