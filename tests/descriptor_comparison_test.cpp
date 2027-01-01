// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/DescriptorComparison.hpp>
#include <dds/xtypes/detail/TypeBuilderCore.hpp>
#include <dds/xtypes/detail/BuiltinApplication.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
namespace {void check(bool ok){if(!ok) std::abort();}}
int main() {
    const ArenaLimits limits{{32,128},10000};using C=DescriptorComparisonResult;
    const auto i=TypeBuilderFactoryCore::get_primitive_type(Kind::Int32,limits),j=TypeBuilderFactoryCore::get_primitive_type(Kind::Int32,limits);
    const auto f=TypeBuilderFactoryCore::get_primitive_type(Kind::Float32,limits);
    check(DescriptorComparison().types(i,j)==C::EqualSubset);
    check(DescriptorComparison().types(i,f)==C::NotEqual);
    const auto a=TypeBuilderFactoryCore::create_sequence_type(i,3,limits),b=TypeBuilderFactoryCore::create_sequence_type(j,3,limits);
    check(DescriptorComparison().types(a,b)==C::EqualSubset);
    check(DescriptorComparison().types(a,TypeBuilderFactoryCore::create_sequence_type(j,4,limits))==C::NotEqual);
    auto x=TypeDescriptorProperties::from(TypeView(a).get_descriptor()),y=TypeDescriptorProperties::from(TypeView(b).get_descriptor());
    check(DescriptorComparison().descriptors(x,y)==C::EqualSubset);
    MemberDescriptorProperties m,n;m.name=n.name="field";m.type.type=i;n.type.implicit=Kind::Int32;
    check(DescriptorComparison().members(m,n)==C::EqualSubset);n.type.implicit=Kind::Float32;
    check(DescriptorComparison().members(m,n)==C::NotEqual);
    auto recursive=[&](std::string member){TypeArenaBuilder arena(limits);auto root=arena.reserve_node(),seq=arena.reserve_node();
        arena.define_node(root,StructSpec{"Node",AggregateExt::Final,{},{{1,std::move(member),seq}}});
        arena.define_node(seq,SequenceSpec{root,0});return TypeRef(arena.freeze(),root);};
    check(DescriptorComparison().types(recursive("next"),recursive("next"))==C::EqualSubset);
    check(DescriptorComparison().types(recursive("next"),recursive("other"))==C::NotEqual);
    TypeBuilderCore t(limits);t.define_type(PrimitiveSpec{Kind::Int32});
    auto decl=std::make_shared<const AnnotationDeclaration>(i.arena(),"Tag",std::vector<AnnotationParameter>{{"value",i.node(),AnnotationValue{std::int64_t{10}}}});
    t.apply_annotation(decl);auto v=t.build().model_type();
    auto copied=TypeBuilderFactoryCore::create_type_copy(v,limits)->build().model_type();
    check(DescriptorComparison().types(v,v)==C::EqualSubset);
    check(DescriptorComparison().types(v,copied)==C::Unavailable);
    check(DescriptorComparison().types(v,i)==C::NotEqual);
    using E=EqualityDecision;
    // DEF-09: observable mismatches dominate missing annotation provenance.
    const auto aggregate=[&](AggregateExt ext,bool nested,unsigned flags,bool union_type=false) {
        TypeArenaBuilder arena(limits);const auto scalar=arena.reserve_node(),root=arena.reserve_node();
        arena.define_node(scalar,PrimitiveSpec{Kind::Int32});
        if (union_type) {
            UnionBranch branch{7,"field",scalar,{{std::int64_t{1}},false}};
            branch.external=bool(flags&1u);branch.must_understand=bool(flags&2u);
            branch.try_construct=(flags&4u)?TryConstruct::UseDefault:TryConstruct::Discard;
            UnionSpec spec{"Same",ext,scalar,{branch}};spec.nested=nested;
            arena.define_node(root,std::move(spec));
        } else {
            StructMember member{7,"field",scalar};member.key=bool(flags&1u);member.optional=bool(flags&2u);
            member.must_understand=member.key || bool(flags&4u);member.external=bool(flags&8u);
            member.try_construct=(flags&16u)?TryConstruct::UseDefault:TryConstruct::Discard;
            StructSpec spec{"Same",ext,{}, {member}};spec.nested=nested;
            arena.define_node(root,std::move(spec));
        }
        return TypeRef(arena.freeze(),root);
    };
    for (bool is_union:{false,true}) {
        const auto plain=aggregate(AggregateExt::Mutable,false,0,is_union);
        const auto mismatch=[&](const TypeRef& other) {
            check(DescriptorComparison().type_equality(plain,other)==E::NotEqual);
            check(DescriptorComparison().type_equality(other,plain)==E::NotEqual);
            check(DescriptorComparison().member_equality(*TypeView(plain).get_member(7),*TypeView(other).get_member(7))==E::NotEqual);
        };
        mismatch(aggregate(AggregateExt::Final,false,0,is_union));
        mismatch(aggregate(AggregateExt::Mutable,true,0,is_union));
        for(unsigned flag=1;flag<=(is_union?4u:16u);flag*=2)
            if (!is_union || flag!=2u) mismatch(aggregate(AggregateExt::Mutable,false,flag,is_union));
        if (!is_union) check(DescriptorComparison().type_equality(aggregate(AggregateExt::Mutable,false,4),aggregate(AggregateExt::Mutable,false,5))==E::NotEqual);
    }
    check(DescriptorComparison().type_equality(i,j)==E::Equal);
    check(DescriptorComparison().type_equality(i,f)==E::NotEqual);
    check(DescriptorComparison().type_equality(a,b)==E::Equal);
    const auto array_a=TypeBuilderFactoryCore::create_array_type(i,{2,3},limits),array_b=TypeBuilderFactoryCore::create_array_type(j,{2,3},limits);
    check(DescriptorComparison().type_equality(array_a,array_b)==E::Equal);
    check(DescriptorComparison().type_equality(array_a,TypeBuilderFactoryCore::create_array_type(j,{3,2},limits))==E::NotEqual);
    const auto map_a=TypeBuilderFactoryCore::create_map_type(i,f,5,limits),map_b=TypeBuilderFactoryCore::create_map_type(j,f,5,limits);
    check(DescriptorComparison().type_equality(map_a,map_b)==E::Equal);
    check(DescriptorComparison().type_equality(map_a,TypeBuilderFactoryCore::create_map_type(j,j,5,limits))==E::NotEqual);
    const auto nondefault_sequence=[&] {
        TypeArenaBuilder arena(limits);const auto element=arena.reserve_node(),seq=arena.reserve_node();
        arena.define_node(element,PrimitiveSpec{Kind::Int32});arena.define_node(seq,SequenceSpec{element,3,{TryConstruct::Trim,false}});
        return TypeRef(arena.freeze(),seq);
    };
    check(DescriptorComparison().type_equality(nondefault_sequence(),nondefault_sequence())==E::Unavailable);
    check(DescriptorComparison().type_equality(a,nondefault_sequence())==E::Unavailable);
    check(DescriptorComparison().type_equality(v,copied)==E::Unavailable);
    check(same_binding_schema(v,copied) && !same_binding_schema(v,i));
    check(DescriptorComparison().type_equality(v,v)==E::Equal);
    // §7.5.2.3.2: a known annotation descriptor is its type plus the
    // exact string map, not its resolved value or sidecar pointer identity.
    auto known_decl=std::make_shared<const AnnotationDeclaration>(i.arena(),"KnownTag",
        std::vector<AnnotationParameter>{{"value",i.node(),AnnotationValue{std::int64_t{10}},17}});
    AnnotationStringDescriptor hex(known_decl),decimal(known_decl),omitted(known_decl);
    hex.set_value("value","0xA");decimal.set_value("value","10");
    const auto applied=[&](const AnnotationStringDescriptor& annotation,bool on_member=false,bool unknown=false) {
        TypeBuilderCore builder(limits);
        auto scalar=builder.import_type(i);
        builder.define_type(StructSpec{"Annotated",AggregateExt::Final,{},{{7,"field",builder.local_id(scalar)}}},{scalar});
        if (on_member) builder.apply_annotation_to_member(AnnotationSiteKind::StructMember,0,annotation.resolve_application());
        else if (unknown) builder.apply_annotation(annotation.type());
        else builder.apply_annotation(annotation.resolve_application());
        return builder.build();
    };
    for (const bool on_member:{false,true}) {
        const auto left=applied(hex,on_member),right=applied(hex,on_member),different=applied(decimal,on_member),absent=applied(omitted,on_member);
        const auto reimport=TypeBuilderFactoryCore::create_type_copy(left.model_type(),limits)->build();
        check(!left.model_type().same_node(right.model_type()));
        check(DescriptorComparison().type_equality(left.model_type(),right.model_type())==E::Equal);
        check(DescriptorComparison().type_equality(left.model_type(),reimport.model_type())==E::Equal);
        check(DescriptorComparison().type_equality(right.model_type(),different.model_type())==E::NotEqual);
        check(DescriptorComparison().type_equality(different.model_type(),absent.model_type())==E::NotEqual);
        check(DescriptorComparison().member_equality(*left.get_member(7),*right.get_member(7))==E::Equal);
        check(DescriptorComparison().member_equality(*left.get_member(7),*different.get_member(7))==E::NotEqual);
    }
    // Audit accepted catalog forms against independent schema projections.
    for (const auto& entry:builtin_catalog) {
        switch (entry.form) {
        case BuiltinParameterForm::Empty:case BuiltinParameterForm::Boolean:
        case BuiltinParameterForm::String:case BuiltinParameterForm::UInt16:
        case BuiltinParameterForm::UInt32:case BuiltinParameterForm::Topic:
        case BuiltinParameterForm::RepresentationBits:
        case BuiltinParameterForm::AutoId:case BuiltinParameterForm::Extensibility:
        case BuiltinParameterForm::TryConstruct:case BuiltinParameterForm::Verbatim: {
            const AnnotationStringDescriptor l(make_builtin_declaration(entry.name,limits)),r(make_builtin_declaration(entry.name,limits));
            check(DescriptorComparison().annotation_equality(l,r)==E::Equal);break;
        }
        default:break;
        }
    }
    // A catalog name is not enough: check the entire schema, including the
    // canonical parameter default, enum value domain and source sidecars.
    const auto autoid=make_builtin_declaration("autoid",limits);
    const AnnotationStringDescriptor canonical_autoid(autoid);
    const auto altered_autoid=[&](bool change_default,bool annotate_enum) {
        TypeArenaBuilder arena(limits);const auto domain=arena.reserve_node(),root=arena.reserve_node();
        arena.define_node(domain,EnumSpec{"autoid::AutoidKind",32,Extensibility::Appendable,{{"SEQUENTIAL",0},{"HASH",1}}});
        arena.define_node(root,AnnotationSpec{"autoid",{{"value",domain,AnnotationValue{std::int64_t{change_default?0:1}},0}}});
        const auto frozen=arena.freeze();TypeRef ref(frozen,root);
        if (annotate_enum) {
            BuiltinTextBuilder text;text.add_verbatim("changed");BuiltinSiteBuilder details(frozen);
            details.add_text({domain,AnnotationSiteKind::Type,0},text.freeze());
            ref=TypeRef(frozen,root,std::make_shared<const DeclarationMetadata>(frozen,DeclarationMetadataParts{{},{},{},{},details.freeze()}));
        }
        AnnotationStringDescriptor result;result.set_type_ref(ref);return result;
    };
    const auto altered=altered_autoid(true,false),modified=altered_autoid(false,true);
    check(DescriptorComparison().annotation_equality(canonical_autoid,altered)==E::NotEqual);
    check(DescriptorComparison().annotation_equality(altered,altered_autoid(true,false))==E::Equal);
    check(DescriptorComparison().annotation_equality(canonical_autoid,modified)==E::Unavailable);
    check(DescriptorComparison().annotation_equality(modified,altered_autoid(false,true))==E::Unavailable);
    auto explicit_autoid=canonical_autoid;explicit_autoid.set_value("value","HASH");
    check(DescriptorComparison().annotation_equality(canonical_autoid,explicit_autoid)==E::NotEqual);
    bool schema_budget=false;try {(void)DescriptorComparison(32).annotation_equality(canonical_autoid,
        AnnotationStringDescriptor(make_builtin_declaration("autoid",limits)));}catch(const std::length_error&){schema_budget=true;}
    check(schema_budget);
    // Native fixtures isolate order and retained-projection behavior from
    // semantic lowering (which is exercised by binding_mapping_test).
    for (const bool member_site:{false,true}) {
        const auto root=applied(hex,member_site).model_type();
        const AnnotationSite site{root.node(),member_site?AnnotationSiteKind::StructMember:AnnotationSiteKind::Type,0};
        const auto& original=root.custom_annotations(site).at(0);
        const auto mixed=[&](AnnotationOrder custom_order,AnnotationOrder builtin_order,
                std::optional<AnnotationLexicalValues> lexical=AnnotationLexicalValues{},std::string name="nested",bool custom=true) {
            AnnotationAttachmentBuilder attachments(root.arena());
            if (custom) {
                auto descriptor=AnnotationStringDescriptor::restore(original.declaration,*original.lexical);
                attachments.add_lexical(site,descriptor.resolve_application(),custom_order);
            }
            BuiltinSiteBuilder builtins(root.arena());
            builtins.add_occurrence(site,std::make_shared<const BuiltinOccurrence>(std::move(name),std::move(lexical),builtin_order));
            auto meta=std::make_shared<const DeclarationMetadata>(root.arena(),DeclarationMetadataParts{attachments.freeze(),{},{},{},builtins.freeze()});
            return TypeRef(root.arena(),root.node(),std::move(meta));
        };
        const auto first=mixed(0,1),gapped=mixed(10,20),reverse=mixed(2,1);
        check(DescriptorComparison().type_equality(first,gapped)==E::Equal);
        check(DescriptorComparison().type_equality(first,reverse)==E::NotEqual);
        check(DescriptorComparison().type_equality(reverse,first)==E::NotEqual);
        check(DescriptorComparison().type_equality(first,mixed({},1))==E::Unavailable);
        check(DescriptorComparison().type_equality(mixed({},{}),mixed({},{}))==E::Unavailable);
        check(DescriptorComparison().type_equality(first,mixed(0,1,std::nullopt))==E::Unavailable);
        const AnnotationLexicalValues large{{"value",std::string(257,'a')}};
        check(DescriptorComparison().type_equality(mixed(0,1,large,"unit"),mixed(0,1,large,"unit"))==E::Unavailable);
        check(DescriptorComparison().type_equality(mixed(0,1,AnnotationLexicalValues{},"default"),mixed(0,1,AnnotationLexicalValues{},"default"))==E::Unavailable);
        check(DescriptorComparison().type_equality(mixed(0,1,AnnotationLexicalValues{},"autoid"),mixed(0,1,AnnotationLexicalValues{},"autoid"))==E::Equal);
        check(DescriptorComparison().type_equality(first,mixed(0,1,AnnotationLexicalValues{{"value","TRUE"}}))==E::NotEqual);
        check(DescriptorComparison().type_equality(mixed({},0,AnnotationLexicalValues{},"nested",false),mixed({},1,AnnotationLexicalValues{},"nested",false))==E::Equal);
        check(DescriptorComparison().member_equality(*TypeView(first).get_member(7),*TypeView(gapped).get_member(7))==E::Equal);
        check(DescriptorComparison().member_equality(*TypeView(first).get_member(7),*TypeView(reverse).get_member(7))==E::NotEqual);
    }
    // Direct text/usage annotations must explain the actual semantic sidecars.
    // The native subset comparison is not promoted by this evidence.
    using TextSite=AnnotationSiteKind;
    const ArenaLimits text_limits{{128,512},3000000};
    const auto with_unit=[&](TextSite site,std::string unit,bool native_only=false) {
        TypeBuilderCore owner(text_limits);const auto scalar=owner.import_type(i);
        if (site==TextSite::Type) owner.define_type(AliasSpec{"Quantity",owner.local_id(scalar)},{scalar});
        else if (site==TextSite::StructMember) owner.define_type(StructSpec{"Quantity",AggregateExt::Appendable,{},
            {{7,"value",owner.local_id(scalar)}}},{scalar});
        else owner.define_type(UnionSpec{"Quantity",AggregateExt::Appendable,owner.local_id(scalar),
            {{7,"value",owner.local_id(scalar),{{std::int64_t{1}}}}}},{scalar,scalar});
        if (native_only) {BuiltinTextBuilder text;text.set_unit(unit);owner.set_builtin_text(site,0,text.freeze());}
        else {
            apply_builtin_lexical_annotation(owner,site,0,"unit",{{"value",std::move(unit)}},text_limits);
            apply_builtin_lexical_annotation(owner,site,0,"verbatim",{{"text","retained"}},text_limits);
        }
        return owner.build().model_type();
    };
    for (const auto site:{TextSite::Type,TextSite::StructMember,TextSite::UnionBranch}) {
        const auto left=with_unit(site,"m/s"),right=with_unit(site,"m/s"),other=with_unit(site,"km/h");
        const auto cloned=TypeBuilderFactoryCore::create_type_copy(left,text_limits)->build().model_type();
        check(DescriptorComparison().type_equality(left,right)==E::Equal);
        check(DescriptorComparison().type_equality(left,cloned)==E::Equal);
        check(DescriptorComparison().type_equality(left,other)==E::NotEqual);
        check(DescriptorComparison().types(left,right)==C::Unavailable);
        check(DescriptorComparison().type_equality(with_unit(site,"m/s",true),with_unit(site,"m/s",true))==E::Unavailable);
        auto stale=TypeBuilderFactoryCore::create_type_copy(left,text_limits);
        BuiltinTextBuilder wrong;wrong.set_unit("km/h");wrong.add_verbatim("retained");
        stale->set_builtin_text(site,0,wrong.freeze());const auto stale_view=stale->build().model_type();
        check(DescriptorComparison().type_equality(left,stale_view)==E::Unavailable);
        if (site!=TextSite::Type) {
            check(DescriptorComparison().member_equality(*TypeView(left).get_member(7),*TypeView(right).get_member(7))==E::Equal);
            check(DescriptorComparison().member_equality(*TypeView(left).get_member(7),*TypeView(stale_view).get_member(7))==E::Unavailable);
        }
        auto duplicate=TypeBuilderFactoryCore::create_type_copy(left,text_limits);
        apply_builtin_lexical_annotation(*duplicate,site,0,"unit",{{"value","m/s"}},text_limits);
        const auto repeated=duplicate->build().model_type();
        check(DescriptorComparison().type_equality(repeated,TypeBuilderFactoryCore::create_type_copy(repeated,text_limits)->build().model_type())==E::Unavailable);
        bool limited=false;try {(void)DescriptorComparison(128).type_equality(left,right);}catch(const std::length_error&){limited=true;}
        check(limited);
    }
    const auto with_usage=[&](AnnotationLexicalValues topic,std::string mask,bool native_only=false) {
        TypeBuilderCore owner(text_limits);owner.define_type(StructSpec{"TopicRecord",AggregateExt::Appendable,{},{},true});
        if (native_only) owner.set_usage({TopicAnnotation{"","*"},{all_representations,5u}});
        else {
            apply_builtin_lexical_annotation(owner,TextSite::Type,0,"topic",topic,text_limits);
            apply_builtin_lexical_annotation(owner,TextSite::Type,0,"data_representation",{{"allowed_kinds",std::move(mask)}},text_limits);
        }
        return owner.build().model_type();
    };
    const auto usage_left=with_usage({},"5"),usage_right=with_usage({},"5");
    check(DescriptorComparison().type_equality(usage_left,usage_right)==E::Equal);
    check(DescriptorComparison().type_equality(usage_left,TypeBuilderFactoryCore::create_type_copy(usage_left,text_limits)->build().model_type())==E::Equal);
    check(DescriptorComparison().type_equality(usage_left,with_usage({{"name",""}},"5"))==E::NotEqual); // explicit map differs
    check(DescriptorComparison().type_equality(usage_left,with_usage({},"0x5"))==E::NotEqual);
    check(DescriptorComparison().type_equality(usage_left,with_usage({},"4"))==E::NotEqual);
    check(DescriptorComparison().type_equality(with_usage({{"platform","DDS"}},"XCDR2"),with_usage({{"platform","DDS"}},"XCDR2"))==E::Equal);
    check(DescriptorComparison().type_equality(with_usage({},"0"),with_usage({},"0"))==E::Equal);
    check(DescriptorComparison().type_equality(with_usage({},"0x80000000"),with_usage({},"0x80000000"))==E::Equal);
    check(DescriptorComparison().type_equality(with_usage({},"5",true),with_usage({},"5",true))==E::Unavailable);
    for (const auto& edited_usage:{TypeUsageMetadata{TopicAnnotation{"stale","*"},{all_representations,5u}},
            TypeUsageMetadata{TopicAnnotation{"","*"},{all_representations,4u}},
            TypeUsageMetadata{TopicAnnotation{"","*"},{1u,5u}},TypeUsageMetadata{}}) {
        auto edited=TypeBuilderFactoryCore::create_type_copy(usage_left,text_limits);edited->set_usage(edited_usage);
        check(DescriptorComparison().type_equality(usage_left,edited->build().model_type())==E::Unavailable);
    }
    // A retained occurrence without a direct usage sidecar is not evidence.
    auto forged=TypeBuilderFactoryCore::create_type_copy(with_usage({},"5",true),text_limits);
    forged->set_usage({});
    forged->apply_builtin_occurrence(TextSite::Type,0,std::make_shared<const BuiltinOccurrence>("topic",AnnotationLexicalValues{}),[]{});
    const auto forged_root=forged->build().model_type();
    check(DescriptorComparison().type_equality(forged_root,TypeBuilderFactoryCore::create_type_copy(forged_root,text_limits)->build().model_type())==E::Unavailable);
    const auto unknown=applied(omitted,false,true),known_omitted=applied(omitted);
    check(DescriptorComparison().type_equality(unknown.model_type(),known_omitted.model_type())==E::Unavailable);
    auto unknown_id=std::make_shared<const AnnotationDeclaration>(i.arena(),"KnownTag",
        std::vector<AnnotationParameter>{{"value",i.node(),AnnotationValue{std::int64_t{10}}}});
    AnnotationStringDescriptor missing_id(unknown_id);missing_id.set_value("value","0xA");
    const auto unknown_left=applied(missing_id),unknown_right=applied(missing_id);
    check(DescriptorComparison().type_equality(unknown_left.model_type(),unknown_right.model_type())==E::Unavailable);
    // Lower-layer lexical attachments may refer to a legacy declaration,
    // even if both snapshots share the very same adapter.
    AnnotationAttachmentBuilder legacy(i.arena());
    legacy.add_lexical({i.node(),AnnotationSiteKind::Type,0},hex.resolve_application());
    auto legacy_custom=legacy.freeze();
    const auto legacy_ref=[&]{return TypeRef(i.arena(),i.node(),std::make_shared<const DeclarationMetadata>(i.arena(),
        DeclarationMetadataParts{legacy_custom,{},{},{},{}}));};
    check(DescriptorComparison().type_equality(legacy_ref(),legacy_ref())==E::Unavailable);

    auto structure=[&](const char* name,const char* sibling){
        TypeArenaBuilder arena(limits);auto root=arena.reserve_node(),field=arena.reserve_node();
        arena.define_node(field,PrimitiveSpec{Kind::Int32});
        arena.define_node(root,StructSpec{name,AggregateExt::Final,{},{{1,"field",field},{2,sibling,field}}});
        return TypeView(TypeRef(arena.freeze(),root));
    };
    const auto s1=structure("Owner","second"),s2=structure("Other","second"),s3=structure("Owner","changed"),s4=structure("Owner","second");
    const auto m1=*s1.get_member(1),m2=*s2.get_member(1),m3=*s3.get_member(1),m4=*s4.get_member(1);
    check(DescriptorComparison().member_views(m1,m2)==C::EqualSubset);
    check(DescriptorComparison().member_equality(m1,m2)==E::NotEqual);
    check(DescriptorComparison().member_equality(m1,m3)==E::NotEqual);
    check(DescriptorComparison().member_equality(m1,m4)==E::Equal);
    check(DescriptorComparison().member_equality(m1,*s1.get_member(2))==E::NotEqual);
    check(DescriptorComparison().type_equality(s1.model_type(),s4.model_type())==E::Equal);
    check(DescriptorComparison().type_equality(recursive("next"),recursive("next"))==E::Equal);
    auto enum_type=[&](std::int32_t value,std::uint32_t bound,bool default_second) {
        TypeBuilderCore builder(limits);builder.define_type(EnumSpec{"E",bound,Extensibility::Final,{{"A",0},{"B",value,default_second}}});return builder.build();
    };
    const auto e1=enum_type(1,32,false),e2=enum_type(2,32,false),e3=enum_type(1,8,false),e4=enum_type(1,32,true),e5=enum_type(1,32,false);
    check(DescriptorComparison().type_equality(e1.model_type(),e2.model_type())==E::NotEqual);
    check(DescriptorComparison().type_equality(e1.model_type(),e3.model_type())==E::NotEqual);
    check(DescriptorComparison().type_equality(e1.model_type(),e4.model_type())==E::NotEqual);
    check(DescriptorComparison().type_equality(e1.model_type(),e5.model_type())==E::Unavailable);
    check(DescriptorComparison().member_equality(*e1.get_member_by_index(1),*e2.get_member_by_index(1))==E::NotEqual);
    auto mask_type=[&](std::uint32_t position) {TypeBuilderCore builder(limits);builder.define_type(BitmaskSpec{"Mask",8,Extensibility::Final,{{"A",position}}});return builder.build();};
    const auto bm1=mask_type(0),bm2=mask_type(1),bm3=mask_type(0);
    check(DescriptorComparison().type_equality(bm1.model_type(),bm2.model_type())==E::NotEqual);
    check(DescriptorComparison().type_equality(bm1.model_type(),bm3.model_type())==E::Unavailable);
    check(DescriptorComparison().member_equality(*bm1.get_member_by_index(0),*bm2.get_member_by_index(0))==E::NotEqual);
    // Independent ordinary enumerations: default facts need no synthetic
    // annotation; explicit values, bounds and default markers need evidence.
    using ES=AnnotationSiteKind;
    const auto plain_enum=[&](bool explicit_zero=false) {
        TypeBuilderCore owner(limits);owner.define_type(EnumSpec{"Plain",32,Extensibility::Appendable,{{"Zero",0},{"One",1}}});
        if (explicit_zero) apply_builtin_lexical_annotation(owner,ES::EnumLiteral,0,"value",{{"value","0"}},limits);
        return owner.build();
    };
    const auto pe1=plain_enum(),pe2=plain_enum(),pe3=plain_enum(true);
    check(DescriptorComparison().type_equality(pe1.model_type(),pe2.model_type())==E::Equal);
    check(DescriptorComparison().member_equality(*pe1.get_member_by_index(0),*pe2.get_member_by_index(0))==E::Equal);
    check(DescriptorComparison().type_equality(pe1.model_type(),pe3.model_type())==E::NotEqual);
    check(DescriptorComparison().member_equality(*pe1.get_member_by_index(0),*pe3.get_member_by_index(0))==E::NotEqual);
    const auto explicit_enum=[&](std::string value,bool retain=true,bool first_default=false) {
        TypeBuilderCore owner(limits);owner.define_type(EnumSpec{"Numbers",32,Extensibility::Appendable,{{"A",0},{"B",1}}});
        if (retain) {
            apply_builtin_lexical_annotation(owner,ES::Type,0,"bit_bound",{{"value","8"}},limits);
            apply_builtin_lexical_annotation(owner,ES::EnumLiteral,1,"value",{{"value",std::move(value)}},limits);
            apply_builtin_lexical_annotation(owner,ES::EnumLiteral,first_default?0:1,"default_literal",{},limits);
        } else {owner.set_bound(8);owner.set_enum_value(1,-3);owner.set_default_literal(1);}
        return owner.build();
    };
    const auto ee1=explicit_enum("-3"),ee2=explicit_enum("-3"),ee3=explicit_enum("-0x3"),ee4=explicit_enum("-3",false),ee5=explicit_enum("-3",true,true);
    check(DescriptorComparison().type_equality(ee1.model_type(),ee2.model_type())==E::Equal);
    check(DescriptorComparison().member_equality(*ee1.get_member_by_index(1),*ee2.get_member_by_index(1))==E::Equal);
    check(DescriptorComparison().type_equality(ee1.model_type(),ee3.model_type())==E::NotEqual);
    check(DescriptorComparison().type_equality(ee1.model_type(),ee4.model_type())==E::Unavailable);
    check(DescriptorComparison().type_equality(ee4.model_type(),explicit_enum("-3",false).model_type())==E::Unavailable);
    check(DescriptorComparison().type_equality(ee1.model_type(),ee5.model_type())==E::NotEqual);
    const auto copied_enum=TypeBuilderFactoryCore::create_type_copy(ee1.model_type(),limits)->build();
    check(DescriptorComparison().type_equality(ee1.model_type(),copied_enum.model_type())==E::Equal);
    const auto masked=[&](bool retain=true,bool alternate=false) {
        TypeBuilderCore owner(limits);owner.define_type(BitmaskSpec{"Flags",8,Extensibility::Appendable,{{"Ready",0},{"Busy",1}}});
        if (retain) apply_builtin_lexical_annotation(owner,ES::BitFlag,1,"position",{{"value",alternate?"0x7":"7"}},limits);
        else owner.set_bit_position(1,7);
        return owner.build();
    };
    const auto bits1=masked(),bits2=masked(),bits3=masked(true,true),bits4=masked(false);
    check(DescriptorComparison().type_equality(bits1.model_type(),bits2.model_type())==E::Equal);
    check(DescriptorComparison().member_equality(*bits1.get_member_by_index(1),*bits2.get_member_by_index(1))==E::Equal);
    check(DescriptorComparison().type_equality(bits1.model_type(),bits3.model_type())==E::NotEqual);
    check(DescriptorComparison().type_equality(bits1.model_type(),bits4.model_type())==E::Unavailable);
    const auto plain_mask=[&](std::uint32_t bound) {TypeBuilderCore owner(limits);owner.define_type(BitmaskSpec{"PlainMask",bound,Extensibility::Appendable,{{"A",0},{"B",1}}});return owner.build();};
    check(DescriptorComparison().type_equality(plain_mask(8).model_type(),plain_mask(8).model_type())==E::Equal);
    check(DescriptorComparison().type_equality(plain_mask(8).model_type(),plain_mask(16).model_type())==E::NotEqual);
    // A raw sidecar with a contradictory or missing literal is not evidence.
    const auto forged_enum=[&](std::optional<AnnotationLexicalValues> value) {
        const auto ref=ee4.model_type();BuiltinSiteBuilder sidecar(ref.arena());
        sidecar.add_occurrence({ref.node(),ES::Type,0},std::make_shared<const BuiltinOccurrence>("bit_bound",AnnotationLexicalValues{{"value","8"}}));
        sidecar.add_occurrence({ref.node(),ES::EnumLiteral,1},std::make_shared<const BuiltinOccurrence>("value",std::move(value)));
        sidecar.add_occurrence({ref.node(),ES::EnumLiteral,1},std::make_shared<const BuiltinOccurrence>("default_literal",AnnotationLexicalValues{}));
        return TypeRef(ref.arena(),ref.node(),std::make_shared<const DeclarationMetadata>(ref.arena(),DeclarationMetadataParts{{},{},{},{},sidecar.freeze()}));
    };
    const auto invalid_enum=forged_enum(AnnotationLexicalValues{{"value","7"}});
    check(DescriptorComparison().type_equality(invalid_enum,forged_enum(AnnotationLexicalValues{{"value","7"}}))==E::Unavailable);
    check(DescriptorComparison().type_equality(forged_enum(std::nullopt),forged_enum(std::nullopt))==E::Unavailable);
    const auto ignore_enum=[&](std::optional<bool> argument,bool retained=true) {
        TypeBuilderCore owner(limits);owner.define_type(EnumSpec{"Ignore",32,Extensibility::Appendable,{{"A",0}}});
        if (retained) {
            AnnotationLexicalValues map;if (argument) map.emplace("value",*argument?"TRUE":"FALSE");
            apply_builtin_lexical_annotation(owner,ES::Type,0,"ignore_literal_names",map,limits);
        } else owner.set_enum_setting(AnnotationSetting<bool>::bare());
        return owner.build();
    };
    const auto ignore1=ignore_enum({}),ignore2=ignore_enum({}),ignore3=ignore_enum(true),ignore4=ignore_enum(false),ignore5=ignore_enum({},false);
    check(DescriptorComparison().type_equality(ignore1.model_type(),ignore2.model_type())==E::Equal);
    check(DescriptorComparison().type_equality(ignore1.model_type(),ignore3.model_type())==E::NotEqual);
    check(DescriptorComparison().type_equality(ignore3.model_type(),ignore4.model_type())==E::NotEqual);
    check(DescriptorComparison().type_equality(ignore1.model_type(),ignore5.model_type())==E::Unavailable);
    // The final enumerator may reach Int32 max and the final flag may reach
    // bit 63. The progression uses wide arithmetic, never signed overflow.
    const auto wide_enum=[&] {
        TypeBuilderCore owner(limits);owner.define_type(EnumSpec{"Wide",32,Extensibility::Appendable,{{"First",0},{"Last",1}}});
        apply_builtin_lexical_annotation(owner,ES::EnumLiteral,1,"value",{{"value","2147483647"}},limits);
        return owner.build().model_type();
    };
    check(DescriptorComparison().type_equality(wide_enum(),wide_enum())==E::Equal);
    const auto wide_mask=[&] {
        TypeBuilderCore owner(limits);owner.define_type(BitmaskSpec{"WideMask",64,Extensibility::Appendable,{{"Last",0}}});
        apply_builtin_lexical_annotation(owner,ES::BitFlag,0,"position",{{"value","63"}},limits);
        return owner.build().model_type();
    };
    check(DescriptorComparison().type_equality(wide_mask(),wide_mask())==E::Equal);
    bool exhausted=false;try {(void)DescriptorComparison(3).type_equality(ee1.model_type(),ee2.model_type());}catch(const std::length_error&){exhausted=true;}
    check(exhausted);
    // Arena-wide ownership must not make unrelated declarations unequal.
    TypeArenaBuilder scoped(limits);
    const auto field=scoped.reserve_node(),record=scoped.reserve_node(),orphan=scoped.reserve_node(),
        alias=scoped.reserve_node(),seq=scoped.reserve_node(),map=scoped.reserve_node(),choice=scoped.reserve_node();
    scoped.define_node(field,PrimitiveSpec{Kind::Int32});
    scoped.define_node(record,StructSpec{"Record",AggregateExt::Final,{},{{7,"field",field}}});
    scoped.define_node(orphan,StructSpec{"Orphan",AggregateExt::Final,{},{{8,"extra",field}}});
    scoped.define_node(alias,AliasSpec{"Alias",field});
    scoped.define_node(seq,SequenceSpec{field,3});
    scoped.define_node(map,MapSpec{field,field,3});
    scoped.define_node(choice,UnionSpec{"Choice",AggregateExt::Final,field,{{1,"one",field,{{std::int64_t{1}}}}}});
    const auto arena=scoped.freeze();
    auto tag=std::make_shared<const AnnotationDeclaration>(arena,"Tag",std::vector<AnnotationParameter>{{"value",field}});
    using Site=AnnotationSiteKind;
    AnnotationAttachmentBuilder unrelated_custom(arena);
    unrelated_custom.add_custom({orphan,Site::Type},tag);
    MemberDefaultBuilder unrelated_default(arena);unrelated_default.add({orphan,0},std::int64_t{12});
    BuiltinTextBuilder text;text.set_unit("m");BuiltinSiteBuilder unrelated_text(arena);
    unrelated_text.add_text({orphan,Site::StructMember,0},text.freeze());
    TypeUsageBuilder unrelated_usage(arena);unrelated_usage.add(orphan,{{},{all_representations,5u}});
    auto metadata=std::make_shared<const DeclarationMetadata>(arena,DeclarationMetadataParts{
        unrelated_custom.freeze(),unrelated_default.freeze(),{},unrelated_usage.freeze(),unrelated_text.freeze()});
    const TypeRef plain_field(arena,field),scoped_field(arena,field,metadata),plain_record(arena,record),scoped_record(arena,record,metadata);
    check(DescriptorComparison().type_equality(plain_field,scoped_field)==E::Equal);
    check(DescriptorComparison().type_equality(scoped_field,i)==E::Equal);
    check(DescriptorComparison().type_equality(plain_record,scoped_record)==E::Equal);
    check(DescriptorComparison().member_equality(*TypeView(plain_record).get_member(7),*TypeView(scoped_record).get_member(7))==E::Equal);
    m.type={scoped_field,{}};n.type={{},Kind::Int32};
    check(DescriptorComparison().member_descriptor_equality(m,n)==E::Equal);
    AnnotationAttachmentBuilder local_custom(arena);local_custom.add_custom({field,Site::Type},tag);
    const auto local=std::make_shared<const DeclarationMetadata>(arena,DeclarationMetadataParts{local_custom.freeze(),{},{},{},{}});
    m.type={TypeRef(arena,field,local),{}};
    check(DescriptorComparison().member_descriptor_equality(m,n)==E::NotEqual);
    check(DescriptorComparison().type_equality(TypeRef(arena,record,local),plain_record)==E::NotEqual);
    const auto verify_text_site=[&](NodeId node,Site site,std::size_t index=0) {
        BuiltinSiteBuilder details(arena);details.add_text({node,site,index},text.freeze());
        auto meta=std::make_shared<const DeclarationMetadata>(arena,DeclarationMetadataParts{{},{},{},{},details.freeze()});
        check(DescriptorComparison().types(TypeRef(arena,node,meta),TypeRef(arena,node))==C::Unavailable);
        if (node!=field) check(DescriptorComparison().type_equality(TypeRef(arena,field,meta),plain_field)==E::Equal);
    };
    verify_text_site(field,Site::Type);
    verify_text_site(record,Site::StructMember);
    verify_text_site(alias,Site::AliasBase);
    verify_text_site(seq,Site::CollectionElement);
    verify_text_site(map,Site::MapKey);
    verify_text_site(choice,Site::Discriminator);
    verify_text_site(choice,Site::UnionBranch);
    NumericRangeBuilder ranges(arena);ranges.add_member({record,0},{std::int64_t{0},std::int64_t{100}});
    auto range_meta=std::make_shared<const DeclarationMetadata>(arena,DeclarationMetadataParts{{},{},ranges.freeze(),{},{}});
    check(DescriptorComparison().type_equality(TypeRef(arena,record,range_meta),plain_record)==E::Unavailable);
    check(DescriptorComparison().type_equality(TypeRef(arena,field,range_meta),plain_field)==E::Equal);
    NumericRangeBuilder collection_ranges(arena);
    collection_ranges.add_collection({seq,Site::CollectionElement},{std::int64_t{0},std::int64_t{100}});
    auto collection_meta=std::make_shared<const DeclarationMetadata>(arena,DeclarationMetadataParts{{},{},collection_ranges.freeze(),{}, {}});
    check(DescriptorComparison().type_equality(TypeRef(arena,seq,collection_meta),TypeRef(arena,seq))==E::Unavailable);
    check(DescriptorComparison().type_equality(TypeRef(arena,field,collection_meta),plain_field)==E::Equal);
    TypeUsageBuilder usage(arena);usage.add(field,{{},{all_representations,5u}});
    auto usage_meta=std::make_shared<const DeclarationMetadata>(arena,DeclarationMetadataParts{{},{},{},usage.freeze(),{}});
    check(DescriptorComparison().type_equality(TypeRef(arena,field,usage_meta),plain_field)==E::Unavailable);
    bool budget=false;try {(void)DescriptorComparison(0).types(a,b);}catch(const std::length_error&){budget=true;}check(budget);
}
