// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "LocalTypeImport.hpp"
#include <dds/xtypes/traditional/DynamicType.hpp>
namespace dds::xtypes::frontend {
#ifndef DDS_XTYPES_BUILD
enum class XmlProfile { Omg, Rti };
#endif
class ScopedXmlImport final {
    struct Impl;
    std::unique_ptr<Impl> state_;
public:
    DDS_XTYPES_API explicit ScopedXmlImport(const std::filesystem::path&, XmlProfile profile=XmlProfile::Omg, bool includes=true);
    DDS_XTYPES_API ~ScopedXmlImport();
};
// SDK convenience calls. A missing or invalid type returns an empty reference.
// Document loading never resolves includes. File includes stay under its directory.
[[nodiscard]] DDS_XTYPES_API traditional::DynamicTypeRef load_xml_document(
    const std::string& xml,const std::string& type_name,XmlProfile profile=XmlProfile::Omg) noexcept;
[[nodiscard]] DDS_XTYPES_API traditional::DynamicTypeRef load_xml_file(
    const std::filesystem::path& path,const std::string& type_name,XmlProfile profile=XmlProfile::Omg) noexcept;
}
