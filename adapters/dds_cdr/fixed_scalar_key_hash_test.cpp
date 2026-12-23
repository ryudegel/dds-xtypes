#include "StaticFinalStructCodec.hpp"
#include "CanonicalKeyProjection.hpp"
#include <cstdlib>

using namespace dds::xtypes::detail;
namespace {
void check(bool ok) { if (!ok) std::abort(); }
NodeId add(TypeArenaBuilder& b,TypeSpec spec) {
    const auto id=b.reserve_node();b.define_node(id,std::move(spec));return id;
}
ValueSelector member(MemberId id){return ValueSelector{{MemberSelector{id}}};}
ValueInput integer(std::int32_t v){return {Kind::Int32,std::int64_t{v}};}
OperationBudget enough(){return OperationBudget({100000,100000,64,1024*1024});}
constexpr DataAccessLimits cap{4,0,1,65536};
}
int main(){
    {
        struct Pair {std::array<std::uint16_t,2> words;};
        using Codec=StaticFinalStructCodec<Pair,StaticKeyArrayField<1,&Pair::words>>;
        auto work=enough();
        KeyHash hash{};
        check(Codec::calculate_key_hash(Pair{{0x1234,0xabcd}},16,work,hash)==Status::Ok);
        check((hash==KeyHash{0x12,0x34,0xab,0xcd}));
        std::string printed="unchanged";
        check(Codec::print_data(Pair{{1,2}},3,work,printed)!=Status::Ok && printed=="unchanged");
        check(Codec::print_data(Pair{{1,2}},64,work,printed)==Status::Ok && printed=="{1: [1, 2]}");
        TypeArenaBuilder types({{16,64},10000});
        const auto mode=add(types,EnumSpec{"Mode",8,Extensibility::Final,{{"Off",0,true},{"On",1}}});
        const auto mask=add(types,BitmaskSpec{"Mask",8,Extensibility::Final,{{"Ready",7}}});
        const auto keyed=add(types,StructSpec{"Keyed",AggregateExt::Final,{},{
            {2,"flags",mask,true,false,true},{1,"mode",mode,true,false,true}}});
        ValueLayout model;
        check(ValueLayout::compile(TypeRef(types.freeze(),keyed),work,model)==Status::Ok);
        CanonicalKeyProjection keys;
        check(CanonicalKeyProjection::lower(model,16,work,keys)==Status::Ok && keys.maximum_size()==2);
        BoundKeyHash bound;
        check(BoundKeyHash::bind(keys,model,work,bound)==Status::Ok);
        NativeData data;
        check(NativeData::create(model,{{member(1),{Kind::Enum,std::int64_t{1}}},
              {member(2),{Kind::Bitmask,std::uint64_t{128}}}},cap,work,data)==Status::Ok);
        check(bound.calculate(data,work,hash)==Status::Ok && (hash==KeyHash{1,128}));
    }
    TypeArenaBuilder b({{16,64},10000});
    const auto p=add(b,PrimitiveSpec{Kind::Int32});
    const auto f=add(b,PrimitiveSpec{Kind::Boolean});
    const auto a=add(b,AliasSpec{"Number",p});
    const auto base=add(b,StructSpec{"Base",AggregateExt::Final,{},{
        {40,"n",a,true,false,true},{10,"flag",f,true,false,true},{1,"nonkey",p}}});
    const auto root=add(b,StructSpec{"Root",AggregateExt::Final,base,{{8,"other",p}}});
    const auto large=add(b,StructSpec{"Large",AggregateExt::Mutable,{},{
        {5,"e",p,true,false,true},{4,"d",p,true,false,true},{3,"c",p,true,false,true},
        {2,"b",p,true,false,true},{1,"a",p,true,false,true}}});
    const auto word=add(b,PrimitiveSpec{Kind::UInt16});
    const auto wide=add(b,PrimitiveSpec{Kind::UInt64});
    const auto origin=add(b,StructSpec{"Origin",AggregateExt::Final,{},{
        {40,"serial",wide,true,false,true},{10,"prefix",word,true,false,true}}});
    const auto derived=add(b,StructSpec{"Derived",AggregateExt::Final,origin,{{7,"ignored",p}}});
    const auto wrapper=add(b,StructSpec{"Wrapper",AggregateExt::Final,{},{{5,"inner",derived,true,false,true}}});
    const auto arena=b.freeze();const TypeRef type(arena,root);
    auto budget=enough();
    ValueLayout layout;
    check(ValueLayout::compile(type,budget,layout)==Status::Ok);
    CanonicalKeyProjection projection;
    check(CanonicalKeyProjection::lower(layout,65536,budget,projection)==Status::Ok);
    BoundKeyHash plan;
    check(BoundKeyHash::bind(projection,layout,budget,plan)==Status::Ok);
    check(plan.maximum_size()==8 && !plan.uses_md5());
    NativeData sample;
    check(NativeData::create(layout,{{member(40),integer(0x12345678)},
        {member(10),{Kind::Boolean,true}}},cap,budget,sample)==Status::Ok);
    const KeyHash expected{1,0,0,0,0x12,0x34,0x56,0x78};
    KeyHash result{};
    check(plan.calculate(sample,budget,result)==Status::Ok && result==expected);
    check(sample.write(member(1),integer(-1),budget)==Status::Ok);
    check(sample.write(member(8),integer(99),budget)==Status::Ok);
    check(plan.calculate(sample,budget,result)==Status::Ok && result==expected);
    // DAT authority blocks hash while a stage is active; legacy scalar loan
    // is not part of the approved compound-only loan contract.
    StagedWrite stage;
    check(sample.begin_write(layout,stage,budget)==Status::Ok);
    check(plan.calculate(sample,budget,result)==Status::Precondition && result==expected);
    stage.abort();
    check(sample.write(member(40),integer(-1),budget)==Status::Ok);
    const KeyHash changed{1,0,0,0,255,255,255,255};
    check(plan.calculate(sample,budget,result)==Status::Ok && result==changed);
    NativeData clone;
    check(sample.clone(budget,clone)==Status::Ok);
    check(plan.calculate(clone,budget,result)==Status::Ok && result==changed);
    ValueLayout foreign_layout;
    check(ValueLayout::compile(type.related(base),budget,foreign_layout)==Status::Ok);
    NativeData foreign;
    check(NativeData::create(foreign_layout,{},cap,budget,foreign)==Status::Ok);
    check(plan.calculate(foreign,budget,result)==Status::InvalidArgument && result==changed);
    // Even identical schema compiled into a separate layout is a foreign binding.
    check(ValueLayout::compile(type,budget,foreign_layout)==Status::Ok);
    check(NativeData::create(foreign_layout,{},cap,budget,foreign)==Status::Ok);
    check(plan.calculate(foreign,budget,result)==Status::InvalidArgument && result==changed);
    ConstBoundAccess read;check(sample.bind_read(layout,read)==Status::Ok);
    ValueInput value{};
    LayoutAddress foreign_slot{};
    check(foreign_layout.resolve_declared(40,foreign_slot)==Status::Ok);
    check(read.read_slot(1,foreign_slot,value,budget)==Status::InvalidArgument);
    LayoutAddress invalid_slot{};
    check(layout.resolve_declared(40,invalid_slot)==Status::Ok);
    invalid_slot.slot=999;
    check(read.read_slot(1,invalid_slot,value,budget)==Status::InvalidArgument);
    // MemberId order, XCDR2 alignment (4), big-endian, then zero fill.
    for(const auto target:{derived,wrapper}){
        ValueLayout key_layout;
        check(ValueLayout::compile(type.related(target),budget,key_layout)==Status::Ok);
        check(CanonicalKeyProjection::lower(key_layout,65536,budget,projection)==Status::Ok);
        BoundKeyHash key_plan;
        check(BoundKeyHash::bind(projection,key_layout,budget,key_plan)==Status::Ok);
        check(key_plan.maximum_size()==12 && !key_plan.uses_md5());
        const auto path=[&](MemberId id){
            return target==derived?member(id):ValueSelector{{MemberSelector{5},MemberSelector{id}}};
        };
        NativeData key_sample;
        check(NativeData::create(key_layout,{{path(10),{Kind::UInt16,std::uint64_t{0x1234}}},
            {path(40),{Kind::UInt64,std::uint64_t{0x0102030405060708ULL}}}},cap,budget,key_sample)==Status::Ok);
        const KeyHash reference{0x12,0x34,0,0,1,2,3,4,5,6,7,8};
        KeyHash actual{};
        check(key_plan.calculate(key_sample,budget,actual)==Status::Ok && actual==reference);
    }
    // Common projection separates schema size from execution cap.
    check(CanonicalKeyProjection::lower(layout,7,budget,projection)==Status::Ok);
    BoundKeyHash small;
    check(BoundKeyHash::bind(projection,layout,budget,small)==Status::Ok && small.maximum_size()==8);
    check(small.calculate(sample,budget,result)==Status::LimitExceeded && result==changed);
    ValueLayout large_layout;
    check(ValueLayout::compile(type.related(large),budget,large_layout)==Status::Ok);
    check(CanonicalKeyProjection::lower(large_layout,65536,budget,projection)==Status::Ok);
    BoundKeyHash big;
    check(BoundKeyHash::bind(projection,large_layout,budget,big)==Status::Ok);
    check(big.maximum_size()==20 && big.uses_md5());
    NativeData large_sample;
    check(NativeData::create(large_layout,{},cap,budget,large_sample)==Status::Ok);
    for(std::uint32_t i=1;i<=5;++i)
        check(large_sample.write(member(i),integer(static_cast<std::int32_t>(i)),budget)==Status::Ok);
    const KeyHash md5{0x43,0x21,0xf7,0x28,0x8e,0x52,0x1a,0xa6,0x2a,0xee,0x27,0x45,0xf3,0xf8,0xd9,0x2b};
    check(big.calculate(large_sample,budget,result)==Status::Ok && result==md5);
}
