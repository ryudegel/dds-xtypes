#pragma once

#include <dds/cdr/CdrSizeCalculator.h>
#include <dds/cdr/ValueCodec.h>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {

// Static, headerless XCDR2 sample payload for a supported primitive sequence. The caller
// owns the typed input span for the duration of the encode call.
template<class Element>
class PrimitiveSequenceXcdr2 final {
    static_assert(std::is_same_v<Element,std::int32_t> || std::is_same_v<Element,std::uint8_t>,
                  "Supported primitive sequence is Int32 or canonical Boolean octets.");
public:
    PrimitiveSequenceXcdr2(cdr::Endianness endian,std::size_t max_elements,std::size_t max_bytes)
        : endian_(endian),max_elements_(max_elements),max_bytes_(max_bytes) {
        if (endian!=cdr::Endianness::BIG && endian!=cdr::Endianness::LITTLE)
            throw std::invalid_argument("primitive sequence XCDR2 endianness");
    }

    std::size_t encoded_size(std::size_t count) const {
        if (count>max_elements_ || count>(std::numeric_limits<std::uint32_t>::max)())
            throw std::length_error("primitive sequence XCDR2 element limit");
        cdr::CdrSizeCalculator size(cdr::CdrVersion::XCDR2,max_bytes_);
        if (!size.sequence(count,sizeof(Element)))
            throw std::length_error("primitive sequence XCDR2 byte limit");
        return size.size();
    }

    std::vector<std::uint8_t> encode(const Element* input,std::size_t count) const {
        if (count && !input) throw std::invalid_argument("primitive sequence XCDR2 input");
        const auto size=encoded_size(count);
        validate_elements(input,count);
        cdr::CdrBuffer buffer(cdr::CdrVersion::XCDR2,endian_,max_bytes_);
        if (!buffer.reserve_output(size) ||
                !cdr::ValueCodec::write_primitive_sequence(buffer,input,count,sizeof(*input),max_elements_))
            throw std::length_error("primitive sequence XCDR2 write");
        if (buffer.input_size()!=size) throw std::logic_error("primitive sequence XCDR2 size mismatch");
        std::vector<std::uint8_t> output;
        if (!buffer.exchange_output(output)) throw std::logic_error("primitive sequence XCDR2 output state");
        return output;
    }

    // The owner stages a typed range, calls the reader within this call, and
    // only publishes after it returns. It must not retain the reader callback.
    template<class OutputOwner>
    auto decode_to(const std::uint8_t* input,std::size_t size,OutputOwner&& owner) const {
        if (size>max_bytes_) throw std::length_error("primitive sequence XCDR2 byte limit");
        if (!input || size<sizeof(std::uint32_t))
            throw std::invalid_argument("primitive sequence XCDR2 payload extent");
        cdr::CdrBuffer buffer(cdr::CdrVersion::XCDR2,endian_,max_bytes_);
        std::uint32_t count=0;
        if (!buffer.borrow_input(input,size) || !buffer.read_scalar(&count,sizeof(count)) ||
                encoded_size(count)!=size)
            throw std::invalid_argument("primitive sequence XCDR2 payload");
        return std::forward<OutputOwner>(owner)(static_cast<std::size_t>(count),[&](Element* out) {
            if (!cdr::ValueCodec::read_primitive_array(buffer,out,count,sizeof(Element)) ||
                    buffer.remaining()!=0)
                throw std::invalid_argument("primitive sequence XCDR2 values");
            validate_elements(out,count);
        });
    }

    std::vector<Element> decode_exact(const std::uint8_t* input,std::size_t size) const {
        return decode_to(input,size,[](std::size_t count,const auto& read) {
            std::vector<Element> values(count);
            read(values.data());
            return values;
        });
    }

private:
    static void validate_elements(const Element* values,std::size_t count) {
        if constexpr (std::is_same_v<Element,std::uint8_t>) {
            for (std::size_t i=0;i<count;++i)
                if (values[i]>1) throw std::invalid_argument("Boolean sequence XCDR2 value");
        } else {
            (void)values;
            (void)count;
        }
    }

    cdr::Endianness endian_;
    std::size_t max_elements_;
    std::size_t max_bytes_;
};

} // namespace dds::xtypes::detail
