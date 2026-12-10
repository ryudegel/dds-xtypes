#pragma once
#include "TypeView.hpp"
#include "AnnotationLiteral.hpp"

namespace dds::xtypes::detail {
// Internal Table 50/53 property projection, not a supported language PSM.
// Keep missing native information and unimplemented comparison distinguishable.
enum class DescriptorPropertyCheck { ValidSubset, Invalid, Unsupported };
enum class DescriptorPropertyComparison { Equal, NotEqual, TypeComparisonRequired };
inline std::string_view predefined_descriptor_name(Kind k) noexcept {
    switch (k) {
    case Kind::Boolean:return "Boolean";case Kind::Byte:return "Byte";
    case Kind::Int8:return "Int8";case Kind::UInt8:return "UInt8";
    case Kind::Int16:return "Int16";case Kind::UInt16:return "UInt16";
    case Kind::Int32:return "Int32";case Kind::UInt32:return "UInt32";
    case Kind::Int64:return "Int64";case Kind::UInt64:return "UInt64";
    case Kind::Float32:return "Float32";case Kind::Float64:return "Float64";
    case Kind::Float128:return "Float128";case Kind::Char8:return "Char8";
    case Kind::Char16:return "Char16";case Kind::String8:return "String8";
    case Kind::String16:return "String16";default:return {};
    }
}
inline bool descriptor_identifier(std::string_view name,bool scoped) noexcept {
    if (!valid_complete_name(name)) return false;
    const auto alpha=[](char c){return (c>='A' && c<='Z') || (c>='a' && c<='z');};
    for (;;) {
        const auto separator=name.find("::");const auto part=name.substr(0,separator);
        if (part.empty() || !alpha(part.front())) return false;
        for (char c:part) if (!alpha(c) && !(c>='0' && c<='9') && c!='_') return false;
        if (separator==std::string_view::npos) return true;
        if (!scoped) return false;
        name.remove_prefix(separator+2);
    }
}
// Implicit primitive element types need not allocate another arena.
struct DescriptorTypeLink {
    TypeRef type;
    std::optional<Kind> implicit;
    bool present() const noexcept {return bool(type) || bool(implicit);}
    bool valid() const noexcept {return !(type && implicit) && (!implicit || is_primitive(*implicit));}
    Kind kind(std::size_t steps=1000000) const {
        if (implicit) return *implicit;
        if (!type) return Kind::None;
        const auto resolved=type.resolve_alias(steps);return binding_kind(resolved.spec());
    }
};
inline bool descriptor_collection(Kind kind) noexcept {
    return kind==Kind::Sequence || kind==Kind::Array || kind==Kind::Map;
}
// SMART DDS implicit naming policy for Table 7. Names are bounded identifiers,
// not type fingerprints or the XCDR1 equivalent-IDL map spelling. Stop at a
// named declaration (including aliases), so recursive aggregates do not recurse.
// Each collection component has an explicit kind/arity; named bytes are hex
// encoded to avoid collisions between scope separators and underscores.
inline std::optional<std::string> implicit_collection_descriptor_name(Kind kind,
        const std::vector<std::uint32_t>& bound,const DescriptorTypeLink& element,
        const DescriptorTypeLink& key,std::size_t steps=1000000) {
    std::string name;
    const auto append=[&](std::string_view part) {
        if (part.size()>256-name.size()) return false;
        if (part.size()>steps) throw std::length_error("collection name budget");
        steps-=part.size();name.append(part);return true;
    };
    const auto number=[&](std::uint64_t value) {return append(std::to_string(value)) && append("_");};
    const auto header=[&](Kind k,const std::vector<std::uint32_t>& bounds) {
        if (!descriptor_collection(k) || bounds.empty() ||
                (k!=Kind::Array && bounds.size()!=1)) return false;
        if (!append(k==Kind::Sequence?"Sequence_":k==Kind::Array?"Array_":"Map_")) return false;
        if (k==Kind::Array && !number(bounds.size())) return false;
        for (auto b:bounds) if ((k==Kind::Array && !b) || !number(b)) return false;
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
            return header(k,{s->bound}) && self(self,{link.type.related(s->element),{}});
        if (const auto* a=std::get_if<ArraySpec>(&spec))
            return header(k,a->dimensions) && self(self,{link.type.related(a->element),{}});
        if (const auto* m=std::get_if<MapSpec>(&spec))
            return header(k,{m->bound}) && self(self,{link.type.related(m->key),{}}) && self(self,{link.type.related(m->element),{}});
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
    if (!header(kind,bound) || (kind==Kind::Map && !child(child,key)) || !child(child,element)) return {};
    name.pop_back();return name;
}
inline DescriptorPropertyComparison compare_descriptor_link(const DescriptorTypeLink& a,const DescriptorTypeLink& b) {
    using C=DescriptorPropertyComparison;
    if (!a.valid() || !b.valid()) return C::TypeComparisonRequired;
    if (a.present()!=b.present()) return C::NotEqual;
    if (!a.present() || (a.type && b.type && a.type.same_snapshot(b.type)) || (a.implicit && a.implicit==b.implicit)) return C::Equal;
    if (a.implicit && b.implicit) return C::NotEqual;
    return C::TypeComparisonRequired;
}
inline DescriptorPropertyComparison merge_descriptor_comparison(DescriptorPropertyComparison a,DescriptorPropertyComparison b) noexcept {
    using C=DescriptorPropertyComparison;
    if (a==C::NotEqual || b==C::NotEqual) return C::NotEqual;
    if (a==C::TypeComparisonRequired || b==C::TypeComparisonRequired) return C::TypeComparisonRequired;
    return C::Equal;
}
struct TypeDescriptorProperties {
    Kind kind=Kind::None;
    std::string name;
    DescriptorTypeLink base_type,discriminator_type,element_type,key_element_type;
    std::vector<std::uint32_t> bound;
    // One projection for immutable views and transitional builders. The
    // resolver returns an owning TypeRef for a direct descriptor dependency.
    template<class Resolve> static TypeDescriptorProperties from_spec(const TypeSpec& spec,Resolve&& resolve) {
        TypeDescriptorProperties out;out.kind=binding_kind(spec);out.name=std::string(binding_name(spec));
        const auto fixed=predefined_descriptor_name(out.kind);if (!fixed.empty()) out.name=std::string(fixed);
        std::visit([&](const auto& s){
            using T=std::decay_t<decltype(s)>;
            if constexpr (std::is_same_v<T,AliasSpec>) out.base_type.type=resolve(s.base);
            else if constexpr (std::is_same_v<T,StructSpec>) {if (s.base) out.base_type.type=resolve(*s.base);}
            else if constexpr (std::is_same_v<T,UnionSpec>) out.discriminator_type.type=resolve(s.discriminator);
            else if constexpr (std::is_same_v<T,StringSpec>) {out.bound={s.bound};out.element_type.implicit=s.element_kind();}
            else if constexpr (std::is_same_v<T,SequenceSpec>) {out.bound={s.bound};out.element_type.type=resolve(s.element);}
            else if constexpr (std::is_same_v<T,ArraySpec>) {out.bound=s.dimensions;out.element_type.type=resolve(s.element);}
            else if constexpr (std::is_same_v<T,MapSpec>) {out.bound={s.bound};out.element_type.type=resolve(s.element);out.key_element_type.type=resolve(s.key);}
            else if constexpr (std::is_same_v<T,BitmaskSpec>) {out.bound={s.bound};out.element_type.implicit=Kind::Boolean;}
        },spec);
        if (descriptor_collection(out.kind)) {
            const auto implicit=implicit_collection_descriptor_name(out.kind,out.bound,out.element_type,out.key_element_type);
            if (implicit) out.name=*implicit;
        }
        return out;
    }
    static TypeDescriptorProperties from(const TypeDescriptorView& view) {
        const auto type=view.type();return from_spec(view.spec(),[&](NodeId node){return type.related(node);});
    }
    DescriptorPropertyCheck check_properties(std::size_t steps=1000000) const {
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
        if (!fixed.empty()) return name==fixed?C::ValidSubset:C::Invalid;
        if (collection) {
            const auto implicit=implicit_collection_descriptor_name(kind,bound,element_type,key_element_type,steps);
            if (!implicit) return name.empty() || descriptor_identifier(name,true)?C::Unsupported:C::Invalid;
            return name==*implicit?C::ValidSubset:C::Invalid;
        }
        return descriptor_identifier(name,true)?C::ValidSubset:C::Invalid;
    }
    DescriptorPropertyComparison compare_properties(const TypeDescriptorProperties* other) const {
        using C=DescriptorPropertyComparison;
        if (!other || kind!=other->kind || name!=other->name || bound!=other->bound) return C::NotEqual;
        auto result=compare_descriptor_link(base_type,other->base_type);
        result=merge_descriptor_comparison(result,compare_descriptor_link(discriminator_type,other->discriminator_type));
        result=merge_descriptor_comparison(result,compare_descriptor_link(element_type,other->element_type));
        return merge_descriptor_comparison(result,compare_descriptor_link(key_element_type,other->key_element_type));
    }
};
struct MemberDescriptorProperties {
    std::string name;
    std::optional<std::uint32_t> id; // absent maps to MEMBER_ID_INVALID later
    DescriptorTypeLink type;
    std::optional<std::string> default_value;
    std::uint32_t index=0;
    std::vector<std::int64_t> label;
    bool default_label=false;
    static MemberDescriptorProperties from(const MemberView& view,std::size_t steps=3000000) {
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
    // Local properties only; sibling collisions, insertion and enclosing
    // type identity are validated separately by the builder/model.
    DescriptorPropertyCheck check_properties(Kind owner,bool adding,std::size_t steps=3000000) const {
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
    DescriptorPropertyComparison compare_properties(const MemberDescriptorProperties* other) const {
        if (!other || name!=other->name || id!=other->id || default_value!=other->default_value || index!=other->index || label!=other->label || default_label!=other->default_label)
            return DescriptorPropertyComparison::NotEqual;
        return compare_descriptor_link(type,other->type);
    }
};
} // namespace dds::xtypes::detail
