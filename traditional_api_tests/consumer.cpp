// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/traditional/DynamicType.hpp>
#include <stdexcept>
#include <type_traits>
using namespace dds::xtypes::traditional;
static void check_at(bool value,int line) {if(!value)throw std::runtime_error("Traditional consumer line "+std::to_string(line));}
#define check(...) check_at((__VA_ARGS__),__LINE__)
int main() {
    static_assert(TK_STRUCTURE==0x51 && TK_INT8==0x0c && sizeof(UnionCaseLabelSeq::value_type)==4);
    static_assert(!std::is_copy_constructible_v<DynamicType> && !std::is_move_constructible_v<DynamicTypeMember>);
    const auto factory=DynamicTypeBuilderFactory::get_instance();
    auto i=factory->get_primitive_type(TK_INT32);
    {
        // builder/type wrapper는 직접 이동되거나 복사되지 않는다. 실제
        // 불완전한 enum draft의 실패는 이미 발행된 결과를 그대로 유지한다.
        static_assert(!std::is_move_constructible_v<DynamicTypeBuilder>);
        TypeDescriptor incomplete;
        incomplete.kind=TK_ENUM;incomplete.name="IncompleteFixture";
        auto original=factory->create_type(&incomplete);
        auto saved=i;
        check(bool(original) && original->build(saved)!=RETCODE_OK && saved==i);
        check(original->add_member(nullptr)==RETCODE_BAD_PARAMETER);
        auto retained=preview_detail::Access::get(saved);
        saved.reset();
        check(retained && retained->get_kind()==dds::xtypes::detail::Kind::Int32);
    }
    const auto b=factory->get_primitive_type(TK_BOOLEAN);
    check(i && b && i->get_name()=="Int32" && i->get_kind()==TK_INT32 && i->get_member_count()==0);
    check(!factory->get_primitive_type(TK_STRUCTURE) && !factory->get_primitive_type(0xff));
    TypeDescriptor type;check(i->get_descriptor(type)==RETCODE_OK && type.kind==TK_INT32 && type.is_consistent());
    TypeDescriptor copied;check(copied.copy_from(&type)==RETCODE_OK && copied.equals(&type));
    check(copied.copy_from(nullptr)==RETCODE_BAD_PARAMETER && copied.equals(&type));
    type.kind=TK_STRUCTURE;type.name="Record";type.extensibility_kind=MUTABLE;
    // DEF-09: public type and descriptor equality agree on a definite mismatch.
    auto final_desc=type;final_desc.extensibility_kind=FINAL;
    const auto final_type=factory->create_type(&final_desc)->build();
    const auto mutable_type=factory->create_type(&type)->build();
    bool mismatch=true;check(final_type->compare(mutable_type,mismatch)==RETCODE_OK && !mismatch);
    mismatch=true;check(final_desc.compare(&type,mismatch)==RETCODE_OK && !mismatch);
    auto builder=factory->create_type(&type);check(builder && builder->get_member_count()==0 && builder->get_kind()==TK_STRUCTURE);
    MemberDescriptor m;m.name="value";m.id=9;m.type=i;m.default_value="42";m.is_key=true;m.is_must_understand=true;
    bool consistent=false;check(m.check_consistency(TK_STRUCTURE,true,consistent)==RETCODE_OK && consistent);
    check(m.check_consistency(consistent)==RETCODE_UNSUPPORTED && consistent);
    bool ownerless=false;try {(void)m.is_consistent();}catch(const preview_detail::StatusError& e){ownerless=e.code==RETCODE_UNSUPPORTED;}check(ownerless);
    MemberDescriptor invalid;consistent=true;check(invalid.check_consistency(consistent)==RETCODE_OK && !consistent && !invalid.is_consistent());
    consistent=false;check(m.check_consistency(builder->build(),true,consistent)==RETCODE_OK && consistent);
    check(builder->add_member(&m)==RETCODE_OK);
    DynamicTypeMemberRef live;check(builder->get_member(live,9)==RETCODE_OK && live->get_id()==9);
    auto root=builder->build();check(root && root->get_member_count()==1 && root->get_name()=="Record");
    DynamicTypeMemberRef member;check(root->get_member_by_name(member,"value")==RETCODE_OK);
    MemberDescriptor reflected;check(member->get_descriptor(reflected)==RETCODE_OK && reflected.equals(&m));
    consistent=false;check(reflected.check_consistency(root,false,consistent)==RETCODE_OK && consistent);
    check(reflected.check_consistency(root,true,consistent)==RETCODE_OK && !consistent);
    auto edited_descriptor=reflected;edited_descriptor.index=99;
    check(edited_descriptor.check_consistency(root,false,consistent)==RETCODE_OK && !consistent);
    edited_descriptor=reflected;edited_descriptor.name="other";
    check(edited_descriptor.check_consistency(root,false,consistent)==RETCODE_OK && !consistent);
    check(reflected.check_consistency(DynamicTypeRef{},false,consistent)==RETCODE_BAD_PARAMETER && !consistent);
    check(root->get_member_by_index(member,99)==RETCODE_BAD_PARAMETER && member->get_id()==9);
    check(builder->add_member(&m)==RETCODE_BAD_PARAMETER && builder->get_member_count()==1);
    m.name="second";m.id=MEMBER_ID_INVALID;m.default_value.clear();m.is_key=false;m.is_must_understand=false;m.type=b;m.index=0;
    check(builder->add_member(&m)==RETCODE_OK && builder->get_member_count()==2 && root->get_member_count()==1);
    check(live->get_descriptor(reflected)==RETCODE_OK && reflected.index==1);
    check(builder->get_member_by_index(live,0)==RETCODE_OK && live->get_id()==10);
    {
        TypeDescriptor derived=type;derived.name="DerivedRecord";derived.base_type=root;
        auto derived_builder=factory->create_type(&derived);
        const auto derived_type=derived_builder->build();
        MemberDescriptor local;local.name="local";local.type=i;local.index=1;local.is_key=true;
        consistent=true;
        check(local.check_consistency(derived_type,true,consistent)==RETCODE_OK && !consistent);
        check(derived_builder->add_member(&local)==RETCODE_BAD_PARAMETER && derived_builder->get_member_count()==1);
        local.is_key=false;
        check(local.check_consistency(derived_type,true,consistent)==RETCODE_OK && consistent);
        check(derived_builder->add_member(&local)==RETCODE_OK && derived_builder->get_member_count()==2);
    }
    DynamicTypeMembersById ids;DynamicTypeMembersByName names;
    check(builder->get_all_members(ids)==RETCODE_OK && ids.size()==2 && ids.at(9)->get_name()=="value");
    check(builder->get_all_members_by_name(names)==RETCODE_OK && names.size()==2 && names.at("second")->get_id()==10);
    check(root->get_all_members(ids)==RETCODE_OK && ids.size()==1);
    check(root->get_all_members_by_name(names)==RETCODE_OK && names.size()==1);
    check(!builder->equals(root));
    auto clone=factory->create_type_copy(root);check(bool(clone));bool equal=true;const auto eq=clone->compare(root,equal);check((eq==RETCODE_OK && equal) || (eq==RETCODE_UNSUPPORTED && equal));
    builder.reset();check(live->get_descriptor(reflected)==RETCODE_PRECONDITION_NOT_MET && reflected.id==9);
    auto survivor=root;check(factory->delete_type(root)==RETCODE_OK && !root && survivor->get_name()=="Record");
    survivor.reset();check(member->get_descriptor(reflected)==RETCODE_OK && reflected.id==9);
    check(factory->delete_type(i)==RETCODE_OK && i);
    // Primitive, bounded collections and absent implicit name policy.
    const auto str=factory->create_string_type(16)->build();check(str->get_descriptor(type)==RETCODE_OK && type.bound==BoundSeq{16} && type.element_type->get_kind()==TK_CHAR8);
    check(factory->create_wstring_type(0)->build()->get_kind()==TK_STRING16);
    const auto seq=factory->create_sequence_type(i,20)->build();check(seq->get_descriptor(type)==RETCODE_OK && type.element_type->equals(i));
    consistent=false;check(type.check_consistency(consistent)==RETCODE_OK && consistent && seq->get_name()==type.name);
    const auto recreated=factory->create_type(&type);check(recreated && recreated->build()->equals(seq));
    type.name="Other";check(!type.is_consistent() && !factory->create_type(&type));
    check(factory->create_array_type(b,{2,3})->build()->get_descriptor(type)==RETCODE_OK && type.bound==BoundSeq({2,3}));
    check(factory->create_map_type(i,b,7)->build()->get_descriptor(type)==RETCODE_OK && type.key_element_type->equals(i));
    check(!factory->create_sequence_type({},1) && !factory->create_array_type(i,{0}));
    // 가져온 Complete 객체와 기존 스냅샷은 빌더 수정의 영향을 받지 않는다.
    namespace object=dds::xtypes::type_object_preview;
    const object::CompleteStructType external{4,{"Import::Record"},{},
        {{4,1,{native::Kind::Int32},"original"}}};
    auto imported=factory->create_type_w_type_object(external);
    check(imported && imported->get_name()=="Import::Record");
    const auto imported_before=imported->build();
    check(imported_before && imported_before->get_member_count()==1);
    MemberDescriptor added;
    added.name="added";added.id=7;added.type=b;
    check(imported->add_member(&added)==RETCODE_OK && imported->build()->get_member_count()==2);
    check(imported_before->get_member_count()==1 && external.members.size()==1);
    object::CompleteHash unresolved;
    unresolved.bytes[0]=1;
    check(!factory->create_type_w_type_object(object::CompleteAliasType{{"Missing"},{unresolved}}));
    {
        object::CompleteHash hash{};
        hash.bytes[0]=0x12;
        const object::CompleteComponentMemberId root_id{hash,2,1};
        const object::CompleteComponentMemberId sequence_id{hash,2,2};
        const object::CompleteStructType recursive{2,{"Recursive"},{},{{1,1,{sequence_id},"children"}}};
        const object::CompleteSequenceType sequence{0,32,{},1,{object::CompleteComponentMemberId{{},2,1}}};
        const object::CompleteComponents closure{{hash.bytes,{recursive,sequence}}};
        auto recursive_builder=factory->create_type_from_complete_component(root_id,closure);
        check(bool(recursive_builder));
        const auto original=recursive_builder->build();
        check(original && original->get_member_count()==1);
        DynamicTypeMemberRef children;
        MemberDescriptor descriptor;
        TypeDescriptor collection;
        check(original->get_member(children,1)==RETCODE_OK && children->get_descriptor(descriptor)==RETCODE_OK);
        check(descriptor.type->get_descriptor(collection)==RETCODE_OK &&
              collection.bound==BoundSeq{32} && collection.element_type->get_name()=="Recursive");
        MemberDescriptor new_value;
        new_value.name="value";new_value.id=2;new_value.type=i;
        check(recursive_builder->add_member(&new_value)==RETCODE_OK);
        const auto edited_type=recursive_builder->build();
        check(edited_type && edited_type->get_member_count()==2 && original->get_member_count()==1);
        check(edited_type->get_member(children,1)==RETCODE_OK && children->get_descriptor(descriptor)==RETCODE_OK &&
              descriptor.type->get_descriptor(collection)==RETCODE_OK && collection.element_type->get_member_count()==2);
        const object::CompleteAliasType alias{{"Forest"},{root_id}};
        const auto alias_builder=factory->create_type_w_type_object(alias,{},closure);
        check(alias_builder && alias_builder->build()->get_kind()==TK_ALIAS);
        check(!factory->create_type_from_complete_component(root_id,{}));
    }
    {
        const object::CompleteMapType map{0,23,{},1,{native::Kind::UInt32},1,{native::Kind::Int32}};
        const auto map_builder=factory->create_type_w_type_object(map);
        check(bool(map_builder));
        const auto map_type=map_builder->build();
        TypeDescriptor descriptor;
        check(map_type && map_type->get_kind()==TK_MAP && map_type->get_descriptor(descriptor)==RETCODE_OK &&
              descriptor.bound==BoundSeq{23} && descriptor.key_element_type->get_kind()==TK_UINT32 &&
              descriptor.element_type->get_kind()==TK_INT32);
        auto invalid_map=map;invalid_map.has_key_annotations=true;
        check(!factory->create_type_w_type_object(invalid_map));
    }
    {
        const object::CompleteArrayType array{0,{2,256},{},1,{native::Kind::Int32}};
        const auto array_builder=factory->create_type_w_type_object(array);
        check(bool(array_builder));
        const auto array_type=array_builder->build();
        TypeDescriptor descriptor;
        check(array_type && array_type->get_kind()==TK_ARRAY && array_type->get_descriptor(descriptor)==RETCODE_OK &&
              descriptor.bound==BoundSeq{2,256} && descriptor.element_type->get_kind()==TK_INT32);
        auto invalid_array=array;invalid_array.dimensions={0};
        check(!factory->create_type_w_type_object(invalid_array));
    }
    // Annotation schema and value APIs, including copied values and output preservation.
    TypeDescriptor tag;tag.kind=TK_ANNOTATION;tag.name="Tag";
    auto annotation=factory->create_type(&tag);check(bool(annotation));
    MemberDescriptor parameter;parameter.name="value";parameter.type=i;parameter.default_value="3";
    check(annotation->add_member(&parameter)==RETCODE_OK);
    auto schema=annotation->build();check(schema && schema->get_kind()==TK_ANNOTATION);
    AnnotationDescriptor a;a.type(schema);check(a.set_value("value","5")==RETCODE_OK && a.is_consistent());
    AnnotationDescriptor ac;check(ac.copy_from(&a)==RETCODE_OK && ac.equals(&a) && ac.type()->equals(schema));
    ObjectName value="unchanged";check(ac.get_value(value,"missing")==RETCODE_NO_DATA && value=="unchanged");
    check(ac.get_value(value,"value")==RETCODE_OK && value=="5");
    Parameters all;check(ac.get_all_value(all)==RETCODE_OK && all.at("value")=="5");
    check(clone->apply_annotation(&a)==RETCODE_OK && clone->get_annotation_count()==1);
    check(clone->apply_annotation_to_member(9,&a)==RETCODE_OK);
    check(clone->apply_annotation_to_member(99,&a)==RETCODE_BAD_PARAMETER && clone->apply_annotation_to_member(9,nullptr)==RETCODE_BAD_PARAMETER);
    check(member->get_annotation_count()==0);
    DynamicTypeMemberRef tagged;check(clone->get_member(tagged,9)==RETCODE_OK && tagged->get_annotation_count()==1);
    check(tagged->get_annotation(ac,0)==RETCODE_OK && ac.equals(&a));
    auto annotated=clone->build();check(annotated->get_annotation_count()==1 && annotated->get_annotation(ac,0)==RETCODE_OK && ac.equals(&a));
    check(annotated->get_annotation(ac,1)==RETCODE_BAD_PARAMETER && ac.equals(&a));
    VerbatimTextDescriptor v{"before-declaration","text"},vc;check(vc.copy_from(&v)==RETCODE_OK && vc.equals(&v) && vc.is_consistent());
    check(annotated->get_verbatim_text_count()==0 && annotated->get_verbatim_text(vc,0)==RETCODE_BAD_PARAMETER && vc.equals(&v));
    // Union, bitmask and enumeration construction.
    TypeDescriptor u;u.kind=TK_UNION;u.name="Choice";u.discriminator_type=i;
    auto ub=factory->create_type(&u);check(bool(ub));
    DynamicTypeRef keep=annotated;check(ub->build(keep)!=RETCODE_OK && keep==annotated);
    MemberDescriptor branch;branch.name="choice";branch.type=b;branch.label={-3,8};
    check(ub->add_member(&branch)==RETCODE_OK);
    auto choice=ub->build();check(choice && choice->get_member_by_name(member,"choice")==RETCODE_OK);
    check(member->get_descriptor(reflected)==RETCODE_OK && reflected.label==branch.label);
    auto mask=factory->create_bitmask_type(8);check(mask && !factory->create_bitmask_type(65));
    MemberDescriptor flag;flag.name="flag";flag.type=b;check(mask->add_member(&flag)==RETCODE_OK);
    auto flags=mask->build();check(flags && flags->get_member_by_index(member,0)==RETCODE_OK && member->get_id()==MEMBER_ID_INVALID);
    std::uint32_t position=99;std::int32_t numeric=99;
    check(member->get_bit_flag_position(position)==RETCODE_OK && position==0);
    check(member->get_enum_literal_value(numeric)==RETCODE_PRECONDITION_NOT_MET && numeric==99);
    TypeDescriptor en;en.kind=TK_ENUM;en.name="E";auto eb=factory->create_type(&en);check(eb && !eb->build());
    flag.type.reset();check(eb->add_member(&flag)==RETCODE_BAD_PARAMETER);
    // The explicitly named extension bootstraps a valid nonempty enum.
    // The standard descriptor path still rejects nil and mismatched types.
    check(eb->add_enum_literal("bad name",0,0)==RETCODE_BAD_PARAMETER && eb->get_member_count()==0);
    keep=choice;check(eb->build(keep)!=RETCODE_OK && keep==choice);
    check(ub->add_enum_literal("WrongKind",0,0)==RETCODE_PRECONDITION_NOT_MET);
    check(mask->add_enum_literal("WrongKind",0,0)==RETCODE_PRECONDITION_NOT_MET);
    check(eb->add_enum_literal("First",0,99)==RETCODE_OK);
    const auto seed=eb->build();check(seed && seed->get_kind()==TK_ENUM && seed->get_member_count()==1);
    check(seed->get_member_by_index(member,0)==RETCODE_OK && member->get_name()=="First");
    check(member->get_enum_literal_value(numeric)==RETCODE_OK && numeric==0);
    position=99;check(member->get_bit_flag_position(position)==RETCODE_PRECONDITION_NOT_MET && position==99);
    check(member->get_descriptor(reflected)==RETCODE_OK && reflected.type && reflected.type->equals(seed));
    check(eb->add_enum_literal("First",1,99)==RETCODE_BAD_PARAMETER);
    check(eb->add_enum_literal("DuplicateValue",0,99)==RETCODE_BAD_PARAMETER && eb->get_member_count()==1);
    MemberDescriptor next;next.name="Next";next.index=99;next.type=i;
    check(eb->add_member(&next)==RETCODE_BAD_PARAMETER);
    next.type=seed;check(eb->add_member(&next)==RETCODE_OK && eb->get_member_count()==2);
    next.name="Stale";check(eb->add_member(&next)==RETCODE_BAD_PARAMETER && eb->get_member_count()==2);
    check(eb->add_enum_literal("Negative",-1,0)==RETCODE_OK);
    const auto expanded=eb->build();check(expanded && expanded->get_member_count()==3 && seed->get_member_count()==1);
    check(expanded->get_member_by_index(member,0)==RETCODE_OK && member->get_name()=="Negative");
    check(member->get_enum_literal_value(numeric)==RETCODE_OK && numeric==-1);
    check(eb->apply_annotation_to_enumerated_member(0,&a)==RETCODE_OK);
    check(eb->apply_annotation_to_enumerated_member(99,&a)==RETCODE_BAD_PARAMETER && eb->apply_annotation_to_enumerated_member(0,nullptr)==RETCODE_BAD_PARAMETER);
    check(eb->apply_annotation_to_member(0,&a)!=RETCODE_OK && member->get_annotation_count()==0);
    check(eb->get_member_by_index(tagged,0)==RETCODE_OK && tagged->get_annotation_count()==1 && tagged->get_annotation(ac,0)==RETCODE_OK && ac.equals(&a));
    check(tagged->get_enum_literal_value(numeric)==RETCODE_OK && numeric==-1);
    check(expanded->get_member_by_index(member,2)==RETCODE_OK && member->get_name()=="Next");
    check(eb->add_enum_literal("DuplicateImplicit",1,99)==RETCODE_BAD_PARAMETER && eb->get_member_count()==3);
    // A second empty builder can use a complete prospective self-type via
    // standard add_member. No incomplete DynamicType is ever published.
    auto same=factory->create_type(&en);next.name="First";next.type=seed;
    check(same->add_member(&next)==RETCODE_OK && same->build()->equals(seed));
    auto maximum=factory->create_type(&en);
    check(maximum->add_enum_literal("Max",(std::numeric_limits<std::int32_t>::max)(),0)==RETCODE_OK);
    const auto max_type=maximum->build();next.name="Overflow";next.type=max_type;
    check(maximum->add_member(&next)==RETCODE_BAD_PARAMETER && maximum->get_member_count()==1);
    check(factory->delete_instance()==RETCODE_OK && factory->get_instance()==factory);
}
