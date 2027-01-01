// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "DynamicType.hpp"

namespace dds::core::xtypes {
class CollectionType : public DynamicType {
public:
    static constexpr std::uint32_t UNBOUNDED=0xffffffffu;
    std::uint32_t bounds() const {
        return dds::xtypes::detail::psm2012::CollectionReference::bounds(native(*this));
    }
protected:
    explicit CollectionType(Native value,std::vector<DynamicType> children={})
        :DynamicType(std::move(value),{},std::move(children)) {}
    static DynamicType child(Native value) {
        // Reflect the imported snapshot, including named aggregate types.
        return reflect(std::move(value));
    }
};
class SequenceType : public CollectionType {
public:
    explicit SequenceType(const DynamicType& type):SequenceType(type,UNBOUNDED) {}
    SequenceType(const DynamicType& type,std::uint32_t bound)
        :SequenceType(dds::xtypes::detail::psm2012::SequenceReference(native(type),bound,limits())) {}
    // Preview extension: the archive's key_type() spelling for a sequence
    // is not treated as a normative key accessor.
    const DynamicType& element_type() const {return child_at(TypeKind::SEQUENCE_TYPE,0);}
private:
    friend struct dds::xtypes::extensions::BindingInteropAccess;
    explicit SequenceType(const dds::xtypes::detail::psm2012::SequenceReference& value)
        :CollectionType(value,{child(value.element_type())}) {}
};
class MapType : public CollectionType {
public:
    MapType(const DynamicType& key,const DynamicType& value):MapType(key,value,UNBOUNDED) {}
    MapType(const DynamicType& key,const DynamicType& value,std::uint32_t bound)
        :MapType(dds::xtypes::detail::psm2012::MapReference(native(key),native(value),bound,limits())) {}
    const DynamicType& key_type() const {return child_at(TypeKind::MAP_TYPE,0);}
    const DynamicType& value_type() const {return child_at(TypeKind::MAP_TYPE,1);}
private:
    friend struct dds::xtypes::extensions::BindingInteropAccess;
    explicit MapType(const dds::xtypes::detail::psm2012::MapReference& ref)
        :CollectionType(ref,{child(ref.key_type()),child(ref.value_type())}) {}
};
template<class CHAR_T> class TStringType : public CollectionType {
    static Native make(std::uint32_t bound) {
        if constexpr (std::is_same_v<CHAR_T,char>) return dds::xtypes::detail::psm2012::StringReference(bound,limits());
        else throw std::logic_error("unsupported PSM character domain");
    }
public:
    explicit TStringType(std::uint32_t bound):CollectionType(make(bound)) {}
private:
    friend struct dds::xtypes::extensions::BindingInteropAccess;
    explicit TStringType(const dds::xtypes::detail::psm2012::StringReference& ref):CollectionType(ref) {
        if constexpr (!std::is_same_v<CHAR_T,char>) throw dds::xtypes::detail::psm2012::UnsupportedProjection();
    }
};
} // namespace dds::core::xtypes
