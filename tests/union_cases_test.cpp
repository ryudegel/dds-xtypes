// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/UnionCases.hpp>
#include <cstdlib>
#include <iostream>
using namespace dds::xtypes::detail;
void check(bool ok) { if (!ok) { std::cerr << "union case check failed\n"; std::exit(1); } }
template<class E, class F> void rejects(F f) { try { f(); } catch (const E&) { return; } check(false); }
DiscriminatorValue s(std::int64_t v) { return v; }
DiscriminatorValue u(std::uint64_t v) { return v; }
int main() {
    for (unsigned i=0;i<256;++i) {
        const auto k=static_cast<Kind>(i);
        const bool allowed=(i>=1 && i<=8) || i==12 || i==13 || i==16 || i==17;
        if (allowed) check(DiscriminatorDomain::primitive(k).normalize(u(0))==0);
        else rejects<std::invalid_argument>([&]{DiscriminatorDomain::primitive(k);});
    }
    for (const auto k : {Kind::Boolean,Kind::Byte,Kind::Char8,Kind::Char16,
                         Kind::UInt8,Kind::UInt16,Kind::UInt32,Kind::UInt64}) {
        const auto d=DiscriminatorDomain::primitive(k);
        const unsigned bits=k==Kind::Boolean?1:(k==Kind::Byte||k==Kind::Char8||k==Kind::UInt8)?8:
            (k==Kind::Char16||k==Kind::UInt16)?16:k==Kind::UInt32?32:64;
        const auto high=UINT64_MAX>>(64-bits);
        check(d.normalize(u(high))==high);
        rejects<std::invalid_argument>([&]{d.normalize(s(-1));});
        if (bits<64) rejects<std::invalid_argument>([&]{d.normalize(u(high+1));});
    }
    const auto c16=DiscriminatorDomain::primitive(Kind::Char16);
    for (std::uint64_t v : {0u,0xd7ffu,0xe000u,0xffffu}) check(c16.normalize(u(v))==v);
    for (std::uint64_t v : {0xd800u,0xdbffu,0xdc00u,0xdfffu}) {
        rejects<std::invalid_argument>([&]{c16.normalize(u(v));});
        rejects<std::invalid_argument>([&]{c16.normalize(s(static_cast<std::int64_t>(v)));});
        rejects<std::invalid_argument>([&]{UnionCases bad(c16,{{{u(v)}}},{1,1});});
        check(DiscriminatorDomain::primitive(Kind::UInt16).normalize(u(v))==v);
    }
    const UnionCases c16_default(c16,{{{},true}},{1,0});
    rejects<std::invalid_argument>([&]{c16_default.select(u(0xd800));});
    check(c16_default.select(u(0xe000))==0);
    check(c16.all_values_covered(63488) && !c16.all_values_covered(65536));
    for (const auto k : {Kind::Int8,Kind::Int16,Kind::Int32,Kind::Int64}) {
        const auto d=DiscriminatorDomain::primitive(k);
        const unsigned bits=k==Kind::Int8?8:k==Kind::Int16?16:k==Kind::Int32?32:64;
        const auto high=static_cast<std::int64_t>(UINT64_MAX>>(65-bits));
        const auto low=-high-1;
        check(d.normalize(s(low))==static_cast<std::uint64_t>(low));
        check(d.normalize(s(high))==d.normalize(u(static_cast<std::uint64_t>(high))));
        rejects<std::invalid_argument>([&]{d.normalize(u(static_cast<std::uint64_t>(high)+1));});
        if (bits<64) rejects<std::invalid_argument>([&]{d.normalize(s(low-1));});
    }
    const auto d=DiscriminatorDomain::primitive(Kind::Int32);
    UnionCases cases(d,{{{s(-1),u(4)}},{{s(9)},true},{{s(2)}}},{3,4});
    check(cases.select(s(-1))==0 && cases.select(s(4))==0);
    check(cases.select(u(2))==2 && cases.select(s(9))==1 && cases.select(s(88))==1);
    rejects<std::invalid_argument>([&]{cases.select(u(UINT64_MAX));});
    UnionCases no_default(d,{{{s(7)}}},{1,1});
    check(!no_default.select(s(0)) && no_default.select(u(7))==0);
    UnionCases default_zero(d,{{{},true},{{s(7)}}},{2,1});
    check(default_zero.select(s(6))==0 && default_zero.select(s(7))==1);
    rejects<std::invalid_argument>([&]{UnionCases x(d,{{{s(1)}},{{u(1)}}},{2,2});});
    rejects<std::invalid_argument>([&]{UnionCases x(d,{{{s(1),u(1)}}},{1,2});});
    rejects<std::invalid_argument>([&]{UnionCases x(d,{{{},true},{{},true}},{2,0});});
    rejects<std::invalid_argument>([&]{UnionCases x(d,{{{},false}},{1,0});});
    rejects<std::invalid_argument>([&]{UnionCases x(d,{},{1,0});});
    rejects<std::length_error>([&]{UnionCases x(d,{{{s(1)}},{{s(2)}}},{1,2});});
    rejects<std::length_error>([&]{UnionCases x(d,{{{s(1)}},{{s(2)}}},{2,1});});
    const auto e=DiscriminatorDomain::enumeration({{"A",-7},{"B",42}},2);
    UnionCases ec(e,{{{s(-7)}},{{},true}},{2,1});
    check(ec.select(s(-7))==0 && ec.select(u(42))==1);
    rejects<std::invalid_argument>([&]{ec.select(s(0));});
    rejects<std::invalid_argument>([&]{UnionCases x(e,{{{s(0)}}},{1,1});});
    rejects<std::invalid_argument>([]{DiscriminatorDomain::enumeration({{"A",1},{"B",1}},2);});
    rejects<std::length_error>([]{DiscriminatorDomain::enumeration({{"A",1}},0);});
    // Full-width unsigned label must never alias a negative signed label.
    UnionCases wide(DiscriminatorDomain::primitive(Kind::UInt64),{{{u(UINT64_MAX)}}},{1,1});
    check(wide.select(u(UINT64_MAX))==0);
    rejects<std::invalid_argument>([&]{wide.select(s(-1));});
    std::vector<UnionCaseLabels> dense;
    for (unsigned i=0;i<256;++i) if (i%3==0) dense.push_back({{u(i)}});
    dense.push_back({{},true});
    UnionCases exhaustive(DiscriminatorDomain::primitive(Kind::Byte),dense,{256,256});
    for (unsigned i=0;i<256;++i) check(exhaustive.select(u(i))==(i%3==0?i/3:dense.size()-1));
    // Default initialization is distinct from selecting the default-labelled branch.
    check(cases.default_discriminator()==s(0) && cases.default_selection()==1);
    check(no_default.default_discriminator()==s(0) && !no_default.default_selection());
    UnionCases zero(d,{{{s(0)}},{{},true}},{2,1});
    check(zero.default_selection()==0);
    check(exhaustive.default_discriminator()==u(0) && exhaustive.default_selection()==0);
    check(ec.default_discriminator()==s(-7) && ec.default_selection()==0);
    auto ed=DiscriminatorDomain::enumeration({{"A",-7},{"B",42,true}},2);
    UnionCases ec_override(ed,{{{s(-7)}},{{s(42)}}},{2,2});
    check(ec_override.default_discriminator()==s(42) && ec_override.default_selection()==1);
    // Numeric Annex B long conversion never silently wraps large labels.
    const auto i64=DiscriminatorDomain::primitive(Kind::Int64);
    const auto u64=DiscriminatorDomain::primitive(Kind::UInt64);
    check(i64.checked_v13_label(s(INT32_MIN))==INT32_MIN);
    check(i64.checked_v13_label(s(INT32_MAX))==INT32_MAX);
    check(u64.checked_v13_label(u(INT32_MAX))==INT32_MAX);
    rejects<std::overflow_error>([&]{i64.checked_v13_label(s(INT64_MIN));});
    rejects<std::overflow_error>([&]{i64.checked_v13_label(s(INT64_MAX));});
    rejects<std::overflow_error>([&]{u64.checked_v13_label(u(UINT64_MAX));});
    rejects<std::overflow_error>([&]{u64.checked_v13_label(u(UINT32_MAX));});
    rejects<std::invalid_argument>([&]{u64.checked_v13_label(s(-1));});
    rejects<std::invalid_argument>([&]{e.checked_v13_label(s(0));});
    check(cases.checked_v13_labels({{s(4),s(-1)}})==std::vector<std::int32_t>({-1,4}));
    check(cases.checked_v13_labels({{},true}).empty());
}
