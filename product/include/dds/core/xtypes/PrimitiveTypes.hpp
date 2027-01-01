// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "DynamicType.hpp"
#include <type_traits>
namespace dds::core::xtypes {
namespace preview_detail {
template<class T> struct Tag {};
template<class T> DynamicType primitive(Tag<T>){throw dds::xtypes::detail::psm2012::UnsupportedProjection();}
DDS_XTYPES_API DynamicType primitive(Tag<bool>);
DDS_XTYPES_API DynamicType primitive(Tag<std::int16_t>);
DDS_XTYPES_API DynamicType primitive(Tag<std::uint16_t>);
DDS_XTYPES_API DynamicType primitive(Tag<std::int32_t>);
DDS_XTYPES_API DynamicType primitive(Tag<std::uint32_t>);
DDS_XTYPES_API DynamicType primitive(Tag<std::int64_t>);
DDS_XTYPES_API DynamicType primitive(Tag<std::uint64_t>);
DDS_XTYPES_API DynamicType primitive(Tag<char>);
DDS_XTYPES_API DynamicType primitive(Tag<float>);
DDS_XTYPES_API DynamicType primitive(Tag<double>);
}
template<class T> class TPrimitiveType : public DynamicType {
public:
    TPrimitiveType():DynamicType(preview_detail::primitive(preview_detail::Tag<T>{})){}
};
template<class T> TPrimitiveType<T> PrimitiveType() {
    static const TPrimitiveType<T> value;
    return value;
}
} // namespace dds::core::xtypes
