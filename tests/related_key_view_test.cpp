// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/RelatedKeyView.hpp>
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
    using K=RelatedKeyKind;
    constexpr auto ext=AggregateExt::Final;
    TypeArenaBuilder b({{32,64},5000});
    auto p=add(b,PrimitiveSpec{Kind::Int32});
    auto base=add(b,StructSpec{"Base",ext,{},{{5,"key",p,true,false,true},{2,"value",p}}});
    auto derived=add(b,StructSpec{"Derived",ext,base,{{1,"extra",p}}});
    auto alias=add(b,AliasSpec{"Alias",derived});
    auto plain=add(b,StructSpec{"Plain",ext,{},{{1,"x",p,false,true},{2,"hidden",p,false,false,false,false,TryConstruct::Discard,true}}});
    auto pd=add(b,StructSpec{"PlainDerived",ext,plain,{{3,"y",p}}});
    auto empty=add(b,StructSpec{"Empty",ext,{}, {}});
    auto u=add(b,UnionSpec{"U",ext,p,{{1,"a",p,{{std::int64_t{1}}}}},true});
    auto ud=add(b,UnionSpec{"UD",ext,p,{{2,"b",p,{{std::int64_t{2}}}}},false,false,AutoId::Sequential,TryConstruct::Discard,u});
    auto un=add(b,UnionSpec{"UN",ext,p,{{1,"a",p,{{std::int64_t{1}}}}}});
    auto ba=add(b,AliasSpec{"BaseAlias",base});
    auto baa=add(b,AliasSpec{"BaseAlias2",ba});
    auto ad=add(b,StructSpec{"AliasDerived",ext,baa,{{1,"extra",p}}});
    auto pa=add(b,AliasSpec{"PlainAlias",plain});
    auto apd=add(b,StructSpec{"AliasPlainDerived",ext,pa,{{3,"y",p}}});
    auto a=b.freeze();
    // Arena accepts aliased base structures; both related views must do so too.
    RelatedKeyView ah(a,ad,K::Holder,11), ae(a,ad,K::Erased,11);
    check(ah.original_has_key() && ah.struct_member_count()==1);
    check(ah.struct_member_owner(0)==base && ah.struct_member_at(0).id==5);
    check(ae.struct_member_count()==3 && ae.struct_member_owner(0)==base);
    check(ae.struct_member_owner(2)==ad && !ae.struct_member_is_key(0));
    rejects<std::length_error>([&]{RelatedKeyView bad(a,ad,K::Holder,10);});
    RelatedKeyView aph(a,apd,K::Holder);
    check(!aph.original_has_key() && aph.struct_member_count()==3);
    check(aph.struct_member_owner(0)==plain && aph.struct_member_owner(2)==apd);
    for (std::size_t i=0;i<3;++i) check(aph.struct_member_is_key(i));
    RelatedKeyView holder(a,alias,K::Holder), erased(a,alias,K::Erased);
    check(holder.root()==derived && holder.arena()==a && holder.original_has_key());
    check(holder.struct_member_count()==1 && holder.struct_member_is_key(0));
    check(holder.struct_member_owner(0)==base && holder.struct_member_at(0).id==5);
    check(erased.struct_member_count()==3 && erased.struct_member_at(0).id==5);
    check(erased.struct_member_at(1).id==2 && erased.struct_member_at(2).id==1);
    check(erased.struct_member_at(0).key && !erased.struct_member_is_key(0));
    check(erased.struct_member_is_must_understand(0));
    check(!erased.struct_member_is_must_understand(1));
    check(erased.struct_member_owner(2)==derived);
    RelatedKeyView implicit(a,pd,K::Holder);
    check(!implicit.original_has_key() && implicit.struct_member_count()==3);
    for (std::size_t i=0;i<3;++i) {
        check(implicit.struct_member_is_key(i));
        check(implicit.struct_member_is_must_understand(i));
    }
    check(!implicit.struct_member_at(0).must_understand);
    // A hypothetical semantic view is not a validated serialized key path.
    check(implicit.struct_member_at(0).optional && implicit.struct_member_at(1).non_serialized);
    check(RelatedKeyView(a,empty,K::Holder).struct_member_count()==0);
    RelatedKeyView uh(a,ud,K::Holder), ue(a,ud,K::Erased), unkeyed(a,un,K::Holder);
    check(uh.is_union() && uh.original_has_key() && uh.discriminator_is_key());
    check(uh.discriminator_type()==p && uh.union_branch_count()==0);
    check(ue.original_has_key() && !ue.discriminator_is_key() && ue.union_branch_count()==2);
    check(ue.union_branch_at(0).id==1 && ue.union_branch_at(1).id==2);
    check(!unkeyed.discriminator_is_key() && unkeyed.union_branch_count()==1);
    rejects<std::out_of_range>([&]{uh.union_branch_at(0);});
    rejects<std::out_of_range>([&]{holder.struct_member_is_key(1);});
    rejects<std::invalid_argument>([&]{holder.union_branch_count();});
    rejects<std::invalid_argument>([&]{uh.struct_member_count();});
    rejects<std::invalid_argument>([&]{RelatedKeyView bad(a,p,K::Holder);});
    rejects<std::invalid_argument>([&]{RelatedKeyView bad({},p,K::Holder);});
    rejects<std::invalid_argument>([&]{RelatedKeyView bad(a,alias,static_cast<K>(99));});
    rejects<std::out_of_range>([&]{RelatedKeyView bad(a,999,K::Holder);});
    rejects<std::length_error>([&]{RelatedKeyView bad(a,alias,K::Holder,9);});
    check(RelatedKeyView(a,alias,K::Holder,10).struct_member_count()==1);
    static_assert(!std::is_copy_assignable<RelatedKeyView>::value, "view assignment can break provenance");
    const auto copy=holder;
    a.reset();
    check(holder.struct_member_at(0).name=="key" && ue.union_branch_at(1).name=="b");
    check(copy.struct_member_at(0).id==5 && copy.arena()==holder.arena());
}
