#include <dds/xtypes/detail/BindingFacade.hpp>
#include "allocation_failure_fixture.hpp"
using namespace dds::xtypes::detail;
namespace bc=dds::xtypes::detail::binding_candidate;
int main() {
    const ArenaLimits limits{{32,128},10000};using S=bc::Status;using C=DescriptorComparisonResult;using Site=AnnotationSiteKind;
    TypeDescriptorProperties d;d.kind=Kind::Enum;d.name="Color";
    bc::BuilderHandle t,m;
    check(bc::traditional::DynamicTypeBuilderFactory::create_type(&d,&t,limits)==S::Ok);
    check(bc::modern::DynamicTypeBuilderFactory::create_type(d,m,limits)==S::Ok);
    EnumLiteral red{"Red",-3,true},blue{"Blue",7};
    check(t->add_enum_literal(&red,0)==S::Ok && m->add_enum_literal(red,0)==S::Ok);
    bc::MemberRef live;check(t->get_member_by_name(&live,"Red")==S::Ok);
    bc::TypeHandle old,current,other;check(t->build(&old)==S::Ok);
    check(t->add_enum_literal(&blue,0)==S::Ok && m->add_enum_literal(blue,0)==S::Ok);
    check(t->build(current)==S::Ok && m->build(other)==S::Ok);
    check(current->same_resolved_type(*other) && old->get_member_count()==1);
    MemberDescriptorProperties md;MemberConstructionOptions flags;EnumLiteral result;
    check(live->get_descriptor(&md,&flags)==S::Ok && md.index==1 && !md.id && md.type.type && md.type.kind()==Kind::Enum);
    check(live->get_enum_literal(&result)==S::Ok && result.value==-3 && result.is_default);
    bc::MembersById by_id;bc::MembersByName by_name;
    check(current->get_all_members(by_id)==S::Ok && by_id.empty());
    check(current->get_all_members_by_name(&by_name)==S::Ok && by_name.size()==2);
    check(t->add_enum_literal(EnumLiteral{"Duplicate",7},0)==S::BadParameter);
    check(t->add_enum_literal(EnumLiteral{"Red",8},0)==S::BadParameter);
    check(t->add_enum_literal(EnumLiteral{"Other",8,true},0)==S::BadParameter);
    check(t->add_enum_literal(nullptr,0)==S::BadParameter);
    check(t->build(other)==S::Ok && current->same_resolved_type(*other));
    check(DescriptorComparison().types(current->model_type(),other->model_type())==C::Unavailable);
    check(DescriptorComparison().types(old->model_type(),current->model_type())==C::NotEqual);
    TypeDescriptorProperties bm;bm.kind=Kind::Bitmask;bm.name="Flags";bm.bound={8};bm.element_type.implicit=Kind::Boolean;
    check(bc::modern::DynamicTypeBuilderFactory::create_type(bm,m,limits)==S::Ok);
    BitFlag ready{"Ready",7},busy{"Busy",0};
    check(m->add_bit_flag(ready,0)==S::Ok && m->add_bit_flag(&busy,0)==S::Ok);
    check(m->add_bit_flag(BitFlag{"Bad",8},1)==S::BadParameter && m->add_bit_flag(BitFlag{"Duplicate",7},1)==S::BadParameter);
    check(m->add_enum_literal(red,0)==S::BadParameter && t->add_bit_flag(ready,0)==S::BadParameter);
    check(m->build(other)==S::Ok && other->get_member_count()==2);
    check(other->get_member_by_name(live,"Ready")==S::Ok && live->get_descriptor(md,flags)==S::Ok);
    check(md.index==1 && !md.id && md.type.implicit==Kind::Boolean && !md.default_value);
    BitFlag bit;check(live->get_bit_flag(&bit)==S::Ok && bit.position==7);
    check(live->get_enum_literal(result)==S::Precondition);
    auto i=TypeBuilderFactoryCore::get_primitive_type(Kind::Int32,limits);
    auto tag=std::make_shared<const AnnotationDeclaration>(i.arena(),"Tag",std::vector<AnnotationParameter>{{"x",i.node(),AnnotationValue{std::int64_t{1}}}});
    TypeBuilderCore e(limits);e.define_type(EnumSpec{"Tagged",8,Extensibility::Final,{{"A",1},{"B",2}}});
    e.apply_annotation_to_member(Site::EnumLiteral,1,tag);
    BuiltinTextBuilder text;text.add_verbatim("keep","*",VerbatimPlacement::BeforeDeclaration);
    e.set_builtin_text(Site::EnumLiteral,1,text.freeze());
    auto base=e.build();auto copy=TypeBuilderFactoryCore::create_type_copy(base.model_type(),limits);
    copy->apply_annotation_to_member(Site::EnumLiteral,0,tag);
    auto original=copy->effective_member_by_index(1).value();
    copy->insert_enumerated_member(1,EnumLiteral{"C",3});check(!original.valid());
    check(copy->effective_member_by_index(0)->custom_annotations().size()==1 && copy->effective_member_by_index(1)->custom_annotations().empty());
    check(copy->effective_member_by_index(2)->custom_annotations().size()==1);
    copy->insert_enumerated_member(0,EnumLiteral{"D",4});
    auto shifted=copy->build();check(shifted.get_member_by_index(3)->builtin_text()->verbatim().at(0).text=="keep");
    check(shifted.get_member_by_index(3)->custom_annotations().size()==1 && shifted.get_member_by_index(2)->custom_annotations().empty());
    check(base.get_member_by_index(1)->get_name()=="B");
    auto positions=sweep([&](std::size_t n){
        auto target=TypeBuilderFactoryCore::create_type_copy(base.model_type(),limits);
        const bool failed=fail_at(n,[&]{target->insert_enumerated_member(0,EnumLiteral{"New",5});});
        if (failed) {check(target->build().same_resolved_type(base));target->insert_enumerated_member(0,EnumLiteral{"New",5});}
        auto value=target->build();check(value.get_member_count()==3 && value.get_member_by_index(2)->custom_annotations().size()==1);return failed;
    });
    std::cout<<"enumerated insertion allocation positions: "<<positions<<'\n';
}
