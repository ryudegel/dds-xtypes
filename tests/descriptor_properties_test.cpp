// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/DescriptorProperties.hpp>
#include <dds/xtypes/detail/TypeBuilderCore.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
namespace {
void check(bool ok) {if (!ok) std::abort();}
template<class E,class F> void rejects(F f) {try {f();} catch (const E&) {return;} check(false);}
}
int main() {
    const ArenaLimits limits{{32,128},10000};using C=DescriptorPropertyCheck;using E=DescriptorPropertyComparison;
    auto i=TypeBuilderFactoryCore::get_primitive_type(Kind::Int32,limits);
    auto p=TypeDescriptorProperties::from(TypeView(i).get_descriptor());
    check(p.name=="Int32" && p.bound.empty() && p.check_properties()==C::ValidSubset);
    auto pcopy=p;check(p.compare_properties(&pcopy)==E::Equal && p.compare_properties(nullptr)==E::NotEqual);
    pcopy.name="int32";check(pcopy.check_properties()==C::Invalid && p.compare_properties(&pcopy)==E::NotEqual);
    pcopy=p;pcopy.element_type.type=i;check(pcopy.check_properties()==C::Invalid);
    auto string=TypeBuilderFactoryCore::create_string_builder(Kind::String16,0,limits)->build();
    auto s=TypeDescriptorProperties::from(string.get_descriptor());
    check(s.name=="String16" && s.element_type.implicit==Kind::Char16 && s.bound==std::vector<std::uint32_t>{0} && s.check_properties()==C::ValidSubset);
    s.element_type.implicit=Kind::Boolean;check(s.check_properties()==C::Invalid);
    auto array=TypeBuilderFactoryCore::create_array_builder(i,{3,2},limits)->build();
    auto a=TypeDescriptorProperties::from(array.get_descriptor());
    check(a.bound==std::vector<std::uint32_t>({3,2}) && a.name=="Array_2_3_2_P_Int32" && a.check_properties()==C::ValidSubset);
    auto renamed=a;renamed.name="M::Grid";check(renamed.check_properties()==C::Invalid);
    renamed.name.clear();check(renamed.check_properties()==C::Invalid);
    auto acopy=a;acopy.element_type.type=TypeBuilderFactoryCore::get_primitive_type(Kind::Int32,limits);
    check(a.compare_properties(&acopy)==E::TypeComparisonRequired);acopy.bound={3,3};check(a.compare_properties(&acopy)==E::NotEqual);
    a.bound[0]=0;check(a.check_properties()==C::Invalid);
    auto map=TypeBuilderFactoryCore::create_map_builder(i,i,8,limits)->build();
    auto m=TypeDescriptorProperties::from(map.get_descriptor());
    check(m.name=="Map_8_P_Int32_P_Int32" && m.check_properties()==C::ValidSubset && m.key_element_type.kind()==Kind::Int32);
    auto nested=TypeBuilderFactoryCore::create_sequence_builder(array.model_type(),7,limits)->build();
    auto n=TypeDescriptorProperties::from(nested.get_descriptor());
    check(n.name=="Sequence_7_Array_2_3_2_P_Int32" && n.check_properties()==C::ValidSubset);
    const auto nested_map=TypeBuilderFactoryCore::create_sequence_builder(map.model_type(),1,limits)->build();
    const auto nested_map_desc=TypeDescriptorProperties::from(nested_map.get_descriptor());
    check(nested_map_desc.name=="Sequence_1_Map_8_P_Int32_P_Int32" && nested_map_desc.check_properties()==C::ValidSubset);
    auto narrow1=TypeBuilderFactoryCore::create_string_builder(Kind::String8,7,limits)->build();
    auto narrow2=TypeBuilderFactoryCore::create_string_builder(Kind::String8,8,limits)->build();
    const auto n1=TypeDescriptorProperties::from(TypeBuilderFactoryCore::create_sequence_builder(narrow1.model_type(),1,limits)->build().get_descriptor());
    const auto n2=TypeDescriptorProperties::from(TypeBuilderFactoryCore::create_sequence_builder(narrow2.model_type(),1,limits)->build().get_descriptor());
    check(n1.name!=n2.name);
    // Scoped identifiers and underscores must not collapse to one name.
    const auto named_sequence=[&](std::string name) {
        TypeBuilderCore named(limits);named.define_type(StructSpec{std::move(name),AggregateExt::Final,{}, {}});
        return TypeDescriptorProperties::from(TypeBuilderFactoryCore::create_sequence_builder(named.build().model_type(),1,limits)->build().get_descriptor()).name;
    };
    check(named_sequence("M::A")!=named_sequence("M_A"));
    check(named_sequence("M::A")==named_sequence("M::A"));
    const auto inner=TypeBuilderFactoryCore::create_array_builder(i,{2},limits)->build();
    const auto outer=TypeBuilderFactoryCore::create_array_builder(inner.model_type(),{3},limits)->build();
    check(a.name!=TypeDescriptorProperties::from(outer.get_descriptor()).name);
    rejects<std::length_error>([&]{(void)n.check_properties(1);});
    TypeBuilderCore long_name(limits);long_name.define_type(StructSpec{std::string(256,'A'),AggregateExt::Final,{}, {}});
    const auto long_seq=TypeBuilderFactoryCore::create_sequence_builder(long_name.build().model_type(),1,limits)->build();
    const auto long_desc=TypeDescriptorProperties::from(long_seq.get_descriptor());
    check(long_desc.name.empty() && long_desc.check_properties()==C::Unsupported);
    m.key_element_type={};check(m.check_properties()==C::Invalid);
    auto bitmask=TypeBuilderFactoryCore::create_bitmask_builder("Flags",8,Extensibility::Final,limits);
    bitmask->add_member(BitFlag{"Ready",1});auto bits=bitmask->build();
    auto b=TypeDescriptorProperties::from(bits.get_descriptor());check(b.element_type.implicit==Kind::Boolean && b.check_properties()==C::ValidSubset);
    b.bound={65};check(b.check_properties()==C::Invalid);
    auto flag=MemberDescriptorProperties::from(*bits.get_member_by_index(0));check(!flag.id && flag.type.implicit==Kind::Boolean && flag.check_properties(Kind::Bitmask,false)==C::ValidSubset);
    TypeBuilderCore enumeration(limits);enumeration.define_type(EnumSpec{"M::Mode",8,Extensibility::Final,{{"On",2}}});auto e=enumeration.build();
    auto ed=TypeDescriptorProperties::from(e.get_descriptor());check(ed.bound.empty() && ed.check_properties()==C::ValidSubset);
    auto literal=MemberDescriptorProperties::from(*e.get_member_by_index(0));check(!literal.id && literal.type.type.same_snapshot(e.model_type()) && literal.check_properties(Kind::Enum,false)==C::ValidSubset);
    TypeBuilderCore alias(limits);auto ap=alias.import_type(i);alias.define_type(AliasSpec{"M::Number",alias.local_id(ap)},{ap});auto alias_type=alias.build();
    auto ad=TypeDescriptorProperties::from(alias_type.get_descriptor());check(ad.base_type.kind()==Kind::Int32 && ad.check_properties()==C::ValidSubset);
    ad.base_type={};check(ad.check_properties()==C::Invalid);
    TypeBuilderCore st(limits);auto sp=st.import_type(i);st.define_type(StructSpec{"M::Record",AggregateExt::Final,{},{{7,"number",st.local_id(sp)}}},{sp});
    st.set_member_default(0,std::int64_t{15});auto record=st.build();
    auto sd=TypeDescriptorProperties::from(record.get_descriptor());check(sd.name=="M::Record" && sd.check_properties()==C::ValidSubset);
    auto md=MemberDescriptorProperties::from(*record.get_member(7));check(md.default_value=="15" && md.id==7u && md.index==0 && md.check_properties(Kind::Structure,false)==C::ValidSubset);
    auto copy=md;check(md.compare_properties(&copy)==E::Equal);copy.default_value="0xf";check(md.compare_properties(&copy)==E::NotEqual && copy.check_properties(Kind::Structure,false)==C::ValidSubset);
    copy.default_value="1+2";check(copy.check_properties(Kind::Structure,false)==C::Invalid);
    copy=md;copy.id.reset();check(copy.check_properties(Kind::Structure,true)==C::ValidSubset && copy.check_properties(Kind::Structure,false)==C::Invalid);
    copy=md;copy.name="bad-name";check(copy.check_properties(Kind::Structure,false)==C::Invalid);
    copy=md;copy.label={1};check(copy.check_properties(Kind::Structure,false)==C::Invalid);
    TypeBuilderCore u(limits);auto up=u.import_type(i);u.define_type(UnionSpec{"Choice",AggregateExt::Final,u.local_id(up),{{1,"one",u.local_id(up),{{std::int64_t{1}}}}}},{up,up});
    auto choice=u.build();auto ud=TypeDescriptorProperties::from(choice.get_descriptor());check(ud.discriminator_type.kind()==Kind::Int32 && ud.check_properties()==C::ValidSubset);
    auto branch=MemberDescriptorProperties::from(*choice.get_member(1));check(branch.label==std::vector<std::int64_t>{1} && branch.check_properties(Kind::Union,false)==C::ValidSubset);
    branch.label={1,1};check(branch.check_properties(Kind::Union,false)==C::Invalid);branch.label.clear();check(branch.check_properties(Kind::Union,false)==C::Invalid);branch.default_label=true;check(branch.check_properties(Kind::Union,false)==C::ValidSubset);
    rejects<std::logic_error>([&]{MemberDescriptorProperties::from(*choice.get_discriminator());});
    MemberDescriptorProperties primitive;primitive.name="b";primitive.id=1;primitive.type.implicit=Kind::Boolean;
    primitive.default_value="TRUE";check(primitive.check_properties(Kind::Structure,false)==C::ValidSubset);
    primitive.default_value="1";check(primitive.check_properties(Kind::Structure,false)==C::Invalid);
    primitive.type={record.model_type(),{}};primitive.default_value="7";
    check(primitive.check_properties(Kind::Structure,false)==C::Invalid);
    primitive.default_value.reset();check(primitive.check_properties(Kind::Structure,false)==C::ValidSubset);
    TypeBuilderCore annotation(limits);annotation.define_type(AnnotationSpec{"Tag",{}});
    const auto annotation_type=annotation.build().model_type();primitive.type={annotation_type,{}};
    check(primitive.check_properties(Kind::Structure,false)==C::Invalid);
    auto alias_descriptor=ad;alias_descriptor.base_type.type=annotation_type;check(alias_descriptor.check_properties()==C::Invalid);
    auto array_descriptor=a;array_descriptor.bound={3};array_descriptor.element_type.type=annotation_type;
    check(array_descriptor.check_properties()==C::Invalid);
}
