// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/DescriptorConstruction.hpp>
#include "allocation_failure_fixture.hpp"
using namespace dds::xtypes::detail;
namespace {
template<class E,class F> void rejects(F f) {try {f();} catch (const E&) {return;} check(false);}
}
int main() {
    const ArenaLimits limits{{32,128},10000};
    using Site=AnnotationSiteKind;
    TypeDescriptorProperties td;td.kind=Kind::Int32;td.name="Int32";
    auto i=create_descriptor_builder(td,limits)->build().model_type();
    TypeDescriptorProperties seq;seq.kind=Kind::Sequence;seq.bound={7};seq.element_type.type=i;
    const auto seq_view=create_descriptor_builder(seq,limits)->build();
    check(seq.name.empty() && seq_view.get_kind()==Kind::Sequence);
    const auto projected=TypeDescriptorProperties::from(seq_view.get_descriptor());
    check(projected.name=="Sequence_7_P_Int32" && projected.check_properties()==DescriptorPropertyCheck::ValidSubset);
    seq.name="wrong";rejects<std::invalid_argument>([&]{(void)create_descriptor_builder(seq,limits);});
    TypeDescriptorProperties sd;sd.kind=Kind::Structure;sd.name="Record";
    auto b=create_descriptor_builder(sd,limits,{AggregateExt::Mutable,true});
    MemberDescriptorProperties m;m.name="a";m.type.type=i;m.index=0;m.default_value="10";
    add_descriptor_member(*b,m,limits);
    m.name="b";m.index=99;m.default_value="20";add_descriptor_member(*b,m,limits);
    auto ann=std::make_shared<const AnnotationDeclaration>(i.arena(),"Tag",std::vector<AnnotationParameter>{{"x",i.node(),AnnotationValue{std::int64_t{1}}}});
    b->apply_annotation_to_member(Site::StructMember,1,ann);
    BuiltinTextBuilder text;text.set_unit("m");b->set_builtin_text(Site::StructMember,1,text.freeze());
    b->set_member_range(1,{AnnotationValue{std::int64_t{15}},AnnotationValue{std::int64_t{25}}});
    const auto old=b->build();auto copy=TypeBuilderFactoryCore::create_type_copy(old.model_type(),limits);
    copy->set_member_default(1,std::int64_t{21});
    copy->apply_annotation_to_member(Site::StructMember,0,ann);
    auto handle=copy->effective_member_by_index(1).value();
    m.name="middle";m.index=1;m.default_value="30";add_descriptor_member(*copy,m,limits);
    check(!handle.valid());
    auto inserted=copy->build();check(inserted.get_member_count()==3);
    check(inserted.get_member_by_index(1)->get_name()=="middle" && inserted.get_member_by_index(2)->get_name()=="b");
    auto last=inserted.get_member_by_index(2).value();check(last.builtin_text()->unit()=="m" && last.custom_annotations().size()==1);
    check(std::get<std::int64_t>(*copy->effective_member_by_index(2)->explicit_default())==21);
    check(copy->effective_member_by_index(2)->declared_range() && copy->effective_member_by_index(0)->custom_annotations().size()==1);
    check(!copy->effective_member_by_index(1)->declared_range() && copy->effective_member_by_index(1)->custom_annotations().empty());
    check(old.get_member_count()==2 && old.get_member_by_index(1)->get_name()=="b");
    m.name="first";m.index=0;m.default_value.reset();add_descriptor_member(*copy,m,limits);
    auto final=copy->build();check(final.get_member_by_index(3)->builtin_text()->unit()=="m");
    check(std::get<std::int64_t>(*copy->effective_member_by_index(3)->explicit_default())==21);
    m.name="bad";m.index=0;m.default_value="not_a_number";
    rejects<std::invalid_argument>([&]{add_descriptor_member(*copy,m,limits);});
    check(copy->build().same_resolved_type(final));
    m.default_value="10";rejects<std::invalid_argument>([&]{add_descriptor_member(*copy,m,limits,{false,true});});
    check(copy->build().same_resolved_type(final));
    TypeDescriptorProperties ud;ud.kind=Kind::Union;ud.name="Choice";ud.discriminator_type.type=i;
    auto u=create_descriptor_builder(ud,limits);check(u->effective_member_count()==0);
    m.name="one";m.default_value.reset();m.label={1};add_descriptor_member(*u,m,limits);
    m.name="two";m.label={2};m.index=0;add_descriptor_member(*u,m,limits);
    auto choice=u->build();check(choice.get_member_by_index(0)->get_name()=="two");
    m.name="duplicate";rejects<std::invalid_argument>([&]{add_descriptor_member(*u,m,limits);});
    check(u->build().same_resolved_type(choice));
    // Table 55 alias delegates member insertion to its actual base, without
    // replacing the alias root, mutating the source snapshot or losing sidecars.
    TypeDescriptorProperties ad;ad.kind=Kind::Alias;ad.name="RecordAlias";ad.base_type.type=old.model_type();
    auto alias=create_descriptor_builder(ad,limits);alias->apply_annotation(ann);
    const auto alias_before=alias->build();
    TypeDescriptorProperties chained;chained.kind=Kind::Alias;chained.name="RecordAlias2";chained.base_type.type=alias_before.model_type();
    auto chain=create_descriptor_builder(chained,limits);
    MemberDescriptorProperties item;item.name="inserted";item.type.type=i;item.index=1;item.default_value="7";
    add_descriptor_member(*chain,item,limits);
    auto alias_after=chain->build();check(alias_after.get_kind()==Kind::Alias && alias_after.get_name()=="RecordAlias2");
    check(alias_after.get_member_count()==3 && alias_after.get_member_by_index(1)->get_name()=="inserted");
    check(alias_after.get_member_by_index(2)->builtin_text()->unit()=="m" && alias_after.get_member_by_index(2)->custom_annotations().size()==1);
    const auto alias_ref=alias_after.model_type();
    auto retained_base=alias_ref.related(std::get<AliasSpec>(alias_ref.spec()).base);
    const TypeView retained_view(retained_base);check(retained_view.custom_annotations().size()==1);
    check(alias_before.get_member_count()==2 && old.get_member_count()==2);
    rejects<std::invalid_argument>([&]{add_descriptor_member(*chain,item,limits);});
    check(chain->build().same_resolved_type(alias_after));
    const auto alias_positions=sweep([&](std::size_t n){
        auto target=TypeBuilderFactoryCore::create_type_copy(alias_before.model_type(),limits);
        const bool failed=fail_at(n,[&]{add_descriptor_member(*target,item,limits);});
        if (failed) {check(target->build().same_resolved_type(alias_before));add_descriptor_member(*target,item,limits);}
        auto result=target->build();check(result.get_kind()==Kind::Alias && result.get_member_count()==3 && result.custom_annotations().size()==1);
        check(result.get_member_by_index(2)->builtin_text()->unit()=="m");return failed;
    });
    std::cout<<"alias descriptor insertion allocation positions: "<<alias_positions<<'\n';
    const auto positions=sweep([&](std::size_t n){
        auto target=TypeBuilderFactoryCore::create_type_copy(old.model_type(),limits);
        MemberDescriptorProperties fresh;fresh.name="new_member";fresh.type.type=i;fresh.index=0;fresh.default_value="5";
        const bool failed=fail_at(n,[&]{add_descriptor_member(*target,fresh,limits);});
        if (failed) {check(target->build().same_resolved_type(old));add_descriptor_member(*target,fresh,limits);}
        auto result=target->build();check(result.get_member_count()==3 && result.get_member_by_index(2)->builtin_text()->unit()=="m");
        return failed;
    });
    std::cout<<"descriptor insertion allocation positions: "<<positions<<'\n';
}
