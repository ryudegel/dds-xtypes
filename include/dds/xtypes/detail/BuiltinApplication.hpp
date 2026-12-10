#pragma once
#include "BuiltinCatalog.hpp"
#include "TypeBuilderCore.hpp"
#include "AnnotationLiteral.hpp"

namespace dds::xtypes::detail {
// IDL's any-valued builtins have no corresponding generic XTypes data kind.
// Materialize a *contextual candidate* signature using the resolved constant
// domain of this occurrence. This is not a globally declared builtin type,
// nor a claim of normative ANY reflection. Strip usage sidecars: they do not
// change the constant domain and must not recursively capture the occurrence.
inline std::shared_ptr<const AnnotationDeclaration> make_contextual_builtin_declaration(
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
inline TypeRef contextual_builtin_target(const TypeBuilderCore& builder,AnnotationSiteKind site,
        std::size_t index,std::string_view name,ArenaLimits limits) {
    if (name=="value") {
        if (site!=AnnotationSiteKind::EnumLiteral) throw std::invalid_argument("enum value target");
        validate_annotation_site(*builder.annotation_descriptor(site),{0,site,index});
        return TypeBuilderFactoryCore::get_primitive_type(Kind::Int32,limits);
    }
    return builder.annotation_constant_type(site,index);
}
inline TypeRef contextual_builtin_target(const TypeView& view,std::string_view name,ArenaLimits) {
    const auto type=view.model_type();
    const auto* alias=std::get_if<AliasSpec>(&type.spec());
    if (!alias || name=="value") throw std::invalid_argument("contextual builtin type target");
    return type.related(alias->base);
}
inline TypeRef contextual_builtin_target(const MemberView& view,std::string_view name,ArenaLimits limits) {
    const auto site=view.site().kind;
    if (name=="value") {
        if (site!=AnnotationSiteKind::EnumLiteral) throw std::invalid_argument("enum value target");
        return TypeBuilderFactoryCore::get_primitive_type(Kind::Int32,limits);
    }
    if (site!=AnnotationSiteKind::StructMember && site!=AnnotationSiteKind::UnionBranch)
        throw std::invalid_argument("contextual builtin member target");
    return view.get_type();
}
// Native application of an already resolved builtin name and indexed typed
// arguments. Not lexical lookup, a public PSM descriptor, or source duplicate
// annotation checking. Unsupported names never fall back to custom metadata.
inline void lower_builtin_annotation(TypeBuilderCore& builder,AnnotationSiteKind site,std::size_t index,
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
// Capture explicit typed arguments without pretending to recover original
// lexical spelling. Unrepresentable values retain an explicit unknown map.
inline std::optional<AnnotationLexicalValues> format_builtin_arguments(const TypeBuilderCore& builder,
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
inline void apply_builtin_annotation(TypeBuilderCore& builder,AnnotationSiteKind site,std::size_t index,
        std::string_view name,const std::vector<AnnotationArgument>& args,ArenaLimits limits) {
    // Format explicit inputs only. Invalid arguments are still rejected by
    // the lowerer; unsupported typed literals retain unknown lexical provenance.
    std::optional<AnnotationLexicalValues> lexical;
    try {lexical=format_builtin_arguments(builder,site,index,name,args,limits);}
    catch (const std::invalid_argument&) {} catch (const std::out_of_range&) {} catch (const std::bad_variant_access&) {}
    auto occurrence=std::make_shared<const BuiltinOccurrence>(std::string(name),std::move(lexical));
    builder.apply_builtin_occurrence(site,index,std::move(occurrence),[&]{lower_builtin_annotation(builder,site,index,name,args,limits);});
}
// Native adapter for fully evaluated, unquoted literal strings. No source
// expression evaluation, public AnnotationDescriptor mapping or synthetic ANY.
// Resolve every argument before invoking the common typed application path.
inline std::vector<AnnotationArgument> resolve_builtin_arguments(const TypeBuilderCore& builder,
        AnnotationSiteKind site,std::size_t index,std::string_view name,const AnnotationLexicalValues& values,
        ArenaLimits limits,std::size_t steps=1000000) {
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
inline void apply_builtin_lexical_annotation(TypeBuilderCore& builder,AnnotationSiteKind site,std::size_t index,
        std::string_view name,const AnnotationLexicalValues& values,ArenaLimits limits,std::size_t steps=1000000) {
    const auto args=resolve_builtin_arguments(builder,site,index,name,values,limits,steps);
    builder.apply_builtin_occurrence(site,index,std::make_shared<const BuiltinOccurrence>(std::string(name),values),[&]{
        lower_builtin_annotation(builder,site,index,name,args,limits);
    });
}
} // namespace dds::xtypes::detail
