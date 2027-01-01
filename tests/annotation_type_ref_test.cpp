// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/BindingFacade.hpp>
#include "allocation_failure_fixture.hpp"
using namespace dds::xtypes::detail;
namespace bc=dds::xtypes::detail::binding_candidate;
namespace {
template<class E,class F> void rejects(F f) {try {f();} catch (const E&) {return;} check(false);}
}
int main() {
    const ArenaLimits limits{{64,128},100000};using S=bc::Status;
    auto p=TypeBuilderFactoryCore::get_primitive_type(Kind::Int32,limits);
    auto string=TypeBuilderFactoryCore::create_string_type(Kind::String8,32,limits);
    TypeBuilderCore a(limits);auto scalar=a.import_type(p),text=a.import_type(string);
    a.define_type(AnnotationSpec{"Tag",{{"count",a.local_id(scalar),AnnotationValue{std::int64_t{7}},17},
        {"message",a.local_id(text),AnnotationValue{std::string("text")},0},
        {"unknown",a.local_id(scalar),{}}}},{scalar,text,scalar});
    auto type=a.build();auto r=type.model_type();
    check(type.get_kind()==Kind::Annotation && type.get_member_count()==3);
    check(type.get_member(17)->get_name()=="count" && type.get_member(0)->index()==1);
    check(!type.get_member_by_name("unknown")->get_id());
    const auto member=type.get_member(17).value();check(member.get_type().arena()==r.arena());
    check(std::get<std::int64_t>(*member.default_selection().value)==7);
    auto decl=std::make_shared<const AnnotationDeclaration>(r.arena(),r.node());
    check(decl->annotation_node()==r.node() && &decl->parameters()==&std::get<AnnotationSpec>(r.spec()).parameters);
    check(std::get<std::int64_t>(decl->apply({})[0])==7);
    check(std::get<std::int64_t>(decl->apply({})[2])==0);
    rejects<std::invalid_argument>([&]{AnnotationDeclaration invalid(p.arena(),p.node());});
    auto clone=TypeBuilderFactoryCore::create_type_copy(r,limits);auto cloned=clone->build();
    check(cloned.same_resolved_type(type) && !cloned.model_type().same_node(r));
    check(clone->effective_member_by_id(17)->name()=="count" && clone->declared_member_index_by_id(0)==1);
    check(std::get<std::string>(*clone->effective_member_by_id(0)->explicit_default())=="text");
    rejects<std::logic_error>([&]{clone->insert_annotation_member(0,"new_member",{},p);});
    AnnotationStringDescriptor descriptor(decl);descriptor.set_value("count","0xA");
    AnnotationStringDescriptor from_ref;from_ref.set_type_ref(r);from_ref.set_value("count","0xA");
    check(from_ref.type_ref().same_snapshot(r) && from_ref.compare(&descriptor)==AnnotationStringComparison::Equal);
    rejects<std::invalid_argument>([&]{from_ref.set_type_ref(p);});
    check(from_ref.type_ref().same_snapshot(r));
    TypeBuilderCore data(limits);data.define_type(PrimitiveSpec{Kind::Int32});
    data.apply_annotation(descriptor.resolve_application());auto frozen=data.build();auto frozen_ref=frozen.model_type();
    const auto applied=frozen.custom_annotation(0).value();auto schema=applied.declaration();
    check(schema->annotation_node() && schema->arena()==frozen_ref.arena());
    TypeView attached(frozen_ref.related(*schema->annotation_node()));
    check(attached.same_resolved_type(type) && applied.lexical_values()->at("count")=="0xA");
    auto copied=TypeBuilderFactoryCore::create_type_copy(frozen_ref,limits)->build();auto copied_ref=copied.model_type();
    check(copied.same_resolved_type(frozen));
    auto attached_copy=copied.custom_annotation(0)->declaration();
    check(attached_copy->annotation_node() && attached_copy->arena()==copied_ref.arena());
    check(TypeView(copied_ref.related(*attached_copy->annotation_node())).same_resolved_type(type));
    // Reject annotation nodes in ordinary data graphs and invalid constant values.
    rejects<std::invalid_argument>([&]{(void)TypeBuilderFactoryCore::create_sequence_type(r,3,limits);});
    TypeBuilderCore invalid(limits);auto ip=invalid.import_type(p);
    invalid.define_type(AnnotationSpec{"Invalid",{{"value",invalid.local_id(ip),AnnotationValue{std::string("bad")},1}}},{ip});
    rejects<std::invalid_argument>([&]{invalid.build();});
    TypeBuilderCore duplicate(limits);auto dp=duplicate.import_type(p);
    duplicate.define_type(AnnotationSpec{"Duplicate",{{"value",duplicate.local_id(dp),{},1},{"Value",duplicate.local_id(dp),{},2}}},{dp,dp});
    rejects<std::invalid_argument>([&]{duplicate.build();});
    TypeBuilderCore nonconstant(limits);auto seq=nonconstant.import_type(TypeBuilderFactoryCore::create_sequence_type(p,3,limits));
    nonconstant.define_type(AnnotationSpec{"Bad",{{"value",nonconstant.local_id(seq),{},1}}},{seq});
    rejects<std::invalid_argument>([&]{nonconstant.build();});
    // Both provisional call styles construct the same canonical annotation model.
    TypeDescriptorProperties td;td.kind=Kind::Annotation;td.name="Settings";
    bc::BuilderHandle traditional,modern;bc::TypeHandle l,rh;
    check(bc::traditional::DynamicTypeBuilderFactory::create_type(&td,&traditional,limits)==S::Ok);
    check(bc::modern::DynamicTypeBuilderFactory::create_type(td,modern,limits)==S::Ok);
    MemberDescriptorProperties md;md.name="number";md.type.type=p;md.default_value="42";md.id=8;
    check(traditional->add_member(&md)==S::Ok && modern->add_member(md)==S::Ok);
    check(traditional->build(&l)==S::Ok && modern->build(rh)==S::Ok && l->same_resolved_type(*rh));
    md.name="first";md.id.reset();md.index=0;md.type.type=string;md.default_value="abc";
    check(traditional->add_member(md)==S::Ok && modern->add_member(&md)==S::Ok);
    check(traditional->build(l)==S::Ok && modern->build(&rh)==S::Ok && l->same_resolved_type(*rh));
    check(l->compare_properties(*rh)==DescriptorComparisonResult::EqualSubset);
    bc::MemberRef live;check(traditional->get_member(&live,9)==S::Ok);MemberConstructionOptions flags;
    check(live->get_descriptor(&md,&flags)==S::Ok && md.index==0 && md.id==9u && md.default_value=="abc");
    check(traditional->apply_custom_annotation_to_member(9,descriptor)==S::Ok);
    check(traditional->build(l)==S::Ok);auto annotation_ref=l->model_type();
    // A metadata-bearing schema is retained as a full TypeRef. The old
    // lower-layer token API must reject it rather than lose provenance.
    from_ref.set_type_ref(annotation_ref);
    check(from_ref.type_ref().same_snapshot(annotation_ref));
    rejects<std::logic_error>([&]{from_ref.resolve_application();});
    auto parameter_view=TypeView(annotation_ref).get_member(9).value();
    check(parameter_view.custom_annotations().size()==1);
    AnnotationStringDescriptor rich;rich.set_type_ref(annotation_ref);rich.set_value("number","12");
    auto resolved=rich.resolve_with_schema();check(resolved.second.same_snapshot(annotation_ref));
    TypeBuilderCore receiver(limits);receiver.define_type(PrimitiveSpec{Kind::Int32});
    receiver.apply_annotation(resolved.first,resolved.second);
    // A second application with the same adapter and bare snapshot must not
    // be deduplicated with the metadata-bearing imported schema.
    const auto bare=TypeRef(annotation_ref.arena(),annotation_ref.node());
    auto plain=AnnotationStringDescriptor::restore(rich.type(),rich.values(),bare);
    check(plain.compare(&rich)==AnnotationStringComparison::TypeComparisonRequired);
    auto plain_resolved=plain.resolve_with_schema();receiver.apply_annotation(plain_resolved.first,plain_resolved.second);
    auto live_annotations=receiver.custom_annotations();
    check(live_annotations[0].type_ref().same_snapshot(annotation_ref));
    check(live_annotations[1].type_ref().same_snapshot(bare));
    auto received=receiver.build();
    auto rich_applied=received.custom_annotation(0).value(),plain_applied=received.custom_annotation(1).value();
    auto rich_schema=rich_applied.type_ref(),plain_schema=plain_applied.type_ref();
    check(!rich_schema.same_node(plain_schema));
    check(TypeView(rich_schema).same_resolved_type(TypeView(annotation_ref)));
    check(TypeView(rich_schema).get_member(9)->custom_annotations().size()==1);
    check(TypeView(plain_schema).get_member(9)->custom_annotations().empty());
    bc::DynamicType received_binding(received.model_type());AnnotationStringDescriptor roundtrip;
    check(received_binding.get_custom_annotation(0,roundtrip)==S::Ok);
    check(roundtrip.type_ref().same_snapshot(rich_schema));
    // Both candidate facades preserve metadata when the queried annotation
    // is applied again, and an edited typed descriptor retains the schema.
    TypeDescriptorProperties target_td;target_td.kind=Kind::Annotation;target_td.name="Target";
    bc::BuilderHandle target;
    check(bc::modern::DynamicTypeBuilderFactory::create_type(target_td,target,limits)==S::Ok);
    check(target->apply_custom_annotation(roundtrip)==S::Ok);
    AnnotationStringDescriptor queried;check(target->get_custom_annotation(0,queried)==S::Ok);
    check(queried.type_ref().same_snapshot(rich_schema));
    bc::TypeHandle target_type;check(target->build(target_type)==S::Ok);
    check(target_type->get_custom_annotation(0,queried)==S::Ok);
    check(TypeView(queried.type_ref()).get_member(9)->custom_annotations().size()==1);
    TypeBuilderCore edited(limits);edited.define_type(PrimitiveSpec{Kind::Int32});
    rich_applied.set_parameter("number",AnnotationValue{std::int64_t{13}});
    edited.apply_annotation(rich_applied);
    auto edited_type=edited.build();auto edited_application=edited_type.custom_annotation(0).value();
    check(!edited_application.lexical_values());
    check(edited_application.parameter_value(1)==AnnotationValue{std::int64_t{13}});
    check(TypeView(edited_application.type_ref()).get_member(9)->custom_annotations().size()==1);
    // Mismatched schema evidence is rejected transactionally.
    rejects<std::invalid_argument>([&]{receiver.apply_annotation(resolved.first,r);});
    check(receiver.build().same_resolved_type(received));

    bc::BuilderHandle builder_copy;check(bc::modern::DynamicTypeBuilderFactory::create_type_copy(l,builder_copy,limits)==S::Ok);
    md.name="new_first";md.id.reset();md.index=0;
    check(builder_copy->add_member(md)==S::Ok && builder_copy->build(rh)==S::Ok);
    auto shifted=TypeView(rh->model_type()).get_member(9).value();
    check(shifted.index()==1 && shifted.custom_annotations().size()==1);
    auto base=l->model_type();
    auto positions=sweep([&](std::size_t n){
        auto b=TypeBuilderFactoryCore::create_type_copy(base,limits);
        const std::optional<AnnotationValue> v{std::string(20,'a')};
        const bool failed=fail_at(n,[&]{b->insert_annotation_member(0,"extra",{},string,v);});
        if (failed) {check(b->build().same_resolved_type(TypeView(base)));b->insert_annotation_member(0,"extra",{},string,v);}
        check(b->build().get_member_count()==3);return failed;
    });
    std::cout<<"annotation member insertion allocation positions: "<<positions<<'\n';
    const auto schema_positions=sweep([&](std::size_t n){
        TypeBuilderCore b(limits);b.define_type(PrimitiveSpec{Kind::Int32});
        const auto before=b.build();
        const bool failed=fail_at(n,[&]{b.apply_annotation(resolved.first,resolved.second);});
        if (failed) {check(b.build().same_resolved_type(before));b.apply_annotation(resolved.first,resolved.second);}
        auto after=b.build();auto schema_ref=after.custom_annotation(0)->type_ref();
        check(TypeView(schema_ref).get_member(9)->custom_annotations().size()==1);
        return failed;
    });
    std::cout<<"schema-aware application allocation positions: "<<schema_positions<<'\n';
}
