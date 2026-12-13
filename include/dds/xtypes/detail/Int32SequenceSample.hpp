#pragma once

#include "ScalarSample.hpp"
#include "TypedSequenceReadStorage.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace dds::xtypes::detail {

class Int32SequenceReadAccess;
class Int32SequenceWriteAccess;
class Int32SequenceXcdr2Binding;

using Int32SequenceLimits=TypedSequenceLimits;

// An internal typed sample. Callers own input/output spans and serialize access.
class Int32SequenceSample final {
    using Storage=TypedSequenceReadStorage<std::int32_t>;

public:
    using ReadLease=Storage::ReadLease;

    explicit Int32SequenceSample(TypeRef type,Int32SequenceLimits limits={})
        : layout_(std::move(type),Kind::Int32,limits),
          storage_(limits.storage_bytes,limits.account_control_block) {}

    Int32SequenceSample(const Int32SequenceSample&)=delete;
    Int32SequenceSample& operator=(const Int32SequenceSample&)=delete;

    TypeRef model_type() const { return layout_.model_type(); }
    std::size_t size() const noexcept { return storage_.values().size(); }
    std::size_t element_limit() const noexcept { return layout_.element_limit(); }

    void read_into(SampleIndex first,std::int32_t* out,std::size_t count) const {
        const auto pos=layout_.range(first,count,storage_.values().size());
        require_buffer(out,count);
        if (count) std::copy_n(storage_.values().data()+pos,count,out);
    }

    void write_from(SampleIndex first,const std::int32_t* input,std::size_t count) {
        auto& values=storage_.mutable_values();
        const auto pos=layout_.range(first,count,values.size());
        require_buffer(input,count);
        if (count) std::copy_n(input,count,values.data()+pos);
    }

    void append_from(const std::int32_t* input,std::size_t count) {
        auto& values=storage_.mutable_values();
        require_buffer(input,count);
        (void)layout_.grown_size(values.size(),count,values.max_size());
        if (count) values.insert(values.end(),input,input+count);
    }

    void resize(std::size_t size,std::size_t steps=1000000) {
        auto& values=storage_.mutable_values();
        layout_.check_size(size,values.max_size());
        if (size<=values.size()) {
            values.resize(size);
            return;
        }
        const auto value=std::get<std::int32_t>(ScalarSample(layout_.element_type(),{},steps).read());
        values.resize(size,value);
    }

    ReadLease loan_read(SampleIndex first,std::size_t count) { return storage_.loan_read(first,count); }
    void return_loan(ReadLease& lease) { storage_.return_loan(lease); }

private:
    friend class Int32SequenceReadAccess;
    friend class Int32SequenceWriteAccess;

    static void require_buffer(const std::int32_t* data,std::size_t count) {
        if (count && !data) throw std::invalid_argument("Int32 sequence buffer");
    }

    TypedSequenceLayout layout_;
    Storage storage_;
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
        return std::forward<Consumer>(consume)(sample.storage_.values().data(),sample.storage_.values().size());
    }
};

// Int32 후보의 mutable span은 지정된 exact decoder 호출 안에서만 사용한다.
class Int32SequenceWriteAccess final {
    friend class Int32SequenceXcdr2Binding;

    template<class Reader>
    static auto prepare(Int32SequenceSample& sample,std::size_t count,Reader&& read) {
        sample.layout_.check_size(count,sample.storage_.mutable_values().max_size());
        using Stage=TypedCollectionDecodeStage<Int32SequenceSample::Storage,
            Int32SequenceWriteAccess,Int32SequenceXcdr2Binding>;
        return Stage(sample.storage_,count,std::forward<Reader>(read));
    }
};

} // namespace dds::xtypes::detail
