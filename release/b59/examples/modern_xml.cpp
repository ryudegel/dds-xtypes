// Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-ryudegel-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/core/xtypes/DynamicData.hpp>
#include <dds/core/xtypes/TypeProvider.hpp>
#include <dds/xtypes/frontend/LocalXmlImport.hpp>

#include <cstdint>
#include <filesystem>
#include <iostream>
#include <stdexcept>

namespace api = dds::core::xtypes;
namespace source = dds::xtypes::frontend;

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: modern_xml Reading.xml\n";
        return 2;
    }
    try {
        if (dds_xtypes_abi_version() != DDS_XTYPES_SDK_ABI)
            throw std::runtime_error("SDK ABI mismatch");

        const auto path = std::filesystem::absolute(argv[1]);
        source::ScopedXmlImport import_scope(path.parent_path());
        auto type = api::TypeProvider::load_type(source::file_url(path), "Demo::Reading");
        if (type.is_nil()) throw std::runtime_error("Cannot load Demo::Reading from XML");

        api::DynamicData current(type);
        current.value<std::int32_t>("rpm", 1500);
        // clone() preserves the old sample when the current reading changes.
        auto previous = current.clone();
        current.value<std::int32_t>("rpm", 1800);
        const auto before = previous.value<std::int32_t>("rpm");
        const auto after = current.value<std::int32_t>("rpm");
        if (before != 1500 || after != 1800) throw std::runtime_error("Unexpected rpm");
        std::cout << "XML rpm=" << before << " -> " << after << " PASS\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
