// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/ScopeArena.hpp>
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
    static_assert(!std::is_copy_constructible_v<ScopeArenaBuilder>);
    static_assert(!std::is_default_constructible_v<SourceTypeRef>);
    const ArenaLimits al{{32, 64}, 1000};
    const ScopeLimits sl{64, 4096, 512, 64};
    ScopedTypeModel::Ref snapshot;
    std::optional<SourceTypeRef> saved;
    {
        ScopeArenaBuilder a(al, sl, 8), b(al, sl, 8);
        auto p = a.reserve_node(), foreign = b.reserve_node();
        fails<std::invalid_argument>([&]{ a.local_id(foreign); });
        fails<std::invalid_argument>([&]{ a.declare_type("Foreign", K::Alias, foreign); });
        fails<std::invalid_argument>([&]{ a.define_node(foreign, PrimitiveSpec{Kind::Int32}); });
        a.define_node(p, PrimitiveSpec{Kind::Int32});
        fails<std::invalid_argument>([&]{ a.declare_type("Primitive", K::Alias, p); });
        auto m = a.enter_module("M");
        auto t = a.reserve_node();
        auto s = a.forward("T", K::Structure, t);
        fails<std::invalid_argument>([&]{ a.define_node(t, StructSpec{"M::T", AggregateExt::Final, {}, {}}); });
        check(a.begin_aggregate("T", K::Structure, t) == s);
        fails<std::invalid_argument>([&]{ a.define_node(t, AliasSpec{"M::T", a.local_id(p)}); });
        fails<std::invalid_argument>([&]{ a.define_node(t, StructSpec{"T", AggregateExt::Final, {}, {}}); });
        auto member = a.local_id(p);
        const StructSpec descriptor{"M::T", AggregateExt::Final, {}, {{0, "v", member}}};
        fails<std::invalid_argument>([&]{ a.define_node(t, descriptor); });
        fails<std::invalid_argument>([&]{ a.define_node(t, descriptor, {foreign}); }); // same numeric ID
        fails<std::invalid_argument>([&]{ a.define_node(t, descriptor, {t}); }); // wrong local ID
        a.define_node(t, descriptor, {p});
        a.leave(s);
        auto alias = a.reserve_node();
        fails<std::invalid_argument>([&]{ a.define_node(alias, AliasSpec{"M::AliasType", member}); });
        a.declare_type("AliasType", K::Alias, alias);
        a.define_node(alias, AliasSpec{"M::AliasType", a.local_id(a.resolve_type("T"))}, {t});
        auto constant = a.declare_other("C", K::Constant);
        (void)constant;
        fails<std::invalid_argument>([&]{ a.resolve_type("C"); });
        a.leave(m);
        snapshot = a.freeze();
        saved = snapshot->lookup_type(0, "::M::T");
        check(snapshot->arena().size() == 3 && snapshot->local_id(*saved) == a.local_id(t));
        check(std::get<StructSpec>(snapshot->at(*saved)).name == "M::T");
        fails<std::invalid_argument>([&]{ snapshot->at(foreign); });
        b.define_node(foreign, PrimitiveSpec{Kind::Int32});
        auto other = b.freeze();
        fails<std::invalid_argument>([&]{ other->at(p); });
        auto later = a.reserve_node();
        a.define_node(later, StringSpec{Kind::String8, 10});
        fails<std::invalid_argument>([&]{ snapshot->at(later); });
        check(a.freeze()->arena().size() == 4);
    }
    check(std::get<StructSpec>(snapshot->at(*saved)).members.size() == 1);
    ScopeArenaBuilder pending(al, sl, 4);
    auto f = pending.reserve_node();
    auto symbol = pending.forward("F", K::Structure, f);
    fails<std::logic_error>([&]{ pending.freeze(); });
    check(pending.begin_aggregate("F", K::Structure, f) == symbol);
    fails<std::logic_error>([&]{ pending.leave(symbol); });
    fails<std::logic_error>([&]{ pending.freeze(); });
    pending.define_node(f, StructSpec{"F", AggregateExt::Final, {}, {}});
    pending.leave(symbol);
    check(pending.freeze()->arena().size() == 1);
    ScopeArenaBuilder escaped(al, sl, 4);
    auto e = escaped.reserve_node();
    escaped.define_enumeration("_struct", e, EnumSpec{"struct", 32, Extensibility::Final, {{"A", 0}}}, {"A"});
    check(escaped.freeze()->local_id(escaped.resolve_type("_struct")) == 0);
    ScopeArenaBuilder collections(al, sl, 4);
    auto key = collections.reserve_node(), value = collections.reserve_node(), map = collections.reserve_node();
    collections.define_node(key, PrimitiveSpec{Kind::Int32});
    collections.define_node(value, StringSpec{Kind::String8, 16});
    const MapSpec mapping{collections.local_id(key), collections.local_id(value), 4};
    fails<std::invalid_argument>([&]{ collections.define_node(map, mapping, {value, key}); });
    fails<std::invalid_argument>([&]{ collections.define_node(map, mapping, {key, value, key}); });
    collections.define_node(map, mapping, {key, value});
    check(collections.freeze()->arena().graph().dependencies(collections.local_id(map)).size() == 2);
    // Source publication rejects a default label when the effective
    // Boolean domain is exhausted. Raw arena/import policy stays separate.
    for (const bool exhaustive : {false, true}) {
        ScopeArenaBuilder source(al, sl, 4);
        const auto disc = source.reserve_node(), un = source.reserve_node();
        source.define_node(disc, PrimitiveSpec{Kind::Boolean});
        const auto us = source.begin_aggregate("Choice", K::Union, un);
        const auto did = source.local_id(disc);
        UnionSpec choice{"Choice", AggregateExt::Final, did, {
            {1, "zero", did, {{std::uint64_t{0}}}},
            {2, "otherwise", did, {{}, true}}}};
        if (exhaustive) choice.branches.push_back({3, "one", did, {{std::uint64_t{1}}}});
        std::vector<SourceTypeRef> deps{disc,disc,disc};
        if (exhaustive) deps.push_back(disc);
        source.define_node(un, choice, deps);
        source.leave(us);
        if (exhaustive) fails<std::invalid_argument>([&]{ source.freeze(); });
        else check(source.freeze()->arena().select_union_branch(source.local_id(un),std::uint64_t{1})==1);
    }
    // Annotation symbols do not consume data arena nodes. Their handles
    // carry the same provenance guarantees as source type handles.
    static_assert(!std::is_default_constructible_v<SourceAnnotationRef>);
    {
        ScopeArenaBuilder source(al, sl, 4), foreign(al, sl, 4);
        const auto m = source.enter_module("M");
        const auto tag = source.declare_annotation("Tag");
        const auto foreign_m = foreign.enter_module("M");
        const auto foreign_tag = foreign.declare_annotation("Tag");
        check(source.qualified_annotation_name(tag)=="::M::Tag");
        check(source.qualified_annotation_name(source.resolve_annotation("tag"))=="::M::Tag");
        fails<std::invalid_argument>([&]{source.qualified_annotation_name(foreign_tag);});
        fails<std::invalid_argument>([&]{source.resolve_annotation("tag",AnnotationNameCase::Exact);});
        const auto p = source.reserve_node(), t = source.reserve_node();
        source.define_node(p,PrimitiveSpec{Kind::Int32});
        source.declare_type("Tag",K::Alias,t);
        source.define_node(t,AliasSpec{"M::Tag",source.local_id(p)},{p});
        check(source.local_id(source.resolve_type("Tag"))==source.local_id(t));
        source.leave(m); foreign.leave(foreign_m);
        const auto first=source.freeze();
        check(first->arena().size()==2);
        check(first->local_annotation_id(first->lookup_annotation(0,"::M::TAG"))==first->local_annotation_id(tag));
        check(first->qualified_annotation_name(tag)=="::M::Tag");
        check(first->local_id(first->lookup_type(0,"::M::Tag"))==source.local_id(t));
        fails<std::invalid_argument>([&]{first->local_annotation_id(foreign_tag);});
        check(foreign.freeze()->arena().size()==0);
        check(source.enter_module("M")==m);
        const auto later=source.declare_annotation("Later");
        source.leave(m);
        fails<std::invalid_argument>([&]{first->local_annotation_id(later);});
        fails<std::out_of_range>([&]{first->lookup_annotation(m,"Later");});
        check(source.freeze()->qualified_annotation_name(later)=="::M::Later");
    }
    check(source_model_name("::" + std::string(256, 'A')).size() == 256);
    fails<std::invalid_argument>([]{ source_model_name("::" + std::string(257, 'A')); });
    fails<std::invalid_argument>([]{ source_model_name("T"); });
}
