// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/AnnotationStringDescriptor.hpp>
#include <dds/xtypes/detail/TypeBuilderCore.hpp>
#include "allocation_failure_fixture.hpp"
using namespace dds::xtypes::detail;
namespace {
template<class E,class F> void rejects(F f) {try {f();} catch (const E&) {return;} check(false);}
}
int main() {
    {
        AnnotationStringDescriptor descriptor;
        const std::string name(max_name_bytes,'n'),literal(max_annotation_literal_bytes,'1');
        descriptor.set_value(name,literal);
        rejects<std::length_error>([&]{descriptor.set_value(name+"x",literal);});
        rejects<std::length_error>([&]{descriptor.set_value(name,literal+"2");});
        check(descriptor.values().size()==1 && descriptor.values().at(name)==literal);
    }
    const ArenaLimits limits{{32,128},10000};using Site=AnnotationSiteKind;
    auto primitive=TypeBuilderFactoryCore::get_primitive_type(Kind::Int32,limits);
    auto decl=std::make_shared<const AnnotationDeclaration>(primitive.arena(),"Tag",
        std::vector<AnnotationParameter>{{"value",primitive.node(),AnnotationValue{std::int64_t{10}},17}});
    AnnotationStringDescriptor omitted(decl),hex(decl),decimal(decl);
    hex.set_value("value","0xA");decimal.set_value("value","10");
    const auto token=hex.resolve_application();
    TypeBuilderCore builder(limits);auto p=builder.import_type(primitive);
    builder.define_type(StructSpec{"Record",AggregateExt::Final,{},{{7,"value",builder.local_id(p)}}},{p});
    builder.apply_annotation(omitted.resolve_application());
    builder.apply_annotation(token);builder.apply_annotation(decl);
    builder.apply_annotation_to_member(Site::StructMember,0,token);
    hex.set_value("value","99"); // token must own its original state
    auto live=builder.effective_member_by_index(0).value();
    check(live.custom_annotations()[0].lexical_values()->at("value")=="0xA");
    const auto staged=builder.custom_annotations();
    check(staged[0].lexical_values() && staged[0].lexical_values()->empty());
    check(staged[1].lexical_values()->at("value")=="0xA" && !staged[2].lexical_values());
    for (const auto& item:staged) {
        check(std::get<std::int64_t>(item.parameter_value(0))==10);
        check(item.type_ref() && item.declaration()->annotation_node());
    }
    rejects<std::invalid_argument>([&]{builder.apply_annotation_to_member(Site::StructMember,1,token);});
    rejects<std::invalid_argument>([&]{builder.apply_annotation_to_member(Site::Type,0,token);});
    AnnotationStringDescriptor invalid(decl);invalid.set_value("value","10+2");
    rejects<std::invalid_argument>([&]{builder.apply_annotation(invalid.resolve_application());});
    check(builder.custom_annotations().size()==3 && live.custom_annotations().size()==1);
    auto frozen=builder.build();const auto frozen_ref=frozen.model_type();
    auto stored=frozen.custom_annotation(1).value();
    check(stored.declaration()->arena()==frozen_ref.arena());
    // Dynamic member identity survives both pending and imported declaration remapping.
    for (const auto& item:frozen.custom_annotations()) check(item.declaration->parameters()[0].member_id==17u);
    check(frozen.get_member(7)->custom_annotation(0)->declaration()->parameters()[0].member_id==17u);
    auto restored=AnnotationStringDescriptor::restore(stored.declaration(),*stored.lexical_values());
    check(restored.check()==AnnotationStringCheck::Consistent && restored.values().at("value")=="0xA");
    check(frozen.custom_annotation(0)->lexical_values()->empty() && !frozen.custom_annotation(2)->lexical_values());
    auto clone=TypeBuilderFactoryCore::create_type_copy(frozen_ref,limits);
    auto copied=clone->build();check(copied.same_resolved_type(frozen));
    for (const auto& item:copied.custom_annotations()) check(item.declaration->parameters()[0].member_id==17u);
    check(copied.get_member(7)->custom_annotation(0)->declaration()->parameters()[0].member_id==17u);
    check(copied.get_member(7)->custom_annotation(0)->lexical_values()->at("value")=="0xA");
    clone->apply_annotation(stored);check(clone->custom_annotations()[3].lexical_values()->at("value")=="0xA");
    auto changed=stored;changed.set_parameter(0,std::int64_t{12});
    check(!changed.lexical_values() && stored.lexical_values()->at("value")=="0xA");
    clone->apply_annotation(changed);check(!clone->custom_annotations()[4].lexical_values());
    check(frozen.custom_annotations().size()==3);
    // Exact retained comparison distinguishes lexical map presence/spelling.
    TypeBuilderCore a(limits),b(limits),c(limits),d(limits);
    for (auto* x:{&a,&b,&c,&d}) x->define_type(PrimitiveSpec{Kind::Int32});
    a.apply_annotation(token);b.apply_annotation(decimal.resolve_application());
    c.apply_annotation(omitted.resolve_application());d.apply_annotation(decl);
    check(!a.same_resolved_type(b.build()) && !c.same_resolved_type(d.build()));
    // Native exact-retained comparison distinguishes known member identities
    // even if declaration names, argument values and lexical maps are identical.
    auto other_id=std::make_shared<const AnnotationDeclaration>(primitive.arena(),"Tag",
        std::vector<AnnotationParameter>{{"value",primitive.node(),AnnotationValue{std::int64_t{10}},18}});
    auto absent_id=std::make_shared<const AnnotationDeclaration>(primitive.arena(),"Tag",
        std::vector<AnnotationParameter>{{"value",primitive.node(),AnnotationValue{std::int64_t{10}}}});
    AnnotationStringDescriptor lexical_other(other_id),lexical_absent(absent_id);
    lexical_other.set_value("value","0xA");lexical_absent.set_value("value","0xA");
    TypeBuilderCore other_builder(limits),absent_builder(limits);
    other_builder.define_type(PrimitiveSpec{Kind::Int32});absent_builder.define_type(PrimitiveSpec{Kind::Int32});
    other_builder.apply_annotation(lexical_other.resolve_application());absent_builder.apply_annotation(lexical_absent.resolve_application());
    check(!a.same_resolved_type(other_builder.build()) && !a.same_resolved_type(absent_builder.build()));
    // Direct immutable attachment builder preserves the map and charges bytes.
    AnnotationAttachmentBuilder direct(primitive.arena(),AttachmentLimits{2,2,24});
    direct.add_lexical({primitive.node(),Site::Type,0},token);
    rejects<std::length_error>([&]{direct.add_lexical({primitive.node(),Site::Type,0},token);});
    const auto direct_frozen=direct.freeze();
    check(direct_frozen->at({primitive.node(),Site::Type,0}).size()==1);
    check(direct_frozen->at({primitive.node(),Site::Type,0})[0].lexical->at("value")=="0xA");
    // Remapping a lexical enum application to a changed parameter schema is
    // rejected, even when the previously resolved integer is still valid.
    TypeArenaBuilder arena(limits);auto en=arena.reserve_node();
    arena.define_node(en,EnumSpec{"Color",32,Extensibility::Final,{{"Red",0},{"Blue",1}}});
    auto enum_arena=arena.freeze();auto enum_decl=std::make_shared<const AnnotationDeclaration>(enum_arena,"ColorTag",
        std::vector<AnnotationParameter>{{"color",en,{}}});
    AnnotationStringDescriptor color(enum_decl);color.set_value("color","Blue");
    TypeGraphDraft graph(limits);auto enum_id=graph.import_type(TypeRef(enum_arena,en));auto root=graph.reserve_type();
    graph.define_type(root,PrimitiveSpec{Kind::Int32});graph.apply_custom_lexical(root,Site::Type,0,color.resolve_application());
    auto original=graph.build(root);graph.set_enum_value(enum_id,0,2);graph.set_enum_value(enum_id,1,0);graph.set_enum_value(enum_id,0,1);
    rejects<std::invalid_argument>([&]{graph.build(root);});
    check(original.custom_annotations({original.node(),Site::Type,0})[0].lexical->at("color")=="Blue");
    graph.set_enum_value(enum_id,0,2);graph.set_enum_value(enum_id,1,1);graph.set_enum_value(enum_id,0,0);
    check(same_resolved_declaration(original,graph.build(root)));
    // Staged lexical metadata failures must not leave a partially applied item.
    auto limited=limits;limited.name_bytes=20;
    TypeBuilderCore limited_builder(limited);limited_builder.define_type(PrimitiveSpec{Kind::Int32});
    rejects<std::length_error>([&]{limited_builder.apply_annotation(token);});
    check(limited_builder.custom_annotations().empty());
    const auto allocation_positions=sweep([&](std::size_t n){
        TypeBuilderCore target(limits);target.define_type(PrimitiveSpec{Kind::Int32});
        const bool failed=fail_at(n,[&]{target.apply_annotation(token);});
        if (failed) {check(target.custom_annotations().empty());target.apply_annotation(token);}
        check(target.build().custom_annotation(0)->lexical_values()->at("value")=="0xA");return failed;
    });
    std::cout<<"lexical draft application allocation positions: "<<allocation_positions<<'\n';
}
