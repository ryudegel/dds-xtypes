// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "UnionCase.hpp"
#include "PrimitiveTypes.hpp"
namespace dds::core::xtypes {
template<class T> class UnionType : public DynamicType {
    friend struct preview_detail::Access;
    using DynamicType::DynamicType;
public:
    UnionType(const std::string& n,const TPrimitiveType<T>& d,const std::vector<UnionCase<T>>& m)
        :UnionType(n,d,m,std::vector<Annotation>{}){}
    UnionType(const std::string& n,const TPrimitiveType<T>& d,const std::vector<UnionCase<T>>& m,const Annotation& a)
        :UnionType(n,d,m,std::vector<Annotation>{a}){}
    DDS_XTYPES_API UnionType(const std::string&,const TPrimitiveType<T>&,const std::vector<UnionCase<T>>&,const std::vector<Annotation>&);
    DDS_XTYPES_API const std::vector<UnionCase<T>>& members() const;
    DDS_XTYPES_API const MemberType& member(std::uint32_t) const;
    DDS_XTYPES_API const MemberType& member(const std::string&) const;
    DDS_XTYPES_API const std::vector<Annotation>& annotations() const;
    DDS_XTYPES_API UnionType add_member(const UnionCase<T>&) const;
    DDS_XTYPES_API UnionType remove_member(const UnionCase<T>&) const;
    DDS_XTYPES_API UnionType add_annotation(const Annotation&) const;
    DDS_XTYPES_API UnionType remove_annotation(const Annotation&) const;
};
}
