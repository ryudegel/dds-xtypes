// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "Psm2012TypeKind.hpp"
#include "TypeBuilderCore.hpp"
#include "DescriptorComparison.hpp"
#include <type_traits>

namespace dds::xtypes::detail::psm2012 {
// Internal candidate for the 2012 ISO C++ reference/type-construction layer.
// Do not publish as the normative TDynamicType/Reference/Annotation surface.
class UnsupportedProjection : public std::logic_error {
public:
    UnsupportedProjection():std::logic_error("unsupported 2012 PSM projection") {}
};
class TypeReference {
public:
    TypeReference()=default;
    explicit TypeReference(TypeRef type):type_(std::move(type)) {
        if (type_ && !project_type(type_)) throw UnsupportedProjection();
    }
    bool is_nil() const noexcept {return !type_;}
    TypeKindCode kind() const {return *project_type(type_);}
    // A native name is not necessarily the old PSM name. Keep this distinction
    // explicit until primitive and implicit collection naming are settled.
    std::string native_name() const {return std::string(native_name_view());}
    std::string_view native_name_view() const & {
        require_type();const auto fixed=predefined_descriptor_name(binding_kind(type_.spec()));
        return fixed.empty()?binding_name(type_.spec()):fixed;
    }
    std::string_view native_name_view() const && = delete;
    bool same_reference(const TypeReference& other) const {
        return is_nil()?other.is_nil():type_.same_snapshot(other.type_);
    }
    EqualityDecision compare_projection(const TypeReference& other,std::size_t steps=1000000) const {
        if (is_nil() || other.is_nil()) return is_nil()==other.is_nil()?EqualityDecision::Equal:EqualityDecision::NotEqual;
        return DescriptorComparison(steps).type_equality(type_,other.type_);
    }
    // Internal interoperability boundary. The returned handle owns the same
    // immutable snapshot, including all retained annotation metadata.
    TypeRef model_type() const {require_type();return type_;}
protected:
    void require_type() const {if (!type_) throw std::invalid_argument("nil type reference");}
private:
    TypeRef type_;
};
inline bool isPrimitiveType(const TypeReference& type) {return has_category(type.kind(),TypeKindCode::Primitive);}
inline bool isConstructedType(const TypeReference& type) {return has_category(type.kind(),TypeKindCode::Constructed);}
inline bool isCollectionType(const TypeReference& type) {return has_category(type.kind(),TypeKindCode::Collection);}
inline bool isAggregationType(const TypeReference& type) {return has_category(type.kind(),TypeKindCode::Aggregation);}
// Only unambiguous primitive mappings. uint8_t, wchar_t, char16_t/char32_t
// and long double are intentionally not inferred from platform widths.
template<class T> constexpr std::optional<Kind> primitive_kind() noexcept {
    if constexpr (std::is_same_v<T,bool>) return Kind::Boolean;
    else if constexpr (std::is_same_v<T,std::int16_t>) return Kind::Int16;
    else if constexpr (std::is_same_v<T,std::uint16_t>) return Kind::UInt16;
    else if constexpr (std::is_same_v<T,std::int32_t>) return Kind::Int32;
    else if constexpr (std::is_same_v<T,std::uint32_t>) return Kind::UInt32;
    else if constexpr (std::is_same_v<T,std::int64_t>) return Kind::Int64;
    else if constexpr (std::is_same_v<T,std::uint64_t>) return Kind::UInt64;
    else if constexpr (std::is_same_v<T,float> && std::numeric_limits<float>::is_iec559 && std::numeric_limits<float>::digits==24 && sizeof(float)==4) return Kind::Float32;
    else if constexpr (std::is_same_v<T,double> && std::numeric_limits<double>::is_iec559 && std::numeric_limits<double>::digits==53 && sizeof(double)==8) return Kind::Float64;
    else if constexpr (std::is_same_v<T,char> && std::numeric_limits<unsigned char>::digits==8) return Kind::Char8;
    else return std::nullopt;
}
template<class T> TypeReference primitive_type(ArenaLimits limits) {
    constexpr auto kind=primitive_kind<T>();
    if constexpr (!kind) throw UnsupportedProjection();
    else return TypeReference(TypeBuilderFactoryCore::get_primitive_type(*kind,limits));
}
inline std::uint32_t native_bound(std::uint32_t bound) {
    const auto value=resolve_bound(bound);if (!value) throw UnsupportedProjection();return *value;
}
class CollectionReference : public TypeReference {
public:
    explicit CollectionReference(TypeRef type):TypeReference(std::move(type)) {
        (void)bounds(*this);
    }
    std::uint32_t bounds() const {return bounds(*this);}
    static std::uint32_t bounds(const TypeReference& value) {
        // 단일 bounds()는 지원된 문자열/시퀀스/맵에만 적용하며 배열 차원을 축소하지 않는다.
        const auto ref=value.model_type();
        if (!isCollectionType(value) || value.kind()==TypeKindCode::Array) throw UnsupportedProjection();
        const auto values=TypeDescriptorView(ref).bounds();
        if (values.size()!=1) throw UnsupportedProjection();
        const auto bound=project_bound(values.front());if (!bound) throw UnsupportedProjection();return *bound;
    }
};
class SequenceReference final : public CollectionReference {
public:
    explicit SequenceReference(TypeRef type):CollectionReference(std::move(type)) {
        if (kind()!=TypeKindCode::Sequence) throw std::invalid_argument("sequence type required");
    }
    SequenceReference(const TypeReference& element,std::uint32_t bound,ArenaLimits limits)
        :SequenceReference(TypeBuilderFactoryCore::create_sequence_type(element.model_type(),native_bound(bound),limits)) {}
    SequenceReference(const TypeReference& element,ArenaLimits limits):SequenceReference(element,unbounded,limits) {}
    // Source says key_type() for a sequence; retain a clearly internal element
    // accessor until that declaration discrepancy has a public mapping policy.
    TypeReference element_type() const {
        const auto ref=model_type();return TypeReference(ref.related(std::get<SequenceSpec>(ref.spec()).element));
    }
};
class MapReference final : public CollectionReference {
public:
    explicit MapReference(TypeRef type):CollectionReference(std::move(type)) {
        if (kind()!=TypeKindCode::Map) throw std::invalid_argument("map type required");
    }
    MapReference(const TypeReference& key,const TypeReference& value,std::uint32_t bound,ArenaLimits limits)
        :MapReference(TypeBuilderFactoryCore::create_map_type(key.model_type(),value.model_type(),native_bound(bound),limits)) {}
    MapReference(const TypeReference& key,const TypeReference& value,ArenaLimits limits):MapReference(key,value,unbounded,limits) {}
    TypeReference key_type() const {
        const auto ref=model_type();return TypeReference(ref.related(std::get<MapSpec>(ref.spec()).key));
    }
    TypeReference value_type() const {
        const auto ref=model_type();return TypeReference(ref.related(std::get<MapSpec>(ref.spec()).element));
    }
};
class StringReference final : public CollectionReference {
public:
    explicit StringReference(TypeRef type):CollectionReference(std::move(type)) {
        if (kind()!=TypeKindCode::String) throw std::invalid_argument("string type required");
    }
    StringReference(std::uint32_t bound,ArenaLimits limits)
        :StringReference(TypeBuilderFactoryCore::create_string_type(Kind::String8,native_bound(bound),limits)) {}
};
// Detached construction input, not an independently published type model.
// No implicit annotation synthesis: only the unannotated member overload.
struct PlainMemberInput {
    std::string name;
    TypeReference type;
};
class MemberReference final {
public:
    explicit MemberReference(MemberView view):view_(std::move(view)) {
        if (view_.site().kind!=AnnotationSiteKind::StructMember) throw UnsupportedProjection();
    }
    std::string name() const {return view_.get_name();}
    TypeReference type() const {return TypeReference(view_.get_type());}
    std::uint32_t effective_id() const {return view_.get_id().value();}
    std::size_t index() const noexcept {return view_.index();}
    bool is_key() const {
        const auto owner=view_.declaring_type();return std::get<StructSpec>(owner.spec()).members.at(view_.site().index).key;
    }
    MemberView model_member() const {return view_;}
private:
    MemberView view_;
};
class StructureReference final : public TypeReference {
public:
    explicit StructureReference(TypeRef type):TypeReference(std::move(type)) {
        if (kind()!=TypeKindCode::Structure) throw std::invalid_argument("structure type required");
    }
    StructureReference(std::string name,const std::vector<PlainMemberInput>& members,ArenaLimits limits)
        :StructureReference(make(std::move(name),{},members,limits)) {}
    StructureReference(std::string name,const StructureReference& parent,const std::vector<PlainMemberInput>& members,ArenaLimits limits)
        :StructureReference(make(std::move(name),parent.model_type(),members,limits)) {}
    TypeReference parent() const {
        const auto ref=model_type();const auto base=std::get<StructSpec>(ref.spec()).base;
        return base?TypeReference(ref.related(*base)):TypeReference{};
    }
    std::vector<MemberReference> effective_members(std::size_t steps=1000000) const {
        auto members=TypeView(model_type()).get_all_members(steps);std::vector<MemberReference> result;
        result.reserve(members.size());for (auto& member:members) result.emplace_back(std::move(member));return result;
    }
    MemberReference member(std::uint32_t id,std::size_t steps=1000000) const {
        auto result=TypeView(model_type()).get_member(id,steps);
        if (!result) throw std::out_of_range("member ID");
        return MemberReference(std::move(*result));
    }
    MemberReference member(std::string_view name,std::size_t steps=1000000) const {
        auto result=TypeView(model_type()).get_member_by_name(name,steps);
        if (!result) throw std::out_of_range("member name");
        return MemberReference(std::move(*result));
    }
    // Const functional edit, sharing the existing copy/import and validation
    // transaction. Never renumber existing explicit or inherited members.
    StructureReference add_member(const PlainMemberInput& input,ArenaLimits limits) const {
        if (!descriptor_identifier(input.name,false)) throw std::invalid_argument("member name");
        const auto ref=model_type();const auto index=next_plain_id(ref,limits.validation_steps);
        auto builder=TypeBuilderFactoryCore::create_type_copy(ref,limits);
        builder->insert_aggregate_member(builder->member_edit_count(),StructMember{index,input.name,0},input.type.model_type());
        return StructureReference(builder->build().model_type());
    }
private:
    // TStructType's unannotated member ID is its ordinal. Only sequential
    // effective prefixes with matching IDs are supported; do not guess a
    // rule for nonordinal explicit IDs, HASH autoid, or inheritance gaps.
    static std::uint32_t next_plain_id(const TypeRef& type,std::size_t steps) {
        if (std::get<StructSpec>(type.spec()).autoid!=AutoId::Sequential) throw UnsupportedProjection();
        const auto members=TypeView(type).get_all_members(steps);
        for (std::size_t i=0;i<members.size();++i)
            if (members[i].get_id()!=i) throw UnsupportedProjection();
        if (members.size()>max_application_member_id) throw std::length_error("member ID exhaustion");
        return static_cast<std::uint32_t>(members.size());
    }
    static TypeRef make(std::string name,const TypeRef& parent,const std::vector<PlainMemberInput>& inputs,ArenaLimits limits) {
        if (!descriptor_identifier(name,true)) throw std::invalid_argument("structure name");
        std::uint32_t index=parent?next_plain_id(parent,limits.validation_steps):0;
        if (inputs.size()>limits.metadata_items || inputs.size()>limits.validation_steps ||
            inputs.size()>std::size_t(max_application_member_id)+1-index) throw std::length_error("member count budget");
        TypeBuilderCore builder(limits);
        StructSpec spec{std::move(name),AggregateExt::Appendable,{}, {}};
        std::vector<TypeGraphDraft::Id> dependencies;
        if (parent) {
            const auto base=builder.import_type(parent);spec.base=builder.local_id(base);
            spec.ext=std::get<StructSpec>(parent.spec()).ext;dependencies.push_back(base);
        }
        for (const auto& input:inputs) {
            if (!descriptor_identifier(input.name,false)) throw std::invalid_argument("member name");
            const auto type=builder.import_type(input.type.model_type());
            spec.members.push_back({index++,input.name,builder.local_id(type)});dependencies.push_back(type);
        }
        builder.define_type(std::move(spec),dependencies);return builder.build().model_type();
    }
};
} // namespace dds::xtypes::detail::psm2012
