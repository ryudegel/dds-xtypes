// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/NameValidation.hpp>
#include <dds/xtypes/detail/BindingCalls.hpp>
#include <dds/xtypes/detail/DescriptorComparison.hpp>
#include <dds/xtypes/detail/BuiltinApplication.hpp>
#include <dds/xtypes/detail/AnnotationLiteral.hpp>
#include <limits>
#include <new>

namespace dds::xtypes::detail {

// builtin annotation의 형식 검증/하향 변환/발행은 기존 TypeBuilderCore를 재사용한다.
std::shared_ptr<const AnnotationDeclaration> make_contextual_builtin_declaration(
        std::string_view name,const TypeRef& target,ArenaLimits limits) {
    const auto* entry=find_builtin_annotation(name);
    if (!entry || !builtin_contextual_form(entry->form) || !target)
        throw std::invalid_argument("contextual builtin signature");
    auto resolved=target.resolve_alias(limits.validation_steps);
    const auto kind=binding_kind(resolved.spec());
    if (!is_primitive(kind) && kind!=Kind::String8 && kind!=Kind::String16 && kind!=Kind::Enum)
        throw std::invalid_argument("contextual builtin constant domain");
    if (name=="value" && kind!=Kind::Int32)
        throw std::invalid_argument("contextual enum value domain");
    if (name=="min" || name=="max" || name=="range") {
        auto steps=limits.validation_steps;
        const auto sample=AnnotationDeclaration::scalar_type_default(*resolved.arena(),resolved.node(),steps);
        (void)compare_range_value(sample,sample);
        // NumericRanges additionally checks the resolved kind (e.g. chars
        // and enum values must not become numeric merely by variant storage).
        validate_numeric_range(*resolved.arena(),resolved.node(),NumericRange{sample,{}},steps);
    }
    TypeBuilderCore schema(limits);
    const auto imported=schema.import_type(TypeRef(resolved.arena(),resolved.node()));
    const auto count=builtin_special_parameter_count(entry->form);
    std::vector<AnnotationParameter> parameters;
    std::vector<TypeGraphDraft::Id> dependencies;
    for (std::size_t i=0;i<count;++i) {
        parameters.emplace_back(std::string(builtin_special_parameter_name(entry->form,i)),
            schema.local_id(imported),std::nullopt,static_cast<std::uint32_t>(i));
        dependencies.push_back(imported);
    }
    schema.define_type(AnnotationSpec{std::string(name),std::move(parameters)},dependencies);
    const auto frozen=schema.build().model_type();
    return std::make_shared<const AnnotationDeclaration>(frozen.arena(),frozen.node());
}

TypeRef contextual_builtin_target(const TypeBuilderCore& builder,AnnotationSiteKind site,
        std::size_t index,std::string_view name,ArenaLimits limits) {
    if (name=="value") {
        if (site!=AnnotationSiteKind::EnumLiteral) throw std::invalid_argument("enum value target");
        validate_annotation_site(*builder.annotation_descriptor(site),{0,site,index});
        return TypeBuilderFactoryCore::get_primitive_type(Kind::Int32,limits);
    }
    return builder.annotation_constant_type(site,index);
}

TypeRef contextual_builtin_target(const TypeView& view,std::string_view name,ArenaLimits) {
    const auto type=view.model_type();
    const auto* alias=std::get_if<AliasSpec>(&type.spec());
    if (!alias || name=="value") throw std::invalid_argument("contextual builtin type target");
    return type.related(alias->base);
}

TypeRef contextual_builtin_target(const MemberView& view,std::string_view name,ArenaLimits limits) {
    const auto site=view.site().kind;
    if (name=="value") {
        if (site!=AnnotationSiteKind::EnumLiteral) throw std::invalid_argument("enum value target");
        return TypeBuilderFactoryCore::get_primitive_type(Kind::Int32,limits);
    }
    if (site!=AnnotationSiteKind::StructMember && site!=AnnotationSiteKind::UnionBranch)
        throw std::invalid_argument("contextual builtin member target");
    return view.get_type();
}

void lower_builtin_annotation(TypeBuilderCore& builder,AnnotationSiteKind site,std::size_t index,
        std::string_view name,const std::vector<AnnotationArgument>& args,ArenaLimits limits) {
    const auto* entry=find_builtin_annotation(name);
    if (!entry) throw std::invalid_argument("unknown builtin annotation");
    const auto spec=builder.annotation_descriptor(site);
    validate_annotation_site(*spec,{0,site,index});
    const bool type=site==AnnotationSiteKind::Type;
    const bool structure=site==AnnotationSiteKind::StructMember;
    const bool branch=site==AnnotationSiteKind::UnionBranch;
    const bool discriminator=site==AnnotationSiteKind::Discriminator;
    const bool collection=site==AnnotationSiteKind::CollectionElement || site==AnnotationSiteKind::MapKey;
    const bool alias=type && std::holds_alternative<AliasSpec>(*spec);
    const auto require=[](bool ok){if (!ok) throw std::invalid_argument("builtin annotation target");};
    // Target-dependent forms use resolved values, not synthetic any types.
    if (name=="default" || name=="min" || name=="max" || name=="range" || name=="data_representation") {
        const std::size_t count=name=="range"?2:1;
        if (args.size()!=count) throw std::invalid_argument("builtin required arguments");
        const AnnotationValue* values[2]={};
        for (const auto& arg:args) {
            if (arg.index>=count || values[arg.index]) throw std::invalid_argument("builtin argument index");
            values[arg.index]=&arg.value;
        }
        if (name=="data_representation") {
            require(type);
            const auto* mask=std::get_if<std::uint64_t>(values[0]);
            if (!mask || *mask>all_representations) throw std::invalid_argument("representation mask");
            auto usage=builder.usage();usage.representations.declared=static_cast<RepresentationMask>(*mask);
            builder.set_usage(usage);return;
        }
        require(alias || structure || branch);
        const auto target=builder.annotation_constant_type(site,index);
        auto steps=limits.validation_steps;
        std::size_t bytes=limits.name_bytes;
        // Reject incompatible constant types before publishing a staged edit.
        for (std::size_t i=0;i<count;++i)
            AnnotationDeclaration::validate_constant(*target.arena(),target.node(),*values[i],bytes,steps);
        if (name=="default") {
            if (alias) builder.set_alias_default(clone_annotation_value(*values[0]));
            else builder.set_member_default(index,*values[0]);
            return;
        }
        for (std::size_t i=0;i<count;++i) (void)compare_range_value(*values[i],*values[i]);
        const auto prior=alias?builder.alias_range():builder.effective_member_by_index(
            builder.effective_member_count()-builder.member_edit_count()+index).value().declared_range();
        NumericRange range=prior?*prior:NumericRange{};
        if (name=="range") {range.min=clone_annotation_value(*values[0]);range.max=clone_annotation_value(*values[1]);}
        else if (name=="min") range.min=clone_annotation_value(*values[0]);
        else range.max=clone_annotation_value(*values[0]);
        validate_numeric_range(*target.arena(),target.node(),range,steps);
        if (alias) builder.set_alias_range(range);else builder.set_member_range(index,range);
        return;
    }
    if (name=="default_nested") throw std::logic_error("module scope builtin not supported in root draft");
    if (name=="value") {
        require(site==AnnotationSiteKind::EnumLiteral);
        if (args.size()!=1 || args[0].index!=0) throw std::invalid_argument("enum value argument");
        if (const auto* v=std::get_if<std::int64_t>(&args[0].value)) builder.set_enum_value(index,*v);
        else if (const auto* u=std::get_if<std::uint64_t>(&args[0].value)) {
            if (*u>static_cast<std::uint64_t>((std::numeric_limits<std::int32_t>::max)()))
                throw std::invalid_argument("enum value range");
            builder.set_enum_value(index,static_cast<std::int64_t>(*u));
        } else throw std::invalid_argument("enum value argument type");
        return;
    }
    // Validate catalog argument types, indices and required values before edits.
    const auto declaration=make_builtin_declaration(name,limits);
    if (!declaration) throw std::logic_error("builtin signature not supported");
    const auto values=declaration->apply(args,AnnotationOmissionPolicy::Idl42);
    const auto boolean=[&]{return AnnotationSetting<bool>::explicit_value(std::get<bool>(values.at(0)));};
    const auto action=[&]{return AnnotationSetting<TryConstruct>::explicit_value(static_cast<TryConstruct>(std::get<std::int64_t>(values.at(0))));};
    if (name=="id" || name=="hashid") {
        require(structure || branch);
        if (name=="id") builder.set_member_id(index,static_cast<std::uint32_t>(std::get<std::uint64_t>(values.at(0))));
        else {
            const auto& hash=std::get<std::string>(values.at(0));
            const auto& member_name=structure?std::get<StructSpec>(*spec).members.at(index).name:
                std::get<UnionSpec>(*spec).branches.at(index).name;
            if (hash.size()>limits.name_bytes) throw std::length_error("hashid byte budget");
            builder.set_member_id(index,hash_member_id(hash.empty()?member_name:hash));
        }
        return;
    }
    if (name=="position") {
        require(site==AnnotationSiteKind::BitFlag);
        builder.set_bit_position(index,std::get<std::uint64_t>(values.at(0)));return;
    }
    // IDL 4.2 8.3.1.6-9 and XTypes 1.3 Table 12: enumerated types
    // permit FINAL or APPENDABLE, not MUTABLE.
    if (type && (std::holds_alternative<EnumSpec>(*spec) || std::holds_alternative<BitmaskSpec>(*spec)) &&
            (name=="extensibility" || name=="final" || name=="appendable" || name=="mutable")) {
        const auto ext=name=="extensibility"?static_cast<AggregateExt>(std::get<std::int64_t>(values.at(0))):
            name=="final"?AggregateExt::Final:name=="appendable"?AggregateExt::Appendable:AggregateExt::Mutable;
        require(ext==AggregateExt::Final || ext==AggregateExt::Appendable);
        for (const auto& prior:builder.builtin_occurrences(AnnotationSiteKind::Type,0,limits.validation_steps))
            require(prior->name!="extensibility" && prior->name!="final" && prior->name!="appendable" && prior->name!="mutable");
        builder.set_enumerated_extensibility(ext==AggregateExt::Final?Extensibility::Final:Extensibility::Appendable);
        return;
    }
    if (name=="nested" || name=="autoid" || name=="extensibility" || name=="final" || name=="appendable" || name=="mutable") {
        require(type && (std::holds_alternative<StructSpec>(*spec) || std::holds_alternative<UnionSpec>(*spec)));
        AggregateAnnotations a;
        if (name=="nested") a.nested=boolean();
        else if (name=="autoid") a.autoid=AnnotationSetting<AutoId>::explicit_value(static_cast<AutoId>(std::get<std::int64_t>(values.at(0))));
        else if (name=="extensibility") a.extensibility=static_cast<AggregateExt>(std::get<std::int64_t>(values.at(0)));
        else a.extensibility=name=="final"?AggregateExt::Final:name=="appendable"?AggregateExt::Appendable:AggregateExt::Mutable;
        builder.apply_aggregate_annotations(a);return;
    }
    if (name=="bit_bound") {
        require(type && (std::holds_alternative<EnumSpec>(*spec) || std::holds_alternative<BitmaskSpec>(*spec)));
        const auto bound=static_cast<std::uint32_t>(std::get<std::uint64_t>(values.at(0)));
        if (const auto* e=std::get_if<EnumSpec>(spec.get())) {
            // An unfinished enum may receive its bound before its literals.
            if (bound==0 || bound>32) throw std::invalid_argument("invalid enum bit_bound");
            if (!e->literals.empty()) validate_enum(e->name,bound,e->ext,e->literals);
        }
        else {const auto& b=std::get<BitmaskSpec>(*spec);validate_bitmask(b.name,bound,b.ext,b.flags);}
        builder.set_bound(bound);return;
    }
    if (name=="default_literal") {require(site==AnnotationSiteKind::EnumLiteral);builder.set_default_literal(index);return;}
    if (name=="ignore_literal_names") {
        require(type && std::holds_alternative<EnumSpec>(*spec));
        builder.set_enum_setting(args.empty()?AnnotationSetting<bool>::bare():boolean());return;
    }
    if (name=="topic") {
        require(type);auto usage=builder.usage();usage.topic=TopicAnnotation{std::get<std::string>(values[0]),std::get<std::string>(values[1])};
        builder.set_usage(usage);return;
    }
    if (name=="unit" || name=="verbatim") {
        if (name=="unit") require(alias || structure || branch);
        const auto old=builder.builtin_text(site,index);BuiltinTextBuilder text;
        if (name=="unit") text.set_unit(std::get<std::string>(values[0]));
        else if (old && old->unit()) text.set_unit(*old->unit());
        if (old && old->decoded_hash_id()) text.set_decoded_hash_id(*old->decoded_hash_id());
        if (old) for (const auto& v:old->verbatim()) text.add_verbatim(v.text,v.language,v.placement);
        if (name=="verbatim") text.add_verbatim(std::get<std::string>(values[2]),std::get<std::string>(values[0]),
            static_cast<VerbatimPlacement>(std::get<std::int64_t>(values[1])));
        builder.set_builtin_text(site,index,text.freeze());return;
    }
    if (structure) {
        StructMemberAnnotations a;
        if (name=="key") a.key=boolean();else if (name=="optional") a.optional=boolean();
        else if (name=="must_understand") a.must_understand=boolean();else if (name=="external") a.external=boolean();
        else if (name=="non_serialized") a.non_serialized=boolean();else if (name=="try_construct") a.try_construct=action();
        else throw std::invalid_argument("builtin annotation target");
        builder.apply_struct_member_annotations(index,a);return;
    }
    if (branch || collection) {
        require(name=="try_construct" || name=="external");
        // Keep the absent setting distinct from the populated setting.
        // GCC Release inlining can misdiagnose conditional optional temporaries.
        if (name=="try_construct") {
            const auto a=action();
            if (branch) builder.apply_union_branch_annotations(index,a,{});
            else builder.apply_collection_annotations(site,a,{});
        } else {
            const auto e=boolean();
            if (branch) builder.apply_union_branch_annotations(index,{},e);
            else builder.apply_collection_annotations(site,{},e);
        }
        return;
    }
    if (discriminator) {
        require(name=="key" || name=="try_construct");
        builder.apply_union_discriminator_annotations(name=="key"?boolean():AnnotationSetting<bool>{},
            name=="try_construct"?action():AnnotationSetting<TryConstruct>{});return;
    }
    throw std::invalid_argument("builtin annotation target");
}

std::optional<AnnotationLexicalValues> format_builtin_arguments(const TypeBuilderCore& builder,
        AnnotationSiteKind site,std::size_t index,std::string_view name,const std::vector<AnnotationArgument>& args,ArenaLimits limits) {
    const auto* entry=find_builtin_annotation(name);
    if (!entry) throw std::invalid_argument("unknown builtin annotation");
    const auto special=builtin_special_parameter_count(entry->form);
    auto steps=limits.validation_steps;
    AnnotationLexicalValues result;
    try {
        auto declaration=special?nullptr:make_builtin_declaration(name,limits);
        TypeRef target;
        if (special && name!="value" && name!="data_representation") target=builder.annotation_constant_type(site,index);
        for (const auto& arg:args) {
            std::string key, literal;
            if (special) {
                key=builtin_special_parameter_name(entry->form,arg.index);
                if (name=="value" || name=="data_representation") {
                    if (const auto* v=std::get_if<std::int64_t>(&arg.value)) literal=std::to_string(*v);
                    else literal=std::to_string(std::get<std::uint64_t>(arg.value));
                } else literal=AnnotationLiteral::format(*target.arena(),target.node(),arg.value,steps);
            } else {
                const auto& p=declaration->parameters().at(arg.index);key=p.name;
                literal=AnnotationLiteral::format(*declaration->arena(),p.type,arg.value,steps);
            }
            result.emplace(std::move(key),std::move(literal));
        }
    } catch (const UnsupportedAnnotationLiteral&) {return std::nullopt;}
      catch (const std::invalid_argument&) {return std::nullopt;} // e.g. typed NaN
      catch (const std::length_error&) {return std::nullopt;} // optional lexical rendering budget
    return result;
}

void apply_builtin_annotation(TypeBuilderCore& builder,AnnotationSiteKind site,std::size_t index,
        std::string_view name,const std::vector<AnnotationArgument>& args,ArenaLimits limits) {
    // Format explicit inputs only. Invalid arguments are still rejected by
    // the lowerer; unsupported typed literals retain unknown lexical provenance.
    std::optional<AnnotationLexicalValues> lexical;
    try {lexical=format_builtin_arguments(builder,site,index,name,args,limits);}
    catch (const std::invalid_argument&) {} catch (const std::out_of_range&) {} catch (const std::bad_variant_access&) {}
    auto occurrence=std::make_shared<const BuiltinOccurrence>(std::string(name),std::move(lexical));
    builder.apply_builtin_occurrence(site,index,std::move(occurrence),[&]{lower_builtin_annotation(builder,site,index,name,args,limits);});
}

std::vector<AnnotationArgument> resolve_builtin_arguments(const TypeBuilderCore& builder,
        AnnotationSiteKind site,std::size_t index,std::string_view name,const AnnotationLexicalValues& values,
        ArenaLimits limits,std::size_t steps) {
    const auto* entry=find_builtin_annotation(name);
    if (!entry) throw std::invalid_argument("unknown builtin annotation");
    steps=(std::min)(steps,limits.validation_steps);
    const auto spec=builder.annotation_descriptor(site);validate_annotation_site(*spec,{0,site,index});
    const auto debit=[&](std::size_t n) {
        if (n>steps) throw std::length_error("builtin literal work budget");
        steps-=n;
    };
    const auto count=builtin_special_parameter_count(entry->form);
    std::vector<AnnotationArgument> args;
    if (count) {
        if (values.size()!=count) throw std::invalid_argument("builtin required arguments");
        TypeRef target;
        if (name=="value") {
            if (site!=AnnotationSiteKind::EnumLiteral) throw std::invalid_argument("enum value target");
        } else if (entry->form==BuiltinParameterForm::RepresentationBits) {
            if (site!=AnnotationSiteKind::Type) throw std::invalid_argument("representation target");
        } else target=builder.annotation_constant_type(site,index);
        for (std::size_t i=0;i<count;++i) {
            const auto key=builtin_special_parameter_name(entry->form,i);debit(key.size());
            const auto found=values.find(key);
            if (found==values.end()) throw std::invalid_argument("unknown builtin attribute");
            const auto& text=found->second;
            AnnotationValue value;
            if (entry->form==BuiltinParameterForm::RepresentationBits) {
                // Native evaluated mask: named single flag or unsigned numeric
                // literal (including unknown future bits). IDL | expressions
                // belong to the source evaluator, not this adapter.
                value=AnnotationLiteral::parse_representation_mask(text,steps);
            } else if (name=="value") {
                value=AnnotationLiteral::parse_integer(text,true,steps);
                const auto number=std::get<std::int64_t>(value);
                if (number<(std::numeric_limits<std::int32_t>::min)() || number>(std::numeric_limits<std::int32_t>::max)())
                    throw std::invalid_argument("enum value range");
            } else {
                value=AnnotationLiteral::parse(*target.arena(),target.node(),text,steps);
                std::size_t bytes=limits.name_bytes;
                AnnotationDeclaration::validate_constant(*target.arena(),target.node(),value,bytes,steps);
            }
            args.push_back({i,std::move(value)});
        }
        if (target && name!="default") {
            NumericRange range;
            if (name!="max") range.min=clone_annotation_value(args[0].value);
            if (name!="min") range.max=clone_annotation_value(args[name=="range"?1:0].value);
            validate_numeric_range(*target.arena(),target.node(),range,steps);
        }
        return args;
    }
    const auto declaration=make_builtin_declaration(name,limits);
    if (!declaration) throw std::logic_error("builtin signature not supported");
    const auto& parameters=declaration->parameters();
    if (values.size()>parameters.size()) throw std::invalid_argument("builtin argument count");
    for (const auto& item:values) {
        debit(item.first.size());std::size_t i=0;
        for (;i<parameters.size();++i) {debit(1);if (parameters[i].name==item.first) break;}
        if (i==parameters.size()) throw std::invalid_argument("unknown builtin attribute");
        auto value=AnnotationLiteral::parse(*declaration->arena(),parameters[i].type,item.second,steps);
        args.push_back({i,std::move(value)});
    }
    (void)declaration->apply(args,AnnotationOmissionPolicy::Idl42);
    return args;
}

void apply_builtin_lexical_annotation(TypeBuilderCore& builder,AnnotationSiteKind site,std::size_t index,
        std::string_view name,const AnnotationLexicalValues& values,ArenaLimits limits,std::size_t steps) {
    const auto args=resolve_builtin_arguments(builder,site,index,name,values,limits,steps);
    builder.apply_builtin_occurrence(site,index,std::make_shared<const BuiltinOccurrence>(std::string(name),values),[&]{
        lower_builtin_annotation(builder,site,index,name,args,limits);
    });
}

} // namespace dds::xtypes::detail

