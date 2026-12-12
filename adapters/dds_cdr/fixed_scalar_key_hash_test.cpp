#include "FixedScalarKeyHash.hpp"
#include <cstdlib>
using namespace dds::xtypes::detail;
namespace {
void check(bool ok) { if (!ok) std::abort(); }
template<class E,class F> void rejects(F f) { try { f(); } catch (const E&) { return; } std::abort(); }
NodeId add(TypeArenaBuilder& b,TypeSpec spec) {const auto id=b.reserve_node();b.define_node(id,std::move(spec));return id;}
}
int main() {
    TypeArenaBuilder b({{16,64},10000});
    const auto p=add(b,PrimitiveSpec{Kind::Int32}); const auto f=add(b,PrimitiveSpec{Kind::Boolean});
    const auto a=add(b,AliasSpec{"Number",p});
    const auto base=add(b,StructSpec{"Base",AggregateExt::Final,{},{{40,"n",a,true,false,true},{10,"flag",f,true,false,true},{1,"nonkey",p}}});
    const auto root=add(b,StructSpec{"Root",AggregateExt::Final,base,{{8,"other",p}}});
    const auto large=add(b,StructSpec{"Large",AggregateExt::Mutable,{},{{5,"e",p,true,false,true},{4,"d",p,true,false,true},{3,"c",p,true,false,true},{2,"b",p,true,false,true},{1,"a",p,true,false,true}}});
    const auto arena=b.freeze();const TypeRef type(arena,root);
    FixedScalarKeyHash plan(type); check(plan.maximum_serialized_size()==8);
    StructureScalarSample sample(type,{{{40},std::int32_t{0x12345678}},{{10},true}});
    const KeyHash expected{1,0,0,0,0x12,0x34,0x56,0x78};
    check(plan.calculate(sample)==expected);
    sample.write({1},std::int32_t{-1});sample.write({8},std::int32_t{99});
    check(plan.calculate(sample)==expected);
    auto loan=sample.loan({40}); loan.write(std::int32_t{-1});
    check(plan.calculate(sample)==KeyHash({1,0,0,0,255,255,255,255}));
    sample.return_loan(loan);
    const auto clone=sample.clone(); check(plan.calculate(clone)==plan.calculate(sample));
    rejects<std::invalid_argument>([&]{(void)plan.calculate(StructureScalarSample(type.related(base)));});
    rejects<std::invalid_argument>([&]{(void)sample.read_slot(type.related(base),{0});});
    rejects<std::out_of_range>([&]{(void)sample.read_slot(type,{999});});
    rejects<std::length_error>([&]{FixedScalarKeyHash small(type,100,1000,7);});
    const auto large_type=type.related(large); FixedScalarKeyHash big(large_type);
    StructureScalarSample large_sample(large_type);
    for (std::uint32_t i=1;i<=5;++i) large_sample.write({i},static_cast<std::int32_t>(i));
    check(big.maximum_serialized_size()==20);
    check(big.calculate(large_sample)==KeyHash({0x43,0x21,0xf7,0x28,0x8e,0x52,0x1a,0xa6,0x2a,0xee,0x27,0x45,0xf3,0xf8,0xd9,0x2b}));
}
