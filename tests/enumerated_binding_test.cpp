// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/BindingMapping.hpp>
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
    bool consistent=false;check(live->check_descriptor_consistency(&consistent)==S::Ok && consistent);
    check(bc::modern::MemberReference(live).check_descriptor_consistency());
    check(bc::modern::MemberReference(live).enum_literal().value==-3);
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
    check(live->check_descriptor_consistency(consistent)==S::Ok && consistent);
    check(bc::modern::MemberReference(live).bit_flag().position==7);
    check(live->check_descriptor_consistency(nullptr)==S::BadParameter);
    check(live->get_enum_literal(result)==S::Precondition);
    // Cross-binding equals uses the same verified enumeration projection.
    // DCR-655 compares resolved schemas when descriptor evidence is unavailable.
    // A retained builtin occurrence is distinct from an unannotated edit.
    const auto comparable=[&](bool mask,bool retain,std::string literal) {
        TypeBuilderCore owner(limits);
        if (mask) {
            owner.define_type(BitmaskSpec{"ComparableMask",64,Extensibility::Appendable,{{"Flag",0}}});
            if (retain) apply_builtin_lexical_annotation(owner,Site::BitFlag,0,"position",{{"value",std::move(literal)}},limits);
            else owner.set_bit_position(0,63);
        } else {
            owner.define_type(EnumSpec{"ComparableEnum",32,Extensibility::Appendable,{{"Literal",0}}});
            if (retain) apply_builtin_lexical_annotation(owner,Site::EnumLiteral,0,"value",{{"value",std::move(literal)}},limits);
            else owner.set_enum_value(0,-3);
        }
        return bc::modern::TypeReference(std::make_shared<const bc::DynamicType>(owner.build().model_type()));
    };
    for (bool mask:{false,true}) {
        const auto a=comparable(mask,true,mask?"63":"-3"),b=comparable(mask,true,mask?"63":"-3"),
            c=comparable(mask,true,mask?"0x3f":"-0x3"),unknown=comparable(mask,false,"");
        check(a.equals(b) && !a.equals(c));
        check(a.member_by_index(0).equals(b.member_by_index(0)));
        const auto av=a.member_by_index(0).annotation(0),bv=b.member_by_index(0).annotation(0),cv=c.member_by_index(0).annotation(0);
        check(DescriptorComparison().annotation_equality(av,bv)==EqualityDecision::Equal);
        check(DescriptorComparison().annotation_equality(av,cv)==EqualityDecision::NotEqual);
        bool annotation_equal=false;
        check(bc::traditional::AnnotationDescriptorOperations::equals(&av,&bv,&annotation_equal)==0 && annotation_equal);
        check(a.member_by_index(0).annotation_descriptor(0).equals(b.member_by_index(0).annotation_descriptor(0)));
        check(!a.member_by_index(0).annotation_descriptor(0).equals(c.member_by_index(0).annotation_descriptor(0)));
        check(bc::traditional::AnnotationDescriptorOperations::equals(&av,&bv,&annotation_equal,0)==5 && annotation_equal);
        if (!mask) {
            auto copy=av;check(copy.is_contextual_builtin_projection());
            check(DescriptorComparison().annotation_equality(av,copy)==EqualityDecision::Equal);
            copy.set_type(av.type()); // same concrete schema, not verified contextual origin
            check(DescriptorComparison().annotation_equality(av,copy)==EqualityDecision::Unavailable);
            const auto wrong=make_contextual_builtin_declaration("default",TypeBuilderFactoryCore::get_primitive_type(Kind::Int32,limits),limits);
            check(DescriptorComparison().annotation_equality(av,AnnotationStringDescriptor::restore(wrong,av.values(),{},true))==EqualityDecision::NotEqual);
            // Same spelling and contextual flag do not establish the schema.
            TypeArenaBuilder forged(limits);const auto field=forged.reserve_node(),root=forged.reserve_node();
            forged.define_node(field,PrimitiveSpec{Kind::UInt32});
            forged.define_node(root,AnnotationSpec{"value",{{"value",field,{},0}}});
            const auto wrong_domain=std::make_shared<const AnnotationDeclaration>(forged.freeze(),root);
            const auto forged_value=AnnotationStringDescriptor::restore(wrong_domain,av.values(),{},true);
            check(DescriptorComparison().annotation_equality(av,forged_value)==EqualityDecision::Unavailable);
            check(bc::traditional::AnnotationDescriptorOperations::equals(&av,&forged_value,&annotation_equal)==2 && annotation_equal);
        }
        bool equal=false;check(bc::traditional::return_code(a.native()->equal_to(b.native().get(),&equal))==0 && equal);
        check(bc::traditional::return_code(a.native()->equal_to(unknown.native().get(),&equal))==0 && !equal);
        check(!a.equals(unknown) && !unknown.equals(a));
    }
    // Retain verbatim at the declaration and enumerator/flag, including
    // defaulted language/placement, explicit scope and application order.
    for (bool mask:{false,true}) {
        const auto site=mask?Site::BitFlag:Site::EnumLiteral;
        const auto annotated=[&](std::string text,bool reverse=false) {
            TypeBuilderCore owner(limits);
            if (mask) owner.define_type(BitmaskSpec{"TextMask",64,Extensibility::Appendable,{{"Flag",0}}});
            else owner.define_type(EnumSpec{"TextEnum",32,Extensibility::Appendable,{{"Literal",0}}});
            apply_builtin_lexical_annotation(owner,Site::Type,0,"verbatim",{{"text","root"}},limits);
            apply_builtin_lexical_annotation(owner,site,0,mask?"position":"value",{{"value",mask?"63":"-3"}},limits);
            const AnnotationLexicalValues first_text{{"text",std::move(text)}};
            const AnnotationLexicalValues second_text{{"text","second"},{"language","C++"},{"placement","::verbatim::AFTER_DECLARATION"}};
            apply_builtin_lexical_annotation(owner,site,0,"verbatim",reverse?second_text:first_text,limits);
            apply_builtin_lexical_annotation(owner,site,0,"verbatim",reverse?first_text:second_text,limits);
            return owner.build();
        };
        const auto left=annotated("first"),right=annotated("first"),changed=annotated("different"),reordered=annotated("first",true);
        const auto copy=TypeBuilderFactoryCore::create_type_copy(left.model_type(),limits)->build();
        check(DescriptorComparison().type_equality(left.model_type(),right.model_type())==EqualityDecision::Equal);
        check(DescriptorComparison().type_equality(left.model_type(),copy.model_type())==EqualityDecision::Equal);
        check(DescriptorComparison().member_equality(*left.get_member_by_index(0),*right.get_member_by_index(0))==EqualityDecision::Equal);
        check(DescriptorComparison().type_equality(left.model_type(),changed.model_type())==EqualityDecision::NotEqual);
        check(DescriptorComparison().type_equality(left.model_type(),reordered.model_type())==EqualityDecision::NotEqual);
        auto stale=TypeBuilderFactoryCore::create_type_copy(left.model_type(),limits);
        BuiltinTextBuilder edited;edited.add_verbatim("stale");stale->set_builtin_text(site,0,edited.freeze());
        const auto stale_view=stale->build();
        check(DescriptorComparison().type_equality(left.model_type(),stale_view.model_type())==EqualityDecision::Unavailable);
        check(DescriptorComparison().member_equality(*left.get_member_by_index(0),*stale_view.get_member_by_index(0))==EqualityDecision::Unavailable);
        bool exhausted=false;
        try {(void)DescriptorComparison(512).type_equality(left.model_type(),right.model_type());}
        catch (const std::length_error&) {exhausted=true;}
        check(exhausted);
    }
    // Both enumerated kinds accept FINAL/APPENDABLE through the common
    // annotation path and reject MUTABLE or duplicate extensibility.
    for (bool mask:{false,true}) {
        TypeBuilderCore owner(limits);
        if (mask) owner.define_type(BitmaskSpec{"ExtensibleMask",8,Extensibility::Appendable,{{"A",0}}});
        else owner.define_type(EnumSpec{"ExtensibleEnum",32,Extensibility::Appendable,{{"A",0}}});
        const auto source=bc::modern::TypeReference(std::make_shared<const bc::DynamicType>(owner.build().model_type()));
        const auto fresh=[&]{return bc::modern::ReferenceFactory::create_type_copy(source,limits);};
        auto a=fresh(),b=fresh(),c=fresh(),appended=fresh();
        AnnotationStringDescriptor final(make_builtin_declaration("final",limits)),app(make_builtin_declaration("appendable",limits)),
            ext(make_builtin_declaration("extensibility",limits)),mut(make_builtin_declaration("mutable",limits));
        ext.set_value("value","FINAL");
        a.apply_annotation(final);check(b.native()->apply_annotation(&final)==S::Ok);
        c.apply_annotation(ext);appended.apply_annotation(app);
        const auto af=a.build(),bf=b.build(),cf=c.build();
        check(af.descriptor().options.extensibility==AggregateExt::Final && af.equals(bf));
        check(!af.equals(cf) && cf.equals(bc::modern::ReferenceFactory::create_type_copy(cf,limits).build()));
        for (const auto spelling:{"extensibility::FINAL","::extensibility::FINAL"}) {
            auto left=fresh(),right=fresh();ext.set_value("value",spelling);
            left.apply_annotation(ext);check(right.native()->apply_annotation(&ext)==S::Ok);
            const auto l=left.build(),r=right.build();
            check(l.equals(r) && !l.equals(cf));
            bool same=false;check(l.native()->equal_to(r.native().get(),&same)==S::Ok && same);
        }
        check(!source.equals(appended.build()) && !source.equals(af));
        check(source.descriptor().options.extensibility==AggregateExt::Appendable && source.annotation_count()==0);
        check(af.annotation_count()==1 && af.annotation(0).type()->name()=="final");
        auto rejected=fresh();check(rejected.native()->apply_annotation(&mut)==S::BadParameter);
        check(rejected.build().equals(source));
        check(a.native()->apply_annotation(&app)==S::BadParameter && a.native()->apply_annotation(&final)==S::BadParameter);
        check(a.build().equals(af));
        auto bad=source.descriptor();bad.options.extensibility=AggregateExt::Mutable;
        bool valid=true;check(bc::traditional::TypeDescriptorOperations::check_subset(&bad.properties,&bad.options,&valid)==0 && !valid);
        check(!bad.check_subset());
        bool invalid=false;try {(void)bc::modern::ReferenceFactory::create_type(bad,limits);}catch(const bc::modern::InvalidArgumentError&) {invalid=true;}
        check(invalid);
    }
    // A prospective enum self reference must be a valid frozen enum and
    // exactly match the first-literal result, including retained metadata.
    // It is not a synthetic DynamicType for the incomplete builder.
    const auto enum_ref=[&](std::string name,std::uint32_t bound,Extensibility ext,
            std::vector<EnumLiteral> literals,bool tagged=false) {
        TypeBuilderCore owner(limits);owner.define_type(EnumSpec{std::move(name),bound,ext,std::move(literals)});
        if (tagged) {
            BuiltinTextBuilder annotation;annotation.add_verbatim("keep","*",VerbatimPlacement::BeforeDeclaration);
            owner.set_builtin_text(Site::Type,0,annotation.freeze());
        }
        return owner.build().model_type();
    };
    const auto expected=enum_ref("Color",32,Extensibility::Appendable,{{"First",0}});
    bc::BuilderHandle initial;
    check(bc::traditional::DynamicTypeBuilderFactory::create_type(&d,&initial,limits)==S::Ok);
    MemberDescriptorProperties first;first.name="First";first.index=99;
    const auto invalid_first=[&](const MemberDescriptorProperties& candidate) {
        check(initial->add_member(&candidate)==S::BadParameter && initial->get_member_count()==0);
        bc::TypeHandle preserved=old;check(initial->build(&preserved)!=S::Ok && preserved==old);
    };
    invalid_first(first); // nil type is never a self-reference shortcut
    for (const auto& incorrect:{enum_ref("Other",32,Extensibility::Appendable,{{"First",0}}),
            enum_ref("Color",8,Extensibility::Appendable,{{"First",0}}),
            enum_ref("Color",32,Extensibility::Final,{{"First",0}}),
            enum_ref("Color",32,Extensibility::Appendable,{{"Other",0}}),
            enum_ref("Color",32,Extensibility::Appendable,{{"First",1}}),
            enum_ref("Color",32,Extensibility::Appendable,{{"First",0,true}}),
            enum_ref("Color",32,Extensibility::Appendable,{{"First",0},{"Next",1}}),
            enum_ref("Color",32,Extensibility::Appendable,{{"First",0}},true)}) {
        first.type.type=incorrect;invalid_first(first);
    }
    first.type.type=expected;first.id=1;invalid_first(first);first.id.reset();
    check(initial->add_member(&first)==S::Ok && initial->get_member_count()==1);
    bc::TypeHandle first_result;check(initial->build(&first_result)==S::Ok);
    check(same_resolved_declaration(expected,first_result->model_type()));
    check(!expected.same_node(first_result->model_type()));
    bc::modern::TypeDescriptorValue first_desc;first_desc.properties=d;
    auto first_builder=bc::modern::ReferenceFactory::create_type(first_desc,limits);
    bc::modern::MemberDescriptorValue first_member;first_member.properties=first;
    first_builder.add_member(first_member);const auto first_frozen=first_builder.build();
    check(first_frozen.member_by_name("First").enum_literal().value==0);
    first_member.properties.name="Next";first_member.properties.type.type=first_frozen.native()->model_type();
    first_builder.add_member(first_member);
    check(first_builder.build().member_by_name("Next").enum_literal().value==1 && first_frozen.member_count()==1);
    // A mismatch must not discard already staged type metadata. Matching
    // metadata is retained from the actual draft, not copied from the reference.
    auto tagged_builder=create_descriptor_builder(d,limits);
    BuiltinTextBuilder staged_text;staged_text.add_verbatim("keep","*",VerbatimPlacement::BeforeDeclaration);
    tagged_builder->set_builtin_text(Site::Type,0,staged_text.freeze());
    bool mismatch=false;try {add_descriptor_member(*tagged_builder,first,limits);}
    catch (const std::invalid_argument&) {mismatch=true;}
    check(mismatch && tagged_builder->member_edit_count()==0 && tagged_builder->builtin_text()->verbatim().at(0).text=="keep");
    auto tagged_first=first;tagged_first.type.type=enum_ref("Color",32,Extensibility::Appendable,{{"First",0}},true);
    add_descriptor_member(*tagged_builder,tagged_first,limits);
    check(same_resolved_declaration(tagged_builder->build().model_type(),tagged_first.type.type));
    const auto first_failures=sweep([&](std::size_t n){
        auto attempt=bc::modern::ReferenceFactory::create_type(first_desc,limits);S status=S::Ok;
        const bool failed=fail_at(n,[&]{status=attempt.native()->add_member(&first);
            if (status==S::OutOfResources) throw std::bad_alloc();});
        if (failed) {
            check(attempt.member_count()==0);bc::TypeHandle preserved=old;
            check(attempt.native()->build(&preserved)!=S::Ok && preserved==old);
            check(attempt.native()->add_member(&first)==S::Ok);
        } else check(status==S::Ok);
        const auto result_type=attempt.build();
        check(same_resolved_declaration(expected,result_type.native()->model_type()));return failed;
    });
    std::cout<<"first enumeration insertion allocation sites: "<<first_failures<<'\n';
    // Descriptor-based implicit progression is a candidate policy; index
    // remains declaration order and retained numeric values are not renumbered.
    bc::modern::TypeDescriptorValue enum_desc;enum_desc.properties=d;
    auto enum_builder=bc::modern::ReferenceFactory::create_type(enum_desc,limits);
    const auto empty_desc=enum_builder.descriptor();check(empty_desc.properties.kind==Kind::Enum && empty_desc.properties.name=="Color");
    check(enum_builder.member_count()==0);
    enum_builder.add_enum_literal(EnumLiteral{"Seed",10},0);
    auto seed=enum_builder.build();bc::modern::MemberDescriptorValue em;
    em.properties.name="Next";em.properties.type.type=seed.native()->model_type();em.properties.index=99;
    enum_builder.add_member(em);auto with_next=enum_builder.build();
    check(with_next.member_by_name("Next").enum_literal().value==11);
    em.properties.name="WrongOwner";check(enum_builder.native()->add_member(&em.properties)==S::BadParameter);
    em.properties.type.type=with_next.native()->model_type();em.properties.name="First";em.properties.index=0;
    enum_builder.add_member(em);auto with_first=enum_builder.build();
    check(with_first.member_by_index(0).enum_literal().value==0 && with_first.member_by_name("Seed").enum_literal().value==10);
    check(seed.member_count()==1);
    auto enum_copy=bc::modern::ReferenceFactory::create_type_copy(with_first,limits);
    em.properties.type.type=with_first.native()->model_type();em.properties.name="Last";em.properties.index=100;
    check(enum_copy.native()->add_member(&em.properties)==S::Ok && enum_copy.build().member_by_name("Last").enum_literal().value==12);
    bc::modern::TypeDescriptorValue mask_desc;mask_desc.properties=bm;
    auto mask_builder=bc::modern::ReferenceFactory::create_type(mask_desc,limits);
    bc::modern::MemberDescriptorValue bm_member;bm_member.properties.name="Zero";bm_member.properties.type.implicit=Kind::Boolean;
    mask_builder.add_member(bm_member);mask_builder.add_bit_flag(BitFlag{"Seven",7},99);
    auto mask_before=mask_builder.build();bm_member.properties.name="One";bm_member.properties.index=1;
    check(mask_builder.native()->add_member(&bm_member.properties)==S::Ok);
    auto mask_after=mask_builder.build();check(mask_after.member_by_index(1).bit_flag().position==1 && mask_after.member_by_name("Seven").bit_flag().position==7);
    bm_member.properties.name="Overflow";bm_member.properties.index=100;check(mask_builder.native()->add_member(&bm_member.properties)==S::BadParameter);
    check(mask_before.member_count()==2 && mask_builder.build().member_count()==3);
    bm_member.properties.name="Collision";bm_member.properties.index=1;check(mask_builder.native()->add_member(&bm_member.properties)==S::BadParameter);
    bm_member.properties.name="NonBoolean";bm_member.properties.type.implicit=Kind::UInt32;check(mask_builder.native()->add_member(&bm_member.properties)==S::BadParameter);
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
