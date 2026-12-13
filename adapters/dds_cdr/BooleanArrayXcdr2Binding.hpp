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
        // 전체 고정 payload와 값 검사를 완료한 뒤에만 해당 표본을 교체한다.
        auto stage=codec_.decode_to(input,size,[&sample](std::size_t count,const auto& read) {
            return BooleanArrayAccess::prepare(sample,count,read);
        });
        stage.commit();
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
