#pragma once

#include "PrimitiveSequenceXcdr2.hpp"

namespace dds::xtypes::detail {
// The typed storage consists of canonical Boolean octets, never host bool bits.
using BooleanSequenceXcdr2=PrimitiveSequenceXcdr2<std::uint8_t>;
} // namespace dds::xtypes::detail
