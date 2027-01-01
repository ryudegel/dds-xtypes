// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/UnionCases.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
namespace {
void check(bool ok) { if (!ok) std::abort(); }
void rejected(const UnionCases& cases) {
    try { cases.require_idl_default_reachable(); }
    catch (const std::invalid_argument&) { return; }
    std::abort();
}
DiscriminatorValue u(std::uint64_t x) { return x; }
DiscriminatorValue s(std::int64_t x) { return x; }
}
int main() {
    const auto boolean=DiscriminatorDomain::primitive(Kind::Boolean);
    const UnionCases raw(boolean,{{{u(0)}},{{u(1)}},{{},true}},{3,2});
    check(raw.select(u(0))==0 && raw.select(u(1))==1);
    rejected(raw);
    rejected(UnionCases(boolean,{{{u(0),u(1)},true}},{1,2}));
    UnionCases(boolean,{{{u(0)}},{{u(1)}}},{2,2}).require_idl_default_reachable();
    UnionCases(boolean,{{{u(0)}},{{},true}},{2,1}).require_idl_default_reachable();
    UnionCases(boolean,{{{},true}},{1,0}).require_idl_default_reachable();
    const auto e=DiscriminatorDomain::enumeration({{"A",-7},{"B",42},{"C",100}},3);
    rejected(UnionCases(e,{{{s(-7),s(42)}},{{s(100)},true}},{2,3}));
    UnionCases(e,{{{s(-7),s(42)}},{{},true}},{2,2}).require_idl_default_reachable();
    UnionCases(e,{{{s(-7),s(42),s(100)}}},{1,3}).require_idl_default_reachable();
    const auto one=DiscriminatorDomain::enumeration({{"One",-1}},1);
    rejected(UnionCases(one,{{{s(-1)},true}},{1,1}));
    for (const auto kind:{Kind::Byte,Kind::Int8,Kind::UInt8,Kind::Char8,Kind::Int16,Kind::UInt16,Kind::Char16}) {
        const bool wide=kind==Kind::Int16||kind==Kind::UInt16||kind==Kind::Char16;
        const bool signed_kind=kind==Kind::Int8||kind==Kind::Int16;
        const unsigned count=wide?65536u:256u;
        std::vector<DiscriminatorValue> labels;
        labels.reserve(count);
        for (unsigned i=0;i<count;++i) {
            if (kind==Kind::Char16 && i>=0xd800u && i<=0xdfffu) continue;
            labels.push_back(signed_kind?s(static_cast<std::int64_t>(i)-count/2):u(i));
        }
        const auto domain=DiscriminatorDomain::primitive(kind);
        const auto valid_count=labels.size();
        rejected(UnionCases(domain,{{labels},{{},true}},{2,valid_count}));
        UnionCases(domain,{{labels}},{1,valid_count}).require_idl_default_reachable();
        const auto missing=labels.back(); labels.pop_back();
        const UnionCases partial(domain,{{labels},{{},true}},{2,valid_count-1});
        partial.require_idl_default_reachable();
        check(partial.select(missing)==1);
    }
    for (const auto kind:{Kind::Int32,Kind::UInt32,Kind::Int64,Kind::UInt64}) {
        const auto domain=DiscriminatorDomain::primitive(kind);
        UnionCases(domain,{{{u(0)}},{{},true}},{2,1}).require_idl_default_reachable();
    }
    const auto max_count=(std::numeric_limits<std::size_t>::max)();
    check(!DiscriminatorDomain::primitive(Kind::Int64).all_values_covered(max_count));
    check(!DiscriminatorDomain::primitive(Kind::UInt64).all_values_covered(max_count));
}
