// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/NameValidation.hpp>
#include <dds/xtypes/detail/DescriptorConstruction.hpp>
#include <dds/xtypes/detail/DescriptorComparison.hpp>
#include <dds/xtypes/detail/BuiltinApplication.hpp>
#include <dds/xtypes/detail/AnnotationLiteral.hpp>
#include <dds/xtypes/detail/AnnotationMemberInsertion.hpp>
#include <algorithm>
#include <limits>
#include <stdexcept>
#include <unordered_set>

namespace dds::xtypes::detail {

namespace {
void debit_descriptor_context(std::size_t& steps,std::size_t n=1) {
    if (n>steps) throw std::length_error("descriptor context budget");
    steps-=n;
}
} // namespace

std::optional<std::string> implicit_collection_descriptor_name(Kind kind,
        const std::vector<std::uint32_t>& bound,const DescriptorTypeLink& element,
        const DescriptorTypeLink& key,std::size_t steps) {
    std::string name;
    const auto append=[&](std::string_view part) {
        if (part.size()>max_name_bytes-name.size()) return false;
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
        if (named.size()>max_name_bytes || !descriptor_identifier(named,true) || !append("N_") ||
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

// Descriptor 비교: 같은 immutable TypeRef, cycle 탐색 및 누적 비교 budget을 사용한다.
DescriptorComparisonResult DescriptorComparison::types(const TypeRef& a,const TypeRef& b) {
        reset();return enqueue(a,b)?finish():DescriptorComparisonResult::NotEqual;
    }

DescriptorComparisonResult DescriptorComparison::descriptors(const TypeDescriptorProperties& a,const TypeDescriptorProperties& b) {
        reset();return properties(a,b)?finish():DescriptorComparisonResult::NotEqual;
    }

DescriptorComparisonResult DescriptorComparison::members(const MemberDescriptorProperties& a,const MemberDescriptorProperties& b) {
        reset();return properties(a,b)?finish():DescriptorComparisonResult::NotEqual;
    }

DescriptorComparisonResult DescriptorComparison::annotations(const AnnotationStringDescriptor& a,const AnnotationStringDescriptor& b) {
        reset();return annotation_properties(a,b)?finish():DescriptorComparisonResult::NotEqual;
    }

DescriptorComparisonResult DescriptorComparison::member_views(const MemberView& a,const MemberView& b) {
        reset();debit();if (a.same_declaration(b) && a.index()==b.index()) return DescriptorComparisonResult::EqualSubset;
        if (a.site().kind==AnnotationSiteKind::Discriminator || b.site().kind==AnnotationSiteKind::Discriminator ||
            a.site().kind==AnnotationSiteKind::Bitfield || b.site().kind==AnnotationSiteKind::Bitfield)
            return DescriptorComparisonResult::Unavailable;
        try {return member_properties(a,b)?finish():DescriptorComparisonResult::NotEqual;}
        catch (const UnsupportedAnnotationLiteral&) {return DescriptorComparisonResult::Unavailable;}
        catch (const std::overflow_error&) {return DescriptorComparisonResult::Unavailable;}
        catch (const std::invalid_argument&) {return DescriptorComparisonResult::Unavailable;}
    }

EqualityDecision DescriptorComparison::type_equality(const TypeRef& a,const TypeRef& b) {
        reset(true);return decision(enqueue(a,b)?finish():DescriptorComparisonResult::NotEqual);
    }

EqualityDecision DescriptorComparison::type_descriptor_equality(const TypeDescriptorProperties& a,const TypeDescriptorProperties& b) {
        reset(true);return decision(properties(a,b)?finish():DescriptorComparisonResult::NotEqual);
    }

EqualityDecision DescriptorComparison::member_descriptor_equality(const MemberDescriptorProperties& a,const MemberDescriptorProperties& b) {
        reset(true);return decision(properties(a,b)?finish():DescriptorComparisonResult::NotEqual);
    }

EqualityDecision DescriptorComparison::annotation_equality(const AnnotationStringDescriptor& a,const AnnotationStringDescriptor& b) {
        reset(true);return decision(annotation_properties(a,b)?finish():DescriptorComparisonResult::NotEqual);
    }

EqualityDecision DescriptorComparison::member_equality(const MemberView& a,const MemberView& b) {
        reset(true);debit();
        if (a.same_declaration(b) && a.index()==b.index()) return EqualityDecision::Equal;
        if (a.site().kind!=b.site().kind || a.index()!=b.index()) return EqualityDecision::NotEqual;
        if (!enqueue(a.declaring_type(),b.declaring_type())) return EqualityDecision::NotEqual;
        if (a.site().kind==AnnotationSiteKind::Discriminator || a.site().kind==AnnotationSiteKind::Bitfield) unavailable_=true;
        else try {if (!member_properties(a,b)) return EqualityDecision::NotEqual;}
        catch (const UnsupportedAnnotationLiteral&) {unavailable_=true;}
        catch (const std::overflow_error&) {unavailable_=true;}
        catch (const std::invalid_argument&) {unavailable_=true;}
        return decision(finish());
    }

bool DescriptorComparison::annotation_properties(const AnnotationStringDescriptor& a,const AnnotationStringDescriptor& b) {
        debit();if (bool(a.type())!=bool(b.type()) || a.values().size()!=b.values().size()) return false;
        auto it=b.values().begin();for (const auto& entry:a.values()) {
            if (!sequence(entry.first,it->first) || !sequence(entry.second,it->second)) return false;
            ++it;
        }
        // IDL 4.2 §§8.3.1.5, 8.3.3.1–4 define one declaration per
        // contextual builtin, independently of the constant domain at its
        // application site. The retained canonical signature and exact map
        // prove descriptor equality, not equality of native domain schemas.
        if (complete_ && (a.is_contextual_builtin_projection() || b.is_contextual_builtin_projection())) {
            if (a.type() && b.type() && !sequence(a.type()->name(),b.type()->name())) return false;
            if (a.has_retained_builtin_signature() && b.has_retained_builtin_signature()) return true;
            unavailable_=true;return true;
        }
        const auto l=a.type_ref(),r=b.type_ref();
        if (l && r) {if (!enqueue(l,r)) return false;}
        else if (a.type()!=b.type() || (complete_ && a.type())) unavailable_=true;
        return true;
    }

bool DescriptorComparison::enqueue(const TypeRef& a,const TypeRef& b) {
        debit();if (!a || !b) return bool(a)==bool(b);
        if (a.same_snapshot(b)) return true;
        if (seen_.emplace(key(a),key(b)).second) work_.emplace_back(a,b);
        return true;
    }

bool DescriptorComparison::link(const DescriptorTypeLink& a,const DescriptorTypeLink& b) {
        debit();if (!a.valid() || !b.valid()) {unavailable_=true;return true;}
        if (a.present()!=b.present()) return false;
        if (!a.present()) return true;
        if (a.type && b.type) return enqueue(a.type,b.type);
        if (a.implicit && b.implicit) return a.implicit==b.implicit;
        const auto& explicit_type=a.type?a.type:b.type;
        const auto implicit=a.implicit?a.implicit:b.implicit;
        if (binding_kind(explicit_type.spec())!=*implicit) return false;
        // An implicit link denotes an unannotated primitive, not every
        // declaration of that kind. Unrelated arena sidecars are immaterial.
        if (!explicit_type.custom_annotations({explicit_type.node(),AnnotationSiteKind::Type,0}).empty()) return false;
        if (type_sidecars(explicit_type)) unavailable_=true;
        return true;
    }

bool DescriptorComparison::properties(const TypeDescriptorProperties& a,const TypeDescriptorProperties& b) {
        return a.kind==b.kind && sequence(a.name,b.name) && sequence(a.bound,b.bound) &&
            link(a.base_type,b.base_type) && link(a.discriminator_type,b.discriminator_type) &&
            link(a.element_type,b.element_type) && link(a.key_element_type,b.key_element_type);
    }

bool DescriptorComparison::properties(const MemberDescriptorProperties& a,const MemberDescriptorProperties& b) {
        if (!sequence(a.name,b.name) || a.id!=b.id || a.index!=b.index || a.default_label!=b.default_label ||
                !sequence(a.label,b.label) || bool(a.default_value)!=bool(b.default_value)) return false;
        if (a.default_value && !sequence(*a.default_value,*b.default_value)) return false;
        return link(a.type,b.type);
    }

void DescriptorComparison::flags(const CollectionFlags& a,const CollectionFlags& b) {
        if (a.try_construct!=b.try_construct || a.external!=b.external) unavailable_=true;
        // Nondefault element/key policies without a complete annotation
        // projection are not proven equal by resolved flags alone.
        if (complete_ && (a.try_construct!=TryConstruct::Discard || b.try_construct!=TryConstruct::Discard ||
                a.external || b.external)) unavailable_=true;
    }

bool DescriptorComparison::annotation_maps(const AnnotationAttachments::List& a,const AnnotationAttachments::List& b,
            const TypeRef& owner_a,const TypeRef& owner_b) {
        debit();if (a.size()!=b.size()) return false;
        for (std::size_t i=0;i<a.size();++i) {
            debit();const auto& x=a[i];const auto& y=b[i];
            if (!sequence(x.declaration->name(),y.declaration->name())) return false;
            const auto lt=annotation_type_ref(*x.declaration,owner_a),rt=annotation_type_ref(*y.declaration,owner_b);
            if (lt && rt) {if (!enqueue(lt,rt)) return false;}
            else unavailable_=true; // a legacy adapter is not a standard type reference
            if (!x.lexical || !y.lexical) {unavailable_=true;continue;}
            if (x.lexical->size()!=y.lexical->size()) return false;
            auto other=y.lexical->begin();for (const auto& entry:*x.lexical) {
                if (!sequence(entry.first,other->first) || !sequence(entry.second,other->second)) return false;
                ++other;
            }
            // Legacy schema references cannot be declared normatively equal by name alone.
        }
        return true;
    }

bool DescriptorComparison::canonical_enum_builtin(const TypeRef& a,const TypeRef& b) {
        const auto& l=std::get<AnnotationSpec>(a.spec());
        const auto& r=std::get<AnnotationSpec>(b.spec());
        if (l.name!=r.name) return false;
        const auto* entry=find_builtin_annotation(l.name);
        if (!entry || !enum_backed_builtin_projection(entry->form)) return false;
        const std::size_t count=entry->form==BuiltinParameterForm::Verbatim?3u:1u;
        if (l.parameters.size()!=count || r.parameters.size()!=count) return false;
        // Fixed small schema construction has an explicit independent limit
        // and conservative shared work charge; no global cache or retained
        // duplicate schema. Exact comparison consumes the remaining budget.
        debit(512);
        const auto schema=make_builtin_declaration(entry->name,{{8,8},128,32,512},{4,512,128});
        const auto canonical=annotation_type_ref(*schema);
        ResolvedTypeComparison left(remaining_);
        const bool left_equal=left.compare(a,canonical);remaining_=left.remaining_steps();
        if (!left_equal) return false;
        ResolvedTypeComparison right(remaining_);
        const bool right_equal=right.compare(b,canonical);remaining_=right.remaining_steps();
        return right_equal;
    }

bool DescriptorComparison::builtin_maps(const BuiltinOccurrences& a,const BuiltinOccurrences& b,
            bool enumerated_projection,bool enum_value,bool contextual) {
        debit();
        if (a.size()!=b.size()) {if (enumerated_projection) return false;unavailable_=true;return true;}
        for (std::size_t i=0;i<a.size();++i) {
            debit();const auto& l=*a[i];const auto& r=*b[i];
            if (!sequence(l.name,r.name)) return false;
            // These fixed catalog forms have complete supported canonical
            // type projections. A catalog name identifies the same schema
            // used by get_annotation; no per-occurrence arena is needed.
            // Contextual any/range signatures remain unknown.
            const auto* entry=find_builtin_annotation(l.name);
            // For a verified enum literal, @value names the same standard
            // builtin on both sides. Its retained map has already been checked
            // against the Int32 literal value. This does not expose a generic
            // ANY DynamicType or prove arbitrary contextual descriptor equality.
            if (!entry || (!fixed_builtin_projection(entry->form) && !(enum_value && l.name=="value") &&
                    !(contextual && contextual_value_name(l.name)))) unavailable_=true;
            if (!l.lexical || !r.lexical) {unavailable_=true;continue;}
            if (l.lexical->size()!=r.lexical->size()) return false;
            if (l.lexical->size()>1024) unavailable_=true;
            auto other=r.lexical->begin();for (const auto& e:*l.lexical) {
                if (!sequence(e.first,other->first) || !sequence(e.second,other->second)) return false;
                if (e.first.size()>max_name_bytes || e.second.size()>max_annotation_literal_bytes) unavailable_=true;
                ++other;
            }
        }
        return true;
    }

bool DescriptorComparison::mixed_order(const AnnotationAttachments::List& ac,const BuiltinOccurrences& ab,
            const AnnotationAttachments::List& bc,const BuiltinOccurrences& bb) {
        debit();
        if (ac.size()!=bc.size() || ab.size()!=bb.size() || ac.empty() || ab.empty()) return true;
        if (!ac.front().order || !ab.front()->order || !bc.front().order || !bb.front()->order) {
            unavailable_=true;return true;
        }
        std::size_t ci=0,bi=0,cj=0,bj=0;
        while (ci<ac.size() || bi<ab.size()) {
            debit();
            const bool left=ci==ac.size() || (bi<ab.size() && *ab[bi]->order<*ac[ci].order);
            const bool right=cj==bc.size() || (bj<bb.size() && *bb[bj]->order<*bc[cj].order);
            if (left!=right) {
                const auto& ln=left?ab[bi]->name:ac[ci].declaration->name();
                const auto& rn=right?bb[bj]->name:bc[cj].declaration->name();
                if (!sequence(ln,rn)) return false;
                // Native-only attachments can use a reserved builtin name;
                // category identity alone cannot disprove standard equality.
                unavailable_=true;
            }
            if (left) ++bi;else ++ci;
            if (right) ++bj;else ++cj;
        }
        return true;
    }

bool DescriptorComparison::contextual_site_projection(const TypeRef& owner,AnnotationSiteKind kind,std::size_t index) {
        if (!complete_) return false;
        const bool alias=kind==AnnotationSiteKind::Type && std::holds_alternative<AliasSpec>(owner.spec());
        if (!alias && kind!=AnnotationSiteKind::StructMember && kind!=AnnotationSiteKind::UnionBranch) return false;
        debit();const auto metadata=owner.metadata();
        const MemberDefaultSite site{owner.node(),index};
        const auto target=alias?std::get<AliasSpec>(owner.spec()).base:member_default_target(owner.spec(),site).type;
        const AnnotationValue* actual_default=nullptr;const NumericRange* actual_range=nullptr;
        if (metadata) {
            const auto& p=metadata->parts();
            if (p.defaults) actual_default=alias?p.defaults->explicit_alias(owner.node()):p.defaults->explicit_at(site);
            if (p.ranges) actual_range=alias?p.ranges->declared_alias(owner.node()):p.ranges->declared_member(site);
        }
        std::optional<AnnotationValue> expected_default;NumericRange expected_range;
        try {
            for (const auto& occurrence:owner.builtin_occurrences({owner.node(),kind,index})) {
                debit();const auto& o=*occurrence;
                if (!contextual_value_name(o.name)) continue;
                if (!o.lexical || o.lexical->size()!=(o.name=="range"?2u:1u)) return false;
                const auto parse=[&](const char* key)->AnnotationValue {
                    const auto it=o.lexical->find(key);
                    if (it==o.lexical->end() || it->second.size()>max_annotation_literal_bytes) throw std::invalid_argument("contextual lexical projection");
                    auto value=AnnotationLiteral::parse(*owner.arena(),target,it->second,remaining_);
                    std::size_t bytes=1024;
                    AnnotationDeclaration::validate_constant(*owner.arena(),target,value,bytes,remaining_);
                    return value;
                };
                if (o.name=="default") expected_default=parse("value");
                else {
                    if (o.name=="range") {expected_range.min=parse("min");expected_range.max=parse("max");}
                    else if (o.name=="min") expected_range.min=parse("value");
                    else expected_range.max=parse("value");
                    validate_numeric_range(*owner.arena(),target,expected_range,remaining_);
                }
            }
            if (bool(expected_default)!=bool(actual_default) ||
                    (actual_default && *expected_default!=*actual_default)) return false;
            const bool has_range=bool(expected_range.min) || bool(expected_range.max);
            return has_range==bool(actual_range) && (!actual_range ||
                (expected_range.min==actual_range->min && expected_range.max==actual_range->max));
        } catch (const UnsupportedAnnotationLiteral&) {return false;}
        catch (const std::invalid_argument&) {return false;}
        catch (const std::overflow_error&) {return false;}
    }

bool DescriptorComparison::text_projection(const TypeRef& owner,AnnotationSiteKind kind,std::size_t index) {
        const AnnotationSite site{owner.node(),kind,index};
        const auto metadata=owner.metadata();
        const auto* actual=metadata && metadata->parts().builtin?metadata->parts().builtin->text_at(site):nullptr;
        // Decoded hash_id is not evidence of an equivalent source occurrence.
        if (actual && actual->decoded_hash_id()) return false;
        std::size_t count=0;bool unit_seen=false;
        try {
            for (const auto& occurrence:owner.builtin_occurrences(site)) {
                debit();const auto& o=*occurrence;
                if (o.name=="unit") {
                    const bool supported_site=(kind==AnnotationSiteKind::Type && std::holds_alternative<AliasSpec>(owner.spec())) ||
                        kind==AnnotationSiteKind::StructMember || kind==AnnotationSiteKind::UnionBranch;
                    if (!supported_site || unit_seen || !actual || !actual->unit()) return false;
                    const auto target=kind==AnnotationSiteKind::Type?std::get<AliasSpec>(owner.spec()).base:
                        member_default_target(owner.spec(),{owner.node(),index}).type;
                    const auto resolved=resolve_alias_node(target,[&](NodeId node)->const TypeSpec& {return owner.arena()->at(node);},remaining_);
                    const auto target_kind=binding_kind(owner.arena()->at(resolved));
                    if (!is_primitive(target_kind) && target_kind!=Kind::String8 && target_kind!=Kind::String16 && target_kind!=Kind::Enum) return false;
                    const auto values=retained_builtin_values(o,1);
                    if (!values || !sequence(*actual->unit(),std::get<std::string>((*values)[0]))) return false;
                    unit_seen=true;
                } else if (o.name=="verbatim") {
                    if (!actual || count>=actual->verbatim().size()) return false;
                    const auto values=retained_builtin_values(o,3);
                    if (!values) return false;
                    const auto& item=actual->verbatim()[count++];
                    if (!sequence(item.language,std::get<std::string>((*values)[0])) ||
                        item.placement!=static_cast<VerbatimPlacement>(std::get<std::int64_t>((*values)[1])) ||
                        !sequence(item.text,std::get<std::string>((*values)[2]))) return false;
                }
            }
            return actual?unit_seen==bool(actual->unit()) && count==actual->verbatim().size() && (unit_seen || count!=0):!unit_seen && count==0;
        } catch (const UnsupportedAnnotationLiteral&) {return false;}
        catch (const std::invalid_argument&) {return false;}
        catch (const std::overflow_error&) {return false;}
    }

bool DescriptorComparison::usage_projection(const TypeRef& owner) {
        const auto metadata=owner.metadata();
        const TypeUsageMetadata empty{};
        const auto& actual=metadata && metadata->parts().usage?metadata->parts().usage->at(owner.node()):empty;
        if (actual.representations.enclosing!=all_representations) return false;
        bool topic_seen=false,representation_seen=false;
        try {
            for (const auto& occurrence:owner.builtin_occurrences({owner.node(),AnnotationSiteKind::Type,0})) {
                debit();const auto& o=*occurrence;
                if (o.name=="topic") {
                    if (topic_seen || !actual.topic || !topic_eligible(owner.spec())) return false;
                    const auto values=retained_builtin_values(o,2);
                    if (!values) return false;
                    const TopicAnnotation expected{std::get<std::string>((*values)[0]),std::get<std::string>((*values)[1])};
                    validate_topic_annotation(expected);
                    if (!sequence(expected.name,actual.topic->name) || !sequence(expected.platform,actual.topic->platform)) return false;
                    topic_seen=true;
                } else if (o.name=="data_representation") {
                    if (representation_seen || !actual.representations.declared || !o.lexical || o.lexical->size()!=1) return false;
                    const auto found=o.lexical->find("allowed_kinds");
                    if (found==o.lexical->end() || found->second.size()>max_annotation_literal_bytes) return false;
                    debit(found->first.size());
                    const auto mask=AnnotationLiteral::parse_representation_mask(found->second,remaining_);
                    if (std::get<std::uint64_t>(mask)!=*actual.representations.declared) return false;
                    representation_seen=true;
                }
            }
            return topic_seen==bool(actual.topic) && representation_seen==bool(actual.representations.declared);
        } catch (const UnsupportedAnnotationLiteral&) {return false;}
        catch (const std::invalid_argument&) {return false;}
        catch (const std::overflow_error&) {return false;}
    }

bool DescriptorComparison::site_sidecars(const TypeRef& owner,AnnotationSiteKind kind,std::size_t index,
            bool annotations_compared) {
        const auto metadata=owner.metadata();if (!metadata) return false;
        debit();const AnnotationSite site{owner.node(),kind,index};
        const auto& p=metadata->parts();
        // At projected sites retained_annotations checks both categories.
        // Other sites and source-only details remain conservative.
        if ((kind==AnnotationSiteKind::CollectionElement || kind==AnnotationSiteKind::MapKey) &&
            p.ranges && p.ranges->declared_collection(site)) return true;
        if (annotations_compared && complete_) return !text_projection(owner,kind,index);
        return (!annotations_compared && (!owner.custom_annotations(site).empty() || !owner.builtin_occurrences(site).empty())) ||
            (p.builtin && p.builtin->text_at(site));
    }

bool DescriptorComparison::type_sidecars(const TypeRef& owner,bool annotations_compared,bool enumerated_verified,bool contextual) {
        const auto metadata=owner.metadata();if (!metadata) return false;
        if (site_sidecars(owner,AnnotationSiteKind::Type,0,annotations_compared)) return true;
        const auto& p=metadata->parts();const auto id=owner.node();
        if (complete_ && annotations_compared) {
            if (!usage_projection(owner)) return true;
        } else if (p.usage) {
            debit();const auto& u=p.usage->at(id);
            if (u.topic || u.representations.declared || u.representations.enclosing!=all_representations) return true;
        }
        switch (binding_kind(owner.spec())) {
        case Kind::Alias:
            debit();return site_sidecars(owner,AnnotationSiteKind::AliasBase) ||
                (!contextual && ((p.defaults && p.defaults->explicit_alias(id)) || (p.ranges && p.ranges->declared_alias(id))));
        case Kind::Map:
            if (site_sidecars(owner,AnnotationSiteKind::MapKey)) return true;
            [[fallthrough]];
        case Kind::Array:case Kind::Sequence:
            return site_sidecars(owner,AnnotationSiteKind::CollectionElement);
        case Kind::Union:return site_sidecars(owner,AnnotationSiteKind::Discriminator);
        case Kind::Enum:
            debit();return !enumerated_verified && p.builtin && p.builtin->enum_setting(id).present();
        default:return false; // member sites are checked separately below
        }
    }

bool DescriptorComparison::member_sidecars(const MemberView& member,bool contextual) {
        const auto owner=member.declaring_type();const auto site=member.site();
        if (site_sidecars(owner,site.kind,site.index,true)) return true;
        const auto metadata=owner.metadata();if (!metadata) return false;
        if (site.kind!=AnnotationSiteKind::StructMember && site.kind!=AnnotationSiteKind::UnionBranch) return false;
        debit();const auto& p=metadata->parts();const MemberDefaultSite member_site{site.node,site.index};
        return !contextual && ((p.defaults && p.defaults->explicit_at(member_site)) || (p.ranges && p.ranges->declared_member(member_site)));
    }

bool DescriptorComparison::enumerated_integer(const BuiltinOccurrence& occurrence,std::int64_t expected,bool signed_value) {
        if (!occurrence.lexical || occurrence.lexical->size()!=1) return false;
        const auto it=occurrence.lexical->find("value");
        if (it==occurrence.lexical->end() || it->second.size()>max_annotation_literal_bytes) return false;
        try {
            const auto v=AnnotationLiteral::parse_integer(it->second,signed_value,remaining_);
            return signed_value?std::get<std::int64_t>(v)==expected:
                expected>=0 && std::get<std::uint64_t>(v)==static_cast<std::uint64_t>(expected);
        } catch (const std::invalid_argument&) {return false;}
    }

bool DescriptorComparison::enumerated_root_projection(const TypeRef& owner,std::uint32_t bound,Extensibility ext,bool mask) {
        if (!text_projection(owner,AnnotationSiteKind::Type)) return false;
        bool bound_seen=false,ext_seen=false,ignore_seen=false;
        const auto metadata=owner.metadata();
        const auto ignore=!mask && metadata && metadata->parts().builtin?
            metadata->parts().builtin->enum_setting(owner.node()):AnnotationSetting<bool>{};
        for (const auto& occurrence:owner.builtin_occurrences({owner.node(),AnnotationSiteKind::Type,0})) {
            debit();const auto& o=*occurrence;
            if (o.name=="bit_bound") {
                if (bound_seen || !enumerated_integer(o,bound,false)) return false;
                bound_seen=true;
            } else if (o.name=="final" || o.name=="appendable" || o.name=="extensibility") {
                if (ext_seen || !o.lexical) return false;
                if (o.name=="extensibility") {
                    if (o.lexical->size()!=1) return false;
                    const auto it=o.lexical->find("value");
                    if (it==o.lexical->end()) return false;
                    debit(it->second.size());
                    // Same evaluated enum-literal scope accepted by AnnotationLiteral.
                    // Preserve lexical spelling for the later annotation-map comparison.
                    auto literal=std::string_view(it->second);
                    constexpr std::string_view absolute="::extensibility::", relative="extensibility::";
                    if (literal.substr(0,absolute.size())==absolute) literal.remove_prefix(absolute.size());
                    else if (literal.substr(0,relative.size())==relative) literal.remove_prefix(relative.size());
                    if (literal!=(ext==Extensibility::Final?"FINAL":"APPENDABLE")) return false;
                } else if (!o.lexical->empty() || (o.name=="final")!=(ext==Extensibility::Final)) return false;
                ext_seen=true;
            } else if (o.name=="ignore_literal_names" && !mask) {
                if (ignore_seen || !ignore.present() || !o.lexical) return false;
                if (o.lexical->empty()) {
                    if (ignore.argument()) return false;
                } else {
                    if (o.lexical->size()!=1 || !ignore.argument()) return false;
                    const auto it=o.lexical->find("value");if (it==o.lexical->end()) return false;
                    debit(it->second.size());
                    if (it->second!=(*ignore.argument()?"TRUE":"FALSE")) return false;
                }
                ignore_seen=true;
            } else if (o.name!="verbatim") return false; // other source metadata is not yet proven
        }
        // Bitmask bound is a Table 50 property; enum bound is not.
        return (mask || bound==32 || bound_seen) && (ext==Extensibility::Appendable || ext_seen) && ignore_seen==ignore.present();
    }

bool DescriptorComparison::enumerated_projection(const TypeRef& owner) {
        debit();
        if (const auto* e=std::get_if<EnumSpec>(&owner.spec())) {
            if (!enumerated_root_projection(owner,e->bound,e->ext,false)) return false;
            std::int64_t next=0;
            for (std::size_t i=0;i<e->literals.size();++i) {
                debit();const auto& literal=e->literals[i];bool value_seen=false,default_seen=false;
                if (!text_projection(owner,AnnotationSiteKind::EnumLiteral,i)) return false;
                for (const auto& occurrence:owner.builtin_occurrences({owner.node(),AnnotationSiteKind::EnumLiteral,i})) {
                    debit();const auto& o=*occurrence;
                    if (o.name=="value") {
                        if (value_seen || !enumerated_integer(o,literal.value,true)) return false;
                        value_seen=true;
                    } else if (o.name=="default_literal") {
                        if (default_seen || !o.lexical || !o.lexical->empty()) return false;
                        default_seen=true;
                    } else if (o.name!="verbatim") return false;
                }
                if ((!value_seen && literal.value!=next) || literal.is_default!=default_seen) return false;
                next=static_cast<std::int64_t>(literal.value)+1;
            }
            return true;
        }
        if (const auto* b=std::get_if<BitmaskSpec>(&owner.spec())) {
            if (!enumerated_root_projection(owner,b->bound,b->ext,true)) return false;
            std::uint64_t next=0;
            for (std::size_t i=0;i<b->flags.size();++i) {
                debit();const auto& flag=b->flags[i];bool position_seen=false;
                if (!text_projection(owner,AnnotationSiteKind::BitFlag,i)) return false;
                for (const auto& occurrence:owner.builtin_occurrences({owner.node(),AnnotationSiteKind::BitFlag,i})) {
                    debit();const auto& o=*occurrence;
                    if (o.name=="verbatim") continue;
                    if (o.name!="position" || position_seen || !enumerated_integer(o,flag.position,false)) return false;
                    position_seen=true;
                }
                if (!position_seen && flag.position!=next) return false;
                next=static_cast<std::uint64_t>(flag.position)+1;
            }
            return true;
        }
        return false;
    }

bool DescriptorComparison::member_properties(const MemberView& a,const MemberView& b) {
        if (!properties(MemberDescriptorProperties::from(a,remaining_),MemberDescriptorProperties::from(b,remaining_))) return false;
        const bool enumerated=complete_ && (a.site().kind==AnnotationSiteKind::EnumLiteral || a.site().kind==AnnotationSiteKind::BitFlag) &&
            a.site().kind==b.site().kind && enumerated_projection(a.declaring_type()) && enumerated_projection(b.declaring_type());
        const bool contextual_a=contextual_site_projection(a.declaring_type(),a.site().kind,a.site().index);
        const bool contextual_b=contextual_site_projection(b.declaring_type(),b.site().kind,b.site().index);
        if (!retained_annotations(a,b,a.declaring_type(),b.declaring_type(),enumerated,
                enumerated && a.site().kind==AnnotationSiteKind::EnumLiteral,contextual_a && contextual_b)) return false;
        if (member_sidecars(a,contextual_a) || member_sidecars(b,contextual_b)) unavailable_=true;
        const auto l=a.get_descriptor(),r=b.get_descriptor();
        if (l.site.kind!=r.site.kind) {unavailable_=true;return true;}
        if (const auto* s=std::get_if<StructMember>(&l.definition)) {
            const auto& t=std::get<StructMember>(r.definition);
            if (s->key!=t.key || s->optional!=t.optional || s->must_understand!=t.must_understand ||
                s->external!=t.external || s->try_construct!=t.try_construct) {if (complete_) return false;unavailable_=true;}
            if (s->non_serialized!=t.non_serialized) unavailable_=true;
        } else if (const auto* u=std::get_if<UnionBranch>(&l.definition)) {
            const auto& v=std::get<UnionBranch>(r.definition);
            if (u->external!=v.external || u->must_understand!=v.must_understand || u->try_construct!=v.try_construct) {if (complete_) return false;unavailable_=true;}
        } else if (const auto* e=std::get_if<EnumLiteral>(&l.definition)) {
            const auto& f=std::get<EnumLiteral>(r.definition);
            if (e->value!=f.value && complete_) return false;
            if (e->value!=f.value || e->is_default!=f.is_default) unavailable_=true;
        } else if (const auto* f=std::get_if<BitFlag>(&l.definition)) {
            if (f->position!=std::get<BitFlag>(r.definition).position) {
                if (complete_) return false;
                unavailable_=true;
            }
        }
        return true;
    }

bool DescriptorComparison::node(const TypeRef& a,const TypeRef& b) {
        debit();const TypeView x(a),y(b);const auto kind=x.get_kind();
        if (kind!=y.get_kind()) return false;
        if (complete_ && kind==Kind::Annotation && canonical_enum_builtin(a,b)) return true;
        if (!properties(TypeDescriptorProperties::from(x.get_descriptor()),TypeDescriptorProperties::from(y.get_descriptor()))) return false;
        const bool enumerated=complete_ && (kind==Kind::Enum || kind==Kind::Bitmask) &&
            enumerated_projection(a) && enumerated_projection(b);
        const bool contextual_a=contextual_site_projection(a,AnnotationSiteKind::Type);
        const bool contextual_b=contextual_site_projection(b,AnnotationSiteKind::Type);
        if (!retained_annotations(x,y,a,b,enumerated,false,contextual_a && contextual_b)) return false;
        // Sparse sidecars can include source-only properties that are not yet
        // reconstructable as standard annotations; keep the result conservative.
        if (type_sidecars(a,true,enumerated,contextual_a) || type_sidecars(b,true,enumerated,contextual_b)) unavailable_=true;
        // §7.5.2.2.1/.3/.4 defines ordinary collection equality by element/key
        // type and bounds. Absence of a native anonymous name alone must not
        // defeat equality. Unprojected metadata and flags remain conservative.
        if (kind==Kind::Bitset) {
            unavailable_=true;return true;
        }
        if (kind==Kind::Enum || kind==Kind::Bitmask || kind==Kind::Annotation) {
            // Different resolved enum domains/values or bit positions cannot
            // represent the same valid declaration and annotation sequence.
            // Equal resolved facts alone cannot establish equal provenance.
            if (kind==Kind::Enum) {
                const auto& l=std::get<EnumSpec>(a.spec());const auto& r=std::get<EnumSpec>(b.spec());
                if (l.bound!=r.bound || l.ext!=r.ext) {if (complete_) return false;unavailable_=true;}
                if (l.literals.size()!=r.literals.size()) return false;
                for (std::size_t i=0;i<l.literals.size();++i) {
                    debit();if (l.literals[i].value!=r.literals[i].value) {if (complete_) return false;unavailable_=true;}
                }
                if (default_literal_index(l.literals)!=default_literal_index(r.literals)) {if (complete_) return false;unavailable_=true;}
            } else if (kind==Kind::Bitmask) {
                const auto& l=std::get<BitmaskSpec>(a.spec());const auto& r=std::get<BitmaskSpec>(b.spec());
                if (l.ext!=r.ext) {if (complete_) return false;unavailable_=true;}
                if (l.flags.size()!=r.flags.size()) return false;
                for (std::size_t i=0;i<l.flags.size();++i) {
                    debit();if (l.flags[i].position!=r.flags[i].position) {if (complete_) return false;unavailable_=true;}
                }
            }
            // Compare observable member properties. A verified enumerated
            // projection permits a positive decision; unexplained provenance
            // remains unavailable.
            const auto left=x.get_all_members(remaining_),right=y.get_all_members(remaining_);
            debit(left.size());debit(right.size());if (left.size()!=right.size()) return false;
            for (std::size_t i=0;i<left.size();++i) {
                if (!properties(MemberDescriptorProperties::from(left[i],remaining_),MemberDescriptorProperties::from(right[i],remaining_)) ||
                    !retained_annotations(left[i],right[i],left[i].declaring_type(),right[i].declaring_type(),enumerated,
                        enumerated && kind==Kind::Enum)) return false;
                if (member_sidecars(left[i]) || member_sidecars(right[i])) unavailable_=true;
                if (kind==Kind::Annotation && (!left[i].get_id() || !right[i].get_id())) unavailable_=true;
            }
            if (kind!=Kind::Annotation) {
                if (!enumerated) unavailable_=true;
            }
            return true;
        }
        if (kind==Kind::Sequence) flags(std::get<SequenceSpec>(a.spec()).element_flags,std::get<SequenceSpec>(b.spec()).element_flags);
        if (kind==Kind::Array) flags(std::get<ArraySpec>(a.spec()).element_flags,std::get<ArraySpec>(b.spec()).element_flags);
        if (kind==Kind::Map) {
            const auto& l=std::get<MapSpec>(a.spec());const auto& r=std::get<MapSpec>(b.spec());flags(l.key_flags,r.key_flags);flags(l.element_flags,r.element_flags);
        }
        if (kind!=Kind::Structure && kind!=Kind::Union) return true;
        if (kind==Kind::Structure) {
            const auto& l=std::get<StructSpec>(a.spec());const auto& r=std::get<StructSpec>(b.spec());
            if (l.ext!=r.ext || l.nested!=r.nested) {if (complete_) return false;unavailable_=true;}
            if (l.autoid!=r.autoid) unavailable_=true;
        } else {
            const auto& l=std::get<UnionSpec>(a.spec());const auto& r=std::get<UnionSpec>(b.spec());
            if (l.ext!=r.ext || l.nested!=r.nested) {if (complete_) return false;unavailable_=true;}
            if (l.base || r.base || l.autoid!=r.autoid ||
                l.id_policy!=r.id_policy || l.discriminator_key!=r.discriminator_key ||
                l.discriminator_try_construct!=r.discriminator_try_construct) unavailable_=true;
        }
        const auto left=x.get_all_members(remaining_),right=y.get_all_members(remaining_);
        debit(left.size());debit(right.size());if (left.size()!=right.size()) return false;
        for (std::size_t i=0;i<left.size();++i) {
            const auto l=left[i].get_descriptor(),r=right[i].get_descriptor();
            if (l.site.kind!=r.site.kind) return false;
            const auto& lm=left[i];const auto& rm=right[i];
            const bool lc=contextual_site_projection(lm.declaring_type(),lm.site().kind,lm.site().index);
            const bool rc=contextual_site_projection(rm.declaring_type(),rm.site().kind,rm.site().index);
            if (!retained_annotations(lm,rm,lm.declaring_type(),rm.declaring_type(),false,false,lc && rc)) return false;
            if (member_sidecars(lm,lc) || member_sidecars(rm,rc)) unavailable_=true;
            try {
                if (!properties(MemberDescriptorProperties::from(left[i],remaining_),MemberDescriptorProperties::from(right[i],remaining_))) return false;
            } catch (const UnsupportedAnnotationLiteral&) {unavailable_=true;}
            catch (const std::overflow_error&) {unavailable_=true;}
            catch (const std::invalid_argument&) {unavailable_=true;}
            if (const auto* s=std::get_if<StructMember>(&l.definition)) {
                const auto& t=std::get<StructMember>(r.definition);
                if (s->key!=t.key || s->optional!=t.optional || s->must_understand!=t.must_understand ||
                    s->external!=t.external || s->try_construct!=t.try_construct) {if (complete_) return false;unavailable_=true;}
                if (s->non_serialized!=t.non_serialized) unavailable_=true;
            } else {
                const auto& u=std::get<UnionBranch>(l.definition);const auto& v=std::get<UnionBranch>(r.definition);
                if (u.external!=v.external || u.must_understand!=v.must_understand || u.try_construct!=v.try_construct) {if (complete_) return false;unavailable_=true;}
            }
        }
        return true;
    }

DescriptorComparisonResult DescriptorComparison::finish() {
        for (std::size_t i=0;i<work_.size();++i) {const auto current=work_[i];if (!node(current.first,current.second)) return DescriptorComparisonResult::NotEqual;}
        return unavailable_?DescriptorComparisonResult::Unavailable:DescriptorComparisonResult::EqualSubset;
    }

} // namespace dds::xtypes::detail
