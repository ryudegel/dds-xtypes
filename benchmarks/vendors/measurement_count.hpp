// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <algorithm>
#include <array>
#include <cstdlib>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

// Only the expanded vendor comparison uses the static body as a common
// workload reference. Never use elapsed time or a vendor's speed to set counts.
namespace bench_count {
constexpr unsigned by_size(unsigned bytes){
    // Retain the 1 MiB dynamic minimum when raising the static floor.
    return std::clamp(64000000u/bytes,101u,100000u);
}
static_assert(by_size(512)==100000 && by_size(65536)==976 && by_size(1048576)==101);

struct Counts {
    int bytes=0,set_fields=0,get_fields=0,serialize=0,deserialize=0,create_data=0;
    int calls(std::string_view phase) const{
        if(phase=="set_fields")return set_fields;
        if(phase=="get_fields")return get_fields;
        if(phase=="serialize")return serialize;
        if(phase=="deserialize")return deserialize;
        if(phase=="create_data")return create_data;
        throw std::runtime_error("unknown benchmark operation");
    }
};

// Read once per process, outside all timing regions. The launcher expands
// size rules for both XCDR versions. Each worker checks the actual byte count.
struct Plan {
    std::map<std::string,std::array<Counts,2>> rows;
    bool fixture=false;
    Plan(){
        const char* path=std::getenv("XTYPES_BENCH_PLAN");
        if(const char* flag=std::getenv("XTYPES_BENCH_FIXTURE")){
            if(!path || std::string_view(flag)!="1")throw std::runtime_error("invalid fixture request");
            fixture=true;
        }
        if(!path)return;
        std::ifstream input(path);
        std::string line;
        while(std::getline(input,line)){
            std::istringstream stream(line);
            std::string label,extra;
            int version;
            Counts row;
            if(!(stream>>label>>version>>row.bytes>>row.set_fields>>row.get_fields
                       >>row.serialize>>row.deserialize>>row.create_data) || stream>>extra ||
               version<1 || version>2 || row.bytes<1 || row.bytes>1048576)
                throw std::runtime_error("invalid benchmark plan row: "+line);
            for(int n:{row.set_fields,row.get_fields,row.serialize,row.deserialize,row.create_data})
                if(n<1 || n>100000000)throw std::runtime_error("invalid call count for "+label);
            auto& target=rows[label][version-1];
            if(target.bytes)throw std::runtime_error("duplicate benchmark plan row for "+label);
            target=row;
        }
        if(!input.eof() || input.bad() || rows.empty())throw std::runtime_error("unreadable or empty benchmark plan");
        for(const auto& item:rows)
            if(!item.second[0].bytes || !item.second[1].bytes)
                throw std::runtime_error("missing XCDR version for "+item.first);
    }
    bool selected(const std::string& label) const{
        return rows.empty() || rows.count(label)!=0;
    }
    bool root_selected(const std::string& name) const{
        if(name!="TrackData")return selected(name);
        const auto first=rows.lower_bound("TrackData-");
        return rows.empty() || (first!=rows.end() && first->first.rfind("TrackData-",0)==0);
    }
    Counts resolve(const std::string& label,unsigned version,unsigned bytes) const{
        if(rows.empty()){
            const int n=static_cast<int>(by_size(bytes));
            return {static_cast<int>(bytes),n,n,n,n,n};
        }
        const auto& row=rows.at(label).at(version-1);
        if(row.bytes!=static_cast<int>(bytes))throw std::runtime_error("unexpected body size for "+label);
        return row;
    }
};
inline const Plan& plan(){
    static const Plan value;
    return value;
}

inline std::string sample_label(const std::string& name){
    if(name.rfind("TrackData",0)!=0)return name;
    return name=="TrackData"?"TrackData-0":"TrackData-"+name.substr(9);
}
inline std::string body_label(const std::string& name){
    auto label=sample_label(name);
#ifdef _WIN32
    std::replace(label.begin(),label.end(),':','_');
#endif
    return label;
}

inline unsigned target(const std::string& name,const char* phase,unsigned version=0){
    // TrackData construction always uses the zero-history fixture. When only
    // nonempty histories are selected, a separate TrackData row covers it.
    const auto label=body_label(name);
    const auto key=name=="TrackData" && !plan().selected("TrackData-0")?name:sample_label(name);
    const auto calls=[&](unsigned v){
        const auto path="XTypes-"+label+"-"+std::to_string(v)+".bin";
        std::ifstream body(path,std::ios::binary|std::ios::ate);
        const std::streamoff bytes=body.tellg();
        if(bytes<=0 || bytes>1048576)throw std::runtime_error("invalid static body: "+path);
        return plan().resolve(key,v,static_cast<unsigned>(bytes)).calls(phase);
    };
    // A versionless field operation runs once, at the larger of the two counts.
    return static_cast<unsigned>(version?calls(version):std::max(calls(1),calls(2)));
}
}
