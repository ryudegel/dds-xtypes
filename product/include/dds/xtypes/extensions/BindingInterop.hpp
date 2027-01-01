// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <dds/xtypes/traditional/DynamicType.hpp>
#include <dds/core/xtypes/CollectionTypes.hpp>
#include <dds/core/xtypes/StructType.hpp>
#include <dds/core/xtypes/UnionType.hpp>
namespace dds::xtypes::extensions {
namespace classic=dds::xtypes::traditional;
namespace modern=dds::core::xtypes;
DDS_XTYPES_API classic::DynamicTypeRef to_traditional(const modern::DynamicType&);
DDS_XTYPES_API modern::DynamicType to_modern(const classic::DynamicTypeRef&);
DDS_XTYPES_API modern::StructType to_modern_struct(const classic::DynamicTypeRef&);
DDS_XTYPES_API modern::SequenceType to_modern_sequence(const classic::DynamicTypeRef&);
DDS_XTYPES_API modern::MapType to_modern_map(const classic::DynamicTypeRef&);
DDS_XTYPES_API modern::TStringType<char> to_modern_string(const classic::DynamicTypeRef&);
template<class T> DDS_XTYPES_API modern::UnionType<T> to_modern_union(const classic::DynamicTypeRef&);
}
