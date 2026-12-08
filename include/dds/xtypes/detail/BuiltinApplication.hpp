#pragma once
#include "BuiltinCatalog.hpp"
#include "TypeBuilderCore.hpp"

namespace dds::xtypes::detail {
// Native application of an already resolved builtin name and indexed typed
// arguments. Not lexical lookup, a public PSM descriptor, or source duplicate
// annotation checking. Unsupported names never fall back to custom metadata.
inline void apply_builtin_annotation(TypeBuilderCore& builder,AnnotationSiteKind site,std::size_t index,
        std::string_view name,const std::vector<AnnotationArgument>& args,ArenaLimits limits) {
    const auto* entry=find_builtin_annotation(name);
    if (!entry) throw std::invalid_argument("unknown builtin annotation");
    const auto spec=builder.descriptor();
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
        if (name=="default") {
            if (alias) builder.set_alias_default(clone_annotation_value(*values[0]));
            else builder.set_member_default(index,*values[0]);
            return;
        }
        for (std::size_t i=0;i<count;++i) (void)compare_range_value(*values[i],*values[i]);
        const auto prior=alias?builder.alias_range():builder.effective_member_by_index(
            builder.effective_member_count()-builder.declared_member_count()+index).value().declared_range();
        NumericRange range=prior?*prior:NumericRange{};
        if (name=="range") {range.min=clone_annotation_value(*values[0]);range.max=clone_annotation_value(*values[1]);}
        else if (name=="min") range.min=clone_annotation_value(*values[0]);
        else range.max=clone_annotation_value(*values[0]);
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
        if (const auto* e=std::get_if<EnumSpec>(spec.get())) validate_enum(e->name,bound,e->ext,e->literals);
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
        const auto a=name=="try_construct"?action():AnnotationSetting<TryConstruct>{};
        const auto e=name=="external"?boolean():AnnotationSetting<bool>{};
        if (branch) builder.apply_union_branch_annotations(index,a,e);
        else builder.apply_collection_annotations(site,a,e);
        return;
    }
    if (discriminator) {
        require(name=="key" || name=="try_construct");
        builder.apply_union_discriminator_annotations(name=="key"?boolean():AnnotationSetting<bool>{},
            name=="try_construct"?action():AnnotationSetting<TryConstruct>{});return;
    }
    throw std::invalid_argument("builtin annotation target");
}
} // namespace dds::xtypes::detail
