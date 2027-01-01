// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/BindingFacade.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
namespace bc=dds::xtypes::detail::binding_candidate;
namespace { void check(bool ok) {if (!ok) std::abort();} }
int main() {
    const ArenaLimits limits{{32,128},10000};using S=bc::Status;
    bc::TypeHandle p,q;
    check(bc::traditional::DynamicTypeBuilderFactory::get_primitive_type(Kind::Int32,&p,limits)==S::Ok);
    check(bc::modern::DynamicTypeBuilderFactory::get_primitive_type(Kind::Int32,q,limits)==S::Ok);
    check(p->same_resolved_type(*q));
    TypeDescriptorProperties td;td.kind=Kind::Structure;td.name="Common";
    bc::BuilderHandle b,c;
    check(bc::traditional::DynamicTypeBuilderFactory::create_type(&td,&b,limits)==S::Ok);
    check(bc::modern::DynamicTypeBuilderFactory::create_type(td,c,limits)==S::Ok);
    check(bc::traditional::DynamicTypeBuilderFactory::create_type(nullptr,&b,limits)==S::BadParameter && b);
    MemberDescriptorProperties m;m.name="value";m.type.type=p->model_type();m.default_value="10";
    check(b->add_member(&m)==S::Ok && c->add_member(m)==S::Ok);
    bc::MemberRef live;check(b->get_member_by_name(&live,"value")==S::Ok);
    bc::TypeHandle old,other;check(b->build(&old)==S::Ok && c->build(other)==S::Ok);
    check(old->same_resolved_type(*other));
    m.name="first";m.index=0;m.default_value.reset();check(b->add_member(&m)==S::Ok && c->add_member(m)==S::Ok);
    MemberDescriptorProperties desc;MemberConstructionOptions flags;
    check(live->get_descriptor(&desc,&flags)==S::Ok && desc.index==1 && desc.name=="value");
    check(desc.default_value=="10" && desc.type.type.arena()->size()==1);
    const auto retained=desc.type.type;
    bc::BuilderHandle edits;
    check(bc::modern::DynamicTypeBuilderFactory::create_type(td,edits,limits)==S::Ok);
    auto original=m;original.name="value";original.default_value="10";
    check(edits->add_member(original)==S::Ok);
    bc::MemberRef field;
    check(edits->get_member_by_name(field,"value")==S::Ok);
    for (std::uint32_t i=0;i<4;++i) {
        auto inserted=m;
        inserted.name="prefix"+std::to_string(i);
        check(edits->add_member(inserted)==S::Ok);
        check(field->get_descriptor(desc,flags)==S::Ok && desc.index==i+1 &&
              desc.default_value=="10" && desc.type.type.arena()->size()==1);
    }
    {
        TypeBuilderCore alias(limits);
        const auto number=alias.import_type(p->model_type());
        alias.define_type(AliasSpec{"Count",alias.local_id(number)},{number});
        alias.set_alias_default(AnnotationValue{std::int64_t{15}});
        MemberDescriptorProperties member;
        member.type.type=alias.build().model_type();
        member.name="count";
        check(edits->add_member(member)==S::Ok);
        bc::MemberRef count;
        check(edits->get_member_by_name(count,"count")==S::Ok);
        check(count->get_descriptor(desc,flags)==S::Ok && desc.default_value=="15" &&
              desc.type.type.arena()->size()==2);
        member.name="overrideCount";
        member.default_value="19";
        check(edits->add_member(member)==S::Ok);
        check(edits->get_member_by_name(count,"overrideCount")==S::Ok);
        check(count->get_descriptor(desc,flags)==S::Ok && desc.default_value=="19");
        member.name="maybeCount";
        member.default_value.reset();
        MemberConstructionOptions optional_count;
        optional_count.optional=true;
        check(edits->add_member(member,optional_count)==S::Ok);
        check(edits->get_member_by_name(count,"maybeCount")==S::Ok);
        check(count->get_descriptor(desc,flags)==S::Ok && flags.optional && !desc.default_value);
    }
    check(live->get_descriptor(nullptr,&flags)==S::BadParameter);
    check(b->add_member(&m)==S::BadParameter && b->get_member_count()==2);
    bc::TypeHandle current;check(b->build(current)==S::Ok && c->build(&other)==S::Ok);
    check(current->same_resolved_type(*other) && old->get_member_count()==1);
    check(current->get_descriptor(&td)==S::Ok && td.name=="Common");
    bc::MemberRef frozen;check(current->get_member_by_index(frozen,1)==S::Ok);
    check(current->get_member_by_index(frozen,99)==S::BadParameter && frozen);
    check(current->get_member_by_name(&frozen,nullptr)==S::BadParameter);
    bc::BuilderHandle copy;check(bc::modern::DynamicTypeBuilderFactory::create_type_copy(current,copy,limits)==S::Ok);
    check(copy->build(other)==S::Ok && current->same_resolved_type(*other));
    b.reset();check(live->get_descriptor(desc,flags)==S::Precondition);
    check(std::get<PrimitiveSpec>(retained.spec()).kind==Kind::Int32);
    current.reset();check(frozen->get_descriptor(desc,flags)==S::Ok && desc.name=="value");
    TypeDescriptorProperties ud;ud.kind=Kind::Union;ud.name="Choice";ud.discriminator_type.type=p->model_type();
    check(bc::modern::DynamicTypeBuilderFactory::create_type(ud,b,limits)==S::Ok);
    const auto before=other;check(b->build(other)!=S::Ok && other==before);
    // Transitional union descriptor is available before the first branch.
    TypeDescriptorProperties draft_desc;DescriptorConstructionOptions draft_flags;
    check(b->get_descriptor(&draft_desc,&draft_flags)==S::Ok && draft_desc.kind==Kind::Union && draft_desc.name=="Choice");
    check(draft_desc.discriminator_type.kind()==Kind::Int32 && b->get_member_count()==0);
    check(b->build(other)!=S::Ok && other==before);
    m.name="branch";m.label={1};check(b->add_member(m)==S::Ok && b->build(other)==S::Ok);
    check(other->get_kind()==Kind::Union);
    // Both call styles delegate collection factory and descriptor projections.
    bc::BuilderHandle narrow,wide,seq,array,map;
    check(bc::traditional::DynamicTypeBuilderFactory::create_string_type(16,&narrow,limits)==S::Ok);
    check(bc::modern::DynamicTypeBuilderFactory::create_wstring_type(16,wide,limits)==S::Ok);
    check(bc::traditional::DynamicTypeBuilderFactory::create_sequence_type(p,8,&seq,limits)==S::Ok);
    const std::vector<std::uint32_t> bounds{2,3};
    check(bc::traditional::DynamicTypeBuilderFactory::create_array_type(p,&bounds,&array,limits)==S::Ok);
    check(bc::modern::DynamicTypeBuilderFactory::create_map_type(p,q,4,map,limits)==S::Ok);
    check(bc::modern::DynamicTypeBuilderFactory::create_sequence_type({},0,seq,limits)==S::BadParameter && seq);
    bc::TypeHandle s1,s2;check(narrow->build(s1)==S::Ok && wide->build(s2)==S::Ok);
    check(s1->compare_properties(*s2)==DescriptorComparisonResult::NotEqual);
    DescriptorConstructionOptions opt;
    check(array->get_descriptor(&td,&opt)==S::Ok && td.bound==bounds);
    check(seq->get_name()=="Sequence_8_P_Int32");
    check(seq->get_descriptor(td,opt)==S::Ok && td.name==seq->get_name());
    bc::BuilderHandle regenerated;check(bc::FactoryCore::create_type(td,regenerated,limits,opt)==S::Ok);
    check(regenerated->get_name()==td.name);
    td.name.clear();check(bc::FactoryCore::create_type(td,regenerated,limits,opt)==S::Ok);
    check(regenerated->get_name()==seq->get_name());
    // Descriptor/member query, annotation lookup and live view through both styles.
    auto tag=std::make_shared<const AnnotationDeclaration>(p->model_type().arena(),"Tag",std::vector<AnnotationParameter>{{"value",p->model_type().node(),{}}});
    AnnotationStringDescriptor annotation(tag);annotation.set_value("value","0xA");
    check(copy->apply_custom_annotation(&annotation)==S::Ok);
    std::size_t count=0;check(copy->get_custom_annotation_count(count)==S::Ok && count==1);
    AnnotationStringDescriptor read;check(copy->get_custom_annotation(0,&read)==S::Ok && read.values().at("value")=="0xA");
    check(copy->get_custom_annotation(1,read)==S::BadParameter);
    bc::MembersByName by_name;bc::MembersById by_id;
    check(copy->get_all_members_by_name(&by_name)==S::Ok && by_name.size()==2);
    check(copy->get_all_members(by_id)==S::Ok && by_id.size()==2);
    std::optional<std::uint32_t> id;std::string name;
    check(by_name.at("value")->get_id(&id)==S::Ok && id && by_name.at("value")->get_name(name)==S::Ok && name=="value");
    check(copy->apply_custom_annotation_to_member(*id,annotation)==S::Ok);
    check(by_name.at("value")->get_custom_annotation_count(count)==S::Ok && count==1);
    check(by_name.at("value")->get_custom_annotation(0,&read)==S::Ok && read.values().at("value")=="0xA");
    auto builtin=make_builtin_declaration("key",limits);AnnotationStringDescriptor key(builtin);
    check(copy->apply_custom_annotation(key)==S::Unsupported);
    check(copy->build(s1)==S::Ok && s1->get_custom_annotation_count()==1);
    check(s1->get_all_members_by_name(by_name)==S::Ok && by_name.size()==2);
    check(s1->get_all_members(&by_id)==S::Ok && by_id.size()==2);
    check(s1->get_custom_annotation(0,read)==S::Ok);
    DescriptorComparisonResult result=DescriptorComparisonResult::NotEqual;
    check(copy->compare_properties(*s1,result)==S::Ok && result==DescriptorComparisonResult::Unavailable);

}
