#pragma once
#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <string>

// Only the expanded vendor comparison uses the static body as a common
// workload reference. Never use elapsed time or a vendor's speed to set counts.
namespace bench_count {
constexpr unsigned by_size(unsigned bytes){
    // Retain the 1 MiB dynamic minimum when raising the static floor.
    return std::clamp(64000000u/bytes,101u,100000u);
}
static_assert(by_size(512)==100000 && by_size(65536)==976 && by_size(1048576)==101);

inline std::string body_label(const std::string& name){
    auto label=name;
    if(name.rfind("TrackData",0)==0){
        label="TrackData-"+(name=="TrackData"?std::string("0"):name.substr(9));
    }
#ifdef _WIN32
    std::replace(label.begin(),label.end(),':','_');
#endif
    return label;
}

inline unsigned target(const std::string& name,unsigned version=0){
    // Read sizes outside all timed regions, from this side's validated bodies.
    // TrackData without a count is object construction before history is filled.
    const auto label=body_label(name);
    const auto calls=[&](unsigned v){
        const auto path="XTypes-"+label+"-"+std::to_string(v)+".bin";
        std::ifstream body(path,std::ios::binary|std::ios::ate);
        const std::streamoff bytes=body.tellg();
        if(bytes<=0 || bytes>1048576)throw std::runtime_error("invalid static body: "+path);
        return by_size(static_cast<unsigned>(bytes));
    };
    // A versionless field operation runs once, at the larger of the two counts.
    return version?calls(version):std::max(calls(1),calls(2));
}
}
