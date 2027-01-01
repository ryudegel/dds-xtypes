// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/ScopeRegistry.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
static void check(bool value) { if (!value) std::abort(); }
template<class E, class F> static void fails(F f) {
    try { f(); } catch (const E&) { return; }
    std::abort();
}
int main() {
    using K = ScopeSymbolKind;
    ScopeRegistry r({64, 512, 128, 64});
    auto a = r.declare(0, "ArgType", K::Type, 0);
    auto c = r.declare(0, "Count", K::Constant);
    auto m = r.declare(0, "M", K::Module);
    auto s = r.declare(m, "S", K::Structure, 1);
    auto t = r.declare(s, "T", K::Structure, 2);
    check(r.resolve(t, "ArgType") == a);
    check(r.resolve(t, "Count") == c);
    check(r.resolve(t, "ArgType") == a); // repeated lookup consumes no new metadata
    r.finish(t);
    fails<std::invalid_argument>([&]{ r.declare(s, "ArgType", K::Type, 3); });
    fails<std::invalid_argument>([&]{ r.declare(s, "Count", K::Type, 4); });
    auto u = r.declare(s, "U", K::Structure, 5);
    r.declare(u, "Count", K::Other); // sibling member is not a type declaration
    r.finish(u);
    r.finish(s);
    auto shadow = r.declare(m, "ArgType", K::Type, 3); // module boundary
    auto v = r.declare(m, "V", K::Structure, 6);
    check(r.resolve(v, "ArgType") == shadow);
    check(r.resolve(v, "::ArgType") == a);
    r.finish(v);
    ScopeRegistry retry({5, 128, 64, 64});
    retry.declare(0, "X", K::Type, 0);
    auto p = retry.declare(0, "P", K::Structure, 1);
    auto q = retry.declare(p, "Q", K::Structure, 2);
    auto z = retry.declare(q, "Z", K::Structure, 3);
    fails<std::length_error>([&]{ retry.resolve(z, "X"); }); // needs 3 entries, only 1 free
    retry.declare(z, "X", K::Other); // no partially introduced name
    check(retry.resolve(z, "X") != 0);
    ScopeRegistry absolute({16, 128, 64, 16});
    auto global = absolute.declare(0, "X", K::Type, 0);
    auto outer = absolute.declare(0, "Outer", K::Structure, 1);
    auto inner = absolute.declare(outer, "Inner", K::Structure, 2);
    check(absolute.resolve(inner, "::X") == global);
    absolute.finish(inner);
    absolute.declare(outer, "X", K::Type, 3); // absolute lookup does not introduce
}
