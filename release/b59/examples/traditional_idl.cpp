// Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-ryudegel-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/frontend/LocalTypeImport.hpp>
#include <dds/xtypes/wire/DynamicCodec.hpp>

#include <cstdint>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace api = dds::xtypes::traditional;
namespace source = dds::xtypes::frontend;

static void check(api::ReturnCode_t status, const char* operation) {
    if (status != api::RETCODE_OK)
        throw std::runtime_error(std::string(operation) + " failed, code " + std::to_string(status));
}

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: traditional_idl Reading.idl\n";
        return 2;
    }
    try {
        if (dds_xtypes_abi_version() != DDS_XTYPES_SDK_ABI)
            throw std::runtime_error("SDK ABI mismatch");

        const auto path = std::filesystem::absolute(argv[1]);
        source::ScopedIdlImport import_scope(path.parent_path());
        auto builder = api::DynamicTypeBuilderFactory::create_type_w_uri(
            source::file_url(path), "Demo::Reading", {});
        if (!builder) throw std::runtime_error("Cannot load Demo::Reading from IDL");
        auto type = builder->build();
        if (!type) throw std::runtime_error("Cannot build Demo::Reading");

        api::DynamicDataRef sent;
        check(api::DynamicData::create(type, sent), "create");
        const auto rpm_id = sent->get_member_id_by_name("rpm");
        if (rpm_id == api::MEMBER_ID_INVALID) throw std::runtime_error("Missing rpm");
        constexpr std::int32_t expected = 1500;
        check(sent->set_int32_value(rpm_id, expected), "write rpm");

        // Use a fresh receive sample for each bare, little-endian XCDR payload.
        for (bool xcdr1 : {true, false}) {
            dds::xtypes::wire::DynamicCodec codec;
            constexpr bool little = true;
            check(codec.bind(sent, little, little, 4096, 64, {}, xcdr1), "bind");
            std::vector<std::uint8_t> bytes;
            check(codec.serialize(sent, bytes), "serialize");

            api::DynamicDataRef received;
            check(codec.create_sample(received), "create_sample");
            check(codec.deserialize(received, bytes, little), "deserialize");
            std::int32_t rpm = 0;
            check(received->get_int32_value(rpm, rpm_id), "read rpm");
            if (rpm != expected) throw std::runtime_error("Round-trip mismatch");
            std::cout << "XCDR" << (xcdr1 ? 1 : 2) << " rpm=" << rpm << " PASS\n";
        }
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
