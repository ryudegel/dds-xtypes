#pragma once

#include "TypeView.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {

struct TypedArrayLimits {
    std::size_t elements=1000000;
    std::size_t type_steps=1000000;
    std::optional<std::size_t> storage_bytes={};
};

class TypedArrayLayout final {
public:
    using FlatIndex=ArrayIndexLayout::FlatIndex;

    TypedArrayLayout(TypeRef type,Kind element_kind,TypedArrayLimits limits)
        : array_(std::move(type),limits.elements,limits.type_steps) {
        if (TypeView(array_.element_type().resolve_alias(limits.type_steps)).get_kind()!=element_kind)
            throw std::invalid_argument("typed array element kind");
    }

    TypeRef model_type() const { return array_.model_type(); }
    TypeRef element_type() const { return array_.element_type(); }
    std::size_t extent() const noexcept { return static_cast<std::size_t>(array_.extent()); }

    FlatIndex flatten(const std::vector<std::uint32_t>& coordinates,std::size_t steps) const {
        return array_.flatten(coordinates,steps);
    }

    std::size_t position(FlatIndex index) const {
        if (!array_.contains(index)) throw std::out_of_range("typed array flat position");
        return static_cast<std::size_t>(index.value);
    }

private:
    ArrayIndexLayout array_;
};

} // namespace dds::xtypes::detail
