// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "DynamicType.hpp"
namespace dds::core::xtypes {
class TypeProvider final {
public:
    static DDS_XTYPES_API DynamicType load_type(const std::string& uri);
    static DDS_XTYPES_API std::vector<DynamicType> load_types(const std::string& uri);
    static DDS_XTYPES_API DynamicType load_type(const std::string& uri,const std::string& name);
    static DDS_XTYPES_API DynamicType load_type_from(const dds::xtypes::detail::TypeParser& parser,
            std::string_view uri,std::string_view name,
            const dds::xtypes::detail::TypeParseOptions& options,dds::xtypes::detail::OperationBudget& budget,
            dds::xtypes::detail::ParseFailure* failure=nullptr);
    static DDS_XTYPES_API DynamicType load_type_from_document(const dds::xtypes::detail::TypeParser& parser,
            const dds::xtypes::detail::ParserSourceText& source,std::string_view name,
            const dds::xtypes::detail::TypeParseOptions& options,dds::xtypes::detail::OperationBudget& budget,
            dds::xtypes::detail::ParseFailure* failure=nullptr);
    static DDS_XTYPES_API std::vector<DynamicType> load_types_from(const dds::xtypes::detail::TypeParser& parser,
            std::string_view uri,const dds::xtypes::detail::TypeParseOptions& options,
            dds::xtypes::detail::OperationBudget& budget,dds::xtypes::detail::ParseFailure* failure=nullptr);
    static DDS_XTYPES_API std::vector<DynamicType> load_types_from_document(const dds::xtypes::detail::TypeParser& parser,
            const dds::xtypes::detail::ParserSourceText& source,const dds::xtypes::detail::TypeParseOptions& options,
            dds::xtypes::detail::OperationBudget& budget,dds::xtypes::detail::ParseFailure* failure=nullptr);
};
}
