// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "LocalTypeImport.hpp"
#include <optional>
#include <string_view>
namespace dds::xtypes::frontend {
class IdlTypeIndex final {
    struct Impl;
    std::shared_ptr<const Impl> state_;
public:
    [[nodiscard]] DDS_XTYPES_API bool set_root_directory(const std::filesystem::path&);
    [[nodiscard]] DDS_XTYPES_API std::optional<std::filesystem::path> find_file(std::string_view) const;
};
}
