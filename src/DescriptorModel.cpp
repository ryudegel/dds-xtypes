#include <dds/xtypes/detail/DescriptorConstruction.hpp>
#include <dds/xtypes/detail/AnnotationLiteral.hpp>
#include <dds/xtypes/detail/AnnotationMemberInsertion.hpp>
#include <algorithm>
#include <limits>
#include <stdexcept>
#include <unordered_set>

namespace dds::xtypes::detail {

std::optional<std::string> implicit_collection_descriptor_name(Kind kind,
        const std::vector<std::uint32_t>& bound,const DescriptorTypeLink& element,
        const DescriptorTypeLink& key,std::size_t steps) {
    std::string name;
    const auto append=[&](std::string_view part) {
        if (part.size()>256-name.size()) return false;
        if (part.size()>steps) throw std::length_error("collection name budget");
        steps-=part.size();name.append(part);return true;
    };
    const auto number=[&](std::uint64_t value) {return append(std::to_string(value)) && append("_");};
    const auto header=[&](Kind k,const std::uint32_t* bounds,std::size_t count) {
        if (!descriptor_collection(k) || !count ||
                (k!=Kind::Array && count!=1)) return false;
        if (!append(k==Kind::Sequence?"Sequence_":k==Kind::Array?"Array_":"Map_")) return false;
        if (k==Kind::Array && !number(count)) return false;
        for (std::size_t i=0;i<count;++i) {
            const auto b=bounds[i];
            if ((k==Kind::Array && !b) || !number(b)) return false;
        }
        return true;
    };
    const auto child=[&](auto&& self,const DescriptorTypeLink& link)->bool {
        if (!link.valid() || !link.present()) return false;
        if (link.implicit) return append("P_") && append(predefined_descriptor_name(*link.implicit)) && append("_");
        const auto& spec=link.type.spec();const auto k=binding_kind(spec);
        if (is_primitive(k)) return append("P_") && append(predefined_descriptor_name(k)) && append("_");
        if (const auto* s=std::get_if<StringSpec>(&spec))
            return append("S_") && append(predefined_descriptor_name(k)) && append("_") && number(s->bound);
        if (const auto* s=std::get_if<SequenceSpec>(&spec))
            return header(k,&s->bound,1) && self(self,{link.type.related(s->element),{}});
        if (const auto* a=std::get_if<ArraySpec>(&spec))
            return header(k,a->dimensions.data(),a->dimensions.size()) && self(self,{link.type.related(a->element),{}});
        if (const auto* m=std::get_if<MapSpec>(&spec))
            return header(k,&m->bound,1) && self(self,{link.type.related(m->key),{}}) && self(self,{link.type.related(m->element),{}});
        const auto named=binding_name(spec);
        if (named.size()>256 || !descriptor_identifier(named,true) || !append("N_") ||
                !number(static_cast<std::uint8_t>(k)) || !number(named.size())) return false;
        constexpr char hex[]="0123456789ABCDEF";
        for (unsigned char c:named) {
            const char bytes[]={hex[c>>4],hex[c&15]};if (!append(std::string_view(bytes,2))) return false;
        }
        return append("_");
    };
    // Every recursive level appends a nonempty header before descending;
    // the 256-byte cap bounds recursion even for malformed/deep input.
    if (!header(kind,bound.data(),bound.size()) || (kind==Kind::Map && !child(child,key)) || !child(child,element)) return {};
    name.pop_back();return name;
}

DescriptorPropertyCheck TypeDescriptorProperties::check_properties_with_name(std::string_view effective_name,std::size_t steps) const {
        using C=DescriptorPropertyCheck;
        if (!base_type.valid() || !discriminator_type.valid() || !element_type.valid() || !key_element_type.valid()) return C::Invalid;
        const bool string=kind==Kind::String8 || kind==Kind::String16;
        const bool collection=kind==Kind::Sequence || kind==Kind::Array || kind==Kind::Map;
        const bool bitmask=kind==Kind::Bitmask;
        if (kind==Kind::None) return C::Invalid;
        if (kind==Kind::Bitset) return C::Unsupported;
        if (!is_primitive(kind) && !string && !collection && !bitmask && kind!=Kind::Alias && kind!=Kind::Enum && kind!=Kind::Structure && kind!=Kind::Union && kind!=Kind::Annotation) return C::Invalid;
        // An annotation schema is metadata, not a data type. Match the
        // arena dependency contract before advertising a consistent descriptor.
        for (const auto* link:{&base_type,&discriminator_type,&element_type,&key_element_type})
            if (link->present() && link->kind(steps)==Kind::Annotation) return C::Invalid;
        if (kind==Kind::Alias ? !base_type.present() : kind!=Kind::Structure && base_type.present()) return C::Invalid;
        if (kind==Kind::Structure && base_type.present() && base_type.kind(steps)!=Kind::Structure) return C::Invalid;
        if (discriminator_type.present()!=(kind==Kind::Union) || element_type.present()!=(collection || string || bitmask) || key_element_type.present()!=(kind==Kind::Map)) return C::Invalid;
        if (kind==Kind::Array) {if (bound.empty() || std::find(bound.begin(),bound.end(),0u)!=bound.end()) return C::Invalid;}
        else if (collection || string || bitmask) {if (bound.size()!=1 || (bitmask && (!bound[0] || bound[0]>64))) return C::Invalid;}
        else if (!bound.empty()) return C::Invalid;
        if (string && element_type.kind(steps)!=(kind==Kind::String8?Kind::Char8:Kind::Char16)) return C::Invalid;
        if (bitmask && element_type.kind(steps)!=Kind::Boolean) return C::Invalid;
        if (kind==Kind::Union) {
            const auto k=discriminator_type.kind(steps);
            if (k!=Kind::Enum) {try {(void)DiscriminatorDomain::primitive(k);} catch (const std::invalid_argument&) {return C::Invalid;}}
        }
        const auto fixed=predefined_descriptor_name(kind);
        if (!fixed.empty()) return effective_name==fixed?C::ValidSubset:C::Invalid;
        if (collection) {
            const auto implicit=implicit_collection_descriptor_name(kind,bound,element_type,key_element_type,steps);
            if (!implicit) return effective_name.empty() || descriptor_identifier(effective_name,true)?C::Unsupported:C::Invalid;
            return effective_name==*implicit?C::ValidSubset:C::Invalid;
        }
        return descriptor_identifier(effective_name,true)?C::ValidSubset:C::Invalid;
    }

MemberDescriptorProperties MemberDescriptorProperties::from(const MemberView& view,std::size_t steps) {
        const auto d=view.get_descriptor();
        if (d.site.kind==AnnotationSiteKind::Discriminator || d.site.kind==AnnotationSiteKind::Bitfield)
            throw std::logic_error("member descriptor mapping not implemented for this site");
        if (d.index>(std::numeric_limits<std::uint32_t>::max)()) throw std::overflow_error("member descriptor index");
        MemberDescriptorProperties out;out.name=view.get_name();out.id=d.id;out.type={d.type,d.implicit_kind};out.index=static_cast<std::uint32_t>(d.index);
        if (const auto* branch=std::get_if<UnionBranch>(&d.definition)) {
            out.default_label=branch->cases.is_default;
            for (const auto& value:branch->cases.labels) {
                if (const auto* v=std::get_if<std::int64_t>(&value)) out.label.push_back(*v);
                else {
                    const auto u=std::get<std::uint64_t>(value);
                    if (u>static_cast<std::uint64_t>((std::numeric_limits<std::int64_t>::max)())) throw std::overflow_error("signed descriptor label");
                    out.label.push_back(static_cast<std::int64_t>(u));
                }
            }
        }
        if (d.site.kind==AnnotationSiteKind::StructMember || d.site.kind==AnnotationSiteKind::UnionBranch || d.site.kind==AnnotationSiteKind::AnnotationParameter) {
            const auto selected=view.default_selection(steps);
            if (selected.value) out.default_value=AnnotationLiteral::format(*d.owner.arena(),selected.type,*selected.value,steps);
        }
        return out;
    }

DescriptorPropertyCheck MemberDescriptorProperties::check_properties(Kind owner,bool adding,std::size_t steps) const {
        using C=DescriptorPropertyCheck;
        if (!descriptor_identifier(name,false) || !type.valid() || !type.present()) return C::Invalid;
        if (owner==Kind::Alias || owner==Kind::Bitset) return C::Unsupported;
        const bool aggregate=owner==Kind::Structure || owner==Kind::Union || owner==Kind::Annotation;
        if (!aggregate && owner!=Kind::Enum && owner!=Kind::Bitmask) return C::Invalid;
        if (aggregate) {if (id?!valid_member_id(*id,MemberIdRange::StrictV13):!adding) return C::Invalid;}
        else if (id) return C::Invalid;
        if (owner==Kind::Union) {
            if (ascii_iequals(name,"discriminator") || (label.empty() && !default_label)) return C::Invalid;
            if (label.size()>steps) throw std::length_error("descriptor label budget");
            std::unordered_set<std::int64_t> seen;for (auto value:label) if (!seen.insert(value).second) return C::Invalid;
        } else if (!label.empty() || default_label) return C::Invalid;
        const auto k=type.kind(steps);
        if (k==Kind::Annotation) return C::Invalid;
        if (owner==Kind::Enum || owner==Kind::Bitmask) {
            // Table 51 specifies the containing enum itself or Boolean,
            // not an alias with a compatible underlying type. Full enum
            // owner identity and flag position require a containing type.
            const auto declared=type.type?binding_kind(type.type.spec()):*type.implicit;
            if (declared!=(owner==Kind::Enum?Kind::Enum:Kind::Boolean)) return C::Invalid;
        }
        if (owner==Kind::Annotation) {
            if (k==Kind::Bitmask) return C::Unsupported; // exact builtin owner context required
            if (!is_primitive(k) && k!=Kind::String8 && k!=Kind::String16 && k!=Kind::Enum) return C::Invalid;
        }
        if (default_value && !default_value->empty()) {
            // §7.5.2.7.3: no explicit literal exists for aggregate or
            // collection values. This is an invalid descriptor, not a gap
            // in parsing a potentially legal scalar literal.
            if (k==Kind::Structure || k==Kind::Union || k==Kind::Sequence ||
                    k==Kind::Array || k==Kind::Map || k==Kind::Bitset) return C::Invalid;
            try {
                auto constant_type=type.type;
                if (!constant_type) {
                    // Materialize the implicit primitive in a bounded local
                    // arena only for literal validation; no stored duplicate.
                    TypeArenaBuilder arena({{1,0},steps});const auto constant_node=arena.reserve_node();
                    arena.define_node(constant_node,PrimitiveSpec{*type.implicit});constant_type=TypeRef(arena.freeze(),constant_node);
                }
                auto value=AnnotationLiteral::parse(*constant_type.arena(),constant_type.node(),*default_value,steps);
                std::size_t bytes=1024*1024;
                AnnotationDeclaration::validate_constant(*constant_type.arena(),constant_type.node(),value,bytes,steps);
            } catch (const UnsupportedAnnotationLiteral&) {return C::Unsupported;}
            catch (const std::invalid_argument&) {return C::Invalid;}
        }
        return C::ValidSubset;
    }

EnumeratedInsertionPlan plan_enumerated_insertion(const TypeSpec& spec,
        const MemberDescriptorProperties& candidate,std::size_t steps) {
    using C=DescriptorPropertyCheck;
    const auto kind=binding_kind(spec);
    if (kind!=Kind::Enum && kind!=Kind::Bitmask) return {C::Unsupported,0,0};
    const auto local=candidate.check_properties(kind,true,steps);
    if (local!=C::ValidSubset) return {local,0,0};
    if (candidate.default_value && !candidate.default_value->empty()) return {C::Unsupported,0,0};
    if (const auto* e=std::get_if<EnumSpec>(&spec)) {
        const auto index=(std::min)(std::size_t(candidate.index),e->literals.size());
        const auto value=index?std::int64_t(e->literals[index-1].value)+1:0;
        if (value>(std::numeric_limits<std::int32_t>::max)() ||
                !enum_fits_holder(e->bound,static_cast<std::int32_t>(value))) return {};
        for (const auto& member:e->literals) {
            debit_descriptor_context(steps);
            if (member.name==candidate.name || member.value==value) return {};
        }
        return {C::ValidSubset,index,value};
    }
    const auto& b=std::get<BitmaskSpec>(spec);
    const auto index=(std::min)(std::size_t(candidate.index),b.flags.size());
    const auto position=index?std::uint64_t(b.flags[index-1].position)+1:0;
    if (position>=b.bound || position>=64) return {};
    for (const auto& member:b.flags) {
        debit_descriptor_context(steps);
        if (member.name==candidate.name || member.position==position) return {};
    }
    return {C::ValidSubset,index,static_cast<std::int64_t>(position)};
}

MemberInsertionPlan assess_member_insertion(const TypeView& owner,const MemberDescriptorProperties& candidate,
        std::size_t steps) {
    using C=DescriptorPropertyCheck;
    // Table 55: alias insertion has the behavior of the resolved base.
    const auto root=owner.model_type().resolve_alias(steps);const auto kind=binding_kind(root.spec());
    if (kind==Kind::Annotation) {
        const auto local=candidate.check_properties(kind,true,steps);
        if (local!=C::ValidSubset) return {local,{},0,0};
        try {
            const auto plan=plan_annotation_member_insertion(std::get<AnnotationSpec>(root.spec()),
                candidate.name,candidate.id,candidate.index,steps);
            if (!plan) return {C::Unsupported,{},0,0};
            return {C::ValidSubset,plan->id,plan->index,plan->index};
        } catch (const std::invalid_argument&) {return {};}
    }
    if (kind==Kind::Enum || kind==Kind::Bitmask) {
        const auto plan=plan_enumerated_insertion(root.spec(),candidate,steps);
        if (plan.status!=C::ValidSubset) return {plan.status,{},0,0};
        if (kind==Kind::Enum && !same_resolved_declaration(candidate.type.type,root,steps)) return {};
        return {C::ValidSubset,{},plan.index,plan.index};
    }
    if (kind!=Kind::Structure && kind!=Kind::Union) return {C::Unsupported,{},0,0};
    const auto local=candidate.check_properties(kind,true,steps);
    if (local!=C::ValidSubset) return {local,{},0,0};
    const auto* structure=std::get_if<StructSpec>(&root.spec());
    const auto* union_type=std::get_if<UnionSpec>(&root.spec());
    const auto local_count=structure?structure->members.size():union_type->branches.size();
    const auto siblings=owner.get_all_members(steps);
    debit_descriptor_context(steps,siblings.size());
    const auto prefix=siblings.size()-local_count;
    const auto insertion=(std::min)(std::size_t(candidate.index),siblings.size());
    // Existing base declarations cannot be shifted by editing the derived type.
    if (insertion<prefix) return {C::Unsupported,{},0,0};
    const bool reserve_zero=union_type && union_type->id_policy==UnionIdPolicy::ReserveZero;
    if (union_type && ascii_iequals(candidate.name,"discriminator")) return {};
    if (candidate.id && reserve_zero && *candidate.id==0) return {};
    std::optional<std::uint32_t> largest;
    std::optional<DiscriminatorDomain> domain;
    std::unordered_set<std::uint64_t> proposed_labels;
    try {
        if (union_type) {
            const auto disc=root.related(union_type->discriminator).resolve_alias(steps);
            if (const auto* e=std::get_if<EnumSpec>(&disc.spec())) {
                debit_descriptor_context(steps,e->literals.size());
                domain=DiscriminatorDomain::enumeration(e->literals,e->literals.size());
            } else domain=DiscriminatorDomain::primitive(binding_kind(disc.spec()));
            for (auto label:candidate.label) {
                debit_descriptor_context(steps);
                proposed_labels.insert(domain->normalize(label));
            }
        }
        for (const auto& sibling:siblings) {
            const auto sid=sibling.get_id();
            if (!sid) throw std::logic_error("aggregate sibling without ID");
            if (candidate.id==sid || candidate.name==sibling.get_name()) return {};
            if (!largest || *sid>*largest) largest=sid;
            if (domain) {
                const auto declaring=sibling.declaring_type();
                const auto& branch=std::get<UnionSpec>(declaring.spec()).branches.at(sibling.site().index);
                if (candidate.default_label && branch.cases.is_default) return {};
                for (const auto& label:branch.cases.labels) {
                    debit_descriptor_context(steps);
                    if (proposed_labels.count(domain->normalize(label))) return {};
                }
            }
        }
    } catch (const std::invalid_argument&) {return {};}
    auto id=candidate.id;
    if (!id) {
        if (largest && *largest>=max_application_member_id) return {};
        id=largest?*largest+1u:(reserve_zero?1u:0u);
    }
    return {C::ValidSubset,id,insertion-prefix,insertion};
}

DescriptorPropertyCheck check_existing_member_descriptor(const MemberView& member,std::size_t steps) {
    using C=DescriptorPropertyCheck;
    const auto site=member.site().kind;
    if (site==AnnotationSiteKind::Bitfield || site==AnnotationSiteKind::Discriminator) return C::Unsupported;
    const auto owner=member.declaring_type();const auto kind=binding_kind(owner.spec());
    const auto descriptor=MemberDescriptorProperties::from(member,steps);
    const auto local=descriptor.check_properties(kind,false,steps);
    if (kind==Kind::Annotation && local==C::Unsupported && descriptor.type.type) {
        const auto& spec=std::get<AnnotationSpec>(owner.spec());
        const auto resolved=descriptor.type.type.resolve_alias(steps);
        if (representation_mask_parameter(spec.name,spec.parameters.size(),descriptor.name,resolved.spec()) &&
                descriptor.id && valid_member_id(*descriptor.id,MemberIdRange::StrictV13) && !descriptor.default_value &&
                descriptor.label.empty() && !descriptor.default_label && descriptor_identifier(descriptor.name,false)) return C::ValidSubset;
    }
    if (local!=C::ValidSubset) return local;
    if (kind==Kind::Enum && (!descriptor.type.type || !descriptor.type.type.same_snapshot(owner))) return C::Invalid;
    if (kind==Kind::Bitmask) {
        const auto& spec=std::get<BitmaskSpec>(owner.spec());
        if (member.site().index>=spec.flags.size() || spec.flags[member.site().index].position>=spec.bound) return C::Invalid;
    }
    return C::ValidSubset;
}

DescriptorPropertyCheck check_type_descriptor_context_with_name(const TypeDescriptorProperties& descriptor,
        std::string_view effective_name,std::size_t steps) {
    using C=DescriptorPropertyCheck;
    const auto local=descriptor.check_properties_with_name(effective_name,steps);
    if (local==C::Invalid || descriptor.kind!=Kind::Map) return local;
    // Match the current arena-supported key subset, not every legal IDL key.
    switch (descriptor.key_element_type.kind(steps)) {
    case Kind::Int8:case Kind::UInt8:case Kind::Int16:case Kind::UInt16:
    case Kind::Int32:case Kind::UInt32:case Kind::Int64:case Kind::UInt64:
    case Kind::String8:case Kind::String16:return local;
    default:return C::Unsupported;
    }
}

DescriptorPropertyCheck check_type_descriptor_context_with_name(const TypeDescriptorProperties& d,
        DescriptorConstructionOptions options,std::string_view effective_name,std::size_t steps) {
    using C=DescriptorPropertyCheck;
    const auto flags=check_type_descriptor_options(d.kind,options);
    if (flags==C::Invalid) return C::Invalid;
    const auto local=check_type_descriptor_context_with_name(d,effective_name,steps);
    if (local==C::Invalid) return C::Invalid;
    if (d.kind==Kind::Structure && d.base_type.type) {
        const auto base=d.base_type.type.resolve_alias(steps);
        const auto* structure=std::get_if<StructSpec>(&base.spec());
        if (!structure || structure->ext!=options.extensibility) return C::Invalid;
    }
    return local==C::Unsupported || flags==C::Unsupported?C::Unsupported:C::ValidSubset;
}

DescriptorPropertyCheck check_member_descriptor_properties(const MemberDescriptorProperties& d,
        MemberConstructionOptions options,Kind owner,bool adding,std::size_t steps) {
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

std::unique_ptr<TypeBuilderCore> create_descriptor_builder(const TypeDescriptorProperties& d,ArenaLimits limits,
        DescriptorConstructionOptions options) {
    using C=DescriptorPropertyCheck;
    const bool collection=descriptor_collection(d.kind);
    // Empty name on creation is the existing native automatic-name extension.
    // A detached reflected descriptor must carry the actual generated name.
    const auto check=[&] {
        if (collection && d.name.empty()) {
            const auto name=implicit_collection_descriptor_name(d.kind,d.bound,d.element_type,d.key_element_type,limits.validation_steps);
            if (name) {
                return check_type_descriptor_context_with_name(d,options,*name,limits.validation_steps);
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

void add_descriptor_member(TypeBuilderCore& builder,const MemberDescriptorProperties& d,ArenaLimits limits,
        MemberConstructionOptions options) {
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
