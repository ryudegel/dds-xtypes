#pragma once

#include "SampleStorageAllocator.hpp"
#include "ScalarSample.hpp"
#include "TypedSequenceLayout.hpp"
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {

// A typed Boolean sequence with a contiguous canonical 0/1 byte block.
class BooleanSequenceSample final {
public:
    explicit BooleanSequenceSample(TypeRef type,TypedSequenceLimits limits={})
        : layout_(std::move(type),Kind::Boolean,limits),
          values_(SampleStorageAllocator<std::uint8_t>(limits.storage_bytes)) {}

    BooleanSequenceSample(const BooleanSequenceSample&)=delete;
    BooleanSequenceSample& operator=(const BooleanSequenceSample&)=delete;

    TypeRef model_type() const { return layout_.model_type(); }
    std::size_t size() const noexcept { return values_.size(); }

    void read_into(SampleIndex first,bool* out,std::size_t count) const {
        const auto pos=layout_.range(first,count,values_.size());
        require_buffer(out,count);
        for (std::size_t i=0;i<count;++i) out[i]=values_[pos+i]!=0;
    }

    void write_from(SampleIndex first,const bool* input,std::size_t count) {
        const auto pos=layout_.range(first,count,values_.size());
        require_buffer(input,count);
        assign(pos,input,count);
    }

    void append_from(const bool* input,std::size_t count) {
        require_buffer(input,count);
        const auto old=values_.size();
        values_.resize(layout_.grown_size(old,count,values_.max_size()));
        assign(old,input,count);
    }

    void resize(std::size_t size,std::size_t steps=1000000) {
        layout_.check_size(size,values_.max_size());
        if (size<=values_.size()) {
            values_.resize(size);
            return;
        }
        const auto value=std::get<bool>(ScalarSample(layout_.element_type(),{},steps).read());
        values_.resize(size,static_cast<std::uint8_t>(value));
    }

private:
    static void require_buffer(const bool* data,std::size_t count) {
        if (count && !data) throw std::invalid_argument("Boolean sequence buffer");
    }

    void assign(std::size_t offset,const bool* input,std::size_t count) noexcept {
        for (std::size_t i=0;i<count;++i) values_[offset+i]=static_cast<std::uint8_t>(input[i]);
    }

    TypedSequenceLayout layout_;
    std::vector<std::uint8_t,SampleStorageAllocator<std::uint8_t>> values_;
};

} // namespace dds::xtypes::detail
