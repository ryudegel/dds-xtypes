#include <dds/xtypes/detail/TypeArena.hpp>
#include <dds/xtypes/detail/TypeNode.hpp>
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
template<class Old> static void invalid_pair(Old old, TypeSpec spec) {
    rejects<std::invalid_argument>(old);
    rejects<std::invalid_argument>([&]{single(spec);});
}
static void map_key_parity(TypeNode::Ref key, TypeSpec spec, bool allowed) {
    TypeArenaBuilder b({{8,16},100});
    const auto k=add(b,std::move(spec));
    const auto alias=add(b,AliasSpec{"Key",k});
    const auto val=add(b,PrimitiveSpec{Kind::Int32});
    const auto map=add(b,MapSpec{alias,val,32});
    auto old_key=TypeNode::alias("Key",std::move(key));
    auto old_val=TypeNode::primitive(Kind::Int32);
    if (allowed) {
        const auto old=TypeNode::map(old_key,old_val,32);
        const auto arena=b.freeze();
        const auto& desc=std::get<MapSpec>(arena->at(map));
        check(desc.key==alias && desc.element==val && desc.bound==old->bounds().at(0));
        check(arena->resolve_alias(desc.key)==k);
    } else {
        rejects<std::invalid_argument>([&]{TypeNode::map(old_key,old_val);});
        // Arena checks keys at freeze after all dependencies are defined.
        rejects<std::invalid_argument>([&]{b.freeze();});
    }
}
int main() {
    static_assert(std::is_const_v<TypeArena::Ref::element_type>);
    static_assert(static_cast<unsigned>(Kind::Int8)==0x0c);
    static_assert(static_cast<unsigned>(Kind::UInt8)==0x0d);
    for (unsigned i=0;i<256;++i) {
        const auto kind=static_cast<Kind>(i);
        if ((i>=1 && i<=13) || i==16 || i==17) {
            auto old=TypeNode::primitive(kind); auto arena=single(PrimitiveSpec{kind});
            check(std::get<PrimitiveSpec>(arena->at(0)).kind==old->kind());
            check(arena->graph().dependencies(0).empty());
            map_key_parity(old,PrimitiveSpec{kind},(i>=3 && i<=8)||i==12||i==13);
        } else invalid_pair([&]{TypeNode::primitive(kind);},PrimitiveSpec{kind});
    }
    invalid_pair([]{TypeNode::string(Kind::Byte);},StringSpec{Kind::Byte,0});
    rejects<std::invalid_argument>([]{StringSpec{Kind::Byte,0}.element_kind();});
    TypeArena::Ref arena;
    NodeId narrow=0,wide=0,seq=0,arr=0,huge=0,alias=0,base=0,map=0,en=0,mask=0,empty=0;
    auto old_narrow=TypeNode::string(Kind::String8);
    auto old_wide=TypeNode::string(Kind::String16,256);
    auto old_seq=TypeNode::sequence(old_wide,65536);
    std::vector<std::uint32_t> dimensions{3,4,5};
    auto old_array=TypeNode::array(old_seq,dimensions);
    auto old_huge=TypeNode::array(old_seq,{0xffffffffu,0xffffffffu,2});
    auto old_base=TypeNode::primitive(Kind::UInt64);
    auto old_alias=TypeNode::alias("B",TypeNode::alias("A",old_base));
    auto old_map=TypeNode::map(old_alias,old_seq,32);
    std::vector<EnumLiteral> literals{{"ONE",1},{"NEG",-2,true},{"ZERO",0}};
    auto old_enum=TypeNode::enumeration("E",32,Extensibility::Appendable,literals);
    std::vector<BitFlag> flags{{"HIGH",63},{"LOW",0},{"MID",17}};
    auto old_mask=TypeNode::bitmask("M",64,Extensibility::Final,flags);
    {
        TypeArenaBuilder b({{32,64},2000});
        narrow=add(b,StringSpec{Kind::String8,0}); wide=add(b,StringSpec{Kind::String16,256});
        seq=add(b,SequenceSpec{wide,65536}); arr=add(b,ArraySpec{seq,dimensions});
        huge=add(b,ArraySpec{seq,{0xffffffffu,0xffffffffu,2}});
        base=add(b,PrimitiveSpec{Kind::UInt64});
        alias=add(b,AliasSpec{"B",add(b,AliasSpec{"A",base})});
        map=add(b,MapSpec{alias,seq,32});
        en=add(b,EnumSpec{"E",32,Extensibility::Appendable,literals});
        mask=add(b,BitmaskSpec{"M",64,Extensibility::Final,flags});
        empty=add(b,BitmaskSpec{"Empty",1,Extensibility::Appendable,{}});
        const auto unbounded=add(b,SequenceSpec{wide,0});
        const auto unbounded_map=add(b,MapSpec{wide,seq,0});
        dimensions[0]=0; literals[0].value=9; flags[0].position=1;
        arena=b.freeze();
        check(std::get<SequenceSpec>(arena->at(unbounded)).bound==TypeNode::sequence(old_wide)->bounds().at(0));
        check(std::get<MapSpec>(arena->at(unbounded_map)).bound==TypeNode::map(old_wide,old_seq)->bounds().at(0));
    }
    for (const auto id:{narrow,wide}) {
        const auto& desc=std::get<StringSpec>(arena->at(id));
        const auto old=id==narrow?old_narrow:old_wide;
        check(desc.kind==old->kind() && desc.bound==old->bounds().at(0));
        check(desc.element_kind()==old->element()->kind() && arena->graph().dependencies(id).empty());
    }
    const auto& sequence=std::get<SequenceSpec>(arena->at(seq));
    check(sequence.element==wide && sequence.bound==old_seq->bounds().at(0));
    const auto& array=std::get<ArraySpec>(arena->at(arr));
    check(array.element==seq && array.dimensions==old_array->bounds() && array.array_extent()==old_array->array_extent());
    rejects<std::overflow_error>([&]{old_huge->array_extent();});
    rejects<std::overflow_error>([&]{std::get<ArraySpec>(arena->at(huge)).array_extent();});
    check(std::get<AliasSpec>(arena->at(alias)).name==old_alias->name());
    check(arena->resolve_alias(alias,3)==base && TypeNode::resolve_alias(old_alias)==old_base);
    check(arena->resolve_alias(base,1)==base);
    rejects<std::length_error>([&]{arena->resolve_alias(alias,2);});
    rejects<std::length_error>([&]{arena->resolve_alias(base,0);});
    rejects<std::out_of_range>([&]{arena->resolve_alias((std::numeric_limits<NodeId>::max)());});
    const auto& mapping=std::get<MapSpec>(arena->at(map));
    check(mapping.key==alias && mapping.element==seq && mapping.bound==old_map->bounds().at(0));
    const auto& enumeration=std::get<EnumSpec>(arena->at(en));
    check(enumeration.name==old_enum->name() && enumeration.bound==old_enum->bit_bound() && enumeration.ext==old_enum->extensibility());
    check(enumeration.literals.size()==old_enum->literals().size());
    for (std::size_t i=0;i<enumeration.literals.size();++i) {
        const auto& lhs=enumeration.literals[i]; const auto& rhs=old_enum->literals()[i];
        check(lhs.name==rhs.name && lhs.value==rhs.value && lhs.is_default==rhs.is_default);
    }
    const auto& bitmask=std::get<BitmaskSpec>(arena->at(mask));
    check(bitmask.name==old_mask->name() && bitmask.bound==old_mask->bit_bound() && bitmask.ext==old_mask->extensibility());
    check(bitmask.flags.size()==old_mask->flags().size());
    for (std::size_t i=0;i<bitmask.flags.size();++i)
        check(bitmask.flags[i].name==old_mask->flags()[i].name && bitmask.flags[i].position==old_mask->flags()[i].position);
    check(std::get<BitmaskSpec>(arena->at(empty)).flags.empty()==TypeNode::bitmask("Empty",1,Extensibility::Appendable,{})->flags().empty());
    map_key_parity(old_narrow,StringSpec{Kind::String8,0},true);
    map_key_parity(old_wide,StringSpec{Kind::String16,256},true);
    map_key_parity(old_enum,enumeration,false);
    map_key_parity(old_mask,bitmask,false);
    constexpr auto fin=Extensibility::Final;
    for (const auto bound:{0u,33u}) invalid_pair([&]{TypeNode::enumeration("E",bound,fin,{{"A",0}});},EnumSpec{"E",bound,fin,{{"A",0}}});
    for (const std::vector<EnumLiteral>& bad:std::vector<std::vector<EnumLiteral>>{{},{{"A",1},{"A",2}},{{"A",1},{"B",1}},{{"A",1,true},{"B",2,true}},{{"",1}}})
        invalid_pair([&]{TypeNode::enumeration("E",32,fin,bad);},EnumSpec{"E",32,fin,bad});
    for (const auto bound:{0u,65u}) invalid_pair([&]{TypeNode::bitmask("M",bound,fin,{});},BitmaskSpec{"M",bound,fin,{}});
    for (const std::vector<BitFlag>& bad:std::vector<std::vector<BitFlag>>{{{"X",64}},{{"X",1},{"Y",1}},{{"X",1},{"X",2}}})
        invalid_pair([&]{TypeNode::bitmask("M",64,fin,bad);},BitmaskSpec{"M",64,fin,bad});
    invalid_pair([&]{TypeNode::bitmask("M",64,static_cast<Extensibility>(9),{});},BitmaskSpec{"M",64,static_cast<Extensibility>(9),{}});
    invalid_pair([&]{TypeNode::alias("",old_base);},AliasSpec{"",0});
    invalid_pair([&]{TypeNode::array(old_seq,{});},ArraySpec{0,{}});
    invalid_pair([&]{TypeNode::array(old_seq,{1,0});},ArraySpec{0,{1,0}});
    // Null legacy pointer becomes an invalid numeric dependency, not node 0.
    rejects<std::invalid_argument>([]{TypeNode::sequence({});});
    rejects<std::out_of_range>([]{single(SequenceSpec{1,0});});
    rejects<std::invalid_argument>([]{TypeNode::alias("A",{});});
    rejects<std::out_of_range>([]{single(AliasSpec{"A",1});});
    rejects<std::invalid_argument>([&]{TypeNode::array({}, {1});});
    rejects<std::out_of_range>([]{single(ArraySpec{1,{1}});});
    rejects<std::invalid_argument>([]{single(AliasSpec{"Cycle",0});});
    old_wide.reset(); old_seq.reset();
    check(std::get<StringSpec>(arena->at(std::get<SequenceSpec>(arena->at(array.element)).element)).kind==Kind::String16);
}
