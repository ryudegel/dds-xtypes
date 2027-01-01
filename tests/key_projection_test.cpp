// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/TypeArena.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
namespace {
void check(bool ok) { if (!ok) std::abort(); }
template<class E,class F> void rejects(F f) {
    try { f(); } catch (const E&) { return; }
    std::abort();
}
NodeId add(TypeArenaBuilder& b, TypeSpec spec) {
    auto id=b.reserve_node(); b.define_node(id,std::move(spec)); return id;
}
}
int main() {
    using K=KeyProjectionStatus;
    constexpr auto ext=AggregateExt::Final;
    TypeArenaBuilder b({{40,80},5000});
    auto p=add(b,PrimitiveSpec{Kind::Int32});
    auto empty=add(b,StructSpec{"Empty",ext,{}, {}});
    auto hidden=add(b,StructSpec{"Hidden",ext,{},{{1,"ignored",p,false,false,false,false,TryConstruct::Discard,true}}});
    auto alias=add(b,AliasSpec{"EmptyAlias",empty});
    auto nested=add(b,StructSpec{"Nested",ext,{},{{1,"a",alias},{2,"b",hidden}}});
    auto arr=add(b,ArraySpec{nested,{UINT32_MAX,UINT32_MAX}});
    auto seq=add(b,SequenceSpec{empty,0});
    auto keyed=add(b,StructSpec{"KeyEmpty",ext,{},{{1,"k",arr,true,false,true},{2,"other",p}}});
    auto inherited=add(b,StructSpec{"Derived",ext,keyed,{{3,"other2",p}}});
    auto inherited_alias=add(b,AliasSpec{"DerivedAlias",inherited});
    auto outer=add(b,StructSpec{"Outer",ext,{},{{1,"k",inherited_alias,true,false,true}}});
    auto seqkey=add(b,StructSpec{"SeqKey",ext,{},{{1,"k",seq,true,false,true}}});
    auto plain=add(b,StructSpec{"Plain",ext,{},{{1,"x",p}}});
    auto plainkey=add(b,StructSpec{"PlainKey",ext,{},{{1,"k",plain,true,false,true}}});
    auto u=add(b,UnionSpec{"U",ext,p,{{1,"v",empty,{{std::int64_t{1}}}}}});
    auto uk=add(b,UnionSpec{"UK",ext,p,{{1,"v",empty,{{std::int64_t{1}}}}},true});
    auto ud=add(b,UnionSpec{"UD",ext,p,{{2,"w",empty,{{std::int64_t{2}}}}},false,false,AutoId::Sequential,TryConstruct::Discard,uk});
    auto unionkey=add(b,StructSpec{"UnionKey",ext,{},{{1,"k",u,true,false,true}}});
    auto mixed=add(b,StructSpec{"Mixed",ext,{},{{1,"k",empty,true,false,true},{2,"v",p,true,false,true}}});
    // A graph cycle through an external reference has no scalar contribution.
    // This diagnostic deliberately does not assert finite value constructibility.
    auto cycle=b.reserve_node();
    b.define_node(cycle,StructSpec{"Cycle",ext,{},{{1,"self",cycle,false,false,false,true}}});
    auto cyclekey=add(b,StructSpec{"CycleKey",ext,{},{{1,"k",cycle,true,false,true}}});
    auto a=b.freeze();
    for (auto id:{empty,hidden,nested,plain,u,cycle}) check(a->key_projection_status(id)==K::NoKey);
    for (auto id:{keyed,inherited,inherited_alias,outer,cyclekey}) check(a->key_projection_status(id)==K::EmptyProjection);
    for (auto id:{seqkey,plainkey,uk,ud,unionkey,mixed}) check(a->key_projection_status(id)==K::ValueProjection);
    rejects<std::invalid_argument>([&]{a->key_projection_status(p);});
    rejects<std::invalid_argument>([&]{a->key_projection_status(arr);});
    rejects<std::out_of_range>([&]{a->key_projection_status(999);});
    rejects<std::length_error>([&]{a->key_projection_status(inherited_alias,1);});
    rejects<std::length_error>([&]{a->key_projection_status(keyed,2);});
    check(a->key_projection_status(empty,1)==K::NoKey);
    check(a->key_projection_status(uk,1)==K::ValueProjection);
    check(a->key_projection_status(keyed,100)==K::EmptyProjection);
    // Later builder mutations do not modify the stored key designation cache.
    auto later=add(b,StructSpec{"Later",ext,{},{{1,"k",p,true,false,true}}});
    check(b.freeze()->key_projection_status(later)==K::ValueProjection);
    rejects<std::out_of_range>([&]{a->key_projection_status(later);});
    check(a->key_projection_status(keyed)==K::EmptyProjection);
}
