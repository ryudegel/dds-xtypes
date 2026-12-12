#pragma once

#include "SampleStorageAllocator.hpp"
#include "ScalarSample.hpp"
#include "TypedSequenceLayout.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {

class Int32SequenceReadAccess;
class Int32SequenceWriteAccess;

using Int32SequenceLimits=TypedSequenceLimits;

// An internal typed sample. Callers own input/output spans and serialize access.
class Int32SequenceSample final {
public:
    explicit Int32SequenceSample(TypeRef type,Int32SequenceLimits limits={})
        : layout_(std::move(type),Kind::Int32,limits),
          values_(SampleStorageAllocator<std::int32_t>(limits.storage_bytes)) {}

    Int32SequenceSample(const Int32SequenceSample&)=delete;
    Int32SequenceSample& operator=(const Int32SequenceSample&)=delete;

    TypeRef model_type() const { return layout_.model_type(); }
    std::size_t size() const noexcept { return values_.size(); }
    std::size_t element_limit() const noexcept { return layout_.element_limit(); }

    void read_into(SampleIndex first,std::int32_t* out,std::size_t count) const {
        const auto pos=layout_.range(first,count,values_.size());
        require_buffer(out,count);
        if (count) std::copy_n(values_.data()+pos,count,out);
    }

    void write_from(SampleIndex first,const std::int32_t* input,std::size_t count) {
        const auto pos=layout_.range(first,count,values_.size());
        require_buffer(input,count);
        if (count) std::copy_n(input,count,values_.data()+pos);
    }

    void append_from(const std::int32_t* input,std::size_t count) {
        require_buffer(input,count);
        (void)layout_.grown_size(values_.size(),count,values_.max_size());
        if (count) values_.insert(values_.end(),input,input+count);
    }

    void resize(std::size_t size,std::size_t steps=1000000) {
        layout_.check_size(size,values_.max_size());
        if (size<=values_.size()) {
            values_.resize(size);
            return;
        }
        const auto value=std::get<std::int32_t>(ScalarSample(layout_.element_type(),{},steps).read());
        values_.resize(size,value);
    }

private:
    friend class Int32SequenceReadAccess;
    friend class Int32SequenceWriteAccess;

    static void require_buffer(const std::int32_t* data,std::size_t count) {
        if (count && !data) throw std::invalid_argument("Int32 sequence buffer");
    }

    TypedSequenceLayout layout_;
    std::vector<std::int32_t,SampleStorageAllocator<std::int32_t>> values_;
};

// Internal synchronous read boundary. The consumer must not retain the span
// or modify the sample during the call.
class Int32SequenceReadAccess final {
public:
    template<class Consumer>
    static auto apply(const Int32SequenceSample& sample,Consumer&& consume) {
        using Result=std::invoke_result_t<Consumer,const std::int32_t*,std::size_t>;
        static_assert(!std::is_pointer_v<Result> && !std::is_reference_v<Result>,
                      "Sequence access must return an owned result");
        return std::forward<Consumer>(consume)(sample.values_.data(),sample.values_.size());
    }
};

// A new typed block is charged to the same owner as the published values.
class Int32SequenceWriteAccess final {
public:
    template<class Reader>
    static void replace(Int32SequenceSample& sample,std::size_t count,Reader&& read) {
        sample.layout_.check_size(count,sample.values_.max_size());
        decltype(sample.values_) candidate(count,sample.values_.get_allocator());
        std::forward<Reader>(read)(candidate.data());
        sample.values_.swap(candidate);
    }
};

} // namespace dds::xtypes::detail
