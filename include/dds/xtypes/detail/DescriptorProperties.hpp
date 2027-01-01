// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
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
// XTypes implicit naming policy for Table 7. Names are bounded identifiers,
// not type fingerprints or the XCDR1 equivalent-IDL map spelling. Stop at a
// named declaration (including aliases), so recursive aggregates do not recurse.
// Each collection component has an explicit kind/arity; named bytes are hex
// encoded to avoid collisions between scope separators and underscores.
std::optional<std::string> implicit_collection_descriptor_name(Kind kind,
        const std::vector<std::uint32_t>& bound,const DescriptorTypeLink& element,
        const DescriptorTypeLink& key,std::size_t steps=1000000);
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
        return check_properties_with_name(name,steps);
    }
    // 내부 construction 경로의 자동 이름만 빌려 검사한다. 원본 descriptor를 복사하지 않는다.
    DescriptorPropertyCheck check_properties_with_name(std::string_view effective_name,std::size_t steps) const;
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
    static MemberDescriptorProperties from(const MemberView& view,std::size_t steps=3000000);
    // Local properties only; sibling collisions, insertion and enclosing
    // type identity are validated separately by the builder/model.
    DescriptorPropertyCheck check_properties(Kind owner,bool adding,std::size_t steps=3000000) const;
    DescriptorPropertyComparison compare_properties(const MemberDescriptorProperties* other) const {
        if (!other || name!=other->name || id!=other->id || default_value!=other->default_value || index!=other->index || label!=other->label || default_label!=other->default_label)
            return DescriptorPropertyComparison::NotEqual;
        return compare_descriptor_link(type,other->type);
    }
};
} // namespace dds::xtypes::detail
