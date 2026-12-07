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
