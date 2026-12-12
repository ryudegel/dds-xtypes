#pragma once

#include "BooleanSequenceXcdr2.hpp"
#include <dds/xtypes/detail/BooleanSequenceSample.hpp>

namespace dds::xtypes::detail {

class BooleanSequenceXcdr2Binding final {
public:
    BooleanSequenceXcdr2Binding(const BooleanSequenceSample& sample,
            cdr::Endianness endian,std::size_t max_bytes)
        : type_(sample.model_type()),codec_(endian,sample.element_limit(),max_bytes) {}

    std::vector<std::uint8_t> encode(const BooleanSequenceSample& sample) const {
        require_sample(sample);
        return BooleanSequenceAccess::read(sample,[this](const std::uint8_t* values,std::size_t count) {
            return codec_.encode(values,count);
        });
    }

    void decode_exact(const std::uint8_t* input,std::size_t size,BooleanSequenceSample& sample) const {
        require_sample(sample);
        codec_.decode_to(input,size,[&sample](std::size_t count,const auto& read) {
            BooleanSequenceAccess::replace(sample,count,read);
        });
    }

private:
    void require_sample(const BooleanSequenceSample& sample) const {
        if (!type_.same_snapshot(sample.model_type()))
            throw std::invalid_argument("Boolean sequence XCDR2 schema mismatch");
    }

    TypeRef type_;
    BooleanSequenceXcdr2 codec_;
};

} // namespace dds::xtypes::detail
