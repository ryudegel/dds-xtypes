#include <dds/xtypes/detail/DescriptorContext.hpp>
#include <dds/xtypes/detail/TypeBuilderCore.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
namespace {
void check(bool ok) {if (!ok) std::abort();}
template<class E,class F> void rejects(F f) {try {f();} catch (const E&) {return;} check(false);}
}
int main() {
    const ArenaLimits limits{{32,128},10000};using C=DescriptorPropertyCheck;
    const auto i=TypeBuilderFactoryCore::get_primitive_type(Kind::Int32,limits);
    const auto u8=TypeBuilderFactoryCore::get_primitive_type(Kind::UInt8,limits);
    const auto f=TypeBuilderFactoryCore::get_primitive_type(Kind::Float32,limits);
    auto map=TypeDescriptorProperties::from(TypeBuilderFactoryCore::create_map_builder(i,i,0,limits)->build().get_descriptor());
    map.name="Lookup";check(check_type_descriptor_context(map)==C::Unsupported);
    map.key_element_type.type=f;check(check_type_descriptor_context(map)==C::Unsupported);
    map.key_element_type={};check(check_type_descriptor_context(map)==C::Invalid);
    TypeBuilderCore base(limits);auto bp=base.import_type(i);
    base.define_type(StructSpec{"Base",AggregateExt::Appendable,{},{{9,"base_member",base.local_id(bp)}}},{bp});
    const auto base_type=base.build().model_type();
    TypeBuilderCore child(limits);auto bc=child.import_type(base_type),cp=child.import_type(i);
    child.define_type(StructSpec{"Child",AggregateExt::Appendable,child.local_id(bc),{{3,"own",child.local_id(cp)}}},{bc,cp});
    const auto frozen=child.build();MemberDescriptorProperties m;m.name="next";m.type.type=i;m.index=100;
    auto plan=assess_member_insertion(frozen,m);check(plan.status==C::ValidSubset && plan.id==10 && plan.local_index==1 && plan.effective_index==2);
    m.index=1;plan=assess_member_insertion(frozen,m);check(plan.status==C::ValidSubset && plan.local_index==0 && plan.effective_index==1);
    m.index=0;check(assess_member_insertion(frozen,m).status==C::Unsupported);
    m.index=2;m.id=9;check(assess_member_insertion(frozen,m).status==C::Invalid);
    m.id=3;check(assess_member_insertion(frozen,m).status==C::Invalid);
    m.id=7;m.name="base_member";check(assess_member_insertion(frozen,m).status==C::Invalid);
    m.name="own";check(assess_member_insertion(frozen,m).status==C::Invalid);
    m.name="next";m.default_value="2+3";check(assess_member_insertion(frozen,m).status==C::Invalid);
    m.default_value="42";check(assess_member_insertion(frozen,m).id==7);
    check(frozen.get_member_count()==2 && !frozen.get_member(7));
    rejects<std::length_error>([&]{assess_member_insertion(frozen,m,0);});
    TypeBuilderCore empty(limits);empty.define_type(StructSpec{"Empty",AggregateExt::Final,{},{}});
    m.id.reset();m.default_value.reset();plan=assess_member_insertion(empty.build(),m);check(plan.status==C::ValidSubset && plan.id==0 && plan.effective_index==0);
    TypeBuilderCore full(limits);auto fp=full.import_type(i);
    full.define_type(StructSpec{"Full",AggregateExt::Final,{},{{max_application_member_id,"last",full.local_id(fp)}}},{fp});
    check(assess_member_insertion(full.build(),m).status==C::Invalid);
    m.id=1;check(assess_member_insertion(full.build(),m).id==1);
    TypeBuilderCore union_builder(limits);auto disc=union_builder.import_type(u8),value=union_builder.import_type(i);
    UnionSpec u{"Choice",AggregateExt::Final,union_builder.local_id(disc),{{5,"first",union_builder.local_id(value),{{std::uint64_t{1}}}}}};
    u.id_policy=UnionIdPolicy::ReserveZero;
    union_builder.define_type(u,{disc,value});const auto choice=union_builder.build();
    m.id.reset();m.label={2};plan=assess_member_insertion(choice,m);check(plan.status==C::ValidSubset && plan.id==6);
    m.label={1};check(assess_member_insertion(choice,m).status==C::Invalid);
    m.label={256};check(assess_member_insertion(choice,m).status==C::Invalid);
    m.label={-1};check(assess_member_insertion(choice,m).status==C::Invalid);
    m.label={2};m.id=0;check(assess_member_insertion(choice,m).status==C::Invalid);
    m.id.reset();m.name="Discriminator";check(assess_member_insertion(choice,m).status==C::Invalid);
    m.name="next";m.label.clear();m.default_label=true;check(assess_member_insertion(choice,m).status==C::ValidSubset);
    TypeBuilderCore default_union(limits);auto dd=default_union.import_type(u8),dv=default_union.import_type(i);
    default_union.define_type(UnionSpec{"Default",AggregateExt::Final,default_union.local_id(dd),{{1,"other",default_union.local_id(dv),{{},true}}}},{dd,dv});
    check(assess_member_insertion(default_union.build(),m).status==C::Invalid);
    TypeBuilderCore enumeration(limits);enumeration.define_type(EnumSpec{"E",32,Extensibility::Final,{{"A",0},{"B",5},{"C",9}}});
    const auto e=enumeration.build();TypeBuilderCore enum_union(limits);auto ed=enum_union.import_type(e.model_type()),ev=enum_union.import_type(i);
    enum_union.define_type(UnionSpec{"EnumChoice",AggregateExt::Final,enum_union.local_id(ed),{{1,"one",enum_union.local_id(ev),{{std::int64_t{0}}}}}},{ed,ev});
    m.default_label=false;m.label={5};check(assess_member_insertion(enum_union.build(),m).status==C::ValidSubset);
    m.label={1};check(assess_member_insertion(enum_union.build(),m).status==C::Invalid);
    m.label={0};check(assess_member_insertion(enum_union.build(),m).status==C::Invalid);
    // Base labels and IDs participate in the effective union context.
    TypeArenaBuilder arena(limits);for (int n=0;n<3;++n) arena.reserve_node();
    arena.define_node(0,PrimitiveSpec{Kind::Int32});
    arena.define_node(1,UnionSpec{"Parent",AggregateExt::Mutable,0,{{11,"inherited",0,{{std::int64_t{1}}}}}});
    arena.define_node(2,UnionSpec{"Derived",AggregateExt::Mutable,0,{{4,"local",0,{{std::int64_t{2}},true}}},false,false,AutoId::Sequential,TryConstruct::Discard,1});
    const TypeView derived(TypeRef(arena.freeze(),2));
    m.index=2;m.label={1};check(assess_member_insertion(derived,m).status==C::Invalid);
    m.label={3};m.id=11;check(assess_member_insertion(derived,m).status==C::Invalid);
    m.id.reset();m.default_label=true;check(assess_member_insertion(derived,m).status==C::Invalid);
    m.default_label=false;plan=assess_member_insertion(derived,m);
    check(plan.status==C::ValidSubset && plan.id==12 && plan.local_index==1);
    m.index=0;check(assess_member_insertion(derived,m).status==C::Unsupported);
    // Enum/Bitmask insertion assessment shares the actual builder's value
    // progression, holder/bound, duplicate and owner checks.
    m={};m.name="Next";m.type.type=e.model_type();m.index=100;
    plan=assess_member_insertion(e,m);check(plan.status==C::ValidSubset && !plan.id && plan.local_index==3);
    m.index=1;check(assess_member_insertion(e,m).status==C::ValidSubset);
    m.index=0;check(assess_member_insertion(e,m).status==C::Invalid); // value zero already exists
    m.index=100;m.name="A";check(assess_member_insertion(e,m).status==C::Invalid);
    m.name="Next";m.type.type=i;check(assess_member_insertion(e,m).status==C::Invalid);
    TypeBuilderCore small(limits);small.define_type(EnumSpec{"Small",8,Extensibility::Final,{{"Last",127}}});
    const auto small_view=small.build();m.type.type=small_view.model_type();
    check(assess_member_insertion(small_view,m).status==C::Invalid);
    m.type.type=e.model_type();check(assess_member_insertion(small_view,m).status==C::Invalid);
    m.type.type=e.model_type();m.default_value="A";check(assess_member_insertion(e,m).status==C::Unsupported);
    TypeBuilderCore mask(limits);mask.define_type(BitmaskSpec{"Flags",8,Extensibility::Final,{{"Zero",0},{"Seven",7}}});
    const auto mask_view=mask.build();m={};m.name="Next";m.type.implicit=Kind::Boolean;m.index=1;
    plan=assess_member_insertion(mask_view,m);check(plan.status==C::ValidSubset && !plan.id && plan.local_index==1);
    m.index=0;check(assess_member_insertion(mask_view,m).status==C::Invalid);
    m.index=100;check(assess_member_insertion(mask_view,m).status==C::Invalid);
    m.index=1;m.name="Zero";check(assess_member_insertion(mask_view,m).status==C::Invalid);
    m.name="Next";rejects<std::length_error>([&]{assess_member_insertion(mask_view,m,0);});
    check(e.get_member_count()==3 && mask_view.get_member_count()==2);
}
