// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include "Telemetry.hpp"
#include "BlockSupport.hpp"
#include "OctetSupport.hpp"
#include <algorithm>
#include <memory>
#include <type_traits>

namespace n=dds::xtypes::detail;
#ifdef CHECK_MODERN
using Block=generated::Bench::modern::Type_Block1048576;
using Octets=generated::Sample::modern::Type_Octets;
static_assert(std::is_same_v<decltype(std::declval<Bench::Block1048576&>().payload()),std::array<std::uint8_t,1048576>&>);
#else
using Block=generated::Bench::traditional::Type_Block1048576;
using Octets=generated::Sample::traditional::Type_Octets;
static_assert(std::is_same_v<decltype(Block::field_payload),decltype(Bench::Block1048576::payload)>);
#endif
static_assert(std::is_same_v<decltype(Octets::field_marker),std::uint8_t>);
static_assert(std::is_same_v<decltype(Octets::field_enabled),bool>);

template<class T>
bool round_trip(const std::shared_ptr<T>& input,const std::vector<std::uint8_t>& expected){
    using Support=typename T::Support;
    for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2}){
        for(auto order:{dds::cdr::Endianness::LITTLE,dds::cdr::Endianness::BIG}){
            n::OperationBudget budget({100000000,100000000,64,256u*1024*1024});
            std::shared_ptr<const Support> support;
            if(Support::create("OctetTest",{version,order,expected.size()},budget,support)!=n::Status::Ok)return false;
            n::ConstSampleRef sample;
            std::vector<std::uint8_t> wire;
            if(support->borrow_sample(input,sample)!=n::Status::Ok ||
               support->serialize(sample,budget,wire)!=n::Status::Ok || wire!=expected)return false;
            auto output=std::make_unique<T>();
            if(support->deserialize_bare({wire.data(),wire.size()},*output,budget)!=n::Status::Ok ||
               output->field_payload!=input->field_payload)return false;
            if constexpr(std::is_same_v<T,Octets>){
                if(output->field_marker!=255 || !output->field_enabled)return false;
                wire.back()=2;
                if(support->deserialize_bare({wire.data(),wire.size()},*output,budget)==n::Status::Ok ||
                   !output->field_enabled)return false;
            }
            output->field_payload[0]=99;
            if(support->deserialize_bare({wire.data(),wire.size()-1},*output,budget)==n::Status::Ok ||
               output->field_payload[0]!=99)return false;
        }
    }
    return true;
}
int main(){
    Bench::TrackData track{};
#ifdef CHECK_MODERN
    track.name(std::string(64,'x'));
    track.position().latitude(37.5);
    track.history().assign(100,track.position());
    track.velocity()[2]=-3.5f;
    const auto& read=track;
    if(read.history().at(99).latitude()!=37.5 || read.name().size()!=64 || read.velocity()[2]!=-3.5f)return 1;
#else
    track.name.assign(64,'x');
    track.position.latitude=37.5;
    track.history.assign(100,track.position);
    track.velocity[2]=-3.5f;
    if(track.history.at(99).latitude!=37.5 || track.name.size()!=64 || track.velocity[2]!=-3.5f)return 1;
#endif
    auto sample=std::make_shared<Octets>();
    sample->field_marker=255;
    sample->field_enabled=true;
    std::vector<std::uint8_t> bytes{255};
    for(unsigned i=0;i<256;++i){
        sample->field_payload[i]=static_cast<std::uint8_t>(i);
        bytes.push_back(static_cast<std::uint8_t>(i));
    }
    bytes.push_back(1);
    if(!round_trip(sample,bytes))return 2;
    auto block=std::make_shared<Block>();
    bytes.resize(block->field_payload.size());
    for(std::size_t i=0;i<bytes.size();++i)
        block->field_payload[i]=bytes[i]=static_cast<std::uint8_t>(i^(i>>8)^(i>>16));
    return round_trip(block,bytes)?0:3;
}
