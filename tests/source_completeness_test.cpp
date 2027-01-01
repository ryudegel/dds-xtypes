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
    using S = SourceTypeStatus;
    const ArenaLimits al{{64, 128}, 2000};
    const ScopeLimits sl{64, 4096, 512, 128};
    constexpr auto ext = AggregateExt::Final;
    ScopeArenaBuilder b(al, sl, 8);
    auto f = b.reserve_node(), seq = b.reserve_node(), seq_alias = b.reserve_node();
    auto foo = b.forward("Foo", K::Structure, f);
    check(b.source_status(f) == S::IncompleteAggregate);
    check(b.source_status(seq) == S::Unavailable);
    b.define_node(seq, SequenceSpec{b.local_id(f), 0}, {f});
    check(b.source_status(seq) == S::IncompleteSequence);
    b.declare_type("FooSeq", K::Alias, seq_alias);
    b.define_node(seq_alias, AliasSpec{"FooSeq", b.local_id(seq)}, {seq});
    check(b.source_status(seq_alias) == S::IncompleteSequence);
    auto nested = b.reserve_node();
    b.define_node(nested, SequenceSpec{b.local_id(seq_alias), 4}, {seq_alias});
    check(b.source_status(nested) == S::IncompleteSequence);
    auto bar = b.reserve_node();
    auto bar_scope = b.begin_aggregate("Bar", K::Structure, bar);
    fails<std::logic_error>([&]{ b.leave(bar_scope); });
    fails<std::invalid_argument>([&]{ b.define_node(bar, StructSpec{"Bar", ext, {}, {{0, "foo", b.local_id(f)}}}, {f}); });
    b.define_node(bar, StructSpec{"Bar", ext, {}, {{0, "items", b.local_id(seq_alias)}}}, {seq_alias});
    b.leave(bar_scope);
    check(b.source_status(bar) == S::IncompleteAggregate);
    auto arr = b.reserve_node(), map = b.reserve_node(), alias = b.reserve_node(), base = b.reserve_node();
    auto primitive = b.reserve_node();
    b.define_node(primitive, PrimitiveSpec{Kind::Int32});
    fails<std::invalid_argument>([&]{ b.define_node(arr, ArraySpec{b.local_id(seq_alias), {2}}, {seq_alias}); });
    fails<std::invalid_argument>([&]{ b.define_node(map, MapSpec{b.local_id(primitive), b.local_id(bar), 0}, {primitive, bar}); });
    b.declare_type("BarAlias", K::Alias, alias);
    fails<std::invalid_argument>([&]{ b.define_node(alias, AliasSpec{"BarAlias", b.local_id(bar)}, {bar}); });
    auto base_scope = b.begin_aggregate("Derived", K::Structure, base);
    fails<std::invalid_argument>([&]{ b.define_node(base, StructSpec{"Derived", ext, b.local_id(bar), {}}, {bar}); });
    // A named, incomplete aggregate cannot be used directly as a member either.
    fails<std::invalid_argument>([&]{ b.define_node(base, StructSpec{"Derived", ext, {}, {{0, "b", b.local_id(bar)}}}, {bar}); });
    // Strict source grammar does not infer optional-only recursion from the raw storage graph.
    fails<std::invalid_argument>([&]{ b.define_node(base, StructSpec{"Derived", ext, {}, {{0, "b", b.local_id(bar),false,true}}}, {bar}); });
    b.define_node(base, StructSpec{"Derived", ext, {}, {} });
    b.leave(base_scope);
    check(b.begin_aggregate("Foo", K::Structure, f) == foo);
    b.define_node(f, StructSpec{"Foo", ext, {}, {{0, "v", b.local_id(primitive)}}}, {primitive});
    check(b.source_status(f) == S::IncompleteAggregate); // descriptor defined, scope still open
    check(b.source_status(bar) == S::IncompleteAggregate);
    b.leave(foo);
    check(b.source_status(f) == S::Complete && b.source_status(bar) == S::Complete);
    check(b.source_status(seq_alias) == S::Complete && b.source_status(nested) == S::Complete);
    b.define_node(arr, ArraySpec{b.local_id(seq_alias), {2}}, {seq_alias});
    b.define_node(map, MapSpec{b.local_id(primitive), b.local_id(bar), 0}, {primitive, bar});
    b.define_node(alias, AliasSpec{"BarAlias", b.local_id(bar)}, {bar});
    check(b.freeze()->arena().size() == 10);

    // IDL's inline constructed member example: union Bar with nested struct Foo
    // whose sequence refers back to the enclosing union. Explicit source evidence.
    ScopeArenaBuilder recursive(al, sl, 8);
    auto u = recursive.reserve_node(), us = recursive.reserve_node(), child = recursive.reserve_node();
    auto disc = recursive.reserve_node();
    recursive.define_node(disc, PrimitiveSpec{Kind::Int32});
    auto uid = recursive.forward("Bar", K::Union, u);
    recursive.define_node(us, SequenceSpec{recursive.local_id(u), 0}, {u});
    check(recursive.begin_aggregate("Bar", K::Union, u) == uid);
    auto cid = recursive.begin_aggregate("Foo", K::Structure, child);
    recursive.define_node(child, StructSpec{"Bar::Foo", ext, {}, {{0, "nested", recursive.local_id(us)}}}, {us});
    recursive.leave(cid);
    check(recursive.source_status(child) == S::IncompleteAggregate);
    const UnionSpec union_spec{"Bar", ext, recursive.local_id(disc), {{1, "s_mem", recursive.local_id(child), {{std::int64_t{0}}}}}};
    fails<std::invalid_argument>([&]{ recursive.define_node(u, union_spec, {disc, child}); });
    fails<std::invalid_argument>([&]{ recursive.define_node(u, union_spec, {disc, child}, {{1}}); });
    recursive.define_node(u, union_spec, {disc, child}, {{0}});
    recursive.leave(uid);
    check(recursive.source_status(child) == S::Complete && recursive.source_status(us) == S::Complete);
    check(recursive.freeze()->arena().graph().components().count == 2);

    ScopeArenaBuilder bad(al, sl, 8);
    auto unavailable = bad.reserve_node(), x = bad.reserve_node();
    fails<std::invalid_argument>([&]{ bad.define_node(x, SequenceSpec{bad.local_id(unavailable), 0}, {unavailable}); });
    bad.define_node(unavailable, PrimitiveSpec{Kind::Byte});
    bad.define_node(x, SequenceSpec{bad.local_id(unavailable), 0}, {unavailable});
    auto named = bad.reserve_node();
    bad.declare_type("Named", K::Alias, named);
    auto m = bad.enter_module("M");
    fails<std::logic_error>([&]{ bad.define_node(named, AliasSpec{"Named", bad.local_id(x)}, {x}); });
    bad.leave(m);
    bad.define_node(named, AliasSpec{"Named", bad.local_id(x)}, {x});
    check(bad.freeze()->arena().size() == 3);

    ScopeArenaBuilder limited(al, sl, 8, 1);
    auto first = limited.reserve_node(), second = limited.reserve_node();
    limited.define_node(first, PrimitiveSpec{Kind::Int32});
    limited.define_node(second, SequenceSpec{limited.local_id(first), 0}, {first});
    fails<std::length_error>([&]{ limited.source_status(second); });
    check(limited.freeze()->arena().size() == 2);

    // Repeated uses of one incomplete sequence share a validation-local
    // result. Closing the forward type must invalidate negative evidence.
    ScopeArenaBuilder repeated(al, sl, 8, 40);
    auto forward = repeated.reserve_node();
    auto fs = repeated.forward("ForwardType", K::Structure, forward);
    auto tail = forward;
    for (int i = 0; i < 8; ++i) {
        auto next = repeated.reserve_node();
        repeated.define_node(next, SequenceSpec{repeated.local_id(tail), 0}, {tail});
        tail = next;
    }
    auto holder = repeated.reserve_node();
    auto hs = repeated.begin_aggregate("HolderType", K::Structure, holder);
    StructSpec many{"HolderType", ext, {}, {}};
    std::vector<SourceTypeRef> witnesses;
    for (std::uint32_t i = 0; i < 16; ++i) {
        many.members.push_back({i, "v" + std::to_string(i), repeated.local_id(tail)});
        witnesses.push_back(tail);
    }
    repeated.define_node(holder, many, witnesses);
    repeated.leave(hs);
    check(repeated.source_status(holder) == S::IncompleteAggregate);
    check(repeated.begin_aggregate("ForwardType", K::Structure, forward) == fs);
    repeated.define_node(forward, StructSpec{"ForwardType", ext, {}, {}});
    repeated.leave(fs);
    check(repeated.source_status(holder) == S::Complete);
    check(repeated.freeze()->arena().size() == 10);

    // Positive completeness proofs are reused for a long chain, so a small
    // per-operation budget is sufficient once predecessors are complete.
    constexpr NodeId count = 1000;
    ScopeArenaBuilder chain({{count + 1, count}, 10000}, {count, 16000, 64, 16}, 1, 4);
    auto last = chain.reserve_node();
    chain.define_node(last, PrimitiveSpec{Kind::Int32});
    for (NodeId i = 0; i < count; ++i) {
        auto current = chain.reserve_node();
        const auto name = "A" + std::to_string(i);
        chain.declare_type(name, K::Alias, current);
        chain.define_node(current, AliasSpec{name, chain.local_id(last)}, {last});
        last = current;
    }
    check(chain.source_status(last) == S::Complete);
    check(chain.freeze()->arena().size() == count + 1);
}
