// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <dds/xtypes/traditional/DynamicType.hpp>
#include <dds/core/xtypes/StructType.hpp>
#include <dds/core/xtypes/CollectionTypes.hpp>
#include <dds/core/xtypes/UnionType.hpp>

// Explicit XTypes extension: not an OMG PSM operation. Both previews
// retain the same immutable arena/node/metadata, without rebuilding a type.
namespace dds::xtypes::extensions {
namespace classic=dds::xtypes::traditional;
namespace modern=dds::core::xtypes;
struct BindingInteropAccess {
private:
    friend class VerifiedCompleteType;

    static detail::TypeRef native_ref(const classic::DynamicTypeRef& source) {
        return source?classic::preview_detail::Access::get(source)->model_type():detail::TypeRef{};
    }
    static detail::TypeRef require_type(const detail::TypeRef& ref,detail::Kind kind) {
        if (!ref) throw std::invalid_argument("nil type reference");
        if (detail::binding_kind(ref.spec())!=kind) throw std::invalid_argument("type kind mismatch");
        return ref;
    }

    // 선택적 PSM 확장은 동일한 native snapshot을 기존 Modern 투영에 넘긴다.
    static modern::DynamicType project_modern(const detail::TypeRef& ref) {
        return modern::DynamicType::reflect_model(ref);
    }
    static modern::StructType project_struct(const detail::TypeRef& ref) {
        if (!ref) return {};
        return modern::StructType(require_type(ref,detail::Kind::Structure));
    }
    static modern::SequenceType project_sequence(const detail::TypeRef& ref) {
        return modern::SequenceType(detail::psm2012::SequenceReference(require_type(ref,detail::Kind::Sequence)));
    }
    static modern::MapType project_map(const detail::TypeRef& ref) {
        return modern::MapType(detail::psm2012::MapReference(require_type(ref,detail::Kind::Map)));
    }
    template<class T> static modern::UnionType<T> project_union(const detail::TypeRef& ref) {
        return modern::UnionType<T>(require_type(ref,detail::Kind::Union));
    }
public:
    static classic::DynamicTypeRef to_traditional(const modern::DynamicType& source) {
        if (source.is_nil()) return {};
        return classic::preview_detail::Access::wrap_model(modern::DynamicType::native(source).model_type());
    }
    static modern::DynamicType to_modern(const classic::DynamicTypeRef& source) {
        return project_modern(native_ref(source));
    }
    static modern::StructType to_modern_struct(const classic::DynamicTypeRef& source) {
        return project_struct(native_ref(source));
    }
    static modern::SequenceType to_modern_sequence(const classic::DynamicTypeRef& source) {
        return project_sequence(native_ref(source));
    }
    static modern::MapType to_modern_map(const classic::DynamicTypeRef& source) {
        return project_map(native_ref(source));
    }
    static modern::TStringType<char> to_modern_string(const classic::DynamicTypeRef& source) {
        return modern::TStringType<char>(detail::psm2012::StringReference(require_type(native_ref(source),detail::Kind::String8)));
    }
    template<class T> static modern::UnionType<T> to_modern_union(const classic::DynamicTypeRef& source) {
        return project_union<T>(native_ref(source));
    }
};
inline classic::DynamicTypeRef to_traditional(const modern::DynamicType& source) {
    return BindingInteropAccess::to_traditional(source);
}
// Generic base view only; no implied typed downcast or collection projection.
inline modern::DynamicType to_modern(const classic::DynamicTypeRef& source) {
    return BindingInteropAccess::to_modern(source);
}
inline modern::StructType to_modern_struct(const classic::DynamicTypeRef& source) {
    return BindingInteropAccess::to_modern_struct(source);
}
inline modern::SequenceType to_modern_sequence(const classic::DynamicTypeRef& source) {
    return BindingInteropAccess::to_modern_sequence(source);
}
inline modern::MapType to_modern_map(const classic::DynamicTypeRef& source) {
    return BindingInteropAccess::to_modern_map(source);
}
inline modern::TStringType<char> to_modern_string(const classic::DynamicTypeRef& source) {
    return BindingInteropAccess::to_modern_string(source);
}
template<class T> modern::UnionType<T> to_modern_union(const classic::DynamicTypeRef& source) {
    return BindingInteropAccess::to_modern_union<T>(source);
}
} // namespace dds::xtypes::extensions
