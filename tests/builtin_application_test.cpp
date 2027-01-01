// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/BuiltinApplication.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
namespace {
void check(bool ok) {if (!ok) std::abort();}
template<class E,class F> void rejects(F f) {try {f();} catch (const E&) {return;} check(false);}
}
int main() {
    const ArenaLimits limits{{32,128},10000};
    using Site=AnnotationSiteKind;
    auto primitive=TypeBuilderFactoryCore::get_primitive_type(Kind::Int32,limits);
    TypeBuilderCore b(limits);auto p=b.import_type(primitive);
    b.define_type(StructSpec{"Record",AggregateExt::Appendable,{},{{7,"value",b.local_id(p)}}},{p});
    auto apply=[&](Site site,std::size_t i,std::string_view name,const std::vector<AnnotationArgument>& args={}) {
        apply_builtin_annotation(b,site,i,name,args,limits);
    };
    auto old=b.build();
    apply(Site::Type,0,"mutable");apply(Site::Type,0,"nested");
    apply(Site::StructMember,0,"key");apply(Site::StructMember,0,"try_construct");
    auto m=b.effective_member_by_index(0).value();
    check(std::get<StructMember>(m.definition()).key);
    check(std::get<StructMember>(m.definition()).try_construct==TryConstruct::UseDefault);
    auto before=b.build();
    rejects<std::invalid_argument>([&]{apply(Site::StructMember,0,"optional");});
    rejects<std::invalid_argument>([&]{apply(Site::Type,0,"key");});
    rejects<std::invalid_argument>([&]{apply(Site::StructMember,1,"key");});
    rejects<std::invalid_argument>([&]{apply(Site::StructMember,0,"key",{{0,std::uint64_t{1}}});});
    rejects<std::invalid_argument>([&]{apply(Site::StructMember,0,"key",{{0,true},{0,false}});});
    rejects<std::logic_error>([&]{apply(Site::Type,0,"default_nested");});
    rejects<std::invalid_argument>([&]{apply(Site::Type,0,"custom");});
    check(b.same_resolved_type(before));
    apply(Site::StructMember,0,"range",{{1,std::int64_t{20}},{0,std::int64_t{10}}});
    apply(Site::StructMember,0,"min",{{0,std::int64_t{12}}});
    apply(Site::StructMember,0,"default",{{0,std::int64_t{15}}});
    check(std::get<std::int64_t>(*m.declared_range()->min)==12 && std::get<std::int64_t>(*m.declared_range()->max)==20);
    rejects<std::invalid_argument>([&]{apply(Site::StructMember,0,"range",{{0,std::int64_t{1}},{0,std::int64_t{2}}});});
    rejects<std::invalid_argument>([&]{apply(Site::StructMember,0,"max",{{0,std::int64_t{11}}});});
    BuiltinTextBuilder decoded_text;decoded_text.set_decoded_hash_id("original");
    b.set_builtin_text(Site::StructMember,0,decoded_text.freeze());
    apply(Site::StructMember,0,"unit",{{0,std::string("m")}});
    apply(Site::StructMember,0,"verbatim",{{2,std::string("text")}});
    apply(Site::Type,0,"topic",{{0,std::string("record")}});
    apply(Site::Type,0,"data_representation",{{0,std::uint64_t{5}}});
    rejects<std::invalid_argument>([&]{apply(Site::Type,0,"data_representation");});
    rejects<std::invalid_argument>([&]{apply(Site::Type,0,"data_representation",{{0,std::uint64_t{1}<<32}});});
    auto snapshot=b.build();check(snapshot.get_descriptor().usage().representations.effective()==5);
    check(snapshot.get_member(7)->builtin_text()->unit()=="m" && snapshot.get_member(7)->builtin_text()->verbatim().size()==1);
    check(snapshot.get_member(7)->builtin_text()->decoded_hash_id()==std::optional<std::string>{"original"});
    check(!std::get<StructMember>(old.get_member(7)->get_descriptor().definition).key);
    check(b.custom_annotations().empty() && m.custom_annotations().empty());
    TypeBuilderCore alias(limits);auto ap=alias.import_type(primitive);
    alias.define_type(AliasSpec{"Limited",alias.local_id(ap)},{ap});
    apply_builtin_annotation(alias,Site::Type,0,"range",{{0,std::int64_t{1}},{1,std::int64_t{9}}},limits);
    apply_builtin_annotation(alias,Site::Type,0,"default",{{0,std::int64_t{5}}},limits);
    check(alias.build().get_kind()==Kind::Alias);
    auto map=TypeBuilderFactoryCore::create_map_builder(primitive,primitive,4,limits);
    apply_builtin_annotation(*map,Site::MapKey,0,"try_construct",{},limits);
    apply_builtin_annotation(*map,Site::CollectionElement,0,"external",{},limits);
    auto map_spec=std::get<MapSpec>(*map->descriptor());
    check(map_spec.key_flags.try_construct==TryConstruct::UseDefault && map_spec.element_flags.external);
    // DEF-14: an empty builder can set its enum bound; publication still validates it.
    TypeBuilderCore pending(limits);pending.define_type(EnumSpec{"Pending",32,Extensibility::Final,{}});
    rejects<std::invalid_argument>([&]{apply_builtin_annotation(pending,Site::Type,0,"bit_bound",{{0,std::uint64_t{0}}},limits);});
    rejects<std::invalid_argument>([&]{apply_builtin_annotation(pending,Site::Type,0,"bit_bound",{{0,std::uint64_t{33}}},limits);});
    apply_builtin_annotation(pending,Site::Type,0,"bit_bound",{{0,std::uint64_t{8}}},limits);
    check(std::get<EnumSpec>(*pending.descriptor()).bound==8u);
    rejects<std::invalid_argument>([&]{(void)pending.build();});
    pending.add_member(EnumLiteral{"Max",127});
    auto pending_snapshot=pending.build();
    pending.add_member(EnumLiteral{"Out",128});
    rejects<std::invalid_argument>([&]{(void)pending.build();});
    check(pending_snapshot.get_member_count()==1);
    pending.remove_last_member();check(pending.build().get_member_count()==1);
    // DEF-15: extreme finite values now render within the normal work budget.
    const ArenaLimits quad_limits{{32,128},1000000};
    auto quad=TypeBuilderFactoryCore::get_primitive_type(Kind::Float128,quad_limits);
    TypeBuilderCore qb(quad_limits);auto qi=qb.import_type(quad);
    qb.define_type(StructSpec{"Quad",AggregateExt::Final,{},{{1,"value",qb.local_id(qi)}}},{qi});
    Binary128Literal::Bits tiny{};tiny.back()=1;
    std::size_t render_steps=quad_limits.validation_steps;
    const auto tiny_text=Binary128Literal::format(tiny,render_steps);
    check(!tiny_text.empty());
    apply_builtin_annotation(qb,Site::StructMember,0,"default",{{0,tiny}},quad_limits);
    check(std::get<Binary128Literal::Bits>(*qb.effective_member_by_index(0)->explicit_default())==tiny);
    const auto occurrences=qb.builtin_occurrences(Site::StructMember,0);
    check(occurrences.size()==1 && occurrences.front()->lexical);
    check(qb.build().get_member_count()==1);
    // Retain the typed-value fallback under an explicitly tighter render budget.
    TypeBuilderCore limited_quad(quad_limits);auto lqi=limited_quad.import_type(quad);
    limited_quad.define_type(StructSpec{"LimitedQuad",AggregateExt::Final,{},{{1,"value",limited_quad.local_id(lqi)}}},{lqi});
    auto render_limits=quad_limits;render_limits.validation_steps=10000;
    apply_builtin_annotation(limited_quad,Site::StructMember,0,"default",{{0,tiny}},render_limits);
    check(std::get<Binary128Literal::Bits>(*limited_quad.effective_member_by_index(0)->explicit_default())==tiny);
    const auto limited_occurrences=limited_quad.builtin_occurrences(Site::StructMember,0);
    check(limited_occurrences.size()==1 && !limited_occurrences.front()->lexical);
    TypeBuilderCore enumeration(limits);enumeration.define_type(EnumSpec{"E",32,Extensibility::Final,{{"A",0},{"B",1}}});
    apply_builtin_annotation(enumeration,Site::EnumLiteral,1,"default_literal",{},limits);
    apply_builtin_annotation(enumeration,Site::Type,0,"ignore_literal_names",{},limits);
    apply_builtin_annotation(enumeration,Site::Type,0,"bit_bound",{{0,std::uint64_t{8}}},limits);
    check(std::get<EnumSpec>(*enumeration.descriptor()).bound==8u && enumeration.enum_setting().present());
    check(std::get<EnumLiteral>(enumeration.effective_member_by_index(1)->definition()).is_default);
    rejects<std::invalid_argument>([&]{apply_builtin_annotation(enumeration,Site::Type,0,"bit_bound",{{0,std::uint64_t{0}}},limits);});
    check(enumeration.build().get_kind()==Kind::Enum);
    TypeBuilderCore base(limits);auto bp=base.import_type(primitive);
    base.define_type(StructSpec{"Base",AggregateExt::Appendable,{},{{1,"base_value",base.local_id(bp)}}},{bp});
    apply_builtin_annotation(base,Site::StructMember,0,"range",{{0,std::int64_t{1}},{1,std::int64_t{9}}},limits);
    auto base_ref=base.build().model_type();
    TypeBuilderCore child(limits);auto inherited=child.import_type(base_ref);auto cp=child.import_type(primitive);
    child.define_type(StructSpec{"Child",AggregateExt::Appendable,child.local_id(inherited),{{2,"own_value",child.local_id(cp)}}},{inherited,cp});
    apply_builtin_annotation(child,Site::StructMember,0,"min",{{0,std::int64_t{20}}},limits);
    apply_builtin_annotation(child,Site::StructMember,0,"max",{{0,std::int64_t{30}}},limits);
    check(std::get<std::int64_t>(*child.effective_member_by_index(0)->declared_range()->min)==1);
    check(std::get<std::int64_t>(*child.effective_member_by_index(1)->declared_range()->min)==20);
    check(child.build().get_member_count()==2);
    TypeBuilderCore choice(limits);auto dp=choice.import_type(primitive);
    choice.define_type(UnionSpec{"Choice",AggregateExt::Final,choice.local_id(dp),{{3,"one",choice.local_id(dp),{{std::int64_t{1}}}}}},{dp,dp});
    apply_builtin_annotation(choice,Site::UnionBranch,0,"external",{},limits);
    apply_builtin_annotation(choice,Site::Discriminator,0,"key",{},limits);
    apply_builtin_annotation(choice,Site::Discriminator,0,"try_construct",{},limits);
    rejects<std::invalid_argument>([&]{apply_builtin_annotation(choice,Site::Discriminator,0,"external",{},limits);});
    auto choice_snapshot=choice.build();
    check(std::get<UnionBranch>(choice_snapshot.get_member(3)->get_descriptor().definition).external);
    check(std::get<DiscriminatorDescriptor>(choice_snapshot.get_discriminator()->get_descriptor().definition).declared_key);
    auto mask=TypeBuilderFactoryCore::create_bitmask_builder("Flags",16,Extensibility::Final,limits);
    mask->add_member(BitFlag{"Ready",7});
    apply_builtin_annotation(*mask,Site::Type,0,"bit_bound",{{0,std::uint64_t{8}}},limits);
    rejects<std::invalid_argument>([&]{apply_builtin_annotation(*mask,Site::Type,0,"bit_bound",{{0,std::uint64_t{7}}},limits);});
    check(std::get<BitmaskSpec>(*mask->descriptor()).bound==8u && mask->build().get_member_count()==1);
    // Resolved edits keep local sites/handles and frozen snapshots unchanged.
    auto identity=TypeBuilderFactoryCore::create_type_copy(snapshot.model_type(),limits);
    auto live=identity->effective_member_by_id(7).value();
    apply_builtin_annotation(*identity,Site::StructMember,0,"id",{{0,std::uint64_t{8}}},limits);
    check(live.valid() && live.id()==8u && !identity->effective_member_by_id(7));
    auto id_snapshot=identity->build();
    check(id_snapshot.get_member(8)->builtin_text()->unit()=="m" && snapshot.get_member(7));
    check(std::get<std::int64_t>(*live.explicit_default())==15);
    rejects<std::invalid_argument>([&]{apply_builtin_annotation(*identity,Site::StructMember,0,"id",{{0,std::uint64_t{max_application_member_id}+1}},limits);});
    check(live.id()==8u);
    apply_builtin_annotation(*identity,Site::StructMember,0,"hashid",{},limits);
    check(live.id()==hash_member_id("value"));
    apply_builtin_annotation(*identity,Site::StructMember,0,"hashid",{{0,std::string("old_name")}},limits);
    check(live.id()==hash_member_id("old_name"));
    rejects<std::invalid_argument>([&]{apply_builtin_annotation(child,Site::StructMember,0,"id",{{0,std::uint64_t{1}}},limits);});
    check(child.effective_member_by_index(1)->id()==2u);
    apply_builtin_annotation(child,Site::StructMember,0,"id",{{0,std::uint64_t{6}}},limits);
    check(child.build().get_member(6) && child.build().get_member(1));
    apply_builtin_annotation(choice,Site::UnionBranch,0,"id",{{0,std::uint64_t{9}}},limits);
    check(choice.build().get_member(9) && choice_snapshot.get_member(3));
    // alias를 거친 유니온 가지의 ID·기본값·범위는 모두 실제 선언에 붙는다.
    TypeBuilderCore aliased_choice(limits);
    const auto choice_target=aliased_choice.import_type(choice_snapshot.model_type());
    aliased_choice.define_type(AliasSpec{"ChoiceAlias",aliased_choice.local_id(choice_target)},{choice_target});
    apply_builtin_annotation(aliased_choice,Site::UnionBranch,0,"id",{{0,std::uint64_t{11}}},limits);
    apply_builtin_annotation(aliased_choice,Site::UnionBranch,0,"range",{{0,std::int64_t{2}},{1,std::int64_t{8}}},limits);
    apply_builtin_annotation(aliased_choice,Site::UnionBranch,0,"default",{{0,std::int64_t{5}}},limits);
    const auto live_branch=aliased_choice.effective_member_by_index(0).value();
    check(live_branch.id()==11u && std::get<std::int64_t>(*live_branch.explicit_default())==5);
    check(std::get<std::int64_t>(*live_branch.declared_range()->max)==8);
    rejects<std::invalid_argument>([&] {
        apply_builtin_annotation(aliased_choice,Site::StructMember,0,"id",{{0,std::uint64_t{12}}},limits);
    });
    rejects<std::out_of_range>([&] {aliased_choice.set_member_default(1,std::int64_t{6});});
    rejects<std::invalid_argument>([&] {alias.set_member_range(0,{});});
    const auto alias_union=aliased_choice.build().model_type();
    const TypeView branch_owner(alias_union.resolve_alias());
    const auto published_branch=branch_owner.get_member(11).value();
    check(published_branch.site().kind==Site::UnionBranch &&
        published_branch.site().node==branch_owner.model_type().node());
    check(!aliased_choice.alias_default() && std::get<std::int64_t>(*published_branch.default_selection().value)==5);
    check(choice_snapshot.get_member(3) && !choice_snapshot.get_member(11));

    // 공유 base의 값은 유지하고 파생 선언의 로컬 멤버에만 값을 준비한다.
    TypeBuilderCore aliased_child(limits);
    const auto child_target=aliased_child.import_type(child.build().model_type());
    aliased_child.define_type(AliasSpec{"ChildAlias",aliased_child.local_id(child_target)},{child_target});
    rejects<std::invalid_argument>([&] {aliased_child.set_member_id(0,1);});
    check(aliased_child.effective_member_by_index(1)->id()==6u);
    aliased_child.set_member_default(0,std::int64_t{25});
    check(!aliased_child.effective_member_by_index(0)->explicit_default());
    check(std::get<std::int64_t>(*aliased_child.effective_member_by_index(1)->explicit_default())==25);
    const TypeView child_owner(aliased_child.build().model_type().resolve_alias());
    check(child_owner.get_member(1) && std::get<std::int64_t>(*child_owner.get_member(6)->default_selection().value)==25);
    auto enum_before=enumeration.build();
    auto literal=enumeration.effective_member_by_index(1).value();
    apply_builtin_annotation(enumeration,Site::EnumLiteral,1,"value",{{0,std::int64_t{-7}}},limits);
    check(std::get<EnumLiteral>(literal.definition()).value==-7 && std::get<EnumLiteral>(literal.definition()).is_default);
    rejects<std::invalid_argument>([&]{apply_builtin_annotation(enumeration,Site::EnumLiteral,1,"value",{{0,std::int64_t{0}}},limits);});
    rejects<std::invalid_argument>([&]{apply_builtin_annotation(enumeration,Site::EnumLiteral,1,"value",{{0,std::int64_t{128}}},limits);});
    rejects<std::invalid_argument>([&]{apply_builtin_annotation(enumeration,Site::EnumLiteral,1,"value",{{0,std::uint64_t{1}<<32}},limits);});
    rejects<std::invalid_argument>([&]{apply_builtin_annotation(enumeration,Site::EnumLiteral,1,"value",{{0,true}},limits);});
    check(std::get<EnumLiteral>(literal.definition()).value==-7);
    check(std::get<EnumLiteral>(enum_before.get_member_by_index(1)->get_descriptor().definition).value==1);
    apply_builtin_annotation(enumeration,Site::EnumLiteral,1,"value",{{0,std::uint64_t{5}}},limits);
    check(std::get<EnumLiteral>(literal.definition()).value==5);
    mask->add_member(BitFlag{"Other",6});auto mask_before=mask->build();
    apply_builtin_annotation(*mask,Site::BitFlag,0,"position",{{0,std::uint64_t{2}}},limits);
    rejects<std::invalid_argument>([&]{apply_builtin_annotation(*mask,Site::BitFlag,0,"position",{{0,std::uint64_t{6}}},limits);});
    rejects<std::invalid_argument>([&]{apply_builtin_annotation(*mask,Site::BitFlag,0,"position",{{0,std::uint64_t{8}}},limits);});
    check(std::get<BitFlag>(mask->effective_member_by_index(0)->definition()).position==2);
    check(std::get<BitFlag>(mask_before.get_member_by_index(0)->get_descriptor().definition).position==7);
    TypeBuilderCore empty(limits);empty.define_type(StructSpec{"Empty",AggregateExt::Final,{},{}});
    apply_builtin_annotation(empty,Site::Type,0,"autoid",{},limits);
    apply_builtin_annotation(empty,Site::Type,0,"extensibility",{{0,std::int64_t{2}}},limits);
    check(std::get<StructSpec>(*empty.descriptor()).autoid==AutoId::Hash && std::get<StructSpec>(*empty.descriptor()).ext==AggregateExt::Mutable);
    apply_builtin_annotation(empty,Site::Type,0,"appendable",{},limits);
    check(std::get<StructSpec>(*empty.descriptor()).ext==AggregateExt::Appendable);
    apply_builtin_annotation(empty,Site::Type,0,"final",{},limits);
    check(std::get<StructSpec>(*empty.descriptor()).ext==AggregateExt::Final);

    // Special builtin signatures resolve evaluated strings against the actual
    // declared constant domain, without introducing an ANY type node.
    auto lexical=TypeBuilderFactoryCore::create_type_copy(snapshot.model_type(),limits);
    auto lex=[&](std::string_view name,const AnnotationLexicalValues& args) {
        apply_builtin_lexical_annotation(*lexical,Site::StructMember,0,name,args,limits);
    };
    lex("range",{{"max","40"},{"min","0x10"}});
    lex("min",{{"value","20"}});
    lex("max",{{"value","35"}});
    lex("default",{{"value","25"}});
    lex("unit",{{"value","kn"}});
    auto after=lexical->build();
    const auto live_member=lexical->effective_member_by_index(0).value();
    check(std::get<std::int64_t>(*live_member.declared_range()->min)==20);
    check(std::get<std::int64_t>(*live_member.declared_range()->max)==35);
    check(std::get<std::int64_t>(*live_member.explicit_default())==25);
    check(after.get_member(7)->builtin_text()->unit()=="kn");
    rejects<std::invalid_argument>([&]{lex("range",{{"min","30"},{"max","29"}});});
    rejects<std::invalid_argument>([&]{lex("range",{{"min","20"},{"value","40"}});});
    rejects<std::invalid_argument>([&]{lex("default",{{"value","2147483648"}});});
    rejects<std::invalid_argument>([&]{lex("default",{{"value","2+3"}});});
    rejects<std::invalid_argument>([&]{lex("default",{});});
    rejects<std::invalid_argument>([&]{lex("min",{{"value","19.0"}});});
    rejects<std::invalid_argument>([&]{apply_builtin_annotation(*lexical,Site::StructMember,0,"default",{{0,true}},limits);});
    rejects<std::invalid_argument>([&]{apply_builtin_annotation(*lexical,Site::StructMember,0,"max",{{0,std::int64_t{2147483648LL}}},limits);});
    rejects<std::length_error>([&]{apply_builtin_lexical_annotation(*lexical,Site::StructMember,0,"default",{{"value","25"}},limits,1);});
    check(lexical->same_resolved_type(after));
    apply_builtin_lexical_annotation(*lexical,Site::Type,0,"data_representation",{{"allowed_kinds","XCDR2"}},limits);
    check(lexical->usage().representations.declared==4u);
    apply_builtin_lexical_annotation(*lexical,Site::Type,0,"data_representation",{{"allowed_kinds","0x80000005"}},limits);
    check(lexical->usage().representations.declared==0x80000005u);
    rejects<std::invalid_argument>([&]{apply_builtin_lexical_annotation(*lexical,Site::Type,0,"data_representation",{{"value","5"}},limits);});
    rejects<std::invalid_argument>([&]{apply_builtin_lexical_annotation(*lexical,Site::Type,0,"data_representation",{{"allowed_kinds","0x100000000"}},limits);});
    rejects<std::invalid_argument>([&]{apply_builtin_lexical_annotation(*lexical,Site::Type,0,"data_representation",{{"allowed_kinds","XCDR1|XCDR2"}},limits);});
    check(lexical->usage().representations.declared==0x80000005u);
    apply_builtin_lexical_annotation(enumeration,Site::EnumLiteral,1,"value",{{"value","-0x7"}},limits);
    check(std::get<EnumLiteral>(enumeration.effective_member_by_index(1)->definition()).value==-7);
    rejects<std::invalid_argument>([&]{apply_builtin_lexical_annotation(enumeration,Site::EnumLiteral,1,"value",{{"value","-2147483649"}},limits);});
    check(std::get<EnumLiteral>(enumeration.effective_member_by_index(1)->definition()).value==-7);
    // Alias domain is obtained without building the whole enclosing root.
    auto strings=TypeBuilderFactoryCore::create_string_type(Kind::String8,8,limits);
    TypeBuilderCore text_alias(limits);auto string_ref=text_alias.import_type(strings);
    text_alias.define_type(AliasSpec{"Text",text_alias.local_id(string_ref)},{string_ref});
    apply_builtin_lexical_annotation(text_alias,Site::Type,0,"default",{{"value","abc"}},limits);
    check(std::get<std::string>(*text_alias.alias_default())=="abc");
    rejects<std::invalid_argument>([&]{apply_builtin_lexical_annotation(text_alias,Site::Type,0,"default",{{"value","123456789"}},limits);});
    rejects<std::invalid_argument>([&]{apply_builtin_lexical_annotation(text_alias,Site::Type,0,"min",{{"value","abc"}},limits);});
    check(std::get<std::string>(*text_alias.alias_default())=="abc");

}
