// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/KeyHash.hpp>
#include <cstdlib>
#include <string>
using namespace dds::xtypes::detail;
namespace {
void check(bool ok) { if (!ok) std::abort(); }
template<class E,class F> void rejects(F f) { try { f(); } catch (const E&) { return; } std::abort(); }
}
int main() {
    static_assert(!key_hash_uses_md5(16));
    static_assert(key_hash_uses_md5(17));
    static_assert(key_hash_uses_md5(std::nullopt));
    const std::string four("\x12\x34\x56\x78",4);
    const KeyHash padded{0x12,0x34,0x56,0x78};
    check(finish_key_hash(four,4)==padded);
    check(finish_key_hash(four,16)==padded);
    // Independent Python hashlib golden: a short instance of a large schema still hashes.
    const KeyHash hashed{0x89,0x1a,0x26,0xe0,0x58,0x1a,0x7f,0x2c,0x9a,0x57,0x4c,0xef,0xf1,0x54,0x9e,0xe1};
    check(finish_key_hash(four,17)==hashed);
    check(finish_key_hash(four,std::nullopt)==hashed);
    std::string boundary; for (unsigned i=0;i<17;++i) boundary.push_back(static_cast<char>(i));
    const KeyHash exact{0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15};
    check(finish_key_hash(std::string_view(boundary).substr(0,16),16)==exact);
    check(finish_key_hash(boundary,17)==KeyHash({0x1b,0xdd,0x36,0xb0,0xa0,0x24,0xc9,0x0d,0xb3,0x83,0x51,0x26,0x07,0x29,0x36,0x92}));
    check(finish_key_hash({},0,0)==KeyHash{});
    check(finish_key_hash({},std::nullopt,0)==KeyHash({0xd4,0x1d,0x8c,0xd9,0x8f,0x00,0xb2,0x04,0xe9,0x80,0x09,0x98,0xec,0xf8,0x42,0x7e}));
    check(finish_key_hash(std::string_view("\xff\0\x80",3),3)==KeyHash({255,0,128}));
    rejects<std::invalid_argument>([&]{(void)finish_key_hash(boundary,16);});
    rejects<std::invalid_argument>([&]{(void)finish_key_hash(four,3);});
    rejects<std::length_error>([&]{(void)finish_key_hash(four,16,3);});
    rejects<std::length_error>([&]{(void)finish_key_hash(four,std::nullopt,3);});
    check(finish_key_hash(four,4,4)==padded);
}
