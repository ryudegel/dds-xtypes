// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/TypeArena.hpp>
#include <cstdlib>
#include <type_traits>
using namespace dds::xtypes::detail;
static void check(bool ok) { if (!ok) std::abort(); }
template<class E,class F> static void rejects(F f) {
    try { f(); } catch (const E&) { return; }
    std::abort();
}
static NodeId add(TypeArenaBuilder& b, TypeSpec spec) {
    const auto id=b.reserve_node(); b.define_node(id,std::move(spec)); return id;
}
static TypeArena::Ref single(TypeSpec spec) {
    TypeArenaBuilder b({{16,32},1000}); add(b,std::move(spec)); return b.freeze();
}
static void invalid(TypeSpec spec) {
    rejects<std::invalid_argument>([&]{single(spec);});
}
static void map_key(TypeSpec spec, bool allowed) {
    TypeArenaBuilder b({{8,16},100});
    const auto key=add(b,std::move(spec));
    const auto alias=add(b,AliasSpec{"Key",key});
    const auto val=add(b,PrimitiveSpec{Kind::Int32});
    const auto map=add(b,MapSpec{alias,val,32});
    if (allowed) {
        const auto arena=b.freeze();
        const auto& desc=std::get<MapSpec>(arena->at(map));
        check(desc.key==alias && desc.element==val && desc.bound==32);
        check(arena->resolve_alias(desc.key)==key);
    } else rejects<std::invalid_argument>([&]{b.freeze();});
}
int main() {
    static_assert(std::is_const_v<TypeArena::Ref::element_type>);
    static_assert(!std::is_copy_assignable_v<TypeArena>);
    static_assert(static_cast<unsigned>(Kind::Int8)==0x0c);
    static_assert(static_cast<unsigned>(Kind::UInt8)==0x0d);
    for (unsigned i=0;i<256;++i) {
        const auto kind=static_cast<Kind>(i);
        if ((i>=1 && i<=13) || i==16 || i==17) {
            auto arena=single(PrimitiveSpec{kind});
            check(std::get<PrimitiveSpec>(arena->at(0)).kind==kind);
            check(arena->graph().dependencies(0).empty());
            map_key(PrimitiveSpec{kind},(i>=3 && i<=8)||i==12||i==13);
        } else invalid(PrimitiveSpec{kind});
    }
    invalid(StringSpec{Kind::Byte,0});
    rejects<std::invalid_argument>([]{StringSpec{Kind::Byte,0}.element_kind();});
    TypeArena::Ref arena;
    NodeId narrow=0,wide=0,seq=0,arr=0,huge=0,alias=0,first=0,base=0,map=0,en=0,mask=0,empty=0;
    {
        TypeArenaBuilder b({{32,64},2000});
        narrow=add(b,StringSpec{Kind::String8,0}); wide=add(b,StringSpec{Kind::String16,256});
        seq=add(b,SequenceSpec{wide,65536});
        std::vector<std::uint32_t> dimensions{3,4,5};
        arr=add(b,ArraySpec{seq,dimensions}); dimensions[0]=0;
        huge=add(b,ArraySpec{seq,{0xffffffffu,0xffffffffu,2}});
        base=add(b,PrimitiveSpec{Kind::UInt64});
        first=add(b,AliasSpec{"A",base}); alias=add(b,AliasSpec{"B",first});
        map=add(b,MapSpec{alias,seq,32});
        std::vector<EnumLiteral> literals{{"ONE",1},{"NEG",-2,true},{"ZERO",0}};
        en=add(b,EnumSpec{"E",32,Extensibility::Appendable,literals}); literals[0].value=9;
        std::vector<BitFlag> flags{{"HIGH",63},{"LOW",0},{"MID",17}};
        mask=add(b,BitmaskSpec{"M",64,Extensibility::Final,flags}); flags[0].position=1;
        empty=add(b,BitmaskSpec{"Empty",1,Extensibility::Appendable,{}});
        const auto unbounded=add(b,SequenceSpec{wide,0});
        const auto unbounded_map=add(b,MapSpec{wide,seq,0});
        arena=b.freeze();
        check(std::get<SequenceSpec>(arena->at(unbounded)).bound==0);
        check(std::get<MapSpec>(arena->at(unbounded_map)).bound==0);
        add(b,PrimitiveSpec{Kind::Byte}); check(b.freeze()->size()==arena->size()+1);
    }
    const auto& ns=std::get<StringSpec>(arena->at(narrow));
    const auto& ws=std::get<StringSpec>(arena->at(wide));
    check(ns.kind==Kind::String8 && ns.bound==0 && ns.element_kind()==Kind::Char8);
    check(ws.kind==Kind::String16 && ws.bound==256 && ws.element_kind()==Kind::Char16);
    check(arena->graph().dependencies(narrow).empty() && arena->graph().dependencies(wide).empty());
    const auto& sequence=std::get<SequenceSpec>(arena->at(seq));
    check(sequence.element==wide && sequence.bound==65536);
    const auto& array=std::get<ArraySpec>(arena->at(arr));
    check(array.element==seq && array.dimensions==std::vector<std::uint32_t>({3,4,5}) && array.array_extent()==60);
    rejects<std::overflow_error>([&]{std::get<ArraySpec>(arena->at(huge)).array_extent();});
    rejects<std::bad_variant_access>([&]{std::get<ArraySpec>(arena->at(seq)).array_extent();});
    const auto& aliased=std::get<AliasSpec>(arena->at(alias));
    check(aliased.name=="B" && aliased.base==first && arena->resolve_alias(alias,3)==base);
    check(arena->resolve_alias(base,1)==base);
    rejects<std::length_error>([&]{arena->resolve_alias(alias,2);});
    rejects<std::length_error>([&]{arena->resolve_alias(base,0);});
    rejects<std::out_of_range>([&]{arena->resolve_alias((std::numeric_limits<NodeId>::max)());});
    const auto& mapping=std::get<MapSpec>(arena->at(map));
    check(mapping.key==alias && mapping.element==seq && mapping.bound==32);
    const auto& enumeration=std::get<EnumSpec>(arena->at(en));
    check(enumeration.name=="E" && enumeration.bound==32 && enumeration.ext==Extensibility::Appendable);
    check(enumeration.literals.size()==3 && enumeration.literals[0].name=="ONE" && enumeration.literals[0].value==1);
    check(enumeration.literals[1].name=="NEG" && enumeration.literals[1].value==-2 && enumeration.literals[1].is_default);
    check(enumeration.literals[2].name=="ZERO" && enumeration.literals[2].value==0);
    check(default_literal_index(enumeration.literals)==1);
    const auto& bitmask=std::get<BitmaskSpec>(arena->at(mask));
    check(bitmask.name=="M" && bitmask.bound==64 && bitmask.ext==Extensibility::Final);
    check(bitmask.flags.size()==3 && bitmask.flags[0].name=="HIGH" && bitmask.flags[0].position==63);
    check(bitmask.flags[1].name=="LOW" && bitmask.flags[1].position==0 && bitmask.flags[2].name=="MID" && bitmask.flags[2].position==17);
    check(std::get<BitmaskSpec>(arena->at(empty)).flags.empty());
    map_key(ns,true); map_key(ws,true); map_key(enumeration,false); map_key(bitmask,false);
    { TypeArenaBuilder b({{8,16},100}); const auto p=add(b,PrimitiveSpec{Kind::Int32});
      const auto s=add(b,SequenceSpec{p,0}); const auto a=add(b,AliasSpec{"Bad",s});
      add(b,MapSpec{a,s,0}); rejects<std::invalid_argument>([&]{b.freeze();}); }
    constexpr auto fin=Extensibility::Final;
    check(std::get<EnumSpec>(single(EnumSpec{"E",1,fin,{{"A",0}}})->at(0)).bound==1);
    for (const auto bound:{0u,33u}) invalid(EnumSpec{"E",bound,fin,{{"A",0}}});
    invalid(EnumSpec{"",32,fin,{{"A",0}}});
    for (const std::vector<EnumLiteral>& bad:std::vector<std::vector<EnumLiteral>>{{},{{"A",1},{"A",2}},{{"A",1},{"B",1}},{{"A",1,true},{"B",2,true}},{{"",1}}})
        invalid(EnumSpec{"E",32,fin,bad});
    for (const auto bound:{0u,65u}) invalid(BitmaskSpec{"M",bound,fin,{}});
    for (const std::vector<BitFlag>& bad:std::vector<std::vector<BitFlag>>{{{"X",64}},{{"X",1},{"Y",1}},{{"X",1},{"X",2}}})
        invalid(BitmaskSpec{"M",64,fin,bad});
    invalid(BitmaskSpec{"M",64,static_cast<Extensibility>(9),{}});
    invalid(AliasSpec{"",0}); invalid(ArraySpec{0,{}}); invalid(ArraySpec{0,{1,0}});
    rejects<std::out_of_range>([]{single(SequenceSpec{1,0});});
    rejects<std::out_of_range>([]{single(AliasSpec{"A",1});});
    rejects<std::out_of_range>([]{single(ArraySpec{1,{1}});});
    rejects<std::out_of_range>([]{single(MapSpec{1,0,0});});
    rejects<std::out_of_range>([]{single(MapSpec{0,1,0});});
    invalid(AliasSpec{"Cycle",0});
}
