// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "MemberType.hpp"
namespace dds::core::xtypes {
class StructType : public DynamicType {
    friend struct preview_detail::Access;
    using DynamicType::DynamicType;
public:
    StructType()=default;
    explicit StructType(const std::string& n):StructType(n,StructType{},std::vector<MemberType>{}){}
    StructType(const std::string& n,const StructType& p,const std::vector<MemberType>& m):StructType(n,p,m,std::vector<Annotation>{}){}
    StructType(const std::string& n,const StructType& p,const std::vector<MemberType>& m,const Annotation& a):StructType(n,p,m,std::vector<Annotation>{a}){}
    DDS_XTYPES_API StructType(const std::string&,const StructType&,const std::vector<MemberType>&,const std::vector<Annotation>&);
    template<class Iter> StructType(const std::string& name,const StructType& parent,const Iter& begin,const Iter& end)
        :StructType(name,parent,std::vector<MemberType>(begin,end)) {}
    template<class MemberIter,class AnnotationIter> StructType(const std::string& name,const StructType& parent,
            const MemberIter& mb,const MemberIter& me,const AnnotationIter& ab,const AnnotationIter& ae)
        :StructType(name,parent,std::vector<MemberType>(mb,me),std::vector<Annotation>(ab,ae)) {}
    DDS_XTYPES_API StructType parent() const;
    DDS_XTYPES_API const std::vector<MemberType>& members() const;
    DDS_XTYPES_API const MemberType& member(std::uint32_t) const;
    DDS_XTYPES_API const MemberType& member(const std::string&) const;
    DDS_XTYPES_API const std::vector<Annotation>& annotations() const;
    DDS_XTYPES_API StructType add_member(const MemberType&) const;
    DDS_XTYPES_API StructType remove_member(const MemberType&) const;
    DDS_XTYPES_API StructType add_annotation(const Annotation&) const;
    DDS_XTYPES_API StructType remove_annotation(const Annotation&) const;
};
DDS_XTYPES_API bool isFinal(const StructType&);
DDS_XTYPES_API bool isMutable(const StructType&);
DDS_XTYPES_API bool isNested(const StructType&);
}
