// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/NameValidation.hpp>
#include <cstdlib>
#include <iostream>
using namespace dds::xtypes::detail;
namespace {
void check(bool ok) {
    if (!ok) { std::cerr << "name/Unicode validation check failed\n"; std::exit(1); }
}
}
int main() {
    check(valid_utf16_no_nul(u""));
    check(valid_utf16_no_nul(u"ASCII \uD55C\uAE00"));
    check(valid_utf16_no_nul(u"\U00010000\U0010FFFF"));
    // Every possible single code unit, independent scalar-value oracle.
    for (unsigned c=0; c<=0xffff; ++c) {
        const char16_t unit=static_cast<char16_t>(c);
        const bool scalar=c!=0 && !(c>=0xd800 && c<=0xdfff);
        check(valid_utf16_no_nul(std::u16string_view(&unit,1))==scalar);
    }
    // Every supplementary Unicode scalar, encoded as two code units.
    for (unsigned cp=0x10000; cp<=0x10ffff; ++cp) {
        const unsigned n=cp-0x10000;
        const char16_t pair[]={static_cast<char16_t>(0xd800+(n>>10)),
                               static_cast<char16_t>(0xdc00+(n&0x3ff))};
        check(valid_utf16_no_nul(std::u16string_view(pair,2)));
    }
    const char16_t boundaries[]={0,1,0xd7ff,0xd800,0xdbff,0xdc00,0xdfff,0xe000,0xffff};
    const auto single=[](char16_t c) { return c!=0 && (c<0xd800 || c>0xdfff); };
    for (const auto a:boundaries) for (const auto b:boundaries) {
        const char16_t pair[]={a,b};
        const bool supplementary=a>=0xd800 && a<=0xdbff && b>=0xdc00 && b<=0xdfff;
        check(valid_utf16_no_nul(std::u16string_view(pair,2))==((single(a)&&single(b))||supplementary));
    }
    const char16_t bad_tail[]={u'a',0xd800,0xdc00,0xdfff};
    const char16_t nul_tail[]={0xd800,0xdc00,0};
    check(!valid_utf16_no_nul(std::u16string_view(bad_tail,4)));
    check(!valid_utf16_no_nul(std::u16string_view(nul_tail,3)));
    check(valid_utf8_no_nul("\xf4\x8f\xbf\xbf"));
    check(!valid_utf8_no_nul("\xed\xa0\x80"));
    check(!valid_utf8_no_nul("\xf4\x90\x80\x80"));
    check(!valid_utf8_no_nul(std::string_view("a\0b",3)));
    check(ascii_iequals("DDS","dds") && ascii_fold("DDS") == "dds");
    check(valid_complete_name(std::string(max_name_bytes,'x')));
    check(!valid_complete_name(std::string(max_name_bytes+1,'x')));
}
