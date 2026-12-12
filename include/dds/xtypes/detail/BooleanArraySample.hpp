#pragma once

#include "SampleStorageAllocator.hpp"
#include "ScalarSample.hpp"
#include "TypedArrayLayout.hpp"
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {

class BooleanArraySample final {
public:
    using FlatIndex=TypedArrayLayout::FlatIndex;

    BooleanArraySample(TypeRef type,const bool* initial,std::size_t count,TypedArrayLimits limits={})
        : layout_(std::move(type),Kind::Boolean,limits),
          values_(SampleStorageAllocator<std::uint8_t>(limits.storage_bytes)) {
        if (!initial || count!=layout_.extent())
            throw std::invalid_argument("Boolean array initialization extent");
        values_.resize(count);
        for (std::size_t i=0;i<count;++i) values_[i]=static_cast<std::uint8_t>(initial[i]);
    }

    explicit BooleanArraySample(TypeRef type,TypedArrayLimits limits={})
        : layout_(std::move(type),Kind::Boolean,limits),
          values_(SampleStorageAllocator<std::uint8_t>(limits.storage_bytes)) {
        const auto value=std::get<bool>(ScalarSample(layout_.element_type(),{},limits.type_steps).read());
        values_.assign(layout_.extent(),static_cast<std::uint8_t>(value));
    }

    BooleanArraySample(const BooleanArraySample&)=delete;
    BooleanArraySample& operator=(const BooleanArraySample&)=delete;

    TypeRef model_type() const { return layout_.model_type(); }
    std::size_t size() const noexcept { return values_.size(); }

    FlatIndex flatten(const std::vector<std::uint32_t>& coordinates,std::size_t steps=1000000) const {
        return layout_.flatten(coordinates,steps);
    }

    bool read_at(FlatIndex index) const { return values_[layout_.position(index)]!=0; }
    void write_at(FlatIndex index,bool value) {
        values_[layout_.position(index)]=static_cast<std::uint8_t>(value);
    }

    void copy_into(bool* out,std::size_t count) const {
        if (!out || count!=values_.size()) throw std::invalid_argument("Boolean array output extent");
        for (std::size_t i=0;i<count;++i) out[i]=values_[i]!=0;
    }

private:
    TypedArrayLayout layout_;
    std::vector<std::uint8_t,SampleStorageAllocator<std::uint8_t>> values_;
};

} // namespace dds::xtypes::detail
