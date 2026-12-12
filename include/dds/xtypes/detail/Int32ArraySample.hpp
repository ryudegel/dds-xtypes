#pragma once

#include "SampleStorageAllocator.hpp"
#include "TypeView.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {

struct Int32ArrayLimits {
    std::size_t elements=1000000;
    std::size_t type_steps=1000000;
    std::optional<std::size_t> storage_bytes={};
};

// Fixed explicit initialization of an Int32 array. Source and destination
// pointer ranges are caller-owned and are used only during the call.
class Int32ArraySample final {
public:
    using FlatIndex=ArrayIndexLayout::FlatIndex;

    Int32ArraySample(TypeRef type,const std::int32_t* initial,std::size_t count,Int32ArrayLimits limits={})
        : layout_(std::move(type),limits.elements,limits.type_steps),
          values_(SampleStorageAllocator<std::int32_t>(limits.storage_bytes)) {
        if (TypeView(layout_.element_type().resolve_alias(limits.type_steps)).get_kind()!=Kind::Int32)
            throw std::invalid_argument("Int32 array type required");
        if (!initial || count!=layout_.extent())
            throw std::invalid_argument("Int32 array initialization extent");
        values_.assign(initial,initial+count);
    }

    Int32ArraySample(const Int32ArraySample&)=delete;
    Int32ArraySample& operator=(const Int32ArraySample&)=delete;

    TypeRef model_type() const { return layout_.model_type(); }
    std::size_t size() const noexcept { return values_.size(); }

    FlatIndex flatten(const std::vector<std::uint32_t>& coordinates,std::size_t steps=1000000) const {
        return layout_.flatten(coordinates,steps);
    }

    std::int32_t read_at(FlatIndex index) const { return values_[checked_index(index)]; }
    void write_at(FlatIndex index,std::int32_t value) { values_[checked_index(index)]=value; }

    void copy_into(std::int32_t* out,std::size_t count) const {
        if (!out || count!=values_.size()) throw std::invalid_argument("Int32 array output extent");
        std::copy(values_.begin(),values_.end(),out);
    }

private:
    std::size_t checked_index(FlatIndex index) const {
        if (!layout_.contains(index)) throw std::out_of_range("Int32 array flat position");
        return static_cast<std::size_t>(index.value);
    }

    ArrayIndexLayout layout_;
    std::vector<std::int32_t,SampleStorageAllocator<std::int32_t>> values_;
};

} // namespace dds::xtypes::detail
