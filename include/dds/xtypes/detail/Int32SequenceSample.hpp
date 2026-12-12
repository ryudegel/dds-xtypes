#pragma once

#include "SampleStorageAllocator.hpp"
#include "ScalarSample.hpp"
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

struct Int32SequenceLimits {
    std::size_t elements=1000000;
    std::size_t type_steps=1000000;
    std::optional<std::size_t> storage_bytes={};
};

// An internal typed sample. Callers own input/output spans and serialize access.
class Int32SequenceSample final {
public:
    explicit Int32SequenceSample(TypeRef type,Int32SequenceLimits limits={})
        : type_(std::move(type)),layout_(validated_layout(type_,limits)),
          values_(SampleStorageAllocator<std::int32_t>(limits.storage_bytes)) {}

    Int32SequenceSample(const Int32SequenceSample&)=delete;
    Int32SequenceSample& operator=(const Int32SequenceSample&)=delete;

    TypeRef model_type() const { return type_; }
    std::size_t size() const noexcept { return values_.size(); }
    std::size_t element_limit() const noexcept { return layout_.limit; }

    void read_into(SampleIndex first,std::int32_t* out,std::size_t count) const {
        const auto pos=checked_range(first,count);
        require_buffer(out,count);
        if (count) std::copy_n(values_.data()+pos,count,out);
    }

    void write_from(SampleIndex first,const std::int32_t* input,std::size_t count) {
        const auto pos=checked_range(first,count);
        require_buffer(input,count);
        if (count) std::copy_n(input,count,values_.data()+pos);
    }

    void append_from(const std::int32_t* input,std::size_t count) {
        require_buffer(input,count);
        if (count>layout_.limit-values_.size() || count>values_.max_size()-values_.size())
            throw std::length_error("Int32 sequence element limit");
        if (count) values_.insert(values_.end(),input,input+count);
    }

    void resize(std::size_t size,std::size_t steps=1000000) {
        if (size>layout_.limit || size>values_.max_size())
            throw std::length_error("Int32 sequence element limit");
        if (size<=values_.size()) {
            values_.resize(size);
            return;
        }
        const auto value=std::get<std::int32_t>(ScalarSample(layout_.element,{},steps).read());
        values_.resize(size,value);
    }

private:
    friend class Int32SequenceReadAccess;
    friend class Int32SequenceWriteAccess;

    struct Layout { TypeRef element; std::size_t limit; };

    static Layout validated_layout(const TypeRef& type,Int32SequenceLimits limits) {
        const VariableCollectionIndexLayout layout(type,0,limits.elements,limits.type_steps);
        const auto descriptor=layout.descriptor();
        if (descriptor.kind()!=Kind::Sequence ||
                TypeView(descriptor.element_type().resolve_alias(limits.type_steps)).get_kind()!=Kind::Int32)
            throw std::invalid_argument("Int32 sequence type required");
        return {descriptor.element_type(),static_cast<std::size_t>(layout.element_limit())};
    }

    static void require_buffer(const std::int32_t* data,std::size_t count) {
        if (count && !data) throw std::invalid_argument("Int32 sequence buffer");
    }

    std::size_t checked_range(SampleIndex first,std::size_t count) const {
        if (first.value>values_.size())
            throw std::out_of_range("Int32 sequence index");
        const auto pos=static_cast<std::size_t>(first.value);
        if (count>values_.size()-pos)
            throw std::out_of_range("Int32 sequence range");
        return pos;
    }

    TypeRef type_;
    Layout layout_;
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
        if (count>sample.layout_.limit || count>sample.values_.max_size())
            throw std::length_error("Int32 sequence staging limit");
        decltype(sample.values_) candidate(count,sample.values_.get_allocator());
        std::forward<Reader>(read)(candidate.data());
        sample.values_.swap(candidate);
    }
};

} // namespace dds::xtypes::detail
