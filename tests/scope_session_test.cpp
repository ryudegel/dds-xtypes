// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/ScopeSession.hpp>
#include <cstdlib>
#include <type_traits>
using namespace dds::xtypes::detail;
static void check(bool value) { if (!value) std::abort(); }
template<class E, class F> static void fails(F f) {
    try { f(); } catch (const E&) { return; }
    std::abort();
}
int main() {
    using K = ScopeSymbolKind;
    static_assert(!std::is_copy_constructible_v<ScopeSession>);
    static_assert(std::is_const_v<ScopeSession::Snapshot::element_type>);
    ScopeSession::Snapshot first, second;
    {
        ScopeSession s({64, 1024, 128, 128}, 2);
        check(s.current() == 0 && s.depth() == 0);
        fails<std::logic_error>([&]{ s.leave(0); });
        auto global = s.declare("X", K::Type, 0);
        auto m = s.enter_module("M");
        check(s.lookup("X") == global); // inspection must not introduce X
        auto shadow = s.declare("X", K::Type, 1);
        auto f = s.forward("F", K::Structure, 2);
        check(s.forward("F", K::Structure, 2) == f);
        fails<std::logic_error>([&]{ s.snapshot(); });
        fails<std::invalid_argument>([&]{ s.begin_aggregate("F", K::Union, 2); });
        check(s.current() == m && s.depth() == 1);
        check(s.begin_aggregate("F", K::Structure, 2) == f);
        fails<std::logic_error>([&]{ s.leave(m); });
        fails<std::length_error>([&]{ s.enter_module("TooDeep"); });
        check(s.current() == f && s.depth() == 2);
        check(s.resolve("X") == shadow);
        fails<std::invalid_argument>([&]{ s.declare("X", K::Other); });
        auto field = s.declare("field", K::Other);
        s.leave(f);
        s.leave(m);
        first = s.snapshot();
        check(first->size() == 6 && first->at(f).state == DeclarationState::Complete);
        check(first->qualified_name(field) == "::M::F::field");
        check(first->lookup(f, "X") == shadow);
        check(first->symbol_for(2) == f && !first->symbol_for(99));
        check(s.enter_module("M") == m);
        fails<std::invalid_argument>([&]{ s.declare("No", K::Structure, 3); });
        s.declare("Y", K::Type, 3);
        s.leave(m);
        second = s.snapshot();
        fails<std::out_of_range>([&]{ first->lookup(0, "::M::Y"); });
        check(second->lookup(0, "::M::Y") == *second->symbol_for(3));
    }
    check(first->size() == 6 && second->size() == 7);
    ScopeSession pending({8, 128, 64, 32}, 1);
    auto f = pending.forward("F", K::Union, 0);
    fails<std::logic_error>([&]{ pending.snapshot(); });
    check(pending.begin_aggregate("F", K::Union, 0) == f);
    pending.leave(f);
    check(pending.snapshot()->size() == 2);
    ScopeSession flat({4, 64, 32, 8}, 0);
    fails<std::length_error>([&]{ flat.enter_module("M"); });
    flat.declare("M", K::Other); // depth failure has no declaration side effect
    check(flat.snapshot()->size() == 2);
    ScopeSession limited({1, 32, 32, 8}, 2);
    auto m = limited.enter_module("M");
    fails<std::length_error>([&]{ limited.enter_module("N"); });
    check(limited.current() == m && limited.depth() == 1);
    limited.leave(m);
    check(limited.snapshot()->size() == 2);
}
