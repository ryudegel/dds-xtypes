#pragma once
#include "DynamicData.hpp"

namespace dds::xtypes::draft {
// RTPS key hash boundary. Wire key projection and static path remain to be implemented.
class KeyHashCalculator final {
public:
    static Status calculate_key_hash(const DynamicData&, std::array<std::uint8_t,16>&, Limits={});
};
} // namespace dds::xtypes::draft
