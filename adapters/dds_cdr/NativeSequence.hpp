// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <dds/cdr/CdrSizeCalculator.h>
#include <dds/cdr/ValueCodec.h>
#include <dds/cdr/Xcdr2Codec.h>
#include <array>
#include <cstdint>
#include <cstring>
#include <limits>

namespace dds::xtypes::detail {
// Required FINAL scalar fields in non-increasing width order. The first
// field has maximum alignment, and there is no internal CDR padding.
// Never copy the C++ object representation (including its tail padding).
struct NativeSequence {
    static constexpr std::size_t max_width=256;

    static std::size_t gap(cdr::CdrVersion v,std::size_t first,std::size_t width){
        const auto alignment=v==cdr::CdrVersion::XCDR2 && first>4?4:first;
        return (std::size_t(0)-width)&(alignment-1);
    }
    // Called after the collection prefix. Only consecutive records need a gap.
    static bool measure(cdr::CdrSizeCalculator& size,cdr::CdrVersion version,
                        std::size_t count,std::size_t first,std::size_t width){
        if(!count)return true;
        const auto stride=width+gap(version,first,width);
        if(count-1>((std::numeric_limits<std::size_t>::max)()-width)/stride)return false;
        return size.scalar(first) && size.bytes(width-first+(count-1)*stride);
    }

    template<std::size_t Width=0,bool KnownLength=false,class Emit>
    static bool write(cdr::CdrBuffer& b,std::size_t count,std::size_t first,
                      std::size_t width,Emit emit){
        if(count>(std::numeric_limits<std::uint32_t>::max)() ||
           !first || first>width || width>max_width)return false;
        cdr::CdrBuffer::WriteTransaction tx(b);
        if(!tx.valid())return false;
        const bool delimited=b.version()==cdr::CdrVersion::XCDR2;
        // A generated width divisible by four needs no inter-row padding
        // after the aligned XCDR2 count. Compute the length before emitting
        // either word. Width == 0 is the runtime layout, unchanged below.
        if constexpr(KnownLength && Width && Width<=max_width && Width%4==0){
            if(delimited && width==Width){
                if(count>((std::numeric_limits<std::uint32_t>::max)()-4u)/Width)return false;
                const std::uint32_t prefix[2]={static_cast<std::uint32_t>(4+count*Width),
                                               static_cast<std::uint32_t>(count)};
                if(!b.write_array(prefix,2,4))return false;
                return tx.commit(!count || records<Width>(b,count,first,Width,emit));
            }
        }
        // Empty non-primitive sequence: the only XCDR2 body is the count.
        // Both words have the same alignment. Core owns padding and byte order.
        if(!count && delimited){
            constexpr std::uint32_t prefix[2]={4,0};
            return tx.commit(b.write_array(prefix,2,4));
        }
        std::size_t marker=0;
        if(delimited && !cdr::Xcdr2Codec::begin_delimited(b,marker))return false;
        const auto n=static_cast<std::uint32_t>(count);
        if(!b.write_scalar(&n,4))return false;
        if(count && !records<Width>(b,count,first,width,emit))return false;
        return tx.commit(!delimited || cdr::Xcdr2Codec::end_delimited(b,marker));
    }
private:
    template<std::size_t Width,class Emit>
    static bool records(cdr::CdrBuffer& b,std::size_t count,std::size_t first,
                        std::size_t width,Emit& emit){
        // One bounded scratch area per sequence, independent of its bound.
        constexpr std::size_t capacity=1024;
        const auto pad=gap(b.version(),first,width);
        // In XCDR2 the count leaves us aligned for every primitive.
        // Split full chunks outside the element loop when there is no gap.
        if constexpr(Width && Width<=max_width){
            if(width==Width && !pad && b.version()==cdr::CdrVersion::XCDR2){
                constexpr auto batch=capacity/Width;
                std::uint8_t rows[batch][Width];
                for(std::size_t i=0;i<count;){
                    const auto n=count-i<batch?count-i:batch;
                    for(std::size_t j=0;j<n;++j)
                        if(!emit(i+j,rows[j]))return false;
                    if(!b.write_bytes(reinterpret_cast<const std::uint8_t*>(&rows),n*Width))return false;
                    i+=n;
                }
                return true;
            }
        }
        std::array<std::uint8_t,capacity> chunk;
        std::size_t used=0;
        for(std::size_t i=0;i<count;++i){
            if(used+pad+width>chunk.size()){
                if(!b.write_bytes(chunk.data(),used))return false;
                used=0;
            }
            if(i && pad){std::memset(chunk.data()+used,0,pad);used+=pad;}
            if(!emit(i,chunk.data()+used))return false;
            if(!i && first==8 && b.version()==cdr::CdrVersion::XCDR1){
                // The count only aligns to four. Let Core use its actual origin.
                if(!b.write_scalar(chunk.data(),8))return false;
                if(width>8 && !b.write_bytes(chunk.data()+8,width-8))return false;
            }else used+=width;
        }
        return !used || b.write_bytes(chunk.data(),used);
    }
};
}
