#include <dds/xtypes/detail/TypeArena.hpp>
#include <cstdlib>
#include <iostream>
using namespace dds::xtypes::detail;
void check(bool ok) { if (!ok) { std::cerr << "arena check failed\n"; std::exit(1); } }
template<class E, class F> void rejects(F f) { try { f(); } catch (const E&) { return; } check(false); }
int main() {
    static_assert(!std::is_move_constructible_v<TypeArenaBuilder>);
    static_assert(!std::is_copy_constructible_v<TypeArenaBuilder>);
    static_assert(!std::is_move_constructible_v<TypeGraphBuilder>);
    constexpr auto mut = AggregateExt::Mutable;
    TypeArenaBuilder b({{20, 30}, 200});
    const auto p = b.reserve_node(), root = b.reserve_node(), seq = b.reserve_node();
    const auto derived = b.reserve_node(), alias = b.reserve_node(), map = b.reserve_node();
    const auto str = b.reserve_node(), arr = b.reserve_node(), en = b.reserve_node(), mask = b.reserve_node();
    b.define_node(p, PrimitiveSpec{Kind::UInt32});
    StructSpec desc{"Node", mut, {}, {{0,"id",p,true,false,true},{1,"children",seq}}};
    b.define_node(root, desc);
    desc.members[0].name = "changed";
    b.define_node(seq, SequenceSpec{root, 0});
    b.define_node(derived, StructSpec{"Derived",mut,root,{{2,"text",str,false,true,false}}});
    b.define_node(alias, AliasSpec{"Key",p});
    b.define_node(map, MapSpec{alias,derived,16});
    b.define_node(str, StringSpec{Kind::String16, 64});
    b.define_node(arr, ArraySpec{map,{2,3}});
    b.define_node(en, EnumSpec{"E",32,Extensibility::Final,{{"A",0},{"B",1}}});
    b.define_node(mask, BitmaskSpec{"B",64,Extensibility::Appendable,{{"High",63}}});
    auto a = b.freeze();
    check(a->size()==10 && !a->graph().has_inline_cycle());
    auto cc = a->graph().components();
    check(cc.label[root]==cc.label[seq]);
    check(std::get<StructSpec>(a->at(root)).members[0].name=="id");
    check(std::get<MapSpec>(a->at(map)).key==alias);
    const auto extra=b.reserve_node();
    rejects<std::logic_error>([&]{ b.freeze(); });
    rejects<std::invalid_argument>([&]{ b.define_node(extra, PrimitiveSpec{Kind::Map}); });
    b.define_node(extra, PrimitiveSpec{Kind::Byte});
    check(a->size()==10 && b.freeze()->size()==11);
    auto invalid = [&](StructSpec s) {
        TypeArenaBuilder x({{2,8},32}); x.reserve_node(); x.reserve_node();
        x.define_node(0, PrimitiveSpec{Kind::UInt32});
        rejects<std::invalid_argument>([&]{ x.define_node(1, s); });
    };
    invalid({"X",mut,{},{{0x0FFFC000u,"m",0}}});
    invalid({"X",mut,{},{{0,"m",0,true,true,true}}});
    invalid({"X",mut,{},{{0,"m",0,true,false,false}}});
    invalid({"X",mut,{},{{0,"m",0},{0,"n",0}}});
    invalid({"X",mut,{},{{0,"m",0},{1,"m",0}}});
    invalid({"X",mut,0,{{0,"m",0,true,false,true}}});
    auto invalid_base = [&](AggregateExt ext, std::uint32_t id, const char* name) {
        TypeArenaBuilder x({{3,8},32}); for(int i=0;i<3;++i) x.reserve_node();
        x.define_node(0,PrimitiveSpec{Kind::UInt32});
        x.define_node(1,StructSpec{"Base",mut,{},{{0,"m",0}}});
        x.define_node(2,StructSpec{"Derived",ext,1,{{id,name,0}}});
        rejects<std::invalid_argument>([&]{ x.freeze(); });
    };
    invalid_base(mut,0,"n"); invalid_base(mut,1,"m"); invalid_base(AggregateExt::Final,1,"n");
    TypeArenaBuilder x({{1,1},10}); x.reserve_node();
    x.define_node(0,StructSpec{"Cycle",mut,{},{{0,"self",0}}});
    rejects<std::invalid_argument>([&]{ x.freeze(); });
    TypeArenaBuilder y({{1,1},10}); y.reserve_node(); y.define_node(0,AliasSpec{"Cycle",0});
    rejects<std::invalid_argument>([&]{ y.freeze(); });
    TypeArenaBuilder z({{1,0},0}); z.reserve_node(); z.define_node(0,PrimitiveSpec{Kind::Byte});
    rejects<std::length_error>([&]{ z.freeze(); });
    // Siblings may reuse IDs and names, but not those of an ancestor.
    TypeArenaBuilder forest({{5,8},100});
    for (int i=0;i<5;++i) forest.reserve_node();
    forest.define_node(0,PrimitiveSpec{Kind::Int32});
    forest.define_node(1,StructSpec{"Left",mut,4,{{1,"same",0}}});
    forest.define_node(2,StructSpec{"Right",mut,4,{{1,"same",0}}});
    forest.define_node(3,StructSpec{"Base",mut,{},{{0,"base",0}}});
    forest.define_node(4,AliasSpec{"BaseAlias",3});
    check(forest.freeze()->size()==5);
    for (bool collision : {false,true}) {
        constexpr NodeId depth=4000;
        TypeArenaBuilder chain({{depth+1,2*depth},6*depth+10});
        for (NodeId i=0;i<=depth;++i) chain.reserve_node();
        chain.define_node(0,PrimitiveSpec{Kind::Int32});
        for (NodeId i=1;i<=depth;++i) {
            const auto base=i==1?std::optional<NodeId>{}:std::optional<NodeId>{i-1};
            const auto member=collision && i==depth?1:i;
            chain.define_node(i,StructSpec{"S"+std::to_string(i),mut,base,
                                           {{member,"m"+std::to_string(i),0}}});
        }
        if (collision) rejects<std::invalid_argument>([&]{ chain.freeze(); });
        else check(chain.freeze()->size()==depth+1);
    }
    // Reject cycles that never traverse a structure, even if reachable
    // from a valid recursive structure. Preserve legal sequence recursion.
    {
        TypeArenaBuilder g({{1,1},32});
        g.reserve_node(); g.define_node(0,SequenceSpec{0,0});
        rejects<std::invalid_argument>([&]{ g.freeze(); });
    }
    {
        TypeArenaBuilder g({{2,2},32});
        g.reserve_node(); g.reserve_node();
        g.define_node(0,PrimitiveSpec{Kind::Int32});
        g.define_node(1,MapSpec{0,1,0});
        rejects<std::invalid_argument>([&]{ g.freeze(); });
    }
    {
        TypeArenaBuilder g({{2,2},32});
        g.reserve_node(); g.reserve_node();
        g.define_node(0,AliasSpec{"Bad",1});
        g.define_node(1,SequenceSpec{0,0});
        rejects<std::invalid_argument>([&]{ g.freeze(); });
    }
    {
        TypeArenaBuilder g({{4,5},64});
        for (int i=0;i<4;++i) g.reserve_node();
        g.define_node(0,StructSpec{"Node",mut,{},{{0,"children",1},{1,"bad",2}}});
        g.define_node(1,SequenceSpec{0,0});
        g.define_node(2,SequenceSpec{3,0});
        g.define_node(3,ArraySpec{2,{1}});
        rejects<std::invalid_argument>([&]{ g.freeze(); });
    }
    {
        TypeArenaBuilder g({{3,3},64});
        for (int i=0;i<3;++i) g.reserve_node();
        g.define_node(0,StructSpec{"Node",mut,{},{{0,"children",1}}});
        g.define_node(1,SequenceSpec{2,0});
        g.define_node(2,AliasSpec{"NodeAlias",0});
        check(g.freeze()->graph().components().count==1);
    }
    // Table 32 holder bounds, not arbitrary narrower bit-field limits.
    for (std::uint32_t bound = 1; bound <= 32; ++bound) {
        const std::int32_t lo = bound <= 8 ? -128 : bound <= 16 ? -32768 : INT32_MIN;
        const std::int32_t hi = bound <= 8 ? 127 : bound <= 16 ? 32767 : INT32_MAX;
        TypeArenaBuilder g({{1,0},8}); g.reserve_node();
        if (bound <= 16) {
            rejects<std::invalid_argument>([&]{ g.define_node(0,EnumSpec{"E",bound,Extensibility::Final,{{"A",lo-1}}}); });
            rejects<std::invalid_argument>([&]{ g.define_node(0,EnumSpec{"E",bound,Extensibility::Final,{{"A",hi+1}}}); });
        }
        g.define_node(0,EnumSpec{"E",bound,Extensibility::Final,{{"High",hi},{"Low",lo}}});
        auto e = g.freeze();
        check(default_literal_index(std::get<EnumSpec>(e->at(0)).literals)==0);
    }
    check(default_literal_index({{"A",9},{"B",-1,true}})==1);
    rejects<std::invalid_argument>([]{ default_literal_index({}); });
    check((ArraySpec{0,{2,3,4}}.array_extent())==24);
    rejects<std::overflow_error>([]{ ArraySpec{0,{0xffffffffu,0xffffffffu,2}}.array_extent(); });
    rejects<std::invalid_argument>([]{ ArraySpec{0,{0}}.array_extent(); });
    // Cumulative retained metadata budget; failed definitions do not charge.
    {
        TypeArenaBuilder g({{5,5},64,3,8});
        for (int i=0;i<5;++i) g.reserve_node();
        g.define_node(0,PrimitiveSpec{Kind::Int32});
        rejects<std::length_error>([&]{g.define_node(1,ArraySpec{0,{1,1,1,1}});});
        g.define_node(1,ArraySpec{0,{2,3}});
        rejects<std::length_error>([&]{g.define_node(2,EnumSpec{"E",8,Extensibility::Final,{{"A",0},{"B",1}}});});
        rejects<std::invalid_argument>([&]{g.define_node(2,EnumSpec{"E",8,Extensibility::Final,{{"A",128}}});});
        g.define_node(2,EnumSpec{"E",8,Extensibility::Final,{{"A",0}}});
        rejects<std::length_error>([&]{g.define_node(3,BitmaskSpec{"B",64,Extensibility::Final,{{"X",1}}});});
        rejects<std::length_error>([&]{g.define_node(3,AliasSpec{"1234567",0});});
        g.define_node(3,AliasSpec{"123456",0});
        rejects<std::length_error>([&]{g.define_node(4,AliasSpec{"X",0});});
        g.define_node(4,PrimitiveSpec{Kind::Byte});
        check(g.freeze()->size()==5 && g.freeze()->size()==5);
    }
    {
        TypeArenaBuilder g({{2,2},64,0,100});
        g.reserve_node(); g.reserve_node(); g.define_node(0,PrimitiveSpec{Kind::Int32});
        rejects<std::length_error>([&]{g.define_node(1,StructSpec{"S",mut,{},{{0,"m",0}}});});
        g.define_node(1,StructSpec{"S",mut,{}, {}});
        check(g.freeze()->size()==2);
    }
    {
        TypeArenaBuilder g({{2,1},32,1,0});
        g.reserve_node(); g.reserve_node();
        g.define_node(0,PrimitiveSpec{Kind::Int32});
        rejects<std::length_error>([&]{g.define_node(1,ArraySpec{0,std::vector<std::uint32_t>(50000,1)});});
        rejects<std::out_of_range>([&]{g.define_node(1,ArraySpec{2,{1}});});
        g.define_node(1,ArraySpec{0,{1}});
        check(g.freeze()->size()==2);
    }
}
