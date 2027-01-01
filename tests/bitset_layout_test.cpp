// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/BitsetLayout.hpp>
#include <cstdlib>
#include <iostream>
using namespace dds::xtypes::detail;
void check(bool ok) { if (!ok) { std::cerr << "bitset layout check failed\n"; std::exit(1); } }
template<class E, class F> void rejects(F f) { try { f(); } catch (const E&) { return; } check(false); }
int main() {
    static_assert(!valid_wire_bitfield(Kind::Boolean,1));
    static_assert(valid_wire_bitfield(Kind::UInt8,1));
    static_assert(!valid_wire_bitfield(Kind::UInt8,9));
    static_assert(!valid_wire_bitfield(Kind::UInt64,0));
    constexpr BitsetLayoutLimits limits{100,65536};
    for (unsigned width=1; width<=64; ++width) {
        const auto expected=width==1?Kind::Boolean:width<=8?Kind::Byte:
            width<=16?Kind::UInt16:width<=32?Kind::UInt32:Kind::UInt64;
        check(default_bitfield_holder(width)==expected);
        validate_bitset_layout("B",width,{{"f",0,width,expected}},limits);
    }
    for (unsigned width : {0u,65u,UINT32_MAX})
        rejects<std::invalid_argument>([&]{default_bitfield_holder(width);});
    for (unsigned i=0;i<256;++i) {
        const auto k=static_cast<Kind>(i);
        const unsigned expected=i==1?1:(i==2||i==12||i==13)?8:
            (i==3||i==6)?16:(i==4||i==7)?32:(i==5||i==8)?64:0;
        check(bitfield_holder_width(k)==expected);
        if(expected) {
            validate_bitset_layout("B",expected,{{"f",0,expected,k}},limits);
            rejects<std::invalid_argument>([&]{validate_bitset_layout("B",65,{{"f",0,expected+1,k}},limits);});
        } else rejects<std::invalid_argument>([&]{validate_bitset_layout("B",1,{{"f",0,1,k}},limits);});
    }
    const std::vector<BitfieldSpec> example{{"d",18,12,Kind::Int16},{"a",0,3,Kind::Byte},
        {"b",3,1,Kind::Boolean},{"c",8,10,Kind::UInt16}};
    validate_bitset_layout("MyBitset",30,example,limits);
    validate_bitset_layout("MyBitset",40,example,limits);
    check(example[0].name=="d");
    validate_bitset_layout("Empty",0,{},limits);
    validate_bitset_layout("Padding",64,{},limits);
    validate_bitset_layout("Wide",128,{{"a",0,64,Kind::UInt64},{"b",64,64,Kind::Int64}},limits);
    validate_bitset_layout("Last",65536,{{"f",65535,1,Kind::Boolean}},limits);
    for (const auto& fields : std::vector<std::vector<BitfieldSpec>>{
        {{"a",0,8,Kind::Byte},{"b",7,1,Kind::Boolean}},
        {{"a",0,1,Kind::Boolean},{"a",1,1,Kind::Boolean}},
        {{"a",0,0,Kind::Byte}}, {{"a",65536,1,Kind::Boolean}},
        {{"a",UINT32_MAX,64,Kind::UInt64}}, {{"a",65535,2,Kind::Byte}},
        {{"",0,1,Kind::Boolean}}, {{std::string("a\0b",3),0,1,Kind::Boolean}}})
        rejects<std::invalid_argument>([&]{validate_bitset_layout("B",65536,fields,limits);});
    rejects<std::invalid_argument>([&]{validate_bitset_layout("",30,example,limits);});
    rejects<std::length_error>([&]{validate_bitset_layout("B",30,example,{3,65536});});
    rejects<std::length_error>([&]{validate_bitset_layout("B",30,example,{4,29});});
}
