#pragma once

#include "SampleStorageAllocator.hpp"
#include "ScalarSample.hpp"
#include "TypedArrayLayout.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {

class Int32ArrayAccess;

using Int32ArrayLimits=TypedArrayLimits;

// Fixed explicit initialization of an Int32 array. Source and destination
// pointer ranges are caller-owned and are used only during the call.
class Int32ArraySample final {
public:
    using FlatIndex=TypedArrayLayout::FlatIndex;

    Int32ArraySample(TypeRef type,const std::int32_t* initial,std::size_t count,Int32ArrayLimits limits={})
        : layout_(std::move(type),Kind::Int32,limits),
          values_(SampleStorageAllocator<std::int32_t>(limits.storage_bytes)) {
        if (!initial || count!=layout_.extent())
            throw std::invalid_argument("Int32 array initialization extent");
        values_.assign(initial,initial+count);
    }

    explicit Int32ArraySample(TypeRef type,Int32ArrayLimits limits={})
        : layout_(std::move(type),Kind::Int32,limits),
          values_(SampleStorageAllocator<std::int32_t>(limits.storage_bytes)) {
        const auto value=std::get<std::int32_t>(ScalarSample(layout_.element_type(),{},limits.type_steps).read());
        values_.assign(layout_.extent(),value);
    }

    Int32ArraySample(const Int32ArraySample&)=delete;
    Int32ArraySample& operator=(const Int32ArraySample&)=delete;

    TypeRef model_type() const { return layout_.model_type(); }
    std::size_t size() const noexcept { return values_.size(); }

    FlatIndex flatten(const std::vector<std::uint32_t>& coordinates,std::size_t steps=1000000) const {
        return layout_.flatten(coordinates,steps);
    }

    std::int32_t read_at(FlatIndex index) const { return values_[layout_.position(index)]; }
    void write_at(FlatIndex index,std::int32_t value) { values_[layout_.position(index)]=value; }

    void copy_into(std::int32_t* out,std::size_t count) const {
        if (!out || count!=values_.size()) throw std::invalid_argument("Int32 array output extent");
        std::copy(values_.begin(),values_.end(),out);
    }

private:
    friend class Int32ArrayAccess;

    TypedArrayLayout layout_;
    std::vector<std::int32_t,SampleStorageAllocator<std::int32_t>> values_;
};

// Scoped internal access. Consumers must not retain values across the call.
class Int32ArrayAccess final {
public:
    template<class Consumer>
    static auto read(const Int32ArraySample& sample,Consumer&& consume) {
        using Result=std::invoke_result_t<Consumer,const std::int32_t*,std::size_t>;
        static_assert(!std::is_pointer_v<Result> && !std::is_reference_v<Result>,
                      "Array access must return an owned result");
        return std::forward<Consumer>(consume)(sample.values_.data(),sample.values_.size());
    }

    template<class Reader>
    static void replace(Int32ArraySample& sample,std::size_t count,Reader&& read) {
        if (count!=sample.values_.size()) throw std::invalid_argument("Int32 array staging extent");
        replace_sample_storage(sample.values_,count,std::forward<Reader>(read));
    }
};

} // namespace dds::xtypes::detail
