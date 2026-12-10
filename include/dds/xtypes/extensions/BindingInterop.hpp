#pragma once
#include <dds/xtypes/traditional/DynamicType.hpp>
#include <dds/core/xtypes/StructType.hpp>
#include <dds/core/xtypes/CollectionTypes.hpp>
#include <dds/core/xtypes/UnionType.hpp>

// Explicit SMART DDS extension: not an OMG PSM operation. Both previews
// retain the same immutable arena/node/metadata, without rebuilding a type.
namespace dds::xtypes::extensions {
namespace classic=dds::xtypes::traditional;
namespace modern=dds::core::xtypes;
struct BindingInteropAccess {
private:
    // Typed views without a nil constructor reject nil and wrong kinds.
    static detail::TypeRef require_type(const classic::DynamicTypeRef& source,detail::Kind kind) {
        if (!source) throw std::invalid_argument("nil type reference");
        const auto ref=classic::preview_detail::Access::get(source)->model_type();
        if (detail::binding_kind(ref.spec())!=kind) throw std::invalid_argument("type kind mismatch");
        return ref;
    }
public:
    static classic::DynamicTypeRef to_traditional(const modern::DynamicType& source) {
        if (source.is_nil()) return {};
        return classic::preview_detail::Access::wrap(
            std::make_shared<const classic::bc::DynamicType>(modern::DynamicType::native(source).model_type()));
    }
    static modern::DynamicType to_modern(const classic::DynamicTypeRef& source) {
        if (!source) return {};
        return modern::DynamicType::reflect(modern::DynamicType::Native(
            classic::preview_detail::Access::get(source)->model_type()));
    }
    static modern::StructType to_modern_struct(const classic::DynamicTypeRef& source) {
        if (!source) return {};
        return modern::StructType(require_type(source,detail::Kind::Structure));
    }
    static modern::SequenceType to_modern_sequence(const classic::DynamicTypeRef& source) {
        return modern::SequenceType(detail::psm2012::SequenceReference(require_type(source,detail::Kind::Sequence)));
    }
    static modern::MapType to_modern_map(const classic::DynamicTypeRef& source) {
        return modern::MapType(detail::psm2012::MapReference(require_type(source,detail::Kind::Map)));
    }
    static modern::TStringType<char> to_modern_string(const classic::DynamicTypeRef& source) {
        return modern::TStringType<char>(detail::psm2012::StringReference(require_type(source,detail::Kind::String8)));
    }
    template<class T> static modern::UnionType<T> to_modern_union(const classic::DynamicTypeRef& source) {
        return modern::UnionType<T>(require_type(source,detail::Kind::Union));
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
