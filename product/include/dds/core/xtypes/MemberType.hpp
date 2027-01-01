// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "DynamicType.hpp"
namespace dds::core::xtypes {
class MemberType {
    friend struct preview_detail::Access;
    std::shared_ptr<const preview_detail::MemberDelegate> impl_;
    explicit MemberType(std::shared_ptr<const preview_detail::MemberDelegate> p):impl_(std::move(p)){}
public:
    MemberType(const std::string& n,const DynamicType& t):MemberType(n,t,std::vector<Annotation>{}){}
    MemberType(const std::string& n,const DynamicType& t,const Annotation& a):MemberType(n,t,std::vector<Annotation>{a}){}
    template<class Iter> MemberType(const std::string& n,const DynamicType& t,const Iter& b,const Iter& e)
       :MemberType(n,t,std::vector<Annotation>(b,e)){}
    DDS_XTYPES_API MemberType(const std::string&,const DynamicType&,const std::vector<Annotation>&);
    // A moved-from member has an empty name, nil type and no annotations.
    // Operations requiring a descriptor reject it until it is reassigned.
    DDS_XTYPES_API const std::string& name() const noexcept;
    DDS_XTYPES_API const DynamicType& type() const noexcept;
    DDS_XTYPES_API MemberType add_annotation(const Annotation&) const;
    DDS_XTYPES_API MemberType remove_annotation(const Annotation&) const;
    DDS_XTYPES_API const std::vector<Annotation>& annotations() const noexcept;
    DDS_XTYPES_API std::uint32_t effective_id() const;
};
inline bool has_annotation(const MemberType& member,AnnotationKind::type kind) {
    for (const auto& a:member.annotations()) if (a.annotation_kind()==kind) return true;
    return false;
}
inline bool isKey(const MemberType& member) {return has_annotation(member,AnnotationKind::KEY_ANNOTATION_TYPE);}
inline bool isMustUnderstand(const MemberType& member) {return has_annotation(member,AnnotationKind::MUST_UNDERSTAND_ANNOTATION_TYPE);}
inline bool hasId(const MemberType& member) {return has_annotation(member,AnnotationKind::ID_ANNOTATION_TYPE);}
DDS_XTYPES_API std::int32_t getId(const MemberType&);
}
