// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "DynamicType.hpp"
namespace dds::core::xtypes {
class CollectionType : public DynamicType {
protected:
    using DynamicType::DynamicType;
public:
    static constexpr std::uint32_t UNBOUNDED=0xffffffffu;
    DDS_XTYPES_API std::uint32_t bounds() const;
};
class SequenceType : public CollectionType {
    friend struct preview_detail::Access;
    using CollectionType::CollectionType;
public:
    explicit SequenceType(const DynamicType& t):SequenceType(t,UNBOUNDED){}
    DDS_XTYPES_API SequenceType(const DynamicType&,std::uint32_t);
    DDS_XTYPES_API const DynamicType& element_type() const;
};
class MapType : public CollectionType {
    friend struct preview_detail::Access;
    using CollectionType::CollectionType;
public:
    MapType(const DynamicType& k,const DynamicType& v):MapType(k,v,UNBOUNDED){}
    DDS_XTYPES_API MapType(const DynamicType&,const DynamicType&,std::uint32_t);
    DDS_XTYPES_API const DynamicType& key_type() const;
    DDS_XTYPES_API const DynamicType& value_type() const;
};
namespace preview_detail {
DDS_XTYPES_API std::shared_ptr<const TypeDelegate> string_type(std::uint32_t);
}
template<class T> class TStringType : public CollectionType {
    friend struct preview_detail::Access;
    using CollectionType::CollectionType;
public:
    explicit TStringType(std::uint32_t n):CollectionType(std::is_same_v<T,char>?
        preview_detail::string_type(n):throw std::logic_error("unsupported PSM character domain")){}
};
}
