// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <string>

// Linux interposes glibc allocation calls in a separate process. Windows
// runs exactly the timing path and reports allocation counts as unavailable.
#ifndef _WIN32
extern "C" void xt_alloc_start() __attribute__((weak));
extern "C" std::uint64_t xt_alloc_stop() __attribute__((weak));
#endif

namespace bench_probe {
constexpr unsigned trials=201;
template<class Fn>
void record(const char* kind,const std::string& name,const char* api,unsigned version,
            const char* phase,const char* policy,Fn operation){
    using Clock=std::chrono::steady_clock;
#ifdef _WIN32
    constexpr bool audit=false;
#else
    const bool audit=xt_alloc_start && xt_alloc_stop;
#endif
    std::ofstream out(audit?"allocations.csv":"probes.csv",std::ios::app);
    out<<kind<<','<<name<<','<<api<<','<<version<<','<<phase<<','<<policy<<',';
    for(unsigned i=0;i<4;++i)operation();
#ifndef _WIN32
    if(audit){
        xt_alloc_start();
        for(unsigned i=0;i<8;++i)operation();
        auto calls=xt_alloc_stop();
        out<<calls/8.0<<'\n';
    }else
#endif
    {
        std::array<std::int64_t,trials> times{};
        for(auto& t:times){
            auto start=Clock::now();
            operation();
            t=std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count();
        }
        std::sort(times.begin(),times.end());
        out<<times[trials/2]<<','<<times[(99*trials-1)/100]<<'\n';
    }
    out.close();
    if(!out)throw std::runtime_error("probe output failed");
}
}
