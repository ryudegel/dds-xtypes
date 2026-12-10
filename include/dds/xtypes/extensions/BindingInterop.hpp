#pragma once
#include <dds/xtypes/traditional/DynamicType.hpp>
#include <dds/core/xtypes/StructType.hpp>

// Explicit SMART DDS extension: not an OMG PSM operation. Both previews
// retain the same immutable arena/node/metadata, without rebuilding a type.
namespace dds::xtypes::extensions {
namespace classic=dds::xtypes::traditional;
namespace modern=dds::core::xtypes;
struct BindingInteropAccess {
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
        const auto ref=classic::preview_detail::Access::get(source)->model_type();
        if (detail::binding_kind(ref.spec())!=detail::Kind::Structure)
            throw std::invalid_argument("structure required");
        return modern::StructType(ref);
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
} // namespace dds::xtypes::extensions
