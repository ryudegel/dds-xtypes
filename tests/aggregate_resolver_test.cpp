// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/AggregateResolver.hpp>
#include <cstdlib>
#include <iostream>
using namespace dds::xtypes::detail;
void check(bool ok) { if (!ok) { std::cerr << "aggregate resolver check failed\n"; std::exit(1); } }
template<class E,class F> void rejects(F f) { try { f(); } catch(const E&) { return; } check(false); }
int main() {
    using P=UnionIdPolicy;
    using B=AnnotationSetting<bool>;
    using T=AnnotationSetting<TryConstruct>;
    using H=AnnotationSetting<std::string>;
    const AggregateAnnotations final_type{AggregateExt::Final,{}, {}};
    const AggregateAnnotations mutable_type{AggregateExt::Mutable,{}, {}};
    const DiscriminatorAnnotations keyed{B::bare(),T::bare()};
    for(auto policy:{P::SeparateDiscriminator,P::ReserveZero}) {
        TypeArenaBuilder b({{10,32},1000});
        for(int i=0;i<10;++i) b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});
        b.define_node(1,AliasSpec{"Disc",0});
        b.define_node(2,PrimitiveSpec{Kind::UInt32});
        UnionBranchDeclaration a{"a",0,{{std::int64_t{0}}}};
        UnionBranchDeclaration c{"c",0,{{std::int64_t{1}}},7};
        c.external=B::bare(); c.try_construct=T::bare();
        auto root=resolve_union(b,policy,"Root",1,{}, {a,c},final_type,keyed);
        check(root.ext==AggregateExt::Final && root.discriminator_key && root.discriminator_try_construct==TryConstruct::UseDefault);
        check(root.branches[0].id==(policy==P::ReserveZero?1u:0u));
        check(root.branches[1].id==7 && root.branches[1].external && !root.branches[1].must_understand && root.branches[1].try_construct==TryConstruct::UseDefault);
        b.define_node(3,root); b.define_node(4,AliasSpec{"RootAlias",3});
        UnionBranchDeclaration d{"d",0,{{std::int64_t{2}}}};
        rejects<std::invalid_argument>([&]{resolve_union(b,policy,"D",0,4,{d},mutable_type);});
        rejects<std::invalid_argument>([&]{resolve_union(b,policy,"D",0,4,{d},{},keyed);});
        rejects<std::invalid_argument>([&]{resolve_union(b,policy==P::ReserveZero?P::SeparateDiscriminator:P::ReserveZero,"D",0,4,{d});});
        rejects<std::length_error>([&]{resolve_union(b,policy,"D",0,4,{d},{},{},{},AggregateExt::Appendable,3);});
        auto collision=d; collision.id=7;
        rejects<std::invalid_argument>([&]{resolve_union(b,policy,"D",0,4,{collision});});
        auto child=resolve_union(b,policy,"Child",0,4,{d});
        check(child.ext==AggregateExt::Final && child.branches[0].id==8 && !child.discriminator_key);
        b.define_node(5,child);
        UnionBranchDeclaration e{"e",0,{{},true}};
        auto leaf=resolve_union(b,policy,"Leaf",1,5,{e});
        check(leaf.branches[0].id==9 && leaf.id_policy==policy);
        b.define_node(6,leaf);
        rejects<std::invalid_argument>([&]{resolve_union(b,policy,"Bad",0,6,{d});});
        StructMemberDeclaration m{};m.name="m";m.type=0;m.id=20;
        b.define_node(7,resolve_struct(b,"S",{}, {m},mutable_type));
        b.define_node(8,AliasSpec{"SRef",7});
        m.name="n";m.id.reset();
        auto st=resolve_struct(b,"D",8,{m});
        check(st.ext==AggregateExt::Mutable && st.members[0].id==21);
        rejects<std::invalid_argument>([&]{resolve_struct(b,"Bad",8,{m},final_type);});
        b.define_node(9,st);
        const auto arena=b.freeze();
        check(arena->union_branch_count(6)==4 && arena->union_discriminator_is_key(6));
        check(arena->union_branch_at(6,2).id==8 && arena->union_branch_at(6,3).id==9);
        check(arena->select_union_branch(6,std::int64_t{0})==0 && arena->select_union_branch(6,std::int64_t{2})==2 && arena->select_union_branch(6,std::int64_t{42})==3);
    }
    {
        TypeArenaBuilder b({{5,8},100}); for(int i=0;i<5;++i)b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});
        b.define_node(1,AliasSpec{"CycleA",2}); b.define_node(2,AliasSpec{"CycleB",1});
        UnionBranchDeclaration branch{"color",0,{{std::int64_t{0}}}};
        branch.hashid=H::bare();
        auto u=resolve_union(b,P::ReserveZero,"Hash",0,{}, {branch});
        check(u.branches[0].id==hash_member_id("color"));
        // Union 소스 allocator는 discriminator 정책 안에서 명시·hash ID 충돌을 검사한다.
        UnionBranchDeclaration explicit_hash_collision{"other",0,{{std::int64_t{1}}}};
        explicit_hash_collision.id=hash_member_id("color");
        rejects<std::invalid_argument>([&]{
            resolve_union(b,P::ReserveZero,"Collision",0,{}, {explicit_hash_collision,branch});
        });
        rejects<std::invalid_argument>([&]{resolve_union(b,P::ReserveZero,"Cycle",0,1,{branch});});
        rejects<std::invalid_argument>([&]{resolve_union(b,P::ReserveZero,"Wrong",0,0,{branch});});
        rejects<std::logic_error>([&]{resolve_union(b,P::ReserveZero,"Forward",0,3,{branch});});
        rejects<std::out_of_range>([&]{resolve_union(b,P::ReserveZero,"Unknown",0,99,{branch});});
        rejects<std::invalid_argument>([&]{resolve_union(b,P::ReserveZero,"Empty",0,{},{});});
        branch.id=0; branch.hashid={};
        rejects<std::invalid_argument>([&]{resolve_union(b,P::ReserveZero,"Zero",0,{}, {branch});});
        u.branches[0].id=0;
        rejects<std::invalid_argument>([&]{b.define_node(3,u);});
        u.branches[0].id=1;u.id_policy=static_cast<P>(99);
        rejects<std::invalid_argument>([&]{b.define_node(3,u);});
    }
    // Direct/imported descriptors cannot bypass policy checks at freeze.
    {
        TypeArenaBuilder b({{3,6},100});for(int i=0;i<3;++i)b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});
        UnionBranchDeclaration a{"a",0,{{std::int64_t{0}}}};
        UnionBranchDeclaration d{"d",0,{{std::int64_t{1}}}};
        b.define_node(1,resolve_union(b,P::ReserveZero,"B",0,{}, {a}));
        auto child=resolve_union(b,P::ReserveZero,"D",0,1,{d});
        child.id_policy=P::SeparateDiscriminator;b.define_node(2,child);
        rejects<std::invalid_argument>([&]{b.freeze();});
    }
    // Existing freeze remains responsible for cross-branch case and domain validation.
    for(bool wrong_domain:{false,true}) {
        TypeArenaBuilder b({{4,8},100});for(int i=0;i<4;++i)b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});b.define_node(1,PrimitiveSpec{Kind::UInt32});
        b.define_node(2,resolve_union(b,P::ReserveZero,"B",0,{},{{"a",0,{{std::int64_t{0}}}}}));
        b.define_node(3,resolve_union(b,P::ReserveZero,"D",wrong_domain?1u:0u,2,{{"d",0,{{std::int64_t{0}}}}}));
        rejects<std::invalid_argument>([&]{b.freeze();});
    }
    std::cout<<"aggregate_resolver_test: PASS\n";
}
