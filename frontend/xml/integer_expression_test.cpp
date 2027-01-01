// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/IntegerExpression.hpp>
#include <iostream>
#include <stdexcept>
#include <string>

namespace x=dds::xtypes::detail;
void check(bool value) {if(!value)throw std::runtime_error("integer expression check");}
template<class E,class F> void rejects(F&& f) {bool caught=false;try{f();}catch(const E&){caught=true;}check(caught);}
x::IntegerValue eval(std::string_view text,unsigned width=64,std::size_t steps=100000) {
    return x::IntegerExpression(text,width,steps).evaluate([](std::string_view name)->x::IntegerValue {
        if(name=="::M::Limit"||name=="Limit")return {17,false};
        if(name=="Negative")return {3,true};
        throw std::invalid_argument("unknown integer name");
    });
}
int main() {
    using E=x::IntegerExpression;
    check(E::narrow<std::uint32_t>(eval("2+3*4"))==14);
    check(E::narrow<std::uint32_t>(eval("(2+3)*4"))==20);
    check(E::narrow<std::uint32_t>(eval("  ::M::Limit + 0x10 + 010 "))==41);
    check(E::narrow<std::int32_t>(eval("Negative * (Limit-20)"))==9);
    check(E::narrow<std::int32_t>(eval("-7 / 3"))==-2);
    check(E::narrow<std::int32_t>(eval("-7 % 3"))==-1);
    check(E::narrow<std::int32_t>(eval("20-5-3"))==12);
    check(E::narrow<std::uint32_t>(eval("1 << 2 + 1"))==8);
    check(E::narrow<std::uint32_t>(eval("7 & 3 ^ 8 | 16"))==27);
    check(E::narrow<std::uint32_t>(eval("~0",32))==(std::numeric_limits<std::uint32_t>::max)());
    check(E::narrow<std::uint64_t>(eval("~0"))==(std::numeric_limits<std::uint64_t>::max)());
    check(E::narrow<std::uint64_t>(eval("1 << 63"))==(std::uint64_t{1}<<63));
    check(E::narrow<std::uint64_t>(eval("18446744073709551615"))==(std::numeric_limits<std::uint64_t>::max)());
    check(E::narrow<std::int64_t>(eval("-9223372036854775808"))==(std::numeric_limits<std::int64_t>::min)());
    check(E::narrow<std::int32_t>(eval("-2147483648",32))==(std::numeric_limits<std::int32_t>::min)());
    check(E::narrow<std::uint64_t>(eval("-0"))==0);
    check(E::narrow<std::int8_t>(eval("-128"))==-128);
    check(E::narrow<std::uint64_t>(eval("18446744073709551615-18446744073709551615"))==0);
    for(const auto* bad:{"","1+","(1","1)","09","0x","1.0","1 / 0","1 % 0","1 << 64","1 >> 64","1 << -1","-1 & 1","~(-1)","18446744073709551615+1","18446744073709551615*2","-9223372036854775808-1","Unknown","::M::","1||2","1<<63<<1","1 2"}) {
        rejects<std::invalid_argument>([&]{(void)eval(bad);});
    }
    rejects<std::invalid_argument>([]{(void)eval("1<<32",32);});
    rejects<std::invalid_argument>([]{(void)eval("4294967295+1",32);});
    rejects<std::invalid_argument>([]{(void)eval("-2147483649",32);});
    rejects<std::invalid_argument>([]{(void)E::narrow<std::int64_t>(eval("9223372036854775808"));});
    rejects<std::invalid_argument>([]{(void)E::narrow<std::uint32_t>(eval("-1"));});
    rejects<std::invalid_argument>([]{(void)E::narrow<std::int8_t>(eval("128"));});
    rejects<std::invalid_argument>([]{(void)E::narrow<std::int8_t>(eval("-129"));});
    rejects<std::invalid_argument>([]{(void)eval("0",16);});
    rejects<std::length_error>([]{(void)eval("1+2",64,2);});
    rejects<std::length_error>([]{(void)eval("1+2",64,4);});
    rejects<std::length_error>([]{(void)eval(std::string(4097,'1'));});
    rejects<std::length_error>([]{(void)eval(std::string(65,'(')+"1"+std::string(65,')'));});
    std::cout<<"bounded integer expressions passed\n";
}
