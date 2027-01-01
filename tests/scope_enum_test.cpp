// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/ScopeArena.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
static void check(bool value) { if (!value) std::abort(); }
template<class E, class F> static void fails(F f) {
    try { f(); } catch (const E&) { return; }
    std::abort();
}
int main() {
    using K = ScopeSymbolKind;
    const ArenaLimits al{{16, 16}, 200};
    const ScopeLimits sl{32, 1024, 128, 64};
    ScopeArenaBuilder b(al, sl, 4), foreign(al, sl, 4);
    auto m = b.enter_module("M");
    auto e = b.reserve_node();
    auto other = foreign.reserve_node();
    fails<std::invalid_argument>([&]{ b.define_enumeration("E", other, {"M::E", 32, Extensibility::Final, {{"A", 0}}}, {"A"}); });
    fails<std::invalid_argument>([&]{ b.declare_type("E", K::Enumeration, e); });
    fails<std::invalid_argument>([&]{ b.define_enumeration("E", e, {"M::E", 32, Extensibility::Final, {{"A", 0}, {"B", 0}}}, {"A", "B"}); });
    fails<std::out_of_range>([&]{ b.resolve_type("E"); });
    fails<std::out_of_range>([&]{ b.resolve_enumerator("A"); });
    fails<std::invalid_argument>([&]{ b.define_enumeration("E", e, {"M::E", 32, Extensibility::Final, {{"A", 0}, {"a", 1}}}, {"A", "a"}); });
    fails<std::out_of_range>([&]{ b.resolve_enumerator("A"); });
    fails<std::invalid_argument>([&]{ b.define_enumeration("E", e, {"M::E", 32, Extensibility::Final, {{"A", 0}}}, {"B"}); });
    fails<std::out_of_range>([&]{ b.resolve_type("E"); });
    auto enum_id = b.define_enumeration("E", e, {"M::E", 32, Extensibility::Final, {{"A", 3}, {"struct", -1, true}}}, {"A", "_struct"});
    check(b.local_id(b.resolve_type("E")) == b.local_id(e));
    auto value = b.resolve_enumerator("A");
    check(b.local_id(value.enumeration) == b.local_id(e) && value.index == 0 && b.enumerator_at(value).value == 3);
    check(b.enumerator_at(b.resolve_enumerator("_struct")).is_default);
    fails<std::invalid_argument>([&]{ b.resolve_type("A"); });
    fails<std::invalid_argument>([&]{ b.resolve_enumerator("E"); });
    fails<std::invalid_argument>([&]{ b.resolve_enumerator("a"); });
    auto e2 = b.reserve_node();
    fails<std::invalid_argument>([&]{ b.define_enumeration("F", e2, {"M::F", 32, Extensibility::Final, {{"B", 0}, {"A", 1}}}, {"B", "A"}); });
    fails<std::out_of_range>([&]{ b.resolve_enumerator("B"); });
    b.define_enumeration("F", e2, {"M::F", 32, Extensibility::Final, {{"B", 1}}}, {"B"});
    auto s = b.reserve_node();
    auto scope = b.begin_aggregate("S", K::Structure, s);
    check(b.enumerator_at(b.resolve_enumerator("A")).value == 3);
    fails<std::invalid_argument>([&]{ b.declare_other("A", K::Other); });
    b.define_node(s, StructSpec{"M::S", AggregateExt::Final, {}, {}});
    b.leave(scope);
    b.leave(m);
    auto snap = b.freeze();
    auto x = snap->lookup_enumerator(0, "::M::A");
    check(snap->enumerator_at(x).value == 3);
    check(snap->scopes().at(snap->scopes().lookup(0, "::M::A")).enumerator->enumeration == enum_id);
    fails<std::invalid_argument>([&]{ snap->lookup_type(0, "::M::A"); });
    fails<std::invalid_argument>([&]{ snap->lookup_enumerator(0, "::M::E::A"); });
    fails<std::out_of_range>([&]{ snap->enumerator_at({x.enumeration, 2}); });
    fails<std::invalid_argument>([&]{ snap->enumerator_at({other, 0}); });
    ScopeArenaBuilder small(al, {3, 8, 32, 32}, 1);
    auto n = small.reserve_node();
    fails<std::length_error>([&]{ small.define_enumeration("E", n, {"E", 32, Extensibility::Final, {{"AAA", 0}, {"BBBBB", 1}}}, {"AAA", "BBBBB"}); });
    small.define_enumeration("E", n, {"E", 32, Extensibility::Final, {{"AAA", 0}, {"BBBB", 1}}}, {"AAA", "BBBB"});
    check(small.freeze()->scopes().size() == 4);
    ScopeArenaBuilder capped({{1, 0}, 20, 1, 64}, sl, 1);
    auto c = capped.reserve_node();
    fails<std::length_error>([&]{ capped.define_enumeration("E", c, {"E", 32, Extensibility::Final, {{"A", 0}, {"B", 1}}}, {"A", "B"}); });
    capped.define_enumeration("E", c, {"E", 32, Extensibility::Final, {{"A", 0}}}, {"A"});
    check(capped.freeze()->scopes().size() == 3);
    ScopeArenaBuilder kinds(al, sl, 1);
    auto a = kinds.reserve_node();
    kinds.declare_type("Mask", K::Bitmask, a);
    fails<std::invalid_argument>([&]{ kinds.define_node(a, BitsetSpec{"Mask", 1, {}}); });
    kinds.define_node(a, BitmaskSpec{"Mask", 8, Extensibility::Final, {{"A", 0}}});
    check(kinds.freeze()->arena().size() == 1);
}
