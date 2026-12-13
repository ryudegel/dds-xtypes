#pragma once

#include "Int32SequenceXcdr2.hpp"
#include <dds/xtypes/detail/Int32SequenceSample.hpp>

namespace dds::xtypes::detail {

// Bound dynamic encoding for one immutable Int32 sequence snapshot/profile.
class Int32SequenceXcdr2Binding final {
public:
    Int32SequenceXcdr2Binding(const Int32SequenceSample& sample,
            cdr::Endianness endian,std::size_t max_bytes)
        : type_(sample.model_type()),codec_(endian,sample.element_limit(),max_bytes) {}

    std::vector<std::uint8_t> encode(const Int32SequenceSample& sample) const {
        require_sample(sample);
        return Int32SequenceReadAccess::apply(sample,
            [this](const std::int32_t* values,std::size_t count) {
                return codec_.encode(values,count);
            });
    }

    void decode_exact(const std::uint8_t* input,std::size_t size,Int32SequenceSample& sample) const {
        require_sample(sample);
        // 불변 snapshot을 확인한 표본에 대해 full exact payload 검사가
        // 완료된 뒤에만 후보를 발행한다. 예외가 나면 기존 값이 유지된다.
        auto stage=codec_.decode_to(input,size,[&sample](std::size_t count,const auto& read) {
            return Int32SequenceWriteAccess::prepare(sample,count,read);
        });
        stage.commit();
    }

private:
    void require_sample(const Int32SequenceSample& sample) const {
        if (!type_.same_snapshot(sample.model_type()))
            throw std::invalid_argument("Int32 sequence XCDR2 schema mismatch");
    }

    TypeRef type_;
    Int32SequenceXcdr2 codec_;
};

} // namespace dds::xtypes::detail
