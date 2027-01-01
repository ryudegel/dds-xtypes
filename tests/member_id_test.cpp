// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/MemberId.hpp>
#include <cstdlib>
#include <iostream>
using namespace dds::xtypes::detail;
void check(bool ok) { if (!ok) { std::cerr << "member id check failed\n"; std::exit(1); } }
template<class F> void rejects(F f) { try { f(); } catch (const std::invalid_argument&) { return; } check(false); }
int main() {
    check(name_hash_word("")==0xd98c1dd4u);
    check(name_hash_word("abc")==0x98500190u);
    check(name_hash_word("\xed\x95\x9c\xea\xb8\x80")==0x4ac5b852u);
    check(hash_member_id("color")==0x0fa5dd70u);
    check(hash_member_id("shapesize")==0x047790dau);
    const unsigned lengths[]={55,56,63,64,65,119,120,128,1000};
    const std::uint32_t expected[]={0xb67217ef,0xc78a0c3b,0xf32165b0,0xd4424801,0x5ea443c7,0x73d07b8a,0xccc0615f,0x3b6810e5,0xdc45beca};
    for (unsigned i=0;i<9;++i) check(name_hash_word(std::string(lengths[i],'a'))==expected[i]);
    // Independent Python hashlib MD5 golden vectors, including binary octets and padding boundaries.
    check(md5_digest("")==Md5Digest({0xd4,0x1d,0x8c,0xd9,0x8f,0x00,0xb2,0x04,0xe9,0x80,0x09,0x98,0xec,0xf8,0x42,0x7e}));
    check(md5_digest("abc")==Md5Digest({0x90,0x01,0x50,0x98,0x3c,0xd2,0x4f,0xb0,0xd6,0x96,0x3f,0x7d,0x28,0xe1,0x7f,0x72}));
    check(md5_digest(std::string("a\0b\xff",4))==Md5Digest({0x0d,0xd4,0xdf,0x5b,0x5b,0xe5,0x3b,0x95,0x66,0xc5,0x33,0x87,0xec,0x9a,0x7b,0xac}));
    check(md5_digest(std::string(55,'a'))==Md5Digest({0xef,0x17,0x72,0xb6,0xdf,0xf9,0xa1,0x22,0x35,0x85,0x52,0x95,0x4a,0xd0,0xdf,0x65}));
    check(md5_digest(std::string(56,'a'))==Md5Digest({0x3b,0x0c,0x8a,0xc7,0x03,0xf8,0x28,0xb0,0x4c,0x6c,0x19,0x70,0x06,0xd1,0x72,0x18}));
    check(md5_digest(std::string(63,'a'))==Md5Digest({0xb0,0x65,0x21,0xf3,0x91,0x53,0xd6,0x18,0x55,0x06,0x06,0xbe,0x29,0x74,0x66,0xd5}));
    check(md5_digest(std::string(64,'a'))==Md5Digest({0x01,0x48,0x42,0xd4,0x80,0xb5,0x71,0x49,0x5a,0x4a,0x03,0x63,0x79,0x3f,0x73,0x67}));
    check(md5_digest(std::string(65,'a'))==Md5Digest({0xc7,0x43,0xa4,0x5e,0x0d,0x2e,0x6a,0x95,0xcb,0x85,0x9a,0xda,0xe0,0x24,0x84,0x35}));
    check(md5_digest(std::string(119,'a'))==Md5Digest({0x8a,0x7b,0xd0,0x73,0x2e,0xd6,0xa2,0x8c,0xe7,0x5f,0x6d,0xab,0xc9,0x0e,0x16,0x13}));
    check(md5_digest(std::string(120,'a'))==Md5Digest({0x5f,0x61,0xc0,0xcc,0xad,0x4c,0xac,0x44,0xc7,0x5f,0xf5,0x05,0xe1,0xf1,0xe5,0x37}));
    check(md5_digest(std::string(128,'a'))==Md5Digest({0xe5,0x10,0x68,0x3b,0x3f,0x5f,0xfe,0x40,0x93,0xd0,0x21,0x80,0x8b,0xc6,0xff,0x70}));
    check(md5_digest(std::string(1000,'a'))==Md5Digest({0xca,0xbe,0x45,0xdc,0xc9,0xae,0x5b,0x66,0xba,0x86,0x60,0x0c,0xca,0x6b,0x8b,0xa8}));
    check(md5_digest(std::string(65536,'a'))==Md5Digest({0x2d,0x61,0xaa,0x54,0xb5,0x8c,0x2e,0x94,0x40,0x3f,0xb0,0x92,0xc3,0xdb,0xc0,0x27}));
    const auto seq=AutoId::Sequential, hash=AutoId::Hash;
    using Ids=std::vector<std::uint32_t>;
    check(assign_member_ids(seq,{},{{"a",{},{}},{"b",{},{}},{"c",8,{}},{"d",{},{}}})==Ids({0,1,8,9}));
    check(assign_member_ids(seq,{100,4},{{"x",{},{}},{"y",{},{}}})==Ids({5,6}));
    const auto inherited_hash=assign_member_ids(hash,{},{{"color",{},{}},{"shapesize",{},{}}});
    check(assign_member_ids(seq,inherited_hash,{{"x",{},{}}})==Ids({0x047790dbu}));
    rejects([&]{assign_member_ids(seq,{10,9},{{"x",{},{}}});});
    check(assign_member_ids(hash,{},{{"color",{},{}},{"size",{},"shapesize"},{"x",3,{}}})==Ids({0x0fa5dd70,0x047790da,3}));
    check(assign_member_ids(seq,{},{{"color",{},""},{"x",{},{}}})==Ids({0x0fa5dd70,0x0fa5dd71}));
    check(assign_member_ids(seq,{max_application_member_id},{{"x",0,{}}})==Ids({0}));
    rejects([&]{assign_member_ids(seq,{max_application_member_id},{{"x",{},{}}});});
    rejects([&]{assign_member_ids(seq,{},{{"x",max_application_member_id+1,{}}});});
    rejects([&]{assign_member_ids(seq,{0},{{"x",0,{}}});});
    rejects([&]{assign_member_ids(hash,{},{{"a",{},"color"},{"b",{},"color"}});});
    rejects([&]{assign_member_ids(seq,{},{{"x",1,"color"}});});
    rejects([&]{assign_member_ids(hash,{},{{"m63227",{},{}}});});
    rejects([&]{assign_member_ids(seq,{1,1},{});});
    rejects([&]{assign_member_ids(static_cast<AutoId>(99),{},{});});
    rejects([&]{assign_member_ids(seq,{},{{"",{},{}}});});
    check(name_hash_bytes("color")==NameHash({0x70,0xdd,0xa5,0xdf}));
    check(name_hash_bytes("abc")==NameHash({0x90,0x01,0x50,0x98}));
    check(valid_utf8_no_nul(""));
    check(valid_utf8_no_nul("\x7f\xc2\x80\xe0\xa0\x80\xf4\x8f\xbf\xbf"));
    check(valid_complete_name(std::string(256,'a')));
    check(!valid_complete_name(std::string(257,'a')));
    for (const std::string& bad : {std::string("a\0b",3),std::string("\xc0\x80"),
            std::string("\xe0\x80\x80"),std::string("\xed\xa0\x80"),
            std::string("\xf4\x90\x80\x80"),std::string("\x80"),
            std::string("\xe2\x82"),std::string("\xc2" "A"),std::string("\xff")}) {
        check(!valid_utf8_no_nul(bad));
        rejects([&]{assign_member_ids(seq,{},{{bad,{},{}}});});
        rejects([&]{assign_member_ids(hash,{},{{"x",{},bad}});});
    }
    rejects([&]{assign_member_ids(seq,{},{{"x",{},{}},{"x",{},{}}});});
    rejects([&]{assign_member_ids(seq,{},{{std::string(257,'a'),{},{}}});});
    check(assign_member_ids(seq,{},{{std::string(256,'a'),{},{}}})==Ids({0}));
    const auto full=MemberIdRange::Full28Bit;
    check(!valid_member_id(max_application_member_id+1,MemberIdRange::StrictV13));
    check(valid_member_id(max_wire_member_id,full));
    check(!valid_member_id(max_wire_member_id+1,full));
    check(assign_member_ids(hash,{},{{"m63227",{},{}}},full)==Ids({0x0fffd2a8}));
    check(assign_member_ids(seq,{},{{"x",max_wire_member_id,{}}},full)==Ids({max_wire_member_id}));
    check(assign_member_ids(seq,{max_application_member_id},{{"x",{},{}}},full)==Ids({max_application_member_id+1}));
    rejects([&]{assign_member_ids(seq,{max_wire_member_id},{{"x",{},{}}},full);});
    rejects([&]{assign_member_ids(seq,{},{{"x",max_wire_member_id+1,{}}},full);});
    rejects([&]{assign_member_ids(seq,{}, {},static_cast<MemberIdRange>(99));});
}
