// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/TypeBuilderCore.hpp>
#include "allocation_failure_fixture.hpp"
using namespace dds::xtypes::detail;
namespace {
template<class E,class F> void rejects(F f) {try {f();} catch(const E&) {return;} check(false);}
const ArenaLimits limits{{32,128},10000};
TypeArena::Ref make_arena() {
    TypeArenaBuilder b({{8,32},1000});for (int i=0;i<4;++i) b.reserve_node();
    b.define_node(0,PrimitiveSpec{Kind::Int32});b.define_node(1,StringSpec{Kind::String8,64});
    b.define_node(2,SequenceSpec{0,0});b.define_node(3,AliasSpec{"Number",0});return b.freeze();
}
AnnotationValue default_value(const MemberView& member) {
    const auto selected=member.default_selection();
    return selected.value?clone_annotation_value(*selected.value):
        AnnotationDeclaration::scalar_type_default(*member.get_type().arena(),selected.type,1000000);
}
TypeRef source_type(const TypeRef& scalar,bool exhausted=false) {
    TypeBuilderCore b(limits);auto p=b.import_type(scalar);
    b.define_type(AnnotationSpec{exhausted?"Exhausted":"Source",{
        {"unknown_first",b.local_id(p),{}},
        {"known",b.local_id(p),{},exhausted?max_application_member_id:20u},
        {"unknown_last",b.local_id(p),{}}}},{p,p,p});
    return b.build().model_type();
}
}
int main() {
    auto arena=make_arena();const TypeRef scalar(arena,0),text(arena,1),alias(arena,3);
    TypeBuilderCore b(limits);b.define_type(AnnotationSpec{"Tag",{}});
    check(b.build().get_kind()==Kind::Annotation && b.build().get_member_count()==0);
    b.insert_annotation_member(100,"number",{},alias);
    auto old=b.build();auto member=old.get_member_by_index(0).value();
    check(member.get_name()=="number" && member.get_type().arena()==old.model_type().arena());
    check(TypeView(member.get_type()).get_kind()==Kind::Alias);
    check(member.get_id()==0u && old.get_member(0)->get_name()=="number");
    check(!member.default_selection().value && std::get<std::int64_t>(default_value(member))==0);
    b.insert_annotation_member(0,"text",{},text,AnnotationValue{std::string(40,'a')});
    auto current=b.build();check(current.get_member_count()==2 && old.get_member_count()==1);
    check(current.get_member_by_name("number")->index()==1 && member.index()==0);
    check(current.get_member(0)->index()==1 && current.get_member(1)->get_name()=="text");
    check(!current.get_member(2) && !current.get_member(max_wire_member_id));
    rejects<std::length_error>([&]{(void)current.get_member(0,1);});
    check(!current.get_member_by_name("Number") && !current.get_member_by_index(2));
    rejects<std::length_error>([&]{(void)current.get_member_by_name("number",1);});
    const auto before=b.descriptor();
    rejects<std::invalid_argument>([&]{b.insert_annotation_member(0,"Number",{},scalar);});
    rejects<std::invalid_argument>([&]{b.insert_annotation_member(0,"sequence",{},TypeRef(arena,2));});
    rejects<std::out_of_range>([&]{b.insert_annotation_member(0,"bad_node",{},TypeRef(arena,99));});
    rejects<std::logic_error>([&]{b.insert_annotation_member(0,"nil",{},TypeRef{});});
    rejects<std::invalid_argument>([&]{b.set_annotation_member_default(0,AnnotationValue{std::int64_t{1}});});
    rejects<std::out_of_range>([&]{b.set_annotation_member_default(2,{});});
    check(b.descriptor()==before && b.same_resolved_type(current));
    b.set_annotation_member_default(1,AnnotationValue{std::int64_t{9}});
    check(std::get<std::int64_t>(default_value(*b.build().get_member_by_index(1)))==9);
    check(!current.get_member_by_index(1)->default_selection().value);
    check(b.build().get_member(0)->index()==1);
    b.set_annotation_member_default(1,{});check(!b.build().get_member_by_index(1)->default_selection().value);
    TypeBuilderCore copy(limits,current.model_type());copy.set_annotation_member_default(0,AnnotationValue{std::string("changed")});
    check(std::get<std::string>(default_value(*current.get_member_by_index(0))).size()==40);
    check(std::get<std::string>(default_value(*copy.build().get_member_by_index(0)))=="changed");
    rejects<std::logic_error>([]{TypeView nil(TypeRef{});});
    auto tight=limits;tight.metadata_items=1;
    TypeBuilderCore limited(tight);limited.define_type(AnnotationSpec{"Limited",{}});
    limited.insert_annotation_member(0,"number",{},scalar);
    rejects<std::length_error>([&]{limited.insert_annotation_member(0,"another",{},scalar);});
    check(limited.build().get_member_count()==1);
    rejects<std::length_error>([&]{TypeBuilderCore too_small(tight,current.model_type());});
    const auto positions=sweep([&](std::size_t n){
        TypeBuilderCore target(limits,current.model_type());const auto saved=target.descriptor();
        const auto type=current.get_member_by_name("text")->get_type();
        const std::optional<AnnotationValue> value=AnnotationValue{std::string(45,'b')};
        const bool failed=fail_at(n,[&]{target.insert_annotation_member(1,"new_parameter",{},type,value);});
        if (failed) {check(target.descriptor()==saved);target.insert_annotation_member(1,"new_parameter",{},type,value);}
        check(target.build().get_member_count()==3 && target.build().get_member_by_index(2)->get_name()=="number");return failed;
    });
    std::cout<<"canonical annotation editor insertion allocation positions: "<<positions<<'\n';
    const auto defaults=sweep([&](std::size_t n){
        TypeBuilderCore target(limits,current.model_type());const auto saved=target.descriptor();
        const std::optional<AnnotationValue> value=AnnotationValue{std::string(50,'c')};
        const bool failed=fail_at(n,[&]{target.set_annotation_member_default(0,value);});
        if (failed) {check(target.descriptor()==saved);target.set_annotation_member_default(0,value);}
        check(std::get<std::string>(default_value(*target.build().get_member_by_index(0))).size()==50);return failed;
    });
    std::cout<<"canonical annotation editor default allocation positions: "<<defaults<<'\n';
    TypeArenaBuilder foreign_builder({{8,32},1000});for (int i=0;i<5;++i) foreign_builder.reserve_node();
    foreign_builder.define_node(0,EnumSpec{"Color",8,Extensibility::Final,{{"Red",1},{"Blue",2,true}}});
    foreign_builder.define_node(1,AliasSpec{"Shade",0});foreign_builder.define_node(2,AliasSpec{"Tint",1});
    foreign_builder.define_node(3,PrimitiveSpec{Kind::UInt32});foreign_builder.define_node(4,SequenceSpec{3,0});
    auto foreign=foreign_builder.freeze();
    TypeBuilderCore combined(limits,current.model_type());
    combined.insert_annotation_member(2,"direct",{},current.get_member_by_name("number")->get_type().resolve_alias());
    const auto before_import=combined.build();
    combined.insert_annotation_member(1,"color",{},TypeRef(foreign,2),AnnotationValue{std::int64_t{1}});
    const auto merged=combined.build();const auto merged_arena=merged.model_type().arena();
    check(merged_arena!=arena && merged_arena!=foreign && merged_arena->size()==7);
    auto color=merged.get_member_by_name("color").value();
    const auto tint=std::get<AliasSpec>(merged_arena->at(color.get_type().node()));
    const auto shade=std::get<AliasSpec>(merged_arena->at(tint.base));
    check(tint.name=="Tint" && shade.name=="Shade" && std::get<EnumSpec>(merged_arena->at(shade.base)).literals[1].is_default);
    check(std::get<std::int64_t>(default_value(color))==1);
    auto number=merged.get_member_by_name("number").value();auto direct=merged.get_member_by_name("direct").value();
    check(number.get_type().resolve_alias().same_node(direct.get_type()));
    check(before_import.get_member_count()==3 && before_import.model_type().arena()->size()==4);
    check(merged.get_member_by_name("text")->default_selection().value);
    const auto merged_spec=combined.descriptor();
    rejects<std::invalid_argument>([&]{combined.insert_annotation_member(0,"bad",{},TypeRef(foreign,4));});
    rejects<std::invalid_argument>([&]{combined.insert_annotation_member(0,"Color",{},TypeRef(foreign,0));});
    rejects<std::invalid_argument>([&]{combined.insert_annotation_member(0,"bad",{},TypeRef(foreign,0),AnnotationValue{std::int64_t{99}});});
    rejects<std::out_of_range>([&]{combined.insert_annotation_member(0,"bad",{},TypeRef(foreign,99));});
    check(combined.descriptor()==merged_spec);
    auto small=limits;small.graph.nodes=4;
    TypeBuilderCore bounded(small,current.model_type());const auto bounded_before=bounded.descriptor();
    rejects<std::length_error>([&]{bounded.insert_annotation_member(0,"new_flag",{},TypeRef(foreign,0));});
    check(bounded.descriptor()==bounded_before);
    auto tiny=limits;tiny.name_bytes=10;TypeBuilderCore byte_limited(tiny);byte_limited.define_type(AnnotationSpec{"Tag",{}});
    rejects<std::length_error>([&]{byte_limited.insert_annotation_member(0,"huge",{},text,AnnotationValue{std::string(30,'a')});});
    check(byte_limited.build().get_member_count()==0);
    TypeBuilderCore same_builder(limits,merged.model_type());
    same_builder.insert_annotation_member(999,"same",{},color.get_type());
    const auto same=same_builder.build();check(same.model_type().arena()->size()==7);
    check(same.get_member_by_name("same")->get_type().same_node(same.get_member_by_name("color")->get_type()));
    check(std::get<std::int64_t>(default_value(*same.get_member_by_name("same")))==2);
    const auto imports=sweep([&](std::size_t n){
        TypeBuilderCore target(limits,current.model_type());const auto saved=target.descriptor();
        const auto type=TypeRef(foreign,2);const std::optional<AnnotationValue> value=AnnotationValue{std::int64_t{1}};
        const bool failed=fail_at(n,[&]{target.insert_annotation_member(1,"foreign_color",{},type,value);});
        if (failed) {check(target.descriptor()==saved);target.insert_annotation_member(1,"foreign_color",{},type,value);}
        check(target.build().get_member_count()==3 && target.build().model_type().arena()->size()==7);return failed;
    });
    std::cout<<"canonical annotation editor foreign import allocation positions: "<<imports<<'\n';
    check(merged.get_member(0)->get_name()=="number" && merged.get_member(1)->get_name()=="text");
    check(merged.get_member(2)->get_name()=="direct" && merged.get_member(3)->get_name()=="color");
    check(same.get_member(4)->get_name()=="same" && same.get_member(3)->index()==1);
    // A foreign arena with the same numeric NodeId is not the same type.
    auto distinct=make_arena();TypeBuilderCore identities(limits);identities.define_type(AnnotationSpec{"Distinct",{}});
    identities.insert_annotation_member(0,"a",{},scalar);identities.insert_annotation_member(1,"b",{},TypeRef(distinct,0));
    const auto separate=identities.build();check(!separate.get_member(0)->get_type().same_node(separate.get_member(1)->get_type()));
    TypeBuilderCore ids(limits);ids.define_type(AnnotationSpec{"Identity",{}});
    ids.insert_annotation_member(0,"high",9,scalar);ids.insert_annotation_member(1,"low",3,scalar);
    ids.insert_annotation_member(1,"automatic",{},scalar);
    auto fixed=ids.build();check(fixed.get_member(9)->index()==0 && fixed.get_member(3)->index()==2 && fixed.get_member(10)->index()==1);
    rejects<std::invalid_argument>([&]{ids.insert_annotation_member(0,"dup",9,scalar);});
    rejects<std::invalid_argument>([&]{ids.insert_annotation_member(0,"reserved",max_application_member_id+1,scalar);});
    check(ids.same_resolved_type(fixed));ids.insert_annotation_member(999,"last",max_application_member_id,scalar);
    auto exhausted=ids.build();rejects<std::invalid_argument>([&]{ids.insert_annotation_member(0,"overflow",{},scalar);});
    rejects<std::invalid_argument>([&]{ids.insert_annotation_member(0,"overflow",{},TypeRef(foreign,0));});
    check(ids.same_resolved_type(exhausted));ids.insert_annotation_member(0,"gap",2,scalar);check(ids.build().get_member(2)->index()==0);
    const auto source=source_type(scalar);TypeBuilderCore editable(limits,source);const TypeView source_view(source);
    check(!source_view.get_member_by_index(0)->get_id() && source_view.get_member(20)->index()==1);
    rejects<std::logic_error>([&]{editable.insert_annotation_member(0,"new_member",{},scalar);});
    editable.set_annotation_member_default(0,AnnotationValue{std::int64_t{7}});
    check(!editable.build().get_member_by_index(0)->get_id());
    const auto live=editable.effective_member_by_index(0).value();
    editable.assign_missing_annotation_member_ids();auto assigned=editable.build();
    check(live.valid() && live.id()==21u);
    check(assigned.get_member(21)->index()==0 && assigned.get_member(22)->index()==2);
    check(assigned.get_member(20)->index()==1 && !source_view.get_member_by_index(0)->get_id());
    const auto assigned_spec=editable.descriptor();editable.assign_missing_annotation_member_ids();check(editable.descriptor()==assigned_spec);
    editable.insert_annotation_member(1,"explicit_foreign",30,TypeRef(foreign,0));
    check(editable.build().get_member(30)->index()==1 && editable.build().get_member(20)->index()==2);
    TypeBuilderCore exhausted_source(limits,source_type(scalar,true));const auto before_ids=exhausted_source.descriptor();
    rejects<std::invalid_argument>([&]{exhausted_source.assign_missing_annotation_member_ids();});
    check(exhausted_source.descriptor()==before_ids);
    const auto assignments=sweep([&](std::size_t n){
        TypeBuilderCore target(limits,source);const auto saved=target.descriptor();
        const bool failed=fail_at(n,[&]{target.assign_missing_annotation_member_ids();});
        if (failed) {check(target.descriptor()==saved);target.assign_missing_annotation_member_ids();}
        check(target.build().get_member(21)->index()==0 && target.build().get_member(22)->index()==2);return failed;
    });
    std::cout<<"canonical annotation editor missing ID allocation positions: "<<assignments<<'\n';
    arena.reset();check(member.get_type().arena() && member.get_name()=="number");
}
