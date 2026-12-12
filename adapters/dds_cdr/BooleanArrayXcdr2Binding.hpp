#pragma once

#include "BooleanArrayXcdr2.hpp"
#include <dds/xtypes/detail/BooleanArraySample.hpp>

namespace dds::xtypes::detail {

class BooleanArrayXcdr2Binding final {
public:
    BooleanArrayXcdr2Binding(const BooleanArraySample& sample,cdr::Endianness endian,std::size_t max_bytes)
        : type_(sample.model_type()),codec_(endian,sample.size(),max_bytes) {}

    std::vector<std::uint8_t> encode(const BooleanArraySample& sample) const {
        require_sample(sample);
        return BooleanArrayAccess::read(sample,[this](const std::uint8_t* values,std::size_t count) {
            return codec_.encode(values,count);
        });
    }

    void decode_exact(const std::uint8_t* input,std::size_t size,BooleanArraySample& sample) const {
        require_sample(sample);
        codec_.decode_to(input,size,[&sample](std::size_t count,const auto& read) {
            BooleanArrayAccess::replace(sample,count,read);
        });
    }

private:
    void require_sample(const BooleanArraySample& sample) const {
        if (!type_.same_snapshot(sample.model_type()))
            throw std::invalid_argument("Boolean array XCDR2 schema mismatch");
    }

    TypeRef type_;
    BooleanArrayXcdr2 codec_;
};

} // namespace dds::xtypes::detail
