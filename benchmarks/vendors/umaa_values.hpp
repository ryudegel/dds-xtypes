// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <array>
#include <cstdint>
#include <vector>
#include <string>

namespace umaa_bench {
using Bytes=std::vector<std::uint8_t>;
struct Stamp {
    std::int64_t seconds;
    std::int32_t nanos;
    bool operator==(const Stamp& b) const{return seconds==b.seconds && nanos==b.nanos;}
};
struct Values {
    Stamp stamp,sent;
    std::int32_t beat;
    double watts;
    Bytes id,parent;
    bool operator==(const Values& b) const{
        return stamp==b.stamp && sent==b.sent && beat==b.beat && watts==b.watts && id==b.id && parent==b.parent;
    }
};
inline Values values(int seed){
    Values result{{1700000000LL+seed,123456789+seed},{1699999999LL+seed,998765432-seed},
                  101+seed,42.75+seed,Bytes(16),Bytes(16)};
    for(unsigned i=0;i<16;++i){
        result.id[i]=static_cast<std::uint8_t>(i+1+seed);
        result.parent[i]=static_cast<std::uint8_t>(170-i-seed);
    }
    return result;
}
inline bool report(const std::string& name){return name.rfind("UMAA::",0)==0;}
inline constexpr char power[]="UMAA::CO::CommsChannelPowerReport::CommsChannelPowerReportType";
inline constexpr char date[]="UMAA::SA::DateTimeStatus::DateTimeReportType";
inline constexpr char pulse[]="UMAA::SO::HeartbeatPulseStatus::HeartbeatPulseReportType";
inline constexpr char clock_report[]="UMAA::CO::CommsChannelSystemTimeReport::CommsChannelSystemTimeReportType";
}
