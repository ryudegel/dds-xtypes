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
