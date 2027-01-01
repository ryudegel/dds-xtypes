// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/ScopedAggregateResolver.hpp>
#include <dds/xtypes/detail/BuiltinDetails.hpp>
#include <cstdlib>
#include <iostream>
using namespace dds::xtypes::detail;
static void check(bool ok) { if (!ok) std::abort(); }
template<class F> static void rejects(F f) {
    try { f(); } catch (const std::invalid_argument&) { return; }
    std::abort();
}
static void verbatim() {
    VerbatimText a{"text","Java",VerbatimPlacement::BeginFile};
    check(a.applies_to("java") && a.applies_to("JAVA") && !a.applies_to("JavaScript"));
    a.language="c++"; check(a.applies_to("C++") && !a.applies_to("C"));
    a.language="*"; check(a.applies_to("any"));
}
static void key_projection() {
    for (unsigned mode=0;mode<5;++mode) {
        TypeArenaBuilder b({{4,8},100});
        for (int i=0;i<4;++i) b.reserve_node();
        b.define_node(0,PrimitiveSpec{Kind::Int32});
        b.define_node(1,StructSpec{"Inner",AggregateExt::Final,{},
            {{0,"id",0,mode==1,false,mode==1},{1,"opt",0,false,true,false,false,TryConstruct::Discard,mode==2}}});
        if (mode==3) b.define_node(2,StructSpec{"Derived",AggregateExt::Final,1,{{2,"extra",0}}});
        else if (mode==4) b.define_node(2,UnionSpec{"U",AggregateExt::Final,0,{{0,"inner",1,{{std::int64_t{0}}}}}});
        else b.define_node(2,AliasSpec{"A",1});
        b.define_node(3,StructSpec{"Outer",AggregateExt::Final,{},{{0,"key",2,true,false,true}}});
        if (mode==1 || mode==2) check(b.freeze()->size()==4);
        else rejects([&]{b.freeze();});
    }
}
static void union_flags() {
    TypeArenaBuilder b({{2,4},100}); b.reserve_node(); b.reserve_node();
    b.define_node(0,PrimitiveSpec{Kind::Int32});
    UnionSpec u{"U",AggregateExt::Final,0,{{1,"v",0,{{std::int64_t{0}}}}}};
    u.branches[0].must_understand=true; rejects([&]{b.define_node(1,u);});
    u.branches[0].must_understand=false;
    u.discriminator_try_construct=TryConstruct::Trim; rejects([&]{b.define_node(1,u);});
    DiscriminatorAnnotations d{}; d.try_construct=AnnotationSetting<TryConstruct>::explicit_value(TryConstruct::Trim);
    rejects([&]{resolve_union(b,UnionIdPolicy::ReserveZero,"U",0,{},{{"v",0,{{std::int64_t{0}}}}},{},d);});
    u.discriminator_try_construct=TryConstruct::UseDefault; b.define_node(1,u);
    check(b.freeze()->select_union_branch(1,std::int64_t{0})==0);
}
static void union_name() {
    for (const auto* name:{"Discriminator","DISCRIMINATOR"}) {
        rejects([&]{assign_union_branch_ids(UnionIdPolicy::ReserveZero,AutoId::Sequential,{},{{name,{},{}}});});
        ScopeArenaBuilder b({{2,4},100},{8,100,32,16},4);
        auto p=b.reserve_node(), u=b.reserve_node(); b.define_node(p,PrimitiveSpec{Kind::Int32});
        const auto scope=b.begin_aggregate("U",ScopeSymbolKind::Union,u);
        UnionSpec spec{"U",AggregateExt::Final,b.local_id(p),{{1,name,b.local_id(p),{{std::int64_t{0}}}}}};
        rejects([&]{b.define_node(u,spec,{p,p});});
        spec.branches[0].name="other"; b.define_node(u,spec,{p,p}); b.leave(scope);
        check(b.freeze()->arena().size()==2);
    }
}
static void external_recursive() {
    using K=ScopeSymbolKind;
    ScopeArenaBuilder b({{5,8},200},{16,200,32,16},4);
    auto a=b.reserve_node(), other=b.reserve_node(), unknown=b.reserve_node();
    auto p=b.reserve_node(), u=b.reserve_node(); b.define_node(p,PrimitiveSpec{Kind::Int32});
    b.forward("B",K::Structure,other);
    auto s=b.begin_aggregate("A",K::Structure,a);
    rejects([&]{b.define_node(a,StructSpec{"A",AggregateExt::Final,{},{{0,"bad",b.local_id(a)}}},{a});});
    rejects([&]{b.define_node(a,StructSpec{"A",AggregateExt::Final,{},{{0,"bad",b.local_id(unknown),false,false,false,true}}},{unknown});});
    b.define_node(a,StructSpec{"A",AggregateExt::Final,{},{{0,"self",b.local_id(a),false,false,false,true},{1,"b",b.local_id(other),false,false,false,true}}},{a,other}); b.leave(s);
    s=b.begin_aggregate("B",K::Structure,other);
    b.define_node(other,StructSpec{"B",AggregateExt::Final,{},{{0,"a",b.local_id(a),false,false,false,true}}},{a}); b.leave(s);
    b.define_node(unknown,PrimitiveSpec{Kind::Byte});
    s=b.begin_aggregate("U",K::Union,u);
    b.define_node(u,UnionSpec{"U",AggregateExt::Final,b.local_id(p),{{1,"self",b.local_id(u),{{std::int64_t{0}}},true}}},{p,u}); b.leave(s);
    check(b.freeze()->arena().size()==5);
}
int main(int argc,char** argv) {
    const std::string_view selected=argc>1?argv[1]:"all";
    if (selected=="all" || selected=="01") verbatim();
    if (selected=="all" || selected=="03") key_projection();
    if (selected=="all" || selected=="06") union_flags();
    if (selected=="all" || selected=="11") union_name();
    if (selected=="all" || selected=="04") external_recursive();
    std::cout<<"review_r032_test: PASS\n";
}
