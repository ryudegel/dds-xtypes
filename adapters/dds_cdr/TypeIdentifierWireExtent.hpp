// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once

#include <dds/xtypes/detail/TypeObjectDto.hpp>
#include <cstddef>
#include <stdexcept>
#include <string_view>

namespace dds::xtypes::type_object_preview {

// PDF Annex B와 20190301 machine IDL의 primitive tag 교집합을 명시한다.
enum class TypeIdentifierEdition { PdfAnnexB13, MachineIdl20190301, RequireAgreement };

struct DecodedTypeIdentifierPrefix {
    TypeIdentifier identifier;
    std::size_t consumed;
};

inline std::string_view type_identifier_prefix(std::string_view wire,std::size_t extent) {
    if (!extent || extent>wire.size())
        throw std::invalid_argument("TypeIdentifier transport extent");
    return wire.substr(0,extent);
}

} // namespace dds::xtypes::type_object_preview
