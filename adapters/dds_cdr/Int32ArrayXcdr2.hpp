#pragma once

#include <dds/cdr/CdrSizeCalculator.h>
#include <dds/cdr/ValueCodec.h>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {

// Static payload for an already-lowered fixed Int32 array in IDL flat order.
class Int32ArrayXcdr2 final {
public:
    Int32ArrayXcdr2(cdr::Endianness endian,std::size_t elements,std::size_t max_bytes)
        : endian_(endian),elements_(elements),size_(payload_size(endian,elements,max_bytes)) {}

    std::size_t encoded_size() const noexcept { return size_; }

    std::vector<std::uint8_t> encode(const std::int32_t* input,std::size_t count) const {
        if (!input || count!=elements_) throw std::invalid_argument("Int32 array XCDR2 input extent");
        cdr::CdrBuffer buffer(cdr::CdrVersion::XCDR2,endian_,size_);
        if (!buffer.reserve_output(size_) ||
                !cdr::ValueCodec::write_primitive_array(buffer,input,count,sizeof(std::int32_t)))
            throw std::length_error("Int32 array XCDR2 write");
        if (buffer.input_size()!=size_) throw std::logic_error("Int32 array XCDR2 size mismatch");
        std::vector<std::uint8_t> output;
        if (!buffer.exchange_output(output)) throw std::logic_error("Int32 array XCDR2 output state");
        return output;
    }

    // The owner supplies a scoped output span with the fixed element extent.
    template<class OutputOwner>
    auto decode_to(const std::uint8_t* input,std::size_t size,OutputOwner&& owner) const {
        if (!input || size!=size_) throw std::invalid_argument("Int32 array XCDR2 payload extent");
        cdr::CdrBuffer buffer(cdr::CdrVersion::XCDR2,endian_,size_);
        if (!buffer.borrow_input(input,size)) throw std::invalid_argument("Int32 array XCDR2 input");
        return std::forward<OutputOwner>(owner)(elements_,[&](std::int32_t* out) {
            if (!cdr::ValueCodec::read_primitive_array(buffer,out,elements_,sizeof(std::int32_t)) ||
                    buffer.remaining()!=0)
                throw std::invalid_argument("Int32 array XCDR2 payload");
        });
    }

    std::vector<std::int32_t> decode_exact(const std::uint8_t* input,std::size_t size) const {
        return decode_to(input,size,[](std::size_t count,const auto& read) {
            std::vector<std::int32_t> values(count);
            read(values.data());
            return values;
        });
    }

private:
    static std::size_t payload_size(cdr::Endianness endian,std::size_t elements,std::size_t max_bytes) {
        if ((endian!=cdr::Endianness::BIG && endian!=cdr::Endianness::LITTLE) || !elements)
            throw std::invalid_argument("Int32 array XCDR2 schema");
        cdr::CdrSizeCalculator size(cdr::CdrVersion::XCDR2,max_bytes);
        if (!size.array(elements,sizeof(std::int32_t))) throw std::length_error("Int32 array XCDR2 byte limit");
        return size.size();
    }

    cdr::Endianness endian_;
    std::size_t elements_;
    std::size_t size_;
};

} // namespace dds::xtypes::detail
