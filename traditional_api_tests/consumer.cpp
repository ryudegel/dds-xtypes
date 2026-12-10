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
    const auto b=factory->get_primitive_type(TK_BOOLEAN);
    check(i && b && i->get_name()=="Int32" && i->get_kind()==TK_INT32 && i->get_member_count()==0);
    check(!factory->get_primitive_type(TK_STRUCTURE) && !factory->get_primitive_type(0xff));
    TypeDescriptor type;check(i->get_descriptor(type)==RETCODE_OK && type.kind==TK_INT32 && type.is_consistent());
    TypeDescriptor copied;check(copied.copy_from(&type)==RETCODE_OK && copied.equals(&type));
    check(copied.copy_from(nullptr)==RETCODE_BAD_PARAMETER && copied.equals(&type));
    type.kind=TK_STRUCTURE;type.name="Record";type.extensibility_kind=MUTABLE;
    auto builder=factory->create_type(&type);check(builder && builder->get_member_count()==0 && builder->get_kind()==TK_STRUCTURE);
    MemberDescriptor m;m.name="value";m.id=9;m.type=i;m.default_value="42";m.is_key=true;m.is_must_understand=true;
    bool consistent=false;check(m.check_consistency(TK_STRUCTURE,true,consistent)==RETCODE_OK && consistent);
    check(builder->add_member(&m)==RETCODE_OK);
    DynamicTypeMemberRef live;check(builder->get_member(live,9)==RETCODE_OK && live->get_id()==9);
    auto root=builder->build();check(root && root->get_member_count()==1 && root->get_name()=="Record");
    DynamicTypeMemberRef member;check(root->get_member_by_name(member,"value")==RETCODE_OK);
    MemberDescriptor reflected;check(member->get_descriptor(reflected)==RETCODE_OK && reflected.equals(&m));
    check(root->get_member_by_index(member,99)==RETCODE_BAD_PARAMETER && member->get_id()==9);
    check(builder->add_member(&m)==RETCODE_BAD_PARAMETER && builder->get_member_count()==1);
    m.name="second";m.id=MEMBER_ID_INVALID;m.default_value.clear();m.is_key=false;m.is_must_understand=false;m.type=b;m.index=0;
    check(builder->add_member(&m)==RETCODE_OK && builder->get_member_count()==2 && root->get_member_count()==1);
    check(live->get_descriptor(reflected)==RETCODE_OK && reflected.index==1);
    check(builder->get_member_by_index(live,0)==RETCODE_OK && live->get_id()==10);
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
    auto annotated=clone->build();check(annotated->get_annotation_count()==1 && annotated->get_annotation(ac,0)==RETCODE_OK && ac.equals(&a));
    check(annotated->get_annotation(ac,1)==RETCODE_BAD_PARAMETER && ac.equals(&a));
    VerbatimTextDescriptor v{"before-declaration","text"},vc;check(vc.copy_from(&v)==RETCODE_OK && vc.equals(&v) && vc.is_consistent());
    check(annotated->get_verbatim_text_count()==0 && annotated->get_verbatim_text(vc,0)==RETCODE_BAD_PARAMETER && vc.equals(&v));
    // Union and bitmask member construction; enum bootstrap remains restricted.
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
    TypeDescriptor en;en.kind=TK_ENUM;en.name="E";auto eb=factory->create_type(&en);check(eb && !eb->build());
    flag.type.reset();check(eb->add_member(&flag)==RETCODE_BAD_PARAMETER);
    check(factory->delete_instance()==RETCODE_OK && factory->get_instance()==factory);
}
