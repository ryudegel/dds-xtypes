// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "TypeKind.hpp"
#include "Annotations.hpp"
#include <dds/xtypes/detail/Psm2012Reference.hpp>

namespace dds::xtypes::extensions { struct BindingInteropAccess; }

namespace dds::core::xtypes {
class MemberType;
class TypeProvider;
// Opt-in public API preview: concrete owning reference, not the final DDS
// Reference<DELEGATE> specialization. No native model accessor is public.
class DynamicType {
public:
    DynamicType()=default;
    DynamicType(const DynamicType&)=default;
    DynamicType(DynamicType&&) noexcept=default;
    DynamicType& operator=(const DynamicType& b) {
        if (this!=&b) {DynamicType copy(b);*this=std::move(copy);}
        return *this;
    }
    DynamicType& operator=(DynamicType&&) noexcept=default;
    virtual ~DynamicType()=default;
    bool is_nil() const noexcept {return reference_.is_nil();}
    TypeKind kind() const {return static_cast<TypeKind::type>(reference_.kind());}
    const std::string& name() const {
        if (is_nil()) throw std::invalid_argument("nil type reference");
        if (name_.empty()) throw std::logic_error("implicit PSM type name not mapped");
        return name_;
    }
    const std::vector<Annotation>& annotations() const {
        if (is_nil()) throw std::invalid_argument("nil type reference");
        if (!annotation_projection_available_)
            throw dds::xtypes::detail::psm2012::UnsupportedProjection();
        static const std::vector<Annotation> empty;
        return annotations_?*annotations_:empty;
    }
    // Explicit preview policy: Reference identity, not Annex C equals().
    bool operator==(const DynamicType& b) const {return reference_.same_reference(b.reference_);}
    bool operator!=(const DynamicType& b) const {return !(*this==b);}
protected:
    using Native=dds::xtypes::detail::psm2012::TypeReference;
    // Store immutable aggregate projection with the base value, so slicing,
    // copy/move and assignment through DynamicType cannot leave stale caches.
    struct Projection {virtual ~Projection()=default;};
    explicit DynamicType(Native reference,std::string name={},std::vector<DynamicType> children={},
            std::shared_ptr<const Projection> projection={})
        :DynamicType(std::move(reference),std::move(name),std::move(children),std::move(projection),nullptr) {}
    DynamicType(Native reference,std::string name,std::vector<DynamicType> children,
            std::shared_ptr<const Projection> projection,dds::xtypes::detail::OperationBudget* budget)
        :reference_(std::move(reference)),name_(std::move(name)),children_(std::move(children)),projection_(std::move(projection)) {
        if (is_nil()) return;
        const auto type=reference_.model_type();
        using namespace dds::xtypes::detail;
        try {
            auto values=preview_detail::AnnotationAccess::reflect(type,{type.node(),AnnotationSiteKind::Type,0},budget);
            if (!values.empty()) {
                preview_detail::AnnotationAccess::charge_projection(budget,1,1,sizeof(std::vector<Annotation>));
                annotations_=std::make_shared<const std::vector<Annotation>>(std::move(values));
            }
        } catch (const psm2012::UnsupportedProjection&) {
            // 일반 참조는 변환이 불가능한 원본 주석도 소유한다. 조회 시
            // 부분 목록으로 숨기지 않고 프로젝션 오류를 보고한다.
            annotation_projection_available_=false;
        }
    }
    template<class P> const P& projection_as(TypeKind expected) const {
        if (kind()!=expected) throw std::invalid_argument("aggregate reference kind mismatch");
        const auto* result=dynamic_cast<const P*>(projection_.get());
        if (!result) throw std::logic_error("aggregate projection not available");
        return *result;
    }
    static std::string_view preview_name_view(const Native& value) {
        using C=dds::xtypes::detail::psm2012::TypeKindCode;
        switch (value.kind()) {
        case C::Boolean:return "bool";case C::Int16:return "int16_t";case C::UInt16:return "uint16_t";
        case C::Int32:return "int32_t";case C::UInt32:return "uint32_t";case C::Int64:return "int64_t";
        case C::UInt64:return "uint64_t";case C::Float32:return "float";case C::Float64:return "double";
        case C::Char8:return "char";
        case C::Structure:case C::Union:case C::Enumeration:case C::Alias:return value.native_name_view();
        default:return {}; // unestablished implicit names and unsupported primitive names
        }
    }
    static std::string preview_name(const Native& value) {return std::string(preview_name_view(value));}
    static DynamicType reflect(Native value) {
        return reflect(std::move(value),nullptr);
    }
    static DynamicType reflect(Native value,dds::xtypes::detail::OperationBudget* budget) {
        const auto view=preview_name_view(value);
        preview_detail::AnnotationAccess::charge_projection(budget,view.size(),0,view.size());
        auto name=std::string(view);
        return DynamicType(std::move(value),std::move(name),{},{},budget);
    }
    const DynamicType& child_at(TypeKind expected,std::size_t index) const {
        if (kind()!=expected) throw std::invalid_argument("collection reference kind mismatch");
        return children_.at(index);
    }
    static const Native& native(const DynamicType& value) noexcept {return value.reference_;}
    static dds::xtypes::detail::ArenaLimits limits() noexcept {return {{65536,262144},1000000};}
private:
    friend class MemberType;
    friend class DynamicData;
    friend class TypeProvider;
    friend struct dds::xtypes::extensions::BindingInteropAccess;
    // 공급자와 상호운용에서 arena/node/metadata가 같은 owning snapshot을 투영한다.
    static DynamicType reflect_model(dds::xtypes::detail::TypeRef type) {
        return reflect_model(std::move(type),nullptr);
    }
    static DynamicType reflect_model(dds::xtypes::detail::TypeRef type,
                                      dds::xtypes::detail::OperationBudget* budget) {
        preview_detail::AnnotationAccess::charge_projection(budget,1,1);
        return type?reflect(Native(std::move(type)),budget):DynamicType{};
    }
    Native reference_;
    std::string name_;
    std::vector<DynamicType> children_;
    std::shared_ptr<const Projection> projection_;
    std::shared_ptr<const std::vector<Annotation>> annotations_;
    bool annotation_projection_available_=true;
};
inline bool isPrimitiveType(const DynamicType& t) {return (t.kind().underlying()&TypeKind::PRIMITIVE_TYPE)!=0;}
inline bool isConstructedType(const DynamicType& t) {return (t.kind().underlying()&TypeKind::CONSTRUCTED_TYPE)!=0;}
inline bool isCollectionType(const DynamicType& t) {return (t.kind().underlying()&TypeKind::COLLECTION_TYPE)!=0;}
inline bool isAggregationType(const DynamicType& t) {return (t.kind().underlying()&TypeKind::AGGREGATION_TYPE)!=0;}
} // namespace dds::core::xtypes
