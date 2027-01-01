// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/ScopeRegistry.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
static void check(bool ok) { if (!ok) std::abort(); }
template<class E, class F> static void fails(F f) {
    try { f(); } catch (const E&) { return; }
    std::abort();
}
int main() {
    using K = ScopeSymbolKind;
    // IDL 4.2 Table 7.6 explicitly lists alias as a keyword.
    for (auto token : {"alias", "Alias", "ALIAS"})
        fails<std::invalid_argument>([&]{ (void)idl_identifier(token); });
    check(idl_identifier("_alias") == "alias");
    TypeGraphBuilder graph({8, 8});
    auto a = graph.reserve_node(), b = graph.reserve_node(), c = graph.reserve_node();
    ScopeRegistry r({32, 256, 128, 32});
    auto m = r.declare(0, "M", K::Module);
    check(r.declare(0, "M", K::Module) == m);
    fails<std::invalid_argument>([&]{ r.declare(0, "m", K::Module); });
    auto x = r.declare(m, "X", K::Structure, a, true);
    check(r.declare(m, "X", K::Structure, a, true) == x);
    fails<std::invalid_argument>([&]{ r.declare(m, "X", K::Union, a, true); });
    check(r.resolve(m, "X") == x);
    fails<std::invalid_argument>([&]{ r.declare(x, "field", K::Other); });
    check(r.declare(m, "X", K::Structure, a) == x);
    auto y = r.declare(x, "_long", K::Type, b);
    check(r.qualified_name(y) == "::M::X::long");
    check(r.resolve(x, "_long") == y);
    fails<std::invalid_argument>([&]{ r.declare(x, "LONG", K::Other); });
    fails<std::invalid_argument>([&]{ r.declare(x, "x", K::Other); });
    fails<std::invalid_argument>([&]{ r.declare(m, "Again", K::Type, b); });
    r.finish(x);
    fails<std::logic_error>([&]{ r.finish(x); });
    auto n = r.declare(m, "N", K::Module);
    check(r.resolve(n, "X::_long") == y);
    fails<std::invalid_argument>([&]{ r.declare(n, "X", K::Other); });
    fails<std::invalid_argument>([&]{ r.resolve(n, "x"); });
    auto p = r.declare(m, "P", K::Module);
    check(r.resolve(p, "::M::X::_long") == y);
    auto shadow = r.declare(p, "X", K::Type, c);
    check(r.resolve(p, "X") == shadow);
    fails<std::invalid_argument>([&]{ r.resolve(p, "X::_long"); });
    fails<std::out_of_range>([&]{ r.resolve(p, "M::Missing"); });
    r.declare(p, "M", K::Other); // failed lookup had no side effects
    for (auto bad : {"", "::", "::M::", "M::::X", "_", "__x", "9x", "a-b", "boolean"})
        fails<std::invalid_argument>([&]{ r.resolve(0, bad); });
    graph.define_node(a, {}); graph.define_node(b, {}); graph.define_node(c, {});
    auto g = graph.freeze(); r.validate_complete(*g);
    ScopeRegistry limited({2, 2, 16, 4});
    auto z = limited.declare(0, "Z", K::Module);
    fails<std::length_error>([&]{ limited.declare(z, "TooLong", K::Other); });
    limited.declare(z, "a", K::Other);
    fails<std::length_error>([&]{ limited.declare(z, "b", K::Other); });
    check(limited.resolve(z, "a") != 0);
    ScopeRegistry pending({4, 32, 32, 8});
    auto f = pending.declare(0, "F", K::Union, a, true);
    fails<std::logic_error>([&]{ pending.validate_complete(*g); });
    pending.declare(0, "F", K::Union, a); pending.finish(f); pending.validate_complete(*g);
    pending.declare(0, "Invalid", K::Type, 99);
    pending.validate_complete(); // source-only validation has no graph provenance yet
    fails<std::out_of_range>([&]{ pending.validate_complete(*g); });
    ScopeRegistry depth({8, 64, 64, 2});
    auto d = depth.declare(0, "D", K::Module);
    auto e = depth.declare(d, "E", K::Module);
    fails<std::length_error>([&]{ depth.resolve(e, "Missing"); });
    check(depth.resolve(d, "E") == e);
}
