// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/DescriptorConstruction.hpp>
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
    check(check_type_descriptor_context(map)==C::ValidSubset);
    map.name="Lookup";check(check_type_descriptor_context(map)==C::Invalid);
    map.key_element_type.type=f;map.name="Map_0_P_Float32_P_Int32";
    check(check_type_descriptor_context(map)==C::Unsupported);
    map.key_element_type={};check(check_type_descriptor_context(map)==C::Invalid);
    TypeBuilderCore base(limits);auto bp=base.import_type(i);
    base.define_type(StructSpec{"Base",AggregateExt::Appendable,{},{{9,"base_member",base.local_id(bp)}}},{bp});
    const auto base_type=base.build().model_type();
    TypeBuilderCore child(limits);auto bc=child.import_type(base_type),cp=child.import_type(i);
    child.define_type(StructSpec{"Child",AggregateExt::Appendable,child.local_id(bc),{{3,"own",child.local_id(cp)}}},{bc,cp});
    const auto frozen=child.build();MemberDescriptorProperties m;m.name="next";m.type.type=i;m.index=100;
    auto plan=assess_member_insertion(frozen,m);check(plan.status==C::ValidSubset && plan.id==10u && plan.local_index==1 && plan.effective_index==2);
    m.index=1;plan=assess_member_insertion(frozen,m);check(plan.status==C::ValidSubset && plan.local_index==0 && plan.effective_index==1);
    m.index=0;check(assess_member_insertion(frozen,m).status==C::Unsupported);
    m.index=2;m.id=9;check(assess_member_insertion(frozen,m).status==C::Invalid);
    m.id=3;check(assess_member_insertion(frozen,m).status==C::Invalid);
    m.id=7;m.name="base_member";check(assess_member_insertion(frozen,m).status==C::Invalid);
    m.name="own";check(assess_member_insertion(frozen,m).status==C::Invalid);
    m.name="next";m.default_value="2+3";check(assess_member_insertion(frozen,m).status==C::Invalid);
    m.default_value="42";check(assess_member_insertion(frozen,m).id==7u);
    check(frozen.get_member_count()==2 && !frozen.get_member(7));
    rejects<std::length_error>([&]{assess_member_insertion(frozen,m,0);});
    TypeBuilderCore empty(limits);empty.define_type(StructSpec{"Empty",AggregateExt::Final,{},{}});
    m.id.reset();m.default_value.reset();plan=assess_member_insertion(empty.build(),m);check(plan.status==C::ValidSubset && plan.id==0u && plan.effective_index==0);
    TypeBuilderCore full(limits);auto fp=full.import_type(i);
    full.define_type(StructSpec{"Full",AggregateExt::Final,{},{{max_application_member_id,"last",full.local_id(fp)}}},{fp});
    check(assess_member_insertion(full.build(),m).status==C::Invalid);
    m.id=1;check(assess_member_insertion(full.build(),m).id==1u);
    TypeBuilderCore union_builder(limits);auto disc=union_builder.import_type(u8),value=union_builder.import_type(i);
    UnionSpec u{"Choice",AggregateExt::Final,union_builder.local_id(disc),{{5,"first",union_builder.local_id(value),{{std::uint64_t{1}}}}}};
    u.id_policy=UnionIdPolicy::ReserveZero;
    union_builder.define_type(u,{disc,value});const auto choice=union_builder.build();
    m.id.reset();m.label={2};plan=assess_member_insertion(choice,m);check(plan.status==C::ValidSubset && plan.id==6u);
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
    check(plan.status==C::ValidSubset && plan.id==12u && plan.local_index==1);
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
    // Alias assessment and actual builder insertion agree (Table 55).
    TypeDescriptorProperties alias;alias.kind=Kind::Alias;alias.name="ChildAlias";alias.base_type.type=frozen.model_type();
    auto alias_builder=create_descriptor_builder(alias,limits);
    const auto alias_before=alias_builder->build();
    m={};m.name="next";m.type.type=i;m.index=100;
    plan=assess_member_insertion(alias_before,m);
    check(plan.status==C::ValidSubset && plan.id==10u && plan.local_index==1 && plan.effective_index==2);
    add_descriptor_member(*alias_builder,m,limits);
    check(alias_builder->build().get_member(10)->get_name()=="next" && alias_before.get_member_count()==2);
    m.index=0;check(assess_member_insertion(alias_before,m).status==C::Unsupported);
    m.index=100;m.name="own";check(assess_member_insertion(alias_before,m).status==C::Invalid);
    alias.name="EnumAlias";alias.base_type.type=e.model_type();
    auto alias_enum=create_descriptor_builder(alias,limits);m={};m.name="Next";m.type.type=e.model_type();m.index=100;
    plan=assess_member_insertion(alias_enum->build(),m);check(plan.status==C::ValidSubset && plan.local_index==3);
    add_descriptor_member(*alias_enum,m,limits);check(alias_enum->build().get_member_count()==4 && e.get_member_count()==3);
    alias.name="ScalarAlias";alias.base_type.type=i;
    check(assess_member_insertion(create_descriptor_builder(alias,limits)->build(),m).status==C::Unsupported);
    // Annotation insertion preserves IDs and defaults when declarations shift.
    TypeDescriptorProperties ad;ad.kind=Kind::Annotation;ad.name="Tag";
    auto ann=create_descriptor_builder(ad,limits);m={};m.name="First";m.type.type=i;m.id=9;m.default_value="12";
    plan=assess_member_insertion(ann->build(),m);check(plan.status==C::ValidSubset && plan.id==9u && plan.local_index==0);
    add_descriptor_member(*ann,m,limits);const auto before=ann->build();
    m.name="Second";m.id.reset();m.default_value="34";m.index=0;
    plan=assess_member_insertion(before,m);check(plan.status==C::ValidSubset && plan.id==10u && plan.local_index==0);
    add_descriptor_member(*ann,m,limits);const auto after=ann->build();
    check(after.get_member_by_index(0)->get_id()==10u && after.get_member_by_index(1)->get_id()==9u);
    check(MemberDescriptorProperties::from(*after.get_member(9)).default_value=="12" && before.get_member_count()==1);
    m.name="FIRST";check(assess_member_insertion(after,m).status==C::Invalid);
    rejects<std::invalid_argument>([&]{add_descriptor_member(*ann,m,limits);});
    m.name="Third";m.id=9;check(assess_member_insertion(after,m).status==C::Invalid);
    m.id.reset();m.default_value="bad";check(assess_member_insertion(after,m).status==C::Invalid);
    m.default_value.reset();m.index=100;plan=assess_member_insertion(after,m);check(plan.id==11u && plan.local_index==2);
    rejects<std::length_error>([&]{assess_member_insertion(after,m,0);});
    m.id=max_application_member_id;add_descriptor_member(*ann,m,limits);
    m.id.reset();m.name="Exhausted";check(assess_member_insertion(ann->build(),m).status==C::Invalid);
    rejects<std::invalid_argument>([&]{add_descriptor_member(*ann,m,limits);});
    TypeBuilderCore incomplete(limits);const auto scalar=incomplete.import_type(i);
    incomplete.define_type(AnnotationSpec{"Imported",{{"p",incomplete.local_id(scalar),{}, {}}}},{scalar});
    const auto imported=incomplete.build();
    check(assess_member_insertion(imported,m).status==C::Unsupported);
    rejects<std::logic_error>([&]{add_descriptor_member(incomplete,m,limits);});
    check(imported.get_member_count()==1 && after.get_member_count()==2);

}
