// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <dds/xtypes/Export.hpp>
#include <filesystem>
#include <memory>
#include <string>
namespace dds::xtypes::frontend {
// A scope is bound to the installing thread. Destroy nested scopes in reverse order.
class ScopedIdlImport final {
    struct Impl;
    std::unique_ptr<Impl> state_;
public:
    DDS_XTYPES_API explicit ScopedIdlImport(const std::filesystem::path&);
    DDS_XTYPES_API ~ScopedIdlImport();
};
DDS_XTYPES_API std::string file_url(const std::filesystem::path&);
}
