// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/cdr/CdrSizeCalculator.h>
#include <dds/cdr/ValueCodec.h>
#include <dds/xtypes/detail/KeyHash.hpp>
#include <cstdlib>
#include <string>
#include <vector>

namespace c=dds::cdr;
namespace n=dds::xtypes::detail;
namespace {
void check(bool ok) { if (!ok) std::abort(); }
std::string_view body(const c::CdrBuffer& b) {
    return {reinterpret_cast<const char*>(b.input_data()),b.input_size()};
}
}
int main() {
    // DDS-XTypes 1.3 §7.6.8 pp.238–241. These are already-lowered
    // fixture holders; general schema lowering and generated access are not claimed.
    c::CdrBuffer b(c::CdrVersion::XCDR2,c::Endianness::BIG);
    const std::uint32_t id=0x12345678u;
    check(b.write_scalar(&id,sizeof(id)));
    c::CdrSizeCalculator max1(c::CdrVersion::XCDR2);
    check(max1.scalar(4) && max1.size()==4);
    check(b.bytes()==std::vector<std::uint8_t>({0x12,0x34,0x56,0x78}));
    check(n::finish_key_hash(body(b),max1.size())==n::KeyHash({0x12,0x34,0x56,0x78}));
    check(b.reset_output());
    const std::uint64_t id64=0x123456789abcdef0ULL;
    check(c::ValueCodec::write_string(b,"BLUE",12) && b.write_scalar(&id64,sizeof(id64)));
    c::CdrSizeCalculator max2(c::CdrVersion::XCDR2);
    check(max2.string(12) && max2.scalar(8) && max2.size()==28);
    check(b.bytes()==std::vector<std::uint8_t>({0,0,0,5,0x42,0x4c,0x55,0x45,0,0,0,0,0x12,0x34,0x56,0x78,0x9a,0xbc,0xde,0xf0}));
    check(n::finish_key_hash(body(b),max2.size())==n::KeyHash({0xf9,0x1a,0x59,0xe3,0x2e,0x45,0x35,0xd9,0xa6,0x9c,0xd5,0xd9,0xf5,0xb6,0xe3,0x6e}));
    check(b.reset_output());
    // Example 3 prints string<16> in the original and string<12> in the holder.
    // Both maxima select MD5. Neither is silently chosen as a general lowering rule.
    check(b.write_scalar(&id,sizeof(id)) && c::ValueCodec::write_string(b,"BLUE",16));
    c::CdrSizeCalculator max3(c::CdrVersion::XCDR2),max3_printed(c::CdrVersion::XCDR2);
    check(max3.scalar(4) && max3.string(16) && max3.size()==25);
    check(max3_printed.scalar(4) && max3_printed.string(12) && max3_printed.size()==21);
    check(b.bytes()==std::vector<std::uint8_t>({0x12,0x34,0x56,0x78,0,0,0,5,0x42,0x4c,0x55,0x45,0}));
    const n::KeyHash expected{0x37,0x4b,0x96,0xe2,0xe7,0x27,0x23,0x7f,0x01,0x6c,0xc4,0xce,0xbb,0x6e,0xb7,0x1e};
    check(n::finish_key_hash(body(b),max3.size())==expected);
    check(n::finish_key_hash(body(b),max3_printed.size())==expected);
}
