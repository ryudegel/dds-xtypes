#pragma once

#include <dds/cdr/CdrSizeCalculator.h>
#include <dds/cdr/ValueCodec.h>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

namespace dds::xtypes::detail {

// Static, headerless XCDR2 sample payload for an Int32 sequence. The caller
// owns the typed input span for the duration of the encode call.
class Int32SequenceXcdr2 final {
public:
    Int32SequenceXcdr2(cdr::Endianness endian,std::size_t max_elements,std::size_t max_bytes)
        : endian_(endian),max_elements_(max_elements),max_bytes_(max_bytes) {
        if (endian!=cdr::Endianness::BIG && endian!=cdr::Endianness::LITTLE)
            throw std::invalid_argument("Int32 sequence XCDR2 endianness");
    }

    std::size_t encoded_size(std::size_t count) const {
        if (count>max_elements_ || count>(std::numeric_limits<std::uint32_t>::max)())
            throw std::length_error("Int32 sequence XCDR2 element limit");
        cdr::CdrSizeCalculator size(cdr::CdrVersion::XCDR2,max_bytes_);
        if (!size.scalar(sizeof(std::uint32_t)) || !size.array(count,sizeof(std::int32_t)))
            throw std::length_error("Int32 sequence XCDR2 byte limit");
        return size.size();
    }

    std::vector<std::uint8_t> encode(const std::int32_t* input,std::size_t count) const {
        if (count && !input) throw std::invalid_argument("Int32 sequence XCDR2 input");
        const auto size=encoded_size(count);
        cdr::CdrBuffer buffer(cdr::CdrVersion::XCDR2,endian_,max_bytes_);
        if (!buffer.reserve_output(size) ||
                !cdr::ValueCodec::write_primitive_sequence(buffer,input,count,sizeof(*input),max_elements_))
            throw std::length_error("Int32 sequence XCDR2 write");
        if (buffer.input_size()!=size) throw std::logic_error("Int32 sequence XCDR2 size mismatch");
        std::vector<std::uint8_t> output;
        if (!buffer.exchange_output(output)) throw std::logic_error("Int32 sequence XCDR2 output state");
        return output;
    }

private:
    cdr::Endianness endian_;
    std::size_t max_elements_;
    std::size_t max_bytes_;
};

} // namespace dds::xtypes::detail
