// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include "DynamicTypeSupport.hpp"
#include "../../tests/test_check.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <vector>

namespace {
using namespace dds::xtypes::detail;
using Bytes = std::vector<std::uint8_t>;
constexpr std::uint32_t mib = 1024U * 1024U;
constexpr Limits work{128U*mib,128U*mib,64,512U*mib};
constexpr DataAccessLimits storage{32,32,16,64U*mib};

void exercise(const TypeRef& type, std::uint32_t n, dds::cdr::CdrVersion version,
              dds::cdr::Endianness order, SampleFraming framing) {
    const BarePrimitiveProfile profile{order,n+8U,n,version};
    DynamicSupportOptions options{profile,profile,storage,true};
    options.tx_frame=options.rx_frame=framing;
    DynamicTypeSupport support;
    NativeData source, destination;
    OperationBudget setup(work);
    check(DynamicTypeSupport::create(type,options,setup,support)==Status::Ok);
    check(support.create_sample(setup,source)==Status::Ok);
    check(support.create_sample(setup,destination)==Status::Ok);

    Bytes body,frame,readback;
    OperationBudget initial(work);
    check(support.serialize(source,initial,body)==Status::Ok);
    check(body.size()==n && std::all_of(body.begin(),body.end(),[](std::uint8_t v){return v==0;}));
    DataStorageUsage start{};
    check(destination.storage_usage(start)==Status::Ok);
    for(unsigned pass=0;pass<3;++pass){
        // Every octet changes. Include embedded zeroes and exercise a reused frame.
        for(std::size_t i=0;i<body.size();++i)
            body[i]=static_cast<std::uint8_t>(i*29U+(i>>8)+pass*113U);
        OperationBudget load(work);
        check(support.deserialize_bare_exact({body.data(),body.size()},profile,source,load)==Status::Ok);
        OperationBudget tx(work);
        check(support.serialize_framed(source,tx,frame)==Status::Ok);
        check(frame.size()==body.size()+4 && std::equal(body.begin(),body.end(),frame.begin()+4));

        // Insufficient TX bytes may not replace the caller's published frame.
        auto low=work;
        low.bytes-=tx.remaining().bytes+1;
        OperationBudget short_tx(low);
        frame[4]^=0xffU;
        const auto previous=frame;
        check(support.serialize_framed(source,short_tx,frame)==Status::BudgetExceeded);
        check(frame==previous);
        frame[4]^=0xffU;

        OperationBudget rx(work);
        check(support.deserialize_framed_exact({frame.data(),frame.size()},destination,rx)==Status::Ok);
        // Poison the old input, then offer a truncated replacement. The last
        // successful sample must still own its data after both failures.
        frame[4]^=0xffU;
        OperationBudget truncated(work);
        check(support.deserialize_framed_exact({frame.data(),frame.size()-1},destination,truncated)!=Status::Ok);
        low=work;
        low.bytes=body.size()-1;
        OperationBudget short_rx(low);
        check(support.deserialize_framed_exact({frame.data(),frame.size()},destination,short_rx)==Status::BudgetExceeded);
        OperationBudget verify(work);
        check(support.serialize(destination,verify,readback)==Status::Ok && readback==body);
        DataStorageUsage now{};
        check(destination.storage_usage(now)==Status::Ok);
        check(now.live_instances==start.live_instances && !now.live_loans && !now.lookup_tokens);
        check(now.charged_bytes==start.charged_bytes && now.peak_charged_bytes<=storage.max_storage_bytes);
        if(pass==2)std::printf("octets=%u version=%u order=%u framing=%u charged=%zu peak=%zu\n",
            static_cast<unsigned>(n),static_cast<unsigned>(version),static_cast<unsigned>(order),
            static_cast<unsigned>(framing),now.charged_bytes,now.peak_charged_bytes);
    }
}
}

int main() {
    for(auto n:{64U*1024U,mib,10U*mib}){
        TypeArenaBuilder builder({{3,4},10000});
        for(unsigned i=0;i<3;++i)builder.reserve_node();
        builder.define_node(0,PrimitiveSpec{Kind::Byte});
        builder.define_node(1,ArraySpec{0,{n}});
        builder.define_node(2,StructSpec{"Octets",AggregateExt::Final,{},{{17,"payload",1}}});
        const TypeRef type(builder.freeze(),2);
        for(auto version:{dds::cdr::CdrVersion::XCDR1,dds::cdr::CdrVersion::XCDR2})
            for(auto order:{dds::cdr::Endianness::BIG,dds::cdr::Endianness::LITTLE})
                for(auto framing:{SampleFraming::CoreTable39FourOctet,SampleFraming::CoreTable60})
                    exercise(type,n,version,order,framing);
    }
}
