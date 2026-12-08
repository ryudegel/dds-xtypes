#pragma once
#include "DescriptorContext.hpp"
#include "TypeBuilderCore.hpp"

namespace dds::xtypes::detail {
// Internal construction options for Annex C fields absent from Tables 50/53.
// Not a public C++ mapping; no collection name or annotation type is invented.
struct DescriptorConstructionOptions {
    AggregateExt extensibility=AggregateExt::Appendable;
    bool nested=false;
};
struct MemberConstructionOptions {
    bool key=false,optional=false,must_understand=false,shared=false;
    TryConstruct try_construct=TryConstruct::Discard;
};
inline DescriptorPropertyCheck check_type_descriptor_options(Kind kind,DescriptorConstructionOptions options) noexcept {
    using C=DescriptorPropertyCheck;
    if (options.extensibility!=AggregateExt::Final && options.extensibility!=AggregateExt::Appendable &&
        options.extensibility!=AggregateExt::Mutable) return C::Invalid;
    if (kind==Kind::Structure || kind==Kind::Union) return C::ValidSubset;
    if (kind==Kind::Enum || kind==Kind::Bitmask)
        return options.nested || options.extensibility==AggregateExt::Mutable?C::Unsupported:C::ValidSubset;
    // No storage for these options on other kinds; report the gap.
    return options.nested || options.extensibility!=AggregateExt::Appendable?C::Unsupported:C::ValidSubset;
}
inline DescriptorPropertyCheck check_member_descriptor_options(Kind owner,MemberConstructionOptions options) noexcept {
    using C=DescriptorPropertyCheck;
    if (options.try_construct!=TryConstruct::Discard && options.try_construct!=TryConstruct::UseDefault &&
        options.try_construct!=TryConstruct::Trim) return C::Invalid;
    if (owner==Kind::Structure) return options.key && options.optional?C::Invalid:C::ValidSubset;
    if (owner==Kind::Union) return options.key || options.optional || options.must_understand?C::Invalid:C::ValidSubset;
    if (owner==Kind::Annotation) return options.key || options.optional || options.must_understand || options.shared ||
        options.try_construct!=TryConstruct::Discard?C::Invalid:C::ValidSubset;
    return options.key || options.optional || options.must_understand || options.shared ||
        options.try_construct!=TryConstruct::Discard?C::Unsupported:C::ValidSubset;
}
class UnsupportedDescriptorConstruction : public std::logic_error {
public:
    UnsupportedDescriptorConstruction():std::logic_error("descriptor construction not supported") {}
};
inline TypeRef materialize_descriptor_link(const DescriptorTypeLink& link,ArenaLimits limits) {
    if (!link.valid() || !link.present()) throw std::invalid_argument("descriptor type link");
    return link.type?link.type:TypeBuilderFactoryCore::get_primitive_type(*link.implicit,limits);
}
inline std::unique_ptr<TypeBuilderCore> create_descriptor_builder(const TypeDescriptorProperties& d,ArenaLimits limits,
        DescriptorConstructionOptions options={}) {
    using C=DescriptorPropertyCheck;
    const auto check=check_type_descriptor_context(d,limits.validation_steps);
    const bool collection=d.kind==Kind::Array || d.kind==Kind::Sequence || d.kind==Kind::Map;
    if (check==C::Invalid) throw std::invalid_argument("inconsistent type descriptor");
    // Native anonymous collections are representable; arbitrary names are not.
    if (collection && !d.name.empty()) throw UnsupportedDescriptorConstruction();
    if (check==C::Unsupported && !collection) throw UnsupportedDescriptorConstruction();
    const auto option_check=check_type_descriptor_options(d.kind,options);
    if (option_check==C::Invalid) throw std::invalid_argument("descriptor extensibility");
    if (option_check==C::Unsupported) throw UnsupportedDescriptorConstruction();
    if (is_primitive(d.kind)) {
        auto b=TypeBuilderFactoryCore::create_type(limits);b->define_type(PrimitiveSpec{d.kind});return b;
    }
    if (d.kind==Kind::String8 || d.kind==Kind::String16) return TypeBuilderFactoryCore::create_string_builder(d.kind,d.bound.at(0),limits);
    if (collection) {
        const auto element=materialize_descriptor_link(d.element_type,limits);
        if (d.kind==Kind::Sequence) return TypeBuilderFactoryCore::create_sequence_builder(element,d.bound.at(0),limits);
        if (d.kind==Kind::Array) return TypeBuilderFactoryCore::create_array_builder(element,d.bound,limits);
        const auto key=materialize_descriptor_link(d.key_element_type,limits);
        auto b=TypeBuilderFactoryCore::create_map_builder(key,element,d.bound.at(0),limits);
        (void)b->build();return b; // reject unsupported key types now
    }
    auto b=TypeBuilderFactoryCore::create_type(limits);
    if (d.kind==Kind::Alias) {
        auto base=b->import_type(materialize_descriptor_link(d.base_type,limits));
        b->define_type(AliasSpec{d.name,b->local_id(base)},{base});
    } else if (d.kind==Kind::Structure) {
        std::optional<NodeId> parent;std::vector<TypeGraphDraft::Id> deps;
        if (d.base_type.present()) {auto base=b->import_type(materialize_descriptor_link(d.base_type,limits));parent=b->local_id(base);deps.push_back(base);}
        b->define_type(StructSpec{d.name,options.extensibility,parent,{},options.nested},deps);
    } else if (d.kind==Kind::Union) {
        auto disc=b->import_type(materialize_descriptor_link(d.discriminator_type,limits));
        b->define_type(UnionSpec{d.name,options.extensibility,b->local_id(disc),{},false,options.nested},{disc});
    } else if (d.kind==Kind::Annotation) {
        if (options.nested || options.extensibility!=AggregateExt::Appendable) throw UnsupportedDescriptorConstruction();
        b->define_type(AnnotationSpec{d.name,{}});
    } else if (d.kind==Kind::Enum || d.kind==Kind::Bitmask) {
        if (options.extensibility==AggregateExt::Mutable || options.nested) throw UnsupportedDescriptorConstruction();
        const auto ext=options.extensibility==AggregateExt::Final?Extensibility::Final:Extensibility::Appendable;
        if (d.kind==Kind::Enum) b->define_type(EnumSpec{d.name,32,ext,{}});
        else b->define_type(BitmaskSpec{d.name,d.bound.at(0),ext,{}});
    } else throw UnsupportedDescriptorConstruction();
    if (d.kind!=Kind::Union && d.kind!=Kind::Enum) (void)b->build();
    return b;
}
inline void add_descriptor_member(TypeBuilderCore& builder,const MemberDescriptorProperties& d,ArenaLimits limits,
        MemberConstructionOptions options={}) {
    using C=DescriptorPropertyCheck;
    const auto kind=builder.get_kind();const auto check=d.check_properties(kind,true,limits.validation_steps);
    if (check==C::Unsupported) throw UnsupportedDescriptorConstruction();
    if (check==C::Invalid) throw std::invalid_argument("inconsistent member descriptor");
    const auto option_check=check_member_descriptor_options(kind,options);
    if (option_check==C::Invalid) throw std::invalid_argument("inconsistent member flags");
    if (option_check==C::Unsupported) throw UnsupportedDescriptorConstruction();
    if (kind!=Kind::Structure && kind!=Kind::Union && kind!=Kind::Annotation) throw UnsupportedDescriptorConstruction();
    const auto type=materialize_descriptor_link(d.type,limits);
    std::optional<AnnotationValue> value;
    if (d.default_value && !d.default_value->empty()) {
        auto steps=limits.validation_steps;
        value=AnnotationLiteral::parse(*type.arena(),type.node(),*d.default_value,steps);
    }
    if (kind==Kind::Annotation) {
        if (options.key || options.optional || options.must_understand || options.shared || options.try_construct!=TryConstruct::Discard)
            throw std::invalid_argument("annotation member flags");
        builder.insert_annotation_member(d.index,d.name,d.id,type,value,limits.validation_steps);return;
    }
    const auto position=builder.aggregate_insertion(d.name,d.id,d.index,limits.validation_steps);
    if (kind==Kind::Structure) {
        StructMember m{position.first,d.name,0,options.key,options.optional,
            options.key || options.must_understand,options.shared,options.try_construct};
        builder.insert_aggregate_member(position.second,std::move(m),type,value);
    } else {
        if (options.key || options.optional || options.must_understand) throw std::invalid_argument("union branch flags");
        UnionCaseLabels cases;cases.is_default=d.default_label;
        for (auto label:d.label) cases.labels.emplace_back(label);
        UnionBranch m{position.first,d.name,0,std::move(cases),options.shared,false,options.try_construct};
        builder.insert_aggregate_member(position.second,std::move(m),type,value);
    }
}
} // namespace dds::xtypes::detail
