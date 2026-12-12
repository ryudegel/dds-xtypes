#pragma once

#include <dds/xtypes/detail/TypeObjectDto.hpp>
#include <cstddef>
#include <stdexcept>
#include <string_view>

namespace dds::xtypes::type_object_preview {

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