namespace dds::xtypes::detail::binding_candidate {

namespace {
std::string_view placement_name(VerbatimPlacement p) {
    switch (p) {
    case VerbatimPlacement::BeginFile:return "begin-declaration-file";
    case VerbatimPlacement::BeforeDeclaration:return "before-declaration";
    case VerbatimPlacement::BeginDeclaration:return "begin-declaration";
    case VerbatimPlacement::EndDeclaration:return "end-declaration";
    case VerbatimPlacement::AfterDeclaration:return "after-declaration";
    case VerbatimPlacement::EndFile:return "end-declaration-file";
    }
    throw std::invalid_argument("verbatim placement");
}
const BuiltinTextDetails* retained_text(const TypeRef& owner,AnnotationSite site) {
    // Caller holds the owning TypeRef for the duration of the borrowed view.
    const auto metadata=owner.metadata();return metadata && metadata->parts().builtin?metadata->parts().builtin->text_at(site):nullptr;
}
std::size_t retained_verbatim_count(const TypeRef& owner,AnnotationSite site) {
    const auto* text=retained_text(owner,site);return text?text->verbatim().size():0;
}
} // namespace

std::size_t DynamicType::get_verbatim_text_count() const {const auto owner=model_type();return retained_verbatim_count(owner,{owner.node(),AnnotationSiteKind::Type,0});}

// Shared failure classification and common binding operations (FSR-002/006).
Status classify_active_exception() noexcept {
    try {throw;}
    catch (const UnsupportedDescriptorConstruction&) {return Status::Unsupported;}
    catch (const UnsupportedAnnotationLiteral&) {return Status::Unsupported;}
    catch (const std::bad_alloc&) {return Status::OutOfResources;}
    catch (const std::length_error&) {return Status::OutOfResources;}
    catch (const std::invalid_argument&) {return Status::BadParameter;}
    catch (const std::out_of_range&) {return Status::BadParameter;}
    catch (const std::logic_error&) {return Status::Precondition;}
    catch (...) {return Status::Error;}
}

Status restore_builtin(const BuiltinOccurrenceRef& a,AnnotationStringDescriptor& out,ArenaLimits limits,
        const TypeRef& contextual_target) {
    if (!a || !a->lexical) return Status::Unsupported;
    auto declaration=make_builtin_declaration(a->name,limits);
    if (!declaration && contextual_target)
        declaration=make_contextual_builtin_declaration(a->name,contextual_target,limits);
    if (!declaration) return Status::Unsupported;
    for (const auto& e:*a->lexical) if (e.first.size()>max_name_bytes || e.second.size()>max_annotation_literal_bytes) return Status::Unsupported;
    const auto* entry=find_builtin_annotation(a->name);
    const bool contextual=entry && builtin_contextual_form(entry->form) && bool(contextual_target);
    auto next=AnnotationStringDescriptor::restore(declaration,*a->lexical,annotation_type_ref(*declaration),contextual);
    // Only this canonical factory path may attest the original IDL signature.
    // A caller-supplied contextual flag cannot establish builtin identity.
    next.retained_builtin_=contextual;
    out=std::move(next);return Status::Ok;
}

std::string DynamicType::get_name() const {return TypeDescriptorProperties::from(view_.get_descriptor()).name;}

std::size_t DynamicType::get_member_count() const {
        const auto resolved=view_.model_type().resolve_alias();
        return binding_kind(resolved.spec())==Kind::Bitset?0:view_.get_member_count();
    }

Status DynamicType::get_descriptor(TypeDescriptorProperties& out) const noexcept {
        return boundary([&]{auto next=TypeDescriptorProperties::from(view_.get_descriptor());out=std::move(next);return Status::Ok;});
    }

Status DynamicType::get_descriptor(TypeDescriptorProperties& out,DescriptorConstructionOptions& options) const noexcept {
        return boundary([&]{auto next=TypeDescriptorProperties::from(view_.get_descriptor());
            auto flags=projected_options(view_);out=std::move(next);options=flags;return Status::Ok;});
    }

Status DynamicType::get_annotation(AnnotationStringDescriptor& out,std::size_t index) const noexcept {
        return boundary([&]{return get_retained_annotation(view_,out,index);});
    }

Status DynamicType::get_custom_annotation(std::size_t index,AnnotationStringDescriptor& out) const noexcept {
        return boundary([&]{return restore_custom(view_.custom_annotation(index),out);});
    }

Status DynamicType::get_verbatim_text(VerbatimDescriptorValue& out,std::size_t index) const noexcept {
        return boundary([&]{const auto owner=model_type();return retained_verbatim(owner,{owner.node(),AnnotationSiteKind::Type,0},out,index);});
    }

Status DynamicType::get_all_members(MembersById& out) const noexcept {
        return boundary([&]{MembersById next;for (auto member:view_.get_all_members()) {
            const auto id=member.get_id();
            if (!id && member.site().kind==AnnotationSiteKind::AnnotationParameter) return Status::Unsupported;
            if (id) next.emplace(*id,std::make_shared<const DynamicTypeMember>(std::move(member)));
        }out.swap(next);return Status::Ok;});
    }

Status DynamicType::get_all_members_by_name(MembersByName& out) const noexcept {
        return boundary([&]{MembersByName next;for (auto member:view_.get_all_members()) {
            if (member.site().kind==AnnotationSiteKind::Bitfield) continue; // native extension, not Table 51
            auto name=member.get_name();next.emplace(std::move(name),std::make_shared<const DynamicTypeMember>(std::move(member)));
        }out.swap(next);return Status::Ok;});
    }

DescriptorComparisonResult DynamicType::compare_properties(const DynamicType& other,std::size_t steps) const {
        return DescriptorComparison(steps).types(model_type(),other.model_type());
    }

namespace {
// Preserve the evidence-sensitive diagnostic API. Public equality can also
// compare fully materialized schemas when lexical source records are absent.
EqualityDecision binding_type_equality(std::size_t steps,const TypeRef& a,const TypeRef& b) {
    DescriptorComparison comparison(steps);
    const auto result=comparison.type_equality(a,b);
    if(result!=EqualityDecision::Unavailable)return result;
    return same_binding_schema(a,b,comparison.remaining_steps())?EqualityDecision::Equal:EqualityDecision::NotEqual;
}
EqualityDecision binding_member_equality(std::size_t steps,const MemberView& a,const MemberView& b) {
    DescriptorComparison comparison(steps);
    const auto result=comparison.member_equality(a,b);
    if(result!=EqualityDecision::Unavailable)return result;
    return a.site().kind==b.site().kind && a.index()==b.index() &&
        same_binding_schema(a.declaring_type(),b.declaring_type(),comparison.remaining_steps())?
        EqualityDecision::Equal:EqualityDecision::NotEqual;
}
}

Status DynamicType::equal_to(const DynamicType* other,bool& out,std::size_t steps) const noexcept {
        return boundary([&]{return publish_equality(other?binding_type_equality(steps,model_type(),other->model_type()):EqualityDecision::NotEqual,out);});
    }

std::string DynamicTypeBuilder::get_name() const {
        const auto kind=get_kind();
        if (descriptor_collection(kind)) return TypeDescriptorProperties::from(read_view().get_descriptor()).name;
        const auto fixed=predefined_descriptor_name(kind);return fixed.empty()?core_->get_name():std::string(fixed);
    }

Status DynamicTypeBuilder::get_descriptor(TypeDescriptorProperties& out,DescriptorConstructionOptions& options) const noexcept {
        return boundary([&]{const auto spec=core_->descriptor();
            const auto* enumeration=std::get_if<EnumSpec>(spec.get());
            const auto* union_type=std::get_if<UnionSpec>(spec.get());
            // Only the known incomplete root forms bypass full publication.
            // For valid roots keep all links in one shared arena snapshot;
            // do not hide arbitrary build failures behind a local projection.
            const bool incomplete=(enumeration && enumeration->literals.empty()) ||
                (union_type && union_type->branches.empty());
            auto next=incomplete?TypeDescriptorProperties::from_spec(*spec,[&](NodeId node){return core_->descriptor_link(node);})
                :TypeDescriptorProperties::from(read_view().get_descriptor());
            auto flags=projected_options(*spec);out=std::move(next);options=flags;return Status::Ok;});
    }

Status DynamicTypeBuilder::get_custom_annotation_count(std::size_t& out) const noexcept {
        return boundary([&]{out=core_->custom_annotations(limits_.validation_steps).size();return Status::Ok;});
    }

Status DynamicTypeBuilder::get_annotation_count(std::size_t& out) const noexcept {
        return boundary([&]{const auto count=core_->custom_annotations(limits_.validation_steps).size();
            out=count+core_->builtin_occurrences(AnnotationSiteKind::Type,0,limits_.validation_steps).size();return Status::Ok;});
    }

Status DynamicTypeBuilder::get_annotation(AnnotationStringDescriptor& out,std::size_t index) const noexcept {
        return boundary([&]{const auto custom=core_->custom_annotations(limits_.validation_steps);
            const auto list=core_->builtin_occurrences(AnnotationSiteKind::Type,0,limits_.validation_steps);
            const auto selected=select_annotation_occurrence(custom.size(),list.size(),index,
                [&](std::size_t i){return custom[i].application_order();},[&](std::size_t i){return list[i]->order;},limits_.validation_steps);
            if (!selected) return Status::BadParameter;
            if (!selected->builtin) return restore_custom(custom[selected->index],out);
            const auto& occurrence=list[selected->index];const auto* entry=find_builtin_annotation(occurrence->name);
            if (entry && builtin_contextual_form(entry->form) && occurrence->lexical)
                return restore_builtin(occurrence,out,limits_,contextual_builtin_target(*core_,AnnotationSiteKind::Type,0,occurrence->name,limits_));
            return restore_builtin(occurrence,out,limits_);});
    }

Status DynamicTypeBuilder::apply_annotation(const AnnotationStringDescriptor& annotation) noexcept {
        cached_view_.reset();
        return boundary([&]{return apply_descriptor_annotation(*core_,AnnotationSiteKind::Type,0,annotation,limits_);});
    }

Status DynamicTypeBuilder::apply_annotation_to_member(std::uint32_t id,const AnnotationStringDescriptor& annotation) noexcept {
        cached_view_.reset();
        return boundary([&]{Status status=Status::BadParameter;
            core_->with_member_annotation_target(id,limits_.validation_steps,[&](TypeBuilderCore& target,AnnotationSiteKind site,std::size_t index){
                status=apply_descriptor_annotation(target,site,index,annotation,limits_);return status==Status::Ok;
            });return status;});
    }

Status DynamicTypeBuilder::apply_annotation_to_enumerated_member(std::size_t index,const AnnotationStringDescriptor& annotation) noexcept {
        cached_view_.reset();
        return boundary([&]{const auto kind=core_->member_edit_kind(limits_.validation_steps);
            if (kind!=Kind::Enum && kind!=Kind::Bitmask) return Status::Precondition;
            if (index>=core_->member_edit_count()) return Status::BadParameter;
            return apply_descriptor_annotation(*core_,kind==Kind::Enum?AnnotationSiteKind::EnumLiteral:AnnotationSiteKind::BitFlag,index,annotation,limits_);});
    }

Status DynamicTypeBuilder::get_custom_annotation(std::size_t index,AnnotationStringDescriptor& out) const noexcept {
        return boundary([&]{const auto list=core_->custom_annotations(limits_.validation_steps);
            if (index>=list.size()) return Status::BadParameter;
            return restore_custom(list[index],out);});
    }

Status DynamicTypeBuilder::get_all_members(MembersById& out) const noexcept {
        return boundary([&]{MembersById next;const auto owner=weak_from_this();if (owner.expired()) return Status::Precondition;
            if (empty_transitional_members()) {out.swap(next);return Status::Ok;}
            if(core_->get_kind()==Kind::Structure){
                core_->visit_structure_members(limits_.validation_steps,[&](const StructMember& member){
                    if(!next.emplace(member.id,MemberRef(new DynamicTypeMember(owner,member.name))).second)
                        throw std::invalid_argument("duplicate draft member");
                });
                out.swap(next);return Status::Ok;
            }
            const auto view=read_view();for (const auto& member:view.get_all_members(limits_.validation_steps)) {
                const auto id=member.get_id();
                if (!id && member.site().kind==AnnotationSiteKind::AnnotationParameter) return Status::Unsupported;
                if (id) next.emplace(*id,MemberRef(new DynamicTypeMember(owner,member.get_name())));
            }out.swap(next);return Status::Ok;});
    }

Status DynamicTypeBuilder::get_all_members_by_name(MembersByName& out) const noexcept {
        return boundary([&]{MembersByName next;const auto owner=weak_from_this();if (owner.expired()) return Status::Precondition;
            if (empty_transitional_members()) {out.swap(next);return Status::Ok;}
            if(core_->get_kind()==Kind::Structure){
                core_->visit_structure_members(limits_.validation_steps,[&](const StructMember& member){
                    if(!next.emplace(member.name,MemberRef(new DynamicTypeMember(owner,member.name))).second)
                        throw std::invalid_argument("duplicate draft member");
                });
                out.swap(next);return Status::Ok;
            }
            const auto view=read_view();for (const auto& member:view.get_all_members(limits_.validation_steps)) {
                if (member.site().kind==AnnotationSiteKind::Bitfield) continue;
                const auto name=member.get_name();next.emplace(name,MemberRef(new DynamicTypeMember(owner,name)));
            }out.swap(next);return Status::Ok;});
    }

Status DynamicTypeBuilder::compare_properties(const DynamicType& other,DescriptorComparisonResult& out) const noexcept {
        return boundary([&]{const auto view=read_view();out=DescriptorComparison(limits_.validation_steps).types(view.model_type(),other.model_type());return Status::Ok;});
    }

Status DynamicTypeBuilder::equal_to(const DynamicType* other,bool& out,std::size_t steps) const noexcept {
        return boundary([&]{if (!other) {out=false;return Status::Ok;}
            const auto budget=(std::min)(steps,limits_.validation_steps);
            if (!budget) return Status::OutOfResources;
            // A frozen enum or union always has members (arena invariant).
            // A known empty transitional root cannot equal any frozen type:
            // either its kind or its member properties differ. Do not attempt
            // to publish the incomplete root merely to answer equals.
            if (empty_transitional_members()) {out=false;return Status::Ok;}
            const auto view=read_view();return publish_equality(binding_type_equality(budget,view.model_type(),other->model_type()),out);});
    }

Status DynamicTypeBuilder::equal_builder(const DynamicTypeBuilder* other,bool& out,std::size_t steps) const noexcept {
        return boundary([&]{if (!other) {out=false;return Status::Ok;}
            if (!steps) return Status::OutOfResources;
            if (other==this) {out=true;return Status::Ok;}
            const auto budget=(std::min)({steps,limits_.validation_steps,other->limits_.validation_steps});
            if (!budget) return Status::OutOfResources;
            if (empty_transitional_members() || other->empty_transitional_members()) {
                if (get_kind()!=other->get_kind() || get_member_count()!=other->get_member_count()) {out=false;return Status::Ok;}
                // The builder-to-builder operation is a native extension.
                // Different names are conclusive, but an equal partial draft
                // requires a complete draft property/provenance projection.
                if (get_name()!=other->get_name()) {out=false;return Status::Ok;}
                return Status::Unsupported;
            }
            const auto a=read_view(),b=other->read_view();
            return publish_equality(binding_type_equality(budget,a.model_type(),b.model_type()),out);});
    }

std::size_t DynamicTypeBuilder::get_member_count() const {
        const auto kind=core_->get_kind();
        if (kind==Kind::Bitset) return 0;
        if (kind==Kind::Alias) {
            const auto first=core_->effective_member_by_index(0,limits_.validation_steps);
            if (first && std::holds_alternative<BitfieldSpec>(first->definition())) return 0;
        }
        return core_->effective_member_count(limits_.validation_steps);
    }

Status DynamicTypeBuilder::add_member(const MemberDescriptorProperties& member,MemberConstructionOptions flags) noexcept {
        cached_view_.reset();
        return boundary([&]{const auto kind=core_->member_edit_kind(limits_.validation_steps);
            // XTypes 1.3 §7.5.2.9.4 / Table 55: resolve aliases before
            // checking whether the underlying kind permits member addition.
            if (kind!=Kind::Structure && kind!=Kind::Union && kind!=Kind::Annotation &&
                kind!=Kind::Enum && kind!=Kind::Bitmask) return Status::Precondition;
            add_descriptor_member(*core_,member,limits_,flags);return Status::Ok;});
    }

Status DynamicTypeBuilder::add_enum_literal(const EnumLiteral& literal,std::size_t index) noexcept {
        cached_view_.reset();
        return boundary([&]{if (!descriptor_identifier(literal.name,false)) return Status::BadParameter;
            core_->insert_enumerated_member(index,literal);return Status::Ok;});
    }

Status DynamicTypeBuilder::add_bit_flag(const BitFlag& flag,std::size_t index) noexcept {
        cached_view_.reset();
        return boundary([&]{if (!descriptor_identifier(flag.name,false)) return Status::BadParameter;
            core_->insert_enumerated_member(index,flag);return Status::Ok;});
    }

Status DynamicTypeBuilder::apply_custom_annotation(const AnnotationStringDescriptor& annotation) noexcept {
        cached_view_.reset();
        return boundary([&]{if (annotation.type() && find_builtin_annotation(annotation.type()->name())) return Status::Unsupported;
            auto resolved=annotation.resolve_with_schema(limits_.validation_steps);
            core_->apply_annotation(resolved.first,resolved.second);return Status::Ok;});
    }

Status DynamicTypeBuilder::apply_custom_annotation_to_member(std::uint32_t id,const AnnotationStringDescriptor& annotation) noexcept {
        cached_view_.reset();
        return boundary([&]{if (annotation.type() && find_builtin_annotation(annotation.type()->name())) return Status::Unsupported;
            return core_->with_member_annotation_target(id,limits_.validation_steps,[&](TypeBuilderCore& target,AnnotationSiteKind site,std::size_t index){
                auto resolved=annotation.resolve_with_schema(limits_.validation_steps);
                target.apply_annotation_to_member(site,index,resolved.first,resolved.second);return true;
            })?Status::Ok:Status::BadParameter;});
    }

Status DynamicTypeBuilder::build(TypeHandle& out) const noexcept {
        return boundary([&]{auto next=std::make_shared<const DynamicType>(core_->build().model_type());out=std::move(next);return Status::Ok;});
    }

bool DynamicTypeBuilder::empty_transitional_members() const {
        const auto spec=core_->descriptor();
        if (const auto* e=std::get_if<EnumSpec>(spec.get())) return e->literals.empty();
        if (const auto* u=std::get_if<UnionSpec>(spec.get())) return u->branches.empty() && !u->base;
        return false;
    }

template<class F> Status FactoryCore::make(BuilderHandle& out,ArenaLimits limits,F&& factory) noexcept {
        return boundary([&]{auto next=std::make_shared<DynamicTypeBuilder>(factory(),limits);out=std::move(next);return Status::Ok;});
    }

Status FactoryCore::create_bitmask_type(std::uint32_t bound,BuilderHandle& out,ArenaLimits limits) noexcept {
        if (!bound || bound>64) return Status::BadParameter;
        // The bound-only operation has no name/extensibility arguments.
        // Use a deterministic valid native name and the existing default
        // descriptor extensibility. This is a candidate policy, not a
        // standardized spelling or a globally registered type name.
        return make(out,limits,[&]{return TypeBuilderFactoryCore::create_bitmask_builder(
            std::string("Bitmask")+std::to_string(bound),bound,Extensibility::Appendable,limits);});
    }

Status FactoryCore::create_string_type(std::uint32_t bound,BuilderHandle& out,ArenaLimits limits) noexcept {
        return make(out,limits,[&]{return TypeBuilderFactoryCore::create_string_builder(Kind::String8,bound,limits);});
    }

Status FactoryCore::create_wstring_type(std::uint32_t bound,BuilderHandle& out,ArenaLimits limits) noexcept {
        return make(out,limits,[&]{return TypeBuilderFactoryCore::create_string_builder(Kind::String16,bound,limits);});
    }

Status FactoryCore::create_sequence_type(const TypeHandle& element,std::uint32_t bound,BuilderHandle& out,ArenaLimits limits) noexcept {
        if (!element) return Status::BadParameter;
        return make(out,limits,[&]{return TypeBuilderFactoryCore::create_sequence_builder(element->model_type(),bound,limits);});
    }

Status FactoryCore::create_array_type(const TypeHandle& element,const std::vector<std::uint32_t>& bound,BuilderHandle& out,ArenaLimits limits) noexcept {
        if (!element) return Status::BadParameter;
        return make(out,limits,[&]{return TypeBuilderFactoryCore::create_array_builder(element->model_type(),bound,limits);});
    }

Status FactoryCore::create_map_type(const TypeHandle& key,const TypeHandle& element,std::uint32_t bound,BuilderHandle& out,ArenaLimits limits) noexcept {
        if (!key || !element) return Status::BadParameter;
        return make(out,limits,[&]{auto next=TypeBuilderFactoryCore::create_map_builder(key->model_type(),element->model_type(),bound,limits);
            (void)next->build();return next;});
    }

Status FactoryCore::create_type(const TypeDescriptorProperties& d,BuilderHandle& out,ArenaLimits limits,
            DescriptorConstructionOptions options) noexcept {
        return boundary([&]{auto next=std::make_shared<DynamicTypeBuilder>(create_descriptor_builder(d,limits,options),limits);
            out=std::move(next);return Status::Ok;});
    }

Status FactoryCore::create_type_copy(const TypeHandle& source,BuilderHandle& out,ArenaLimits limits) noexcept {
        if(!source)return Status::BadParameter;
        return boundary([&]{return create_type_copy(source->model_type(),out,limits);});
    }

Status FactoryCore::create_type_copy(const TypeRef& source,BuilderHandle& out,ArenaLimits limits) noexcept {
        if(!source)return Status::BadParameter;
        return make(out,limits,[&]{return TypeBuilderFactoryCore::create_type_copy(source,limits);});
    }

Status FactoryCore::create_type_copy(const TypeRef& source,BuilderHandle& out,ArenaLimits limits,
                                     OperationBudget& budget) noexcept {
        if(!source)return Status::BadParameter;
        const auto storage=budget.charge(0,3,sizeof(DynamicTypeBuilder)+sizeof(TypeBuilderCore)+sizeof(TypeGraphDraft));
        if(storage!=::dds::xtypes::detail::Status::Ok){
            ErrorContext failure{};failure.code=storage;failure.stage=ErrorStage::Binding;
            budget.record_failure(failure);return common_status(storage);
        }
        const auto initial=budget.remaining().steps;
        auto remaining=initial;
        BuilderHandle next;
        const auto st=make(next,limits,[&]{
            try{return TypeBuilderFactoryCore::create_type_copy(source,limits,remaining,budget);}
            catch(const ValidationStepsExceeded&){
                ErrorContext failure{};failure.code=::dds::xtypes::detail::Status::BudgetExceeded;
                failure.stage=ErrorStage::Binding;budget.record_failure(failure);throw;
            }
        });
        // No other user of this exclusive OperationBudget is invoked during import.
        // Settle even when construction or the final handle allocation failed.
        const auto settled=budget.charge(initial-remaining,0,0);
        if(settled!=::dds::xtypes::detail::Status::Ok)return common_status(settled);
        if(st==Status::Ok)out.swap(next);
        return st;
    }

Status FactoryCore::get_primitive_type(Kind kind,TypeHandle& out,ArenaLimits limits) noexcept {
        return boundary([&]{auto next=std::make_shared<const DynamicType>(TypeBuilderFactoryCore::get_primitive_type(kind,limits),DynamicType::FactoryPrimitiveTag{});
            out=std::move(next);return Status::Ok;});
    }


// 기존 두 바인딩의 공통 descriptor/member 경계. 오류/출력/수명 정책을 보존한다.
Status equal_annotation_descriptors(const AnnotationStringDescriptor& a,const AnnotationStringDescriptor* b,
        bool& out,std::size_t steps) noexcept {
    return boundary([&]{return publish_equality(b?DescriptorComparison(steps).annotation_equality(a,*b):EqualityDecision::NotEqual,out);});
}

Status get_annotation_value(const AnnotationStringDescriptor* d,std::string* out,std::string_view key) noexcept {
    if (!d || !out) return Status::BadParameter;
    return boundary([&]{
        if (key.size()>max_name_bytes || !valid_utf8_no_nul(key)) return Status::BadParameter;
        const auto it=d->values().find(key);
        if (it==d->values().end()) return Status::NoData;
        std::string next=it->second;out->swap(next);return Status::Ok;
    });
}

Status get_all_annotation_values(const AnnotationStringDescriptor* d,AnnotationStringDescriptor::Values* out) noexcept {
    if (!d || !out) return Status::BadParameter;
    return boundary([&]{auto next=d->values();out->swap(next);return Status::Ok;});
}

Status set_annotation_value(AnnotationStringDescriptor* d,std::string_view key,std::string_view value) noexcept {
    if (!d) return Status::BadParameter;
    return boundary([&]{d->set_value(key,value);return Status::Ok;});
}

Status copy_annotation_descriptor(AnnotationStringDescriptor* out,const AnnotationStringDescriptor* other) noexcept {
    if (!out || !other) return Status::BadParameter;
    return boundary([&]{out->copy_from(*other);return Status::Ok;});
}

Status compare_annotation_descriptors(const AnnotationStringDescriptor& a,const AnnotationStringDescriptor& b,
        DescriptorComparisonResult& out,std::size_t steps) noexcept {
    return boundary([&]{out=DescriptorComparison(steps).annotations(a,b);return Status::Ok;});
}

Status check_annotation_descriptor(const AnnotationStringDescriptor& a,bool& out,std::size_t steps) noexcept {
    return boundary([&]{const auto result=a.check(steps);
        if (result==AnnotationStringCheck::UnsupportedLiteral || (result==AnnotationStringCheck::Consistent && a.type() && !a.type_ref())) return Status::Unsupported;
        out=result==AnnotationStringCheck::Consistent;return Status::Ok;});
}

Status check_type_descriptor(const TypeDescriptorProperties& d,bool& out,std::size_t steps) noexcept {
    return boundary([&]{const auto result=check_type_descriptor_context(d,steps);
        if (result==DescriptorPropertyCheck::Unsupported) return Status::Unsupported;
        out=result==DescriptorPropertyCheck::ValidSubset;return Status::Ok;});
}

Status check_member_descriptor(const MemberDescriptorProperties& d,Kind owner,bool adding,bool& out,
        std::size_t steps) noexcept {
    return boundary([&]{const auto result=d.check_properties(owner,adding,steps);
        if (result==DescriptorPropertyCheck::Unsupported) return Status::Unsupported;
        out=result==DescriptorPropertyCheck::ValidSubset;return Status::Ok;});
}

Status equal_type_descriptors(const TypeDescriptorProperties& a,DescriptorConstructionOptions ao,
        const TypeDescriptorProperties* b,const DescriptorConstructionOptions* bo,bool& out,std::size_t steps) noexcept {
    if (!b) {out=false;return Status::Ok;}
    if (!bo) return Status::BadParameter;
    if (ao.extensibility!=bo->extensibility || ao.nested!=bo->nested) {out=false;return Status::Ok;}
    return boundary([&]{return publish_equality(DescriptorComparison(steps).type_descriptor_equality(a,*b),out);});
}

Status equal_member_descriptors(const MemberDescriptorProperties& a,MemberConstructionOptions ao,
        const MemberDescriptorProperties* b,const MemberConstructionOptions* bo,bool& out,std::size_t steps) noexcept {
    if (!b) {out=false;return Status::Ok;}
    if (!bo) return Status::BadParameter;
    if (ao.key!=bo->key || ao.optional!=bo->optional || ao.must_understand!=bo->must_understand ||
            ao.shared!=bo->shared || ao.try_construct!=bo->try_construct) {out=false;return Status::Ok;}
    return boundary([&]{return publish_equality(DescriptorComparison(steps).member_descriptor_equality(a,*b),out);});
}

Status check_type_descriptor(const TypeDescriptorProperties& d,DescriptorConstructionOptions options,bool& out,
        std::size_t steps) noexcept {
    return boundary([&]{const auto result=check_type_descriptor_context(d,options,steps);
        if (result==DescriptorPropertyCheck::Unsupported) return Status::Unsupported;
        out=result==DescriptorPropertyCheck::ValidSubset;return Status::Ok;});
}

Status check_member_descriptor(const MemberDescriptorProperties& d,MemberConstructionOptions options,Kind owner,bool adding,
        bool& out,std::size_t steps) noexcept {
    return boundary([&]{const auto result=check_member_descriptor_properties(d,options,owner,adding,steps);
        if (result==DescriptorPropertyCheck::Unsupported) return Status::Unsupported;
        out=result==DescriptorPropertyCheck::ValidSubset;return Status::Ok;});
}

Status check_verbatim_descriptor(const VerbatimDescriptorValue& d,bool& out,
        std::size_t steps) noexcept {
    if (d.placement.size()>steps || d.text.size()>steps-d.placement.size()) return Status::OutOfResources;
    if (!valid_utf8_no_nul(d.placement) || !valid_utf8_no_nul(d.text)) {out=false;return Status::Ok;}
    for (const auto p:{VerbatimPlacement::BeginFile,VerbatimPlacement::BeforeDeclaration,
            VerbatimPlacement::BeginDeclaration,VerbatimPlacement::EndDeclaration,
            VerbatimPlacement::AfterDeclaration,VerbatimPlacement::EndFile}) {
        if (ascii_iequals(d.placement,placement_name(p))) {out=true;return Status::Ok;}
    }
    return Status::Unsupported;
}

Status copy_verbatim_descriptor(VerbatimDescriptorValue* out,const VerbatimDescriptorValue* other) noexcept {
    if (!out || !other) return Status::BadParameter;
    return boundary([&]{out->copy_from(*other);return Status::Ok;});
}

Status retained_verbatim(const TypeRef& owner,AnnotationSite site,VerbatimDescriptorValue& out,std::size_t index) {
    const auto* text=retained_text(owner,site);
    if (!text || index>=text->verbatim().size()) return Status::BadParameter;
    const auto& v=text->verbatim()[index];VerbatimDescriptorValue next{std::string(placement_name(v.placement)),v.text};
    out=std::move(next);return Status::Ok;
}

Status restore_custom(const std::optional<AnnotationDescriptorCore>& a,AnnotationStringDescriptor& out) {
    if (!a) return Status::BadParameter;
    auto map=a->lexical_values();if (!map) return Status::Unsupported;
    auto next=AnnotationStringDescriptor::restore(a->declaration(),*map,a->type_ref());out=std::move(next);return Status::Ok;
}

Status apply_descriptor_annotation(TypeBuilderCore& core,AnnotationSiteKind site,std::size_t index,
        const AnnotationStringDescriptor& annotation,ArenaLimits limits) {
    if (!annotation.type()) return Status::BadParameter;
    const auto name=annotation.type()->name();
    if (const auto* entry=find_builtin_annotation(name)) {
        auto declaration=make_builtin_declaration(name,limits);
        if (builtin_contextual_form(entry->form))
            declaration=make_contextual_builtin_declaration(name,contextual_builtin_target(core,site,index,name,limits),limits);
        if (!declaration) return Status::Unsupported;
        const auto schema=annotation.type_ref();
        if (!schema || !same_resolved_declaration(schema,annotation_type_ref(*declaration),limits.validation_steps))
            return Status::BadParameter; // reject forged or altered builtin schema
        auto args=annotation.resolve_arguments(limits.validation_steps);
        // XTypes 1.3 §7.3.1.2.5 supplies a type default when the declaration
        // has no explicit default. IDL 4.2 source syntax is stricter. Fill
        // only missing required values for the typed lowerer, not the
        // retained explicit map (or bare/explicit flags with a default).
        auto effective=declaration->apply(args,AnnotationOmissionPolicy::XTypes13);
        std::vector<bool> present(effective.size(),false);
        for (const auto& arg:args) present.at(arg.index)=true;
        for (std::size_t i=0;i<effective.size();++i)
            if (!present[i] && !declaration->parameters()[i].default_value)
                args.push_back({i,std::move(effective[i])});
        auto occurrence=std::make_shared<const BuiltinOccurrence>(name,annotation.values());
        core.apply_builtin_occurrence(site,index,std::move(occurrence),[&]{lower_builtin_annotation(core,site,index,name,args,limits);});
        return Status::Ok;
    }
    auto resolved=annotation.resolve_with_schema(limits.validation_steps);
    if (site==AnnotationSiteKind::Type) core.apply_annotation(resolved.first,resolved.second);
    else core.apply_annotation_to_member(site,index,resolved.first,resolved.second);
    return Status::Ok;
}

DescriptorConstructionOptions projected_options(const TypeSpec& spec) {
    if (const auto* s=std::get_if<StructSpec>(&spec)) return {s->ext,s->nested};
    if (const auto* u=std::get_if<UnionSpec>(&spec)) return {u->ext,u->nested};
    const auto ext=[](Extensibility value){return value==Extensibility::Final?AggregateExt::Final:AggregateExt::Appendable;};
    if (const auto* e=std::get_if<EnumSpec>(&spec)) return {ext(e->ext),false};
    if (const auto* b=std::get_if<BitmaskSpec>(&spec)) return {ext(b->ext),false};
    return {};
}

DescriptorConstructionOptions projected_options(const TypeView& view) {
    const auto type=view.model_type();return projected_options(type.spec());
}

MemberView DynamicTypeMember::current() const {
    if (frozen_) return *frozen_;
    const auto owner=builder_.lock();if (!owner) throw std::logic_error("expired builder member");
    const auto view=owner->read_view();const auto member=view.get_member_by_name(name_,owner->limits_.validation_steps);
    if (!member) throw std::logic_error("missing builder member");
    return *member;
}

Status DynamicTypeMember::get_descriptor(MemberDescriptorProperties& out,MemberConstructionOptions& flags) const noexcept {
    return boundary([&]{
        if (!frozen_) {
            const auto owner=builder_.lock();
            if (!owner) return Status::Precondition;
            if (!owner->cached_view_ && owner->core_->get_kind()==Kind::Structure) {
                const auto draft=owner->core_->effective_member_by_name(name_,owner->limits_.validation_steps);
                if (!draft) return Status::Precondition;
                const auto type=draft->structure_field_type();
                if (draft->index()>(std::numeric_limits<std::uint32_t>::max)())
                    throw std::overflow_error("member descriptor index");
                const auto field=std::get<StructMember>(draft->definition());
                MemberDescriptorProperties next;
                next.name=field.name;
                next.id=field.id;
                next.index=static_cast<std::uint32_t>(draft->index());
                next.type.type=type;
                if (!field.optional) {
                    std::size_t steps=3000000;
                    if (const auto value=draft->structure_default(type,steps))
                        next.default_value=AnnotationLiteral::format(*type.arena(),type.node(),*value,steps);
                }
                out=std::move(next);
                flags={field.key,field.optional,field.must_understand,field.external,field.try_construct};
                return Status::Ok;
            }
        }
        const auto member=current();const auto d=member.get_descriptor();
        if (d.site.kind!=AnnotationSiteKind::StructMember && d.site.kind!=AnnotationSiteKind::UnionBranch &&
            d.site.kind!=AnnotationSiteKind::EnumLiteral && d.site.kind!=AnnotationSiteKind::BitFlag &&
            d.site.kind!=AnnotationSiteKind::AnnotationParameter) return Status::Unsupported;
        auto next=MemberDescriptorProperties::from(member);MemberConstructionOptions options;
        if (const auto* s=std::get_if<StructMember>(&d.definition)) options={s->key,s->optional,s->must_understand,s->external,s->try_construct};
        else if (const auto* u=std::get_if<UnionBranch>(&d.definition)) options={false,false,u->must_understand,u->external,u->try_construct};
        out=std::move(next);flags=options;return Status::Ok;});
}

Status DynamicTypeMember::get_custom_annotation(std::size_t index,AnnotationStringDescriptor& out) const noexcept {
    return boundary([&]{return restore_custom(current().custom_annotation(index),out);});
}

Status DynamicTypeMember::get_annotation_count(std::size_t& out) const noexcept {
    return boundary([&]{const auto member=current();out=member.custom_annotations().size()+member.builtin_occurrences().size();return Status::Ok;});
}

Status DynamicTypeMember::get_annotation(AnnotationStringDescriptor& out,std::size_t index) const noexcept {
    return boundary([&]{const auto member=current();return get_retained_annotation(member,out,index);});
}

Status DynamicTypeMember::get_verbatim_text_count(std::size_t& out) const noexcept {
    return boundary([&]{const auto member=current();out=retained_verbatim_count(member.declaring_type(),member.site());return Status::Ok;});
}

Status DynamicTypeMember::get_verbatim_text(VerbatimDescriptorValue& out,std::size_t index) const noexcept {
    return boundary([&]{const auto member=current();return retained_verbatim(member.declaring_type(),member.site(),out,index);});
}

Status DynamicTypeMember::compare_properties(const DynamicTypeMember& other,DescriptorComparisonResult& out,std::size_t steps) const noexcept {
    return boundary([&]{out=DescriptorComparison(steps).member_views(current(),other.current());return Status::Ok;});
}

Status DynamicTypeMember::equal_to(const DynamicTypeMember* other,bool& out,std::size_t steps) const noexcept {
    return boundary([&]{
        const auto a=current(); // validate even a nil-other comparison on a live handle
        if (!other) {out=false;return Status::Ok;}
        const auto b=other->current();
        if (!frozen_ && !other->frozen_ && !builder_.owner_before(other->builder_) &&
            !other->builder_.owner_before(builder_) && name_==other->name_) {
            if (!steps) return Status::OutOfResources;
            out=true;return Status::Ok;
        }
        return publish_equality(binding_member_equality(steps,a,b),out);
    });
}

} // namespace dds::xtypes::detail::binding_candidate

namespace dds::xtypes::detail::binding_candidate::modern {
[[noreturn]] void throw_binding_error(Status status) {
    switch (status) {
    case Status::Ok:break;
    case Status::BadParameter:throw InvalidArgumentError("invalid XTypes argument");
    case Status::Unsupported:throw UnsupportedError("XTypes projection not supported");
    case Status::Precondition:throw PreconditionNotMetError("XTypes precondition");
    case Status::OutOfResources:throw OutOfResourcesError("XTypes resource limit");
    case Status::NoData:throw Error("XTypes no data");
    case Status::Error:break;
    }
    throw Error("XTypes operation failed");
}
} // namespace dds::xtypes::detail::binding_candidate::modern
