// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/BindingMapping.hpp>
#include "allocation_failure_fixture.hpp"
using namespace dds::xtypes::detail;
namespace bc=dds::xtypes::detail::binding_candidate;
namespace {
using Site=AnnotationSiteKind;using S=bc::Status;using C=DescriptorComparisonResult;
const ArenaLimits limits{{64,256},1000000};
std::unique_ptr<TypeBuilderCore> record(const TypeRef& type) {
    auto builder=std::make_unique<TypeBuilderCore>(limits);auto p=builder->import_type(type);
    builder->define_type(StructSpec{"Record",AggregateExt::Appendable,{},{{7,"value",builder->local_id(p)}}},{p});
    return builder;
}
template<class E,class F> void rejects(F&& f) {try {f();} catch (const E&) {return;}check(false);}
}
int main() {
    const auto p=TypeBuilderFactoryCore::get_primitive_type(Kind::Int32,limits);
    // Independent enum-backed reflection schemas and actual semantic
    // application share the same canonical catalog on both call paths.
    const auto enum_annotations=[&](std::string_view action) {
        auto owner=std::make_shared<bc::DynamicTypeBuilder>(record(p),limits);
        AnnotationStringDescriptor autoid(make_builtin_declaration("autoid",limits));autoid.set_value("value","SEQUENTIAL");
        AnnotationStringDescriptor ext(make_builtin_declaration("extensibility",limits));ext.set_value("value","APPENDABLE");
        AnnotationStringDescriptor tc(make_builtin_declaration("try_construct",limits));tc.set_value("value",action);
        check(owner->apply_annotation(&autoid)==S::Ok && owner->apply_annotation(ext)==S::Ok);
        check(owner->apply_annotation_to_member(7,&tc)==S::Ok);
        bc::TypeHandle out;check(owner->build(out)==S::Ok);return bc::modern::TypeReference(out);
    };
    const auto enum_left=enum_annotations("USE_DEFAULT"),enum_right=enum_annotations("USE_DEFAULT"),enum_other=enum_annotations("DISCARD");
    check(enum_left.equals(enum_right) && !enum_left.equals(enum_other));
    check(enum_left.member(7).equals(enum_right.member(7)) && !enum_left.member(7).equals(enum_other.member(7)));
    for (std::size_t k=0;k<2;++k) {
        auto a=enum_left.annotation(k),b=enum_right.annotation(k);bool equal=false;
        check(bc::equal_annotation_descriptors(a,&b,equal)==S::Ok && equal);
    }
    auto enum_member_left=enum_left.member(7).annotation(0),enum_member_right=enum_right.member(7).annotation(0);
    bool enum_equal=false;check(bc::equal_annotation_descriptors(enum_member_left,&enum_member_right,enum_equal)==S::Ok && enum_equal);
    // Verified lexical verbatim explains the retained ordered text sidecar.
    auto v=record(p);apply_builtin_lexical_annotation(*v,Site::Type,0,"verbatim",{{"text","// retained"}},limits);
    const auto v1=v->build(),v2=TypeBuilderFactoryCore::create_type_copy(v1.model_type(),limits)->build();
    check(DescriptorComparison().type_equality(v1.model_type(),v2.model_type())==EqualityDecision::Equal);
    const bc::DynamicType va(v1.model_type()),vb(v2.model_type());AnnotationStringDescriptor vd1,vd2;
    check(va.get_annotation(vd1,0)==S::Ok && vb.get_annotation(vd2,0)==S::Ok);
    enum_equal=false;check(bc::equal_annotation_descriptors(vd1,&vd2,enum_equal)==S::Ok && enum_equal);
    auto b=record(p);const auto old=b->build();
    apply_builtin_annotation(*b,Site::Type,0,"nested",{},limits);
    apply_builtin_lexical_annotation(*b,Site::StructMember,0,"id",{{"value","0xA"}},limits);
    apply_builtin_lexical_annotation(*b,Site::StructMember,0,"default",{{"value","0xF"}},limits);
    auto native=b->builtin_occurrences(Site::StructMember,0);
    check(native.size()==2 && native[0]->lexical->at("value")=="0xA" && native[1]->lexical->at("value")=="0xF");
    const auto snapshot=b->build();
    check(old.builtin_occurrences().empty() && snapshot.builtin_occurrences().size()==1);
    auto member=snapshot.get_member(10).value();check(member.builtin_occurrences().size()==2);
    check(snapshot.builtin_occurrences()[0]->lexical->empty());
    auto copied=TypeBuilderFactoryCore::create_type_copy(snapshot.model_type(),limits);
    copied->insert_aggregate_member(0,StructMember{11,"first",0},p);
    check(copied->builtin_occurrences(Site::StructMember,0).empty());
    check(copied->builtin_occurrences(Site::StructMember,1).size()==2);
    const auto shifted=copied->build();auto shifted_member=shifted.get_member(10).value();
    check(shifted_member.index()==1 && shifted_member.builtin_occurrences()[0]->lexical->at("value")=="0xA");
    check(!copied->build().same_resolved_type(snapshot));
    const auto clone=TypeBuilderFactoryCore::create_type_copy(snapshot.model_type(),limits)->build();
    check(clone.same_resolved_type(snapshot));
    check(DescriptorComparison().type_equality(snapshot.model_type(),clone.model_type())==EqualityDecision::Equal); // retained default explains the sidecar
    auto other=record(p);apply_builtin_annotation(*other,Site::Type,0,"nested",{{0,true}},limits);
    apply_builtin_lexical_annotation(*other,Site::StructMember,0,"id",{{"value","10"}},limits);
    apply_builtin_lexical_annotation(*other,Site::StructMember,0,"default",{{"value","15"}},limits);
    check(!other->build().same_resolved_type(snapshot));
    check(DescriptorComparison().types(snapshot.model_type(),other->build().model_type())==C::NotEqual);
    // Both candidate C++ call conventions share the same descriptor pipeline.
    bc::TypeHandle type=std::make_shared<const bc::DynamicType>(snapshot.model_type());
    AnnotationStringDescriptor d;check(type->get_annotation_count()==1 && type->get_annotation(&d,0)==S::Ok);
    check(d.type()->name()=="nested" && d.values().empty());
    bc::MemberRef ref;check(type->get_member(&ref,10)==S::Ok);
    std::size_t count=0;check(ref->get_annotation_count(&count)==S::Ok && count==2);
    check(ref->get_annotation(d,0)==S::Ok && d.type()->name()=="id" && d.values().at("value")=="0xA");
    AnnotationStringDescriptor contextual_default;
    check(ref->get_annotation(&contextual_default,1)==S::Ok && contextual_default.type()->name()=="default");
    check(contextual_default.values().at("value")=="0xF" && contextual_default.is_contextual_builtin_projection());
    AnnotationStringDescriptor projected_copy;projected_copy.copy_from(contextual_default);
    check(projected_copy.is_contextual_builtin_projection());
    bool projected_equal=false;
    check(bc::equal_annotation_descriptors(contextual_default,&projected_copy,projected_equal)==S::Ok && projected_equal);
    check(projected_copy.has_retained_builtin_signature());
    projected_copy.set_type(contextual_default.type());check(!projected_copy.is_contextual_builtin_projection() && !projected_copy.has_retained_builtin_signature());
    check(bc::equal_annotation_descriptors(contextual_default,&projected_copy,projected_equal)==S::Unsupported && projected_equal);
    const auto unverified=AnnotationStringDescriptor::restore(contextual_default.type(),contextual_default.values(),{},true);
    check(!unverified.has_retained_builtin_signature());
    check(bc::equal_annotation_descriptors(contextual_default,&unverified,projected_equal)==S::Unsupported && projected_equal);
    const auto default_schema=contextual_default.type_ref();
    const auto default_domain=TypeView(default_schema).get_member_by_name("value")->get_type();
    check(binding_kind(default_domain.spec())==Kind::Int32);
    check(!make_builtin_declaration("default",limits)); // no generic ANY data kind
    check(d.type()->name()=="id");
    check(ref->get_annotation(d,2)==S::BadParameter && ref->get_annotation(nullptr,0)==S::BadParameter);
    bc::BuilderHandle traditional,modern;
    TypeDescriptorProperties td;td.kind=Kind::Structure;td.name="Candidate";
    check(bc::traditional::DynamicTypeBuilderFactory::create_type(&td,&traditional,limits)==S::Ok);
    check(bc::modern::DynamicTypeBuilderFactory::create_type(td,modern,limits)==S::Ok);
    MemberDescriptorProperties md;md.name="field";md.type.type=p;md.id=7;
    check(traditional->add_member(&md)==S::Ok && modern->add_member(md)==S::Ok);
    check(traditional->apply_annotation_to_member(7,&d)==S::Ok && modern->apply_annotation_to_member(7,d)==S::Ok);
    auto nested=make_builtin_declaration("nested",limits);AnnotationStringDescriptor nd(nested);
    check(traditional->apply_annotation(&nd)==S::Ok && modern->apply_annotation(nd)==S::Ok);
    auto forged=std::make_shared<const AnnotationDeclaration>(p.arena(),"nested",std::vector<AnnotationParameter>{});
    AnnotationStringDescriptor fake(forged);check(modern->apply_annotation(fake)==S::BadParameter);
    check(modern->get_annotation_count(count)==S::Ok && count==1);
    bc::TypeHandle l,r;check(traditional->build(&l)==S::Ok && modern->build(r)==S::Ok && l->same_resolved_type(*r));
    bc::MemberRef a,c;check(l->get_member(a,10)==S::Ok && r->get_member(c,10)==S::Ok);
    C compare=C::NotEqual;check(a->compare_properties(*c,compare)==S::Ok && compare==C::EqualSubset);
    bool known_equal=false;check(a->equal_to(c.get(),&known_equal)==S::Ok && known_equal);
    known_equal=false;check(l->equal_to(r.get(),&known_equal)==S::Ok && known_equal);
    AnnotationStringDescriptor n1,n2;
    check(l->get_annotation(n1,0)==S::Ok && r->get_annotation(&n2,0)==S::Ok);
    check(bc::compare_annotation_descriptors(n1,n2,compare)==S::Ok && compare==C::EqualSubset);
    n2.set_value("value","TRUE");check(bc::compare_annotation_descriptors(n1,n2,compare)==S::Ok && compare==C::NotEqual);
    bool consistent=false;check(bc::check_annotation_descriptor(n1,consistent)==S::Ok && consistent);
    n2.set_value("unknown","TRUE");check(bc::check_annotation_descriptor(n2,consistent)==S::Ok && !consistent);
    check(bc::check_type_descriptor(td,consistent)==S::Ok && consistent);
    check(bc::check_member_descriptor(md,Kind::Structure,true,consistent)==S::Ok && consistent);
    // Actual standard mask type, not a uint32 substitute; retained descriptor
    // can be reapplied through both call conventions without losing spelling.
    auto representation=make_builtin_declaration("data_representation",limits);
    AnnotationStringDescriptor rep(representation);rep.set_value("allowed_kinds","XCDR2");
    check(bc::check_annotation_descriptor(rep,consistent)==S::Ok && consistent);
    check(traditional->apply_annotation(&rep)==S::Ok && modern->apply_annotation(rep)==S::Ok);
    AnnotationStringDescriptor restored;
    check(modern->get_annotation(restored,1)==S::Ok && restored.values().at("allowed_kinds")=="XCDR2");
    const auto rt=restored.type_ref();const auto rm=TypeView(rt).get_member_by_name("allowed_kinds")->get_type();
    check(binding_kind(rm.spec())==Kind::Bitmask && std::get<BitmaskSpec>(rm.spec()).bound==32);
    check(traditional->build(&l)==S::Ok && modern->build(r)==S::Ok && l->same_resolved_type(*r));
    check(r->get_annotation(restored,1)==S::Ok && restored.values().at("allowed_kinds")=="XCDR2");
    auto other_rep=record(p);bc::DynamicTypeBuilder copy_builder(std::move(other_rep),limits);
    check(copy_builder.apply_annotation(restored)==S::Ok);
    bc::TypeHandle copied_rep;check(copy_builder.build(copied_rep)==S::Ok);
    check(copied_rep->model_type().metadata()->parts().usage->at(copied_rep->model_type().node()).representations.declared==4u);
    rep.set_value("allowed_kinds","0xffffffff");check(modern->apply_annotation(rep)==S::Ok);
    check(modern->get_annotation(restored,2)==S::Ok && restored.values().at("allowed_kinds")=="0xffffffff");
    rep.set_value("allowed_kinds","0x100000000");
    check(bc::check_annotation_descriptor(rep,consistent)==S::Ok && !consistent);
    check(modern->apply_annotation(rep)==S::BadParameter);
    rep.set_value("allowed_kinds","XCDR1 | XCDR2");check(modern->apply_annotation(rep)==S::BadParameter);
    check(modern->get_annotation_count(count)==S::Ok && count==3);
    // XTypes descriptor omission differs from IDL4.2 source syntax. A missing
    // allowed_kinds attribute takes the native zero mask but is not invented
    // as an explicit lexical key. The source adapter still rejects omission.
    AnnotationStringDescriptor empty_rep(representation);
    check(bc::check_annotation_descriptor(empty_rep,consistent)==S::Ok && consistent);
    check(modern->apply_annotation(empty_rep)==S::Ok);
    check(modern->get_annotation(restored,3)==S::Ok && restored.values().empty());
    bool same=false;check(bc::equal_annotation_descriptors(empty_rep,&restored,same)==S::Ok && same);
    check(modern->build(r)==S::Ok);
    check(r->model_type().metadata()->parts().usage->at(r->model_type().node()).representations.declared==0u);
    rejects<std::invalid_argument>([&]{apply_builtin_lexical_annotation(*b,Site::Type,0,"data_representation",{},limits);});
    // An omitted id value also uses its XTypes type default, not the stricter source requirement.
    AnnotationStringDescriptor implicit_id(make_builtin_declaration("id",limits));
    check(modern->apply_annotation_to_member(10,implicit_id)==S::Ok);
    check(modern->get_member(c,0)==S::Ok && c->get_annotation(restored,1)==S::Ok && restored.values().empty());

    // Contextual projections use the actual resolved constant domain. They
    // round-trip all five forms, without introducing a global ANY type.
    auto ranged=record(p);
    apply_builtin_lexical_annotation(*ranged,Site::StructMember,0,"min",{{"value","-2"}},limits);
    apply_builtin_lexical_annotation(*ranged,Site::StructMember,0,"max",{{"value","20"}},limits);
    apply_builtin_lexical_annotation(*ranged,Site::StructMember,0,"range",{{"min","-1"},{"max","19"}},limits);
    apply_builtin_lexical_annotation(*ranged,Site::StructMember,0,"default",{{"value","15"}},limits);
    auto rr=ranged->build();bc::TypeHandle ranged_type=std::make_shared<const bc::DynamicType>(rr.model_type());
    bc::MemberRef range_member;check(ranged_type->get_member(range_member,7)==S::Ok);
    auto target=std::make_shared<bc::DynamicTypeBuilder>(record(p),limits);
    bc::modern::BuilderReference modern_target(target);
    bc::modern::MemberReference modern_range(range_member);
    for (std::size_t k=0;k<4;++k) {
        auto desc=modern_range.annotation(k);
        check(bc::check_annotation_descriptor(desc,consistent)==S::Ok && consistent);
        modern_target.apply_annotation_to_member(7,desc);
    }
    const auto range_result=modern_target.build();check(range_result.native()->same_resolved_type(*ranged_type));
    // The complete owner and member compare equal only after lexical replay
    // proves the direct default/range sidecars at each site.
    check(range_result.equals(bc::modern::TypeReference(ranged_type)));
    check(range_result.member(7).equals(modern_range));
    const auto changed_range=[&](std::string min) {
        auto candidate=record(p);
        apply_builtin_lexical_annotation(*candidate,Site::StructMember,0,"min",{{"value",std::move(min)}},limits);
        apply_builtin_lexical_annotation(*candidate,Site::StructMember,0,"max",{{"value","20"}},limits);
        apply_builtin_lexical_annotation(*candidate,Site::StructMember,0,"range",{{"min","-1"},{"max","19"}},limits);
        apply_builtin_lexical_annotation(*candidate,Site::StructMember,0,"default",{{"value","15"}},limits);
        return candidate->build();
    };
    const auto changed_owner=changed_range("-3");
    check(DescriptorComparison().type_equality(rr.model_type(),changed_owner.model_type())==EqualityDecision::NotEqual);
    // A subsequent native edit cannot be explained by the retained lexical map.
    auto stale=TypeBuilderFactoryCore::create_type_copy(rr.model_type(),limits);
    stale->set_member_range(0,NumericRange{std::int64_t{-1},std::int64_t{18}});
    const auto stale_view=stale->build();
    check(DescriptorComparison().type_equality(rr.model_type(),stale_view.model_type())==EqualityDecision::Unavailable);
    check(DescriptorComparison().member_equality(*rr.get_member(7),*stale_view.get_member(7))==EqualityDecision::Unavailable);
    const auto ranged_union=[&] {
        TypeBuilderCore choice(limits);const auto scalar=choice.import_type(p);
        choice.define_type(UnionSpec{"RangedChoice",AggregateExt::Appendable,choice.local_id(scalar),
            {{7,"value",choice.local_id(scalar),{{std::int64_t{1}}}}}},{scalar,scalar});
        apply_builtin_lexical_annotation(choice,Site::UnionBranch,0,"range",{{"min","0"},{"max","10"}},limits);
        apply_builtin_lexical_annotation(choice,Site::UnionBranch,0,"default",{{"value","5"}},limits);
        return choice.build();
    };
    const auto union_left=ranged_union(),union_right=ranged_union();
    check(DescriptorComparison().type_equality(union_left.model_type(),union_right.model_type())==EqualityDecision::Equal);
    check(DescriptorComparison().member_equality(*union_left.get_member(7),*union_right.get_member(7))==EqualityDecision::Equal);
    bool contextual_budget=false;
    try {(void)DescriptorComparison(16).type_equality(rr.model_type(),range_result.native()->model_type());}
    catch (const std::length_error&) {contextual_budget=true;}
    check(contextual_budget);


    // The projection cannot be forged or silently used on a different domain.
    const auto u=TypeBuilderFactoryCore::get_primitive_type(Kind::UInt32,limits);
    // The same original builtin and lexical map may be reflected through
    // different concrete occurrence domains. The native projection is
    // different; the verified original IDL declaration identity is the same.
    auto unsigned_record=record(u);
    apply_builtin_lexical_annotation(*unsigned_record,Site::StructMember,0,"default",{{"value","0xF"}},limits);
    const bc::DynamicType unsigned_type(unsigned_record->build().model_type());
    bc::MemberRef unsigned_member;check(unsigned_type.get_member(unsigned_member,7)==S::Ok);
    AnnotationStringDescriptor unsigned_default;check(unsigned_member->get_annotation(unsigned_default,0)==S::Ok);
    check(unsigned_default.is_contextual_builtin_projection());
    using AO=bc::traditional::AnnotationDescriptorOperations;
    bool domain_equal=true;
    check(AO::equals(&contextual_default,&unsigned_default,&domain_equal)==0 && domain_equal);
    check(DescriptorComparison().annotations(contextual_default,unsigned_default)==C::NotEqual);
    // Independent reflection, copy, native schema replacement and lexical
    // mutation through both candidate mappings. Generic ANY reflection itself
    // remains unavailable; this only compares the original declaration.
    for (std::size_t k=0;k<4;++k) {
        auto original=modern_range.annotation_descriptor(k);
        auto reflected=modern_range.annotation_descriptor(k);
        check(original.equals(reflected));
        bc::modern::AnnotationDescriptorValue copy;copy.copy_from(original);
        check(copy.equals(original));
        auto raw=modern_range.annotation(k);auto changed=raw;
        changed.set_value(k==2?"min":"value","0");
        check(DescriptorComparison().annotation_equality(raw,changed)==EqualityDecision::NotEqual);
        changed=raw;changed.set_type_ref(raw.type_ref());
        check(!changed.has_retained_builtin_signature());
        check(DescriptorComparison().annotation_equality(raw,changed)==EqualityDecision::Unavailable);
    }
    auto unsigned_ranges=record(u);
    apply_builtin_lexical_annotation(*unsigned_ranges,Site::StructMember,0,"min",{{"value","1"}},limits);
    apply_builtin_lexical_annotation(*unsigned_ranges,Site::StructMember,0,"max",{{"value","20"}},limits);
    apply_builtin_lexical_annotation(*unsigned_ranges,Site::StructMember,0,"range",{{"min","1"},{"max","19"}},limits);
    const bc::DynamicType unsigned_range_type(unsigned_ranges->build().model_type());
    bc::MemberRef unsigned_range_member;check(unsigned_range_type.get_member(unsigned_range_member,7)==S::Ok);
    const bc::modern::MemberReference unsigned_range(unsigned_range_member);
    for (std::size_t k=0;k<3;++k) {
        auto left=modern_range.annotation(k),right=unsigned_range.annotation(k);
        if (k==0) left.set_value("value","1");
        if (k==2) left.set_value("min","1");
        check(DescriptorComparison().annotation_equality(left,right)==EqualityDecision::Equal);
        check(DescriptorComparison().annotations(left,right)==C::NotEqual);
    }
    auto changed_unsigned=unsigned_default;changed_unsigned.set_value("value","0x10");
    check(AO::equals(&contextual_default,&changed_unsigned,&domain_equal)==0 && !domain_equal);
    auto contextual_min=modern_range.annotation(0);contextual_min.set_value("value","0xF");
    domain_equal=true;
    check(AO::equals(&contextual_default,&contextual_min,&domain_equal)==0 && !domain_equal);
    // Consistency here is deliberately only the concrete projection; it
    // does not certify the missing generic ANY type or site applicability.
    for (const auto* projection:{&contextual_default,&unsigned_default,&contextual_min}) {
        bool valid=false;check(AO::check_subset(projection,&valid)==0 && valid);
    }
    auto negative=unsigned_default;negative.set_value("value","-1");
    bool valid=true;check(AO::check_subset(&negative,&valid)==0 && !valid);
    check(AO::check_subset(nullptr,&valid)==3 && !valid);
    check(AO::equals(&contextual_default,nullptr,&domain_equal)==0 && !domain_equal);
    check(AO::equals(&contextual_default,&unsigned_default,nullptr)==3);
    auto wrong=std::make_shared<bc::DynamicTypeBuilder>(record(u),limits);
    auto before_wrong=bc::modern::BuilderReference(wrong).build();
    check(wrong->apply_annotation_to_member(7,contextual_default)==S::BadParameter);
    const auto after_wrong=bc::modern::BuilderReference(wrong).build();check(after_wrong.native()->same_resolved_type(*before_wrong.native()));
    check(target->apply_annotation_to_member(7,contextual_default)==S::Ok);
    auto reversed=modern_range.annotation(2);reversed.set_value("min","100");
    auto before_range=modern_target.build();check(target->apply_annotation_to_member(7,reversed)==S::BadParameter);
    const auto after_range=modern_target.build();check(after_range.native()->same_resolved_type(*before_range.native()));
    auto enumerated=std::make_unique<TypeBuilderCore>(limits);
    enumerated->define_type(EnumSpec{"Numbers",8,Extensibility::Final,{{"First",0},{"Second",1}}});
    apply_builtin_lexical_annotation(*enumerated,Site::EnumLiteral,0,"value",{{"value","-3"}},limits);
    auto enum_snapshot=enumerated->build();
    bc::TypeHandle enum_type=std::make_shared<const bc::DynamicType>(enum_snapshot.model_type());
    bc::MemberRef enum_member;check(enum_type->get_member_by_index(enum_member,0)==S::Ok);
    auto value_desc=bc::modern::MemberReference(enum_member).annotation(0);
    check(value_desc.type()->name()=="value" && value_desc.values().at("value")=="-3");
    auto enum_target=std::make_unique<TypeBuilderCore>(limits);
    enum_target->define_type(EnumSpec{"Numbers",8,Extensibility::Final,{{"First",0},{"Second",1}}});
    auto enum_builder=std::make_shared<bc::DynamicTypeBuilder>(std::move(enum_target),limits);
    bc::modern::BuilderReference enum_modern(enum_builder);
    enum_modern.apply_annotation_to_enumerated_member(0,value_desc);
    const auto enum_result=enum_modern.build();check(enum_result.native()->same_resolved_type(*enum_type));
    check(enum_builder->apply_annotation_to_enumerated_member(2,value_desc)==S::BadParameter);
    check(enum_builder->apply_annotation_to_member(0,value_desc)==S::BadParameter);
    // Root alias context can be queried on live and immutable objects.
    auto alias_core=std::make_unique<TypeBuilderCore>(limits);auto imported=alias_core->import_type(p);
    alias_core->define_type(AliasSpec{"Alias",alias_core->local_id(imported)},{imported});
    apply_builtin_lexical_annotation(*alias_core,Site::Type,0,"default",{{"value","8"}},limits);
    auto alias_builder=std::make_shared<bc::DynamicTypeBuilder>(std::move(alias_core),limits);
    AnnotationStringDescriptor alias_desc;check(alias_builder->get_annotation(&alias_desc,0)==S::Ok);
    auto alias_frozen=bc::modern::BuilderReference(alias_builder).build();
    const auto frozen_alias_desc=alias_frozen.annotation(0);check(frozen_alias_desc.values().at("value")=="8");
    const auto alias_copy=TypeBuilderFactoryCore::create_type_copy(alias_frozen.native()->model_type(),limits)->build();
    check(DescriptorComparison().type_equality(alias_frozen.native()->model_type(),alias_copy.model_type())==EqualityDecision::Equal);
    auto stale_alias=TypeBuilderFactoryCore::create_type_copy(alias_copy.model_type(),limits);
    stale_alias->set_alias_default(std::int64_t{9});
    check(DescriptorComparison().type_equality(alias_copy.model_type(),stale_alias->build().model_type())==EqualityDecision::Unavailable);


    // Contextual default schema also preserves string bounds and enum identity.
    const auto str=TypeBuilderFactoryCore::create_string_builder(Kind::String8,8,limits)->build().model_type();
    auto string_record=record(str);apply_builtin_lexical_annotation(*string_record,Site::StructMember,0,"default",{{"value","hello"}},limits);
    auto string_view=string_record->build();bc::TypeHandle string_type=std::make_shared<const bc::DynamicType>(string_view.model_type());
    bc::MemberRef string_member;check(string_type->get_member(string_member,7)==S::Ok);
    AnnotationStringDescriptor str_desc;check(string_member->get_annotation(str_desc,0)==S::Ok);
    const auto str_schema=str_desc.type_ref();const auto str_domain=TypeView(str_schema).get_member_by_name("value")->get_type();
    check(std::get<StringSpec>(str_domain.spec()).bound==8);
    auto str_builder=std::make_shared<bc::DynamicTypeBuilder>(record(str),limits);
    check(str_builder->apply_annotation_to_member(7,str_desc)==S::Ok);
    bc::TypeHandle str_result;check(str_builder->build(str_result)==S::Ok && str_result->same_resolved_type(*string_type));
    auto enum_record=record(enum_snapshot.model_type());
    apply_builtin_lexical_annotation(*enum_record,Site::StructMember,0,"default",{{"value","Second"}},limits);
    auto enum_record_view=enum_record->build();bc::TypeHandle enum_record_type=std::make_shared<const bc::DynamicType>(enum_record_view.model_type());
    bc::MemberRef enum_default_member;check(enum_record_type->get_member(enum_default_member,7)==S::Ok);
    AnnotationStringDescriptor enum_default;check(enum_default_member->get_annotation(enum_default,0)==S::Ok);
    const auto eds=enum_default.type_ref();const auto enum_domain=TypeView(eds).get_member_by_name("value")->get_type();
    check(binding_kind(enum_domain.spec())==Kind::Enum && !enum_domain.metadata());
    auto enum_record_builder=std::make_shared<bc::DynamicTypeBuilder>(record(enum_snapshot.model_type()),limits);
    check(enum_record_builder->apply_annotation_to_member(7,enum_default)==S::Ok);
    bc::TypeHandle enum_record_result;check(enum_record_builder->build(enum_record_result)==S::Ok && enum_record_result->same_resolved_type(*enum_record_type));
    // Every allocation in materializing a contextual descriptor leaves the
    // old output unchanged if it fails. Applying one also has a strong rollback.
    const auto contextual_query_sites=sweep([&](std::size_t n){
        AnnotationStringDescriptor out=d;
        const bool failed=fail_at(n,[&]{const auto status=ref->get_annotation(out,1);
            if (status==S::OutOfResources) throw std::bad_alloc();
            check(status==S::Ok);});
        if (failed) {check(out.type()->name()=="id" && out.values().at("value")=="0xA");check(ref->get_annotation(out,1)==S::Ok);}
        check(out.is_contextual_builtin_projection() && out.values().at("value")=="0xF");return failed;
    });
    const auto contextual_apply_sites=sweep([&](std::size_t n){
        auto attempt=std::make_shared<bc::DynamicTypeBuilder>(record(p),limits);bc::TypeHandle before_apply;
        check(attempt->build(before_apply)==S::Ok);
        const bool failed=fail_at(n,[&]{const auto status=attempt->apply_annotation_to_member(7,contextual_default);
            if (status==S::OutOfResources) throw std::bad_alloc();
            check(status==S::Ok);});
        if (failed) {bc::TypeHandle retry;check(attempt->build(retry)==S::Ok && retry->same_resolved_type(*before_apply));
            check(attempt->apply_annotation_to_member(7,contextual_default)==S::Ok);}
        bc::TypeHandle done;check(attempt->build(done)==S::Ok);bc::MemberRef mref;check(done->get_member(mref,7)==S::Ok);
        std::size_t total=0;check(mref->get_annotation_count(total)==S::Ok && total==1);return failed;
    });
    std::cout<<"contextual query allocation sites="<<contextual_query_sites<<" apply sites="<<contextual_apply_sites<<'\n';

    // Fail every allocation, including failures after semantic lowering but
    // before occurrence publication. A retry yields exactly one occurrence.
    const AnnotationLexicalValues args{{"value","TRUE"}};
    const auto allocations=sweep([&](std::size_t index){
        auto attempt=record(p);const auto before=attempt->build();
        const bool failed=fail_at(index,[&]{apply_builtin_lexical_annotation(*attempt,Site::StructMember,0,"key",args,limits);});
        if (failed) {
            check(attempt->same_resolved_type(before));
            check(attempt->builtin_occurrences(Site::StructMember,0).empty());
            apply_builtin_lexical_annotation(*attempt,Site::StructMember,0,"key",args,limits);
        }
        const auto after=attempt->build();auto m=after.get_member(7).value();
        check(m.builtin_occurrences().size()==1 && std::get<StructMember>(m.get_descriptor().definition).key);
        return failed;
    });
    std::cout<<"builtin occurrence allocation sites="<<allocations<<"\n";
    // Resource limit failure after semantic lowering is also transactional.
    auto limited=limits;limited.metadata_items=4;
    TypeBuilderCore tiny(limited);tiny.define_type(StructSpec{"Tiny",AggregateExt::Final,{}, {}});
    const auto before=tiny.build();
    // Force metadata quota exhaustion with repeated zero-argument annotation applications.
    std::size_t successful=0;
    for (;;) {
        const auto prior=tiny.build();
        try {apply_builtin_lexical_annotation(tiny,Site::Type,0,"nested",{},limits);++successful;}
        catch (const std::length_error&) {check(tiny.same_resolved_type(prior));break;}
        check(successful<=4);
    }
    check(successful>0 && tiny.builtin_occurrences().size()==successful && !before.get_descriptor().name().empty());
}
