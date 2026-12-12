#pragma once

#include "CanonicalBoolean.hpp"
#include "SampleStorageAllocator.hpp"
#include "ScalarSample.hpp"
#include "TypedArrayLayout.hpp"
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {

class BooleanArrayAccess;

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
    friend class BooleanArrayAccess;

    TypedArrayLayout layout_;
    std::vector<std::uint8_t,SampleStorageAllocator<std::uint8_t>> values_;
};

class BooleanArrayAccess final {
public:
    template<class Consumer>
    static auto read(const BooleanArraySample& sample,Consumer&& consume) {
        using Result=std::invoke_result_t<Consumer,const std::uint8_t*,std::size_t>;
        static_assert(!std::is_pointer_v<Result> && !std::is_reference_v<Result>,
                      "Boolean array access must return an owned result");
        return std::forward<Consumer>(consume)(sample.values_.data(),sample.values_.size());
    }

    template<class Reader>
    static void replace(BooleanArraySample& sample,std::size_t count,Reader&& read) {
        if (count!=sample.values_.size()) throw std::invalid_argument("Boolean array staging extent");
        replace_sample_storage(sample.values_,count,[&](std::uint8_t* out) {
            std::forward<Reader>(read)(out);
            require_boolean_octets(out,count);
        });
    }
};

} // namespace dds::xtypes::detail
