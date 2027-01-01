// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "LocalTypeImport.hpp"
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
}
