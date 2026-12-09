#pragma once
#include "DynamicType.hpp"

namespace dds::core::xtypes {
template<class T> class TPrimitiveType : public DynamicType {
    using K=dds::xtypes::detail::Kind;
    static constexpr const char* primitive_name() noexcept {
        constexpr auto k=dds::xtypes::detail::psm2012::primitive_kind<T>();
        if constexpr (k==K::Boolean) return "bool";
        else if constexpr (k==K::Int16) return "int16_t";
        else if constexpr (k==K::UInt16) return "uint16_t";
        else if constexpr (k==K::Int32) return "int32_t";
        else if constexpr (k==K::UInt32) return "uint32_t";
        else if constexpr (k==K::Int64) return "int64_t";
        else if constexpr (k==K::UInt64) return "uint64_t";
        else if constexpr (k==K::Float32) return "float";
        else if constexpr (k==K::Float64) return "double";
        else if constexpr (k==K::Char8) return "char";
        else return "";
    }
public:
    TPrimitiveType():DynamicType(dds::xtypes::detail::psm2012::primitive_type<T>(limits()),primitive_name()) {}
};
template<class T> TPrimitiveType<T> PrimitiveType() {
    static const TPrimitiveType<T> value;
    return value;
}
} // namespace dds::core::xtypes
