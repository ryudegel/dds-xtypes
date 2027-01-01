// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/frontend/LocalXmlImport.hpp>
#include <dds/xtypes/frontend/IdlTypeIndex.hpp>
#include <dds/xtypes/traditional/DynamicData.hpp>
#include <iostream>
#include <cstdint>
namespace t = dds::xtypes::traditional;
namespace f = dds::xtypes::frontend;

int main() {
    try {
        f::ScopedXmlImport source(".");
        const std::string idl =
            "<types><module name='Demo'><struct name='Reading'><member name='rpm' type='int32'/></struct></module></types>";
        auto b = t::DynamicTypeBuilderFactory::create_type_w_document(
            idl, "Demo::Reading", {});
        if (!b) return 1;
        auto type = b->build();
        if (!type) return 2;
        t::DynamicDataRef sample;
        if (t::DynamicData::create(type, sample) != t::RETCODE_OK) return 3;
        auto id = sample->get_member_id_by_name("rpm");
        if (id == t::MEMBER_ID_INVALID) return 4;
        if (sample->set_int32_value(id, 1500) != t::RETCODE_OK) return 5;
        std::int32_t rpm = 0;
        if (sample->get_int32_value(rpm, id) != t::RETCODE_OK) return 6;
        std::cout << type->get_name() << " rpm=" << rpm << '\n';
        return rpm == 1500 ? 0 : 7;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 8;
    }
}
