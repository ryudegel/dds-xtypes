#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

namespace dds::xtypes::draft {
// Borrowed byte views and owned output; not a second CDR buffer engine.
struct ByteView { const std::uint8_t* data=nullptr; std::size_t size=0; };
struct MutableByteView { std::uint8_t* data=nullptr; std::size_t size=0; };
using Bytes = std::vector<std::uint8_t>;
} // namespace dds::xtypes::draft
