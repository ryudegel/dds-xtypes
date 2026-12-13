#pragma once
#include "DescriptorContext.hpp"
#include "TypeBuilderCore.hpp"

namespace dds::xtypes::detail {
// Internal construction options for Annex C fields absent from Tables 50/53.
// Not a public C++ mapping; collection names follow the explicit local policy.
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
    if (kind==Kind::Enum || kind==Kind::Bitmask) {
        if (options.extensibility==AggregateExt::Mutable) return C::Invalid;
        return options.nested?C::Unsupported:C::ValidSubset;
    }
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
// 상속된 구조체의 새 멤버는 자체 key를 선언할 수 없다. 조회와 편집에서 같은 판정을 사용한다.
inline bool permits_member_key(const TypeSpec& owner,MemberConstructionOptions options) noexcept {
    const auto* structure=std::get_if<StructSpec>(&owner);
    return !options.key || !structure || !structure->base;
}
// A single local assessment for status/out, exception, and construction paths.
// This does not validate all contextual sibling or owner identity constraints.
inline DescriptorPropertyCheck check_member_descriptor_properties(const MemberDescriptorProperties& d,
        MemberConstructionOptions options,Kind owner,bool adding,std::size_t steps=3000000) {
    using C=DescriptorPropertyCheck;
    const auto flags=check_member_descriptor_options(owner,options);
    if (flags==C::Invalid || (owner==Kind::Structure && options.optional && d.default_value && !d.default_value->empty()))
        return C::Invalid;
    const auto local=d.check_properties(owner,adding,steps);
    if (local==C::Invalid) return C::Invalid;
    // The current enumerated construction path cannot apply a descriptor
    // default literal as a numeric value or a bit position.
    if (adding && (owner==Kind::Enum || owner==Kind::Bitmask) && d.default_value && !d.default_value->empty())
        return C::Unsupported;
    return local==C::Unsupported || flags==C::Unsupported?C::Unsupported:C::ValidSubset;
}
// Table 12 requires a derived structure to match its base extensibility.
// Share the contextual check between construction and both bindings.
inline DescriptorPropertyCheck check_type_descriptor_context(const TypeDescriptorProperties& d,
        DescriptorConstructionOptions options,std::size_t steps=1000000) {
    using C=DescriptorPropertyCheck;
    const auto flags=check_type_descriptor_options(d.kind,options);
    if (flags==C::Invalid) return C::Invalid;
    const auto local=check_type_descriptor_context(d,steps);
    if (local==C::Invalid) return C::Invalid;
    if (d.kind==Kind::Structure && d.base_type.type) {
        const auto base=d.base_type.type.resolve_alias(steps);
        const auto* structure=std::get_if<StructSpec>(&base.spec());
        if (!structure || structure->ext!=options.extensibility) return C::Invalid;
    }
    return local==C::Unsupported || flags==C::Unsupported?C::Unsupported:C::ValidSubset;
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
    const bool collection=descriptor_collection(d.kind);
    // Empty name on creation is the existing native automatic-name extension.
    // A detached reflected descriptor must carry the actual generated name.
    const auto check=[&] {
        if (collection && d.name.empty()) {
            const auto name=implicit_collection_descriptor_name(d.kind,d.bound,d.element_type,d.key_element_type,limits.validation_steps);
            if (name) {
                auto normalized=d;normalized.name=*name;
                return check_type_descriptor_context(normalized,options,limits.validation_steps);
            }
        }
        return check_type_descriptor_context(d,options,limits.validation_steps);
    }();
    if (check==C::Invalid) throw std::invalid_argument("inconsistent type descriptor");
    if (check==C::Unsupported && (!collection || !d.name.empty())) throw UnsupportedDescriptorConstruction();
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
    const auto kind=builder.member_edit_kind(limits.validation_steps);
    const auto check=check_member_descriptor_properties(d,options,kind,true,limits.validation_steps);
    if (check==C::Invalid) throw std::invalid_argument("inconsistent member descriptor");
    if (check==C::Unsupported) throw UnsupportedDescriptorConstruction();
    if (kind==Kind::Structure && options.key) {
        const auto spec=builder.member_edit_descriptor(limits.validation_steps);
        if (!permits_member_key(*spec,options)) throw std::invalid_argument("derived structure declares key");
    }
    if (kind==Kind::Enum || kind==Kind::Bitmask) {
        // The descriptor index is declaration order, NOT the numeric value or
        // bit position. Table 55 does not expose a separate value/position
        // field. This candidate uses IDL implicit progression from the
        // preceding declaration (without renumbering retained declarations).
        // Native explicit-value insertion remains a separate operation.
        const auto spec=builder.member_edit_descriptor(limits.validation_steps);
        const auto plan=plan_enumerated_insertion(*spec,d,limits.validation_steps);
        if (plan.status==C::Invalid) throw std::invalid_argument("enumerated insertion");
        if (plan.status==C::Unsupported) throw UnsupportedDescriptorConstruction();
        if (const auto* e=std::get_if<EnumSpec>(spec.get())) {
            // Table 4 forbids a frozen empty enum; the first descriptor must
            // still have a non-nil type (7.5.2.7.10). The graph transaction
            // validates the prospective result against that supplied type.
            if (e->literals.empty()) {
                builder.insert_enumerated_member(plan.index,EnumLiteral{d.name,static_cast<std::int32_t>(plan.value)},d.type.type);
                return;
            }
            if (!same_resolved_declaration(d.type.type,builder.member_edit_type(limits.validation_steps),limits.validation_steps))
                throw std::invalid_argument("enumeration descriptor owner");
            builder.insert_enumerated_member(plan.index,EnumLiteral{d.name,static_cast<std::int32_t>(plan.value)});
        } else {
            builder.insert_enumerated_member(plan.index,BitFlag{d.name,static_cast<std::uint32_t>(plan.value)});
        }
        return;
    }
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
