// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <dds/cdr/AggregateCodec.h>
#include <dds/cdr/Xcdr1Codec.h>
#include <dds/cdr/CdrSizeCalculator.h>
#include <dds/xtypes/detail/OperationBudget.hpp>
#include <cstdint>
#include <limits>

namespace dds::xtypes::detail {
// Core가 헤더를 기록한다. 형식 선택만 실측·최대 증명·구조체 송신에서 공유한다.
enum class MutableForm {Compact,Sized};
inline bool mutable_header_size(cdr::CdrSizeCalculator& size,cdr::CdrVersion version,
                         std::uint32_t id,std::size_t width,MutableForm form) {
    if(form==MutableForm::Sized)return size.sized_member_header(id);
    const auto length=static_cast<std::uint32_t>(width);
    return version==cdr::CdrVersion::XCDR1?size.parameter_header(id,length):size.compact_emheader(length);
}

inline Status check_extent(const cdr::CdrSizeCalculator& size,std::size_t start,bool bounded) {
    return bounded && size.size()-start>(std::numeric_limits<std::uint32_t>::max)()?
        Status::LimitExceeded:Status::Ok;
}

struct AggregateFrame {
    bool mut,delimited,sentinel;
    std::size_t start=0;
    AggregateFrame(cdr::CdrVersion version,cdr::Extensibility ext)
        :mut(ext==cdr::Extensibility::MUTABLE),
         delimited(version==cdr::CdrVersion::XCDR2 && ext!=cdr::Extensibility::FINAL),
         sentinel(mut && version==cdr::CdrVersion::XCDR1){}
    bool begin(cdr::CdrSizeCalculator& size) {
        if(delimited && !size.dheader())return false;
        start=size.size();
        return true;
    }
    Status finish(cdr::CdrSizeCalculator& size) const {
        if(sentinel && !size.sentinel())return Status::LimitExceeded;
        return check_extent(size,start,delimited);
    }
};

template<class Body>
Status size_parameter(cdr::CdrSizeCalculator& size,cdr::CdrVersion version,bool mut,
                      std::uint32_t id,std::size_t width,MutableForm form,Body body) {
    if(!mut)return body(size);
    if(!mutable_header_size(size,version,id,width,form))return Status::LimitExceeded;
    const auto start=size.size();
    Status st=Status::Error;
    if(version==cdr::CdrVersion::XCDR1){
        cdr::CdrSizeCalculator::ScopedOrigin origin(size);
        st=body(size);
    }else st=body(size);
    return st==Status::Ok?check_extent(size,start,true):st;
}
} // namespace dds::xtypes::detail
