// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <dds/xtypes/Values.hpp>
#ifndef DDS_XTYPES_BUILD
#include "TypeKind.hpp"
#include "Annotations.hpp"
namespace dds::xtypes::detail::binding_candidate::modern {
struct Error : std::runtime_error {using std::runtime_error::runtime_error;};
struct InvalidArgumentError : Error {using Error::Error;};
struct UnsupportedError : Error {using Error::Error;};
struct PreconditionNotMetError : Error {using Error::Error;};
struct OutOfResourcesError : Error {using Error::Error;};
}
namespace dds::xtypes::detail::psm2012 {
class UnsupportedProjection : public std::logic_error {
public:
    UnsupportedProjection():std::logic_error("unsupported 2012 PSM projection") {}
};
}
#endif
namespace dds::core::xtypes {
namespace preview_detail { struct Access; struct TypeDelegate; struct MemberDelegate; }
class DynamicType {
    friend struct preview_detail::Access;
protected:
    std::shared_ptr<const preview_detail::TypeDelegate> impl_;
    explicit DynamicType(std::shared_ptr<const preview_detail::TypeDelegate> impl):impl_(std::move(impl)){}
public:
    DynamicType()=default;
    DynamicType(const DynamicType&)=default;
    DynamicType(DynamicType&&) noexcept=default;
    DynamicType& operator=(const DynamicType&)=default;
    DynamicType& operator=(DynamicType&&) noexcept=default;
    virtual ~DynamicType()=default;
    DDS_XTYPES_API bool is_nil() const noexcept;
    DDS_XTYPES_API TypeKind kind() const;
    DDS_XTYPES_API const std::string& name() const;
    DDS_XTYPES_API const std::vector<Annotation>& annotations() const;
    DDS_XTYPES_API bool operator==(const DynamicType&) const;
    bool operator!=(const DynamicType& b) const {return !(*this==b);}
};
inline bool isPrimitiveType(const DynamicType& t) {return (t.kind().underlying()&TypeKind::PRIMITIVE_TYPE)!=0;}
inline bool isConstructedType(const DynamicType& t) {return (t.kind().underlying()&TypeKind::CONSTRUCTED_TYPE)!=0;}
inline bool isCollectionType(const DynamicType& t) {return (t.kind().underlying()&TypeKind::COLLECTION_TYPE)!=0;}
inline bool isAggregationType(const DynamicType& t) {return (t.kind().underlying()&TypeKind::AGGREGATION_TYPE)!=0;}
} // namespace dds::core::xtypes
