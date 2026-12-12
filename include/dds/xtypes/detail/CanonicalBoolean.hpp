#pragma once

#include <cstddef>
#include <cstdint>
#include <stdexcept>

namespace dds::xtypes::detail {

// The caller supplies a valid span of candidate canonical Boolean octets.
inline void require_boolean_octets(const std::uint8_t* values,std::size_t count) {
    for (std::size_t i=0;i<count;++i)
        if (values[i]>1) throw std::invalid_argument("non-canonical Boolean octet");
}

} // namespace dds::xtypes::detail
