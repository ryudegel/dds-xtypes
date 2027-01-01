// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/TypeBuilderCore.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
namespace {
void check(bool ok) {if (!ok) std::abort();}
template<class E,class F> void rejects(F f) {try {f();} catch (const E&) {return;} check(false);}
}
int main() {
    const ArenaLimits limits{{32,128},10000};
    using Bool=AnnotationSetting<bool>;using Action=AnnotationSetting<TryConstruct>;
    auto primitive=TypeBuilderFactoryCore::get_primitive_type(Kind::Int32,limits);
    TypeBuilderCore b(limits);auto id=b.import_type(primitive);
    b.define_type(StructSpec{"Record",AggregateExt::Appendable,{},{{7,"value",b.local_id(id)}}},{id});
    auto old=b.build();
    b.apply_aggregate_annotations({AggregateExt::Mutable,{},Bool::bare()});
    check(std::get<StructSpec>(*b.descriptor()).nested);
    rejects<std::invalid_argument>([&]{b.apply_aggregate_annotations({{},AnnotationSetting<AutoId>::bare(),{}});});
    StructMemberAnnotations a{};a.key=Bool::bare();a.try_construct=Action::bare();
    b.apply_struct_member_annotations(0,a);
    auto next=b.build();
    auto member=std::get<StructMember>(next.get_member(7)->get_descriptor().definition);
    check(member.key && member.must_understand && member.try_construct==TryConstruct::UseDefault);
    check(!b.same_resolved_type(old) && b.same_resolved_type(next));
    a={};a.optional=Bool::bare();rejects<std::invalid_argument>([&]{b.apply_struct_member_annotations(0,a);});
    check(b.same_resolved_type(next));
    a={};a.key=Bool::explicit_value(false);a.must_understand=Bool::explicit_value(false);a.optional=Bool::bare();
    b.apply_struct_member_annotations(0,a);
    check(std::get<StructMember>(b.build().get_member(7)->get_descriptor().definition).optional);
    check(!std::get<StructMember>(old.get_member(7)->get_descriptor().definition).optional);
    auto copied=TypeBuilderFactoryCore::create_type_copy(next.model_type(),limits);
    a={};a.key=Bool::explicit_value(false);copied->apply_struct_member_annotations(0,a);
    check(!std::get<StructMember>(copied->build().get_member(7)->get_descriptor().definition).key);
    auto sb=TypeBuilderFactoryCore::create_string_builder(Kind::String16,9,limits);
    sb->set_bound(12);const auto wide=sb->build().model_type();check(std::get<StringSpec>(wide.spec()).bound==12);
    auto sq=TypeBuilderFactoryCore::create_sequence_builder(primitive,0,limits);
    const auto unbounded=sq->build().model_type();sq->set_bound(10);
    check(std::get<SequenceSpec>(unbounded.spec()).bound==0);
    const auto bounded=sq->build().model_type();check(std::get<SequenceSpec>(bounded.spec()).bound==10);
    auto ar=TypeBuilderFactoryCore::create_array_builder(primitive,{2,3},limits);
    check(ar->build().get_kind()==Kind::Array);
    auto mp=TypeBuilderFactoryCore::create_map_builder(primitive,primitive,4,limits);
    mp->set_bound(8);const auto mapped=mp->build().model_type();check(std::get<MapSpec>(mapped.spec()).bound==8);
    auto bm=TypeBuilderFactoryCore::create_bitmask_builder("Flags",8,Extensibility::Final,limits);
    bm->add_member(BitFlag{"Ready",7});check(bm->build().get_member_count()==1);
    rejects<std::invalid_argument>([&]{TypeBuilderFactoryCore::create_array_builder(primitive,{2,0},limits);});
    rejects<std::invalid_argument>([&]{TypeBuilderFactoryCore::create_bitmask_builder("Flags",65,Extensibility::Final,limits);});
    rejects<std::invalid_argument>([&]{TypeBuilderFactoryCore::create_string_builder(Kind::Int32,2,limits);});
    rejects<std::logic_error>([&]{TypeBuilderFactoryCore::create_sequence_builder(TypeRef{},1,limits);});
    rejects<std::logic_error>([&]{TypeBuilderFactoryCore::create_map_builder(primitive,TypeRef{},1,limits);});
    auto seq=TypeBuilderFactoryCore::create_sequence_type(primitive,16,limits);
    TypeBuilderCore collection(limits,seq);
    collection.apply_collection_annotations(AnnotationSiteKind::CollectionElement,Action::bare(),Bool::bare());
    collection.apply_collection_annotations(AnnotationSiteKind::CollectionElement,{},Bool::explicit_value(false));
    const auto s=std::get<SequenceSpec>(*collection.descriptor());
    check(s.element_flags.try_construct==TryConstruct::UseDefault && !s.element_flags.external);
    rejects<std::invalid_argument>([&]{collection.apply_collection_annotations(AnnotationSiteKind::MapKey,{});});
    check(collection.build().get_kind()==Kind::Sequence);
    TypeBuilderCore u(limits);auto p=u.import_type(primitive);
    u.define_type(UnionSpec{"Choice",AggregateExt::Final,u.local_id(p),{{1,"one",u.local_id(p),{{std::int64_t{1}}}}}},{p,p});
    u.apply_union_branch_annotations(0,Action::bare(),Bool::bare());
    u.apply_union_discriminator_annotations(Bool::bare(),Action::bare());
    const auto snapshot=u.build();
    auto branch=std::get<UnionBranch>(snapshot.get_member(1)->get_descriptor().definition);
    check(branch.external && branch.try_construct==TryConstruct::UseDefault);
    auto disc=std::get<DiscriminatorDescriptor>(snapshot.get_discriminator()->get_descriptor().definition);
    check(disc.declared_key && disc.try_construct==TryConstruct::UseDefault);
    rejects<std::invalid_argument>([&]{u.apply_union_discriminator_annotations({},Action::explicit_value(TryConstruct::Trim));});
    check(u.same_resolved_type(snapshot));
}
