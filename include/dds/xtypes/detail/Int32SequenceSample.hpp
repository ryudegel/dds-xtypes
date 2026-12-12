#pragma once

#include "SampleStorageAllocator.hpp"
#include "ScalarSample.hpp"
#include "TypedSequenceLayout.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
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
    using Values=std::vector<std::int32_t,SampleStorageAllocator<std::int32_t>>;
    struct Storage {
        explicit Storage(std::optional<std::size_t> limit)
            : values(SampleStorageAllocator<std::int32_t>(limit)) {}

        Values values;
        std::uint64_t serial=0;
        bool root_alive=true;
        bool leased=false;
    };

public:
    class ReadLease final {
    public:
        ReadLease() noexcept=default;
        ReadLease(const ReadLease&)=delete;
        ReadLease& operator=(const ReadLease&)=delete;
        ReadLease(ReadLease&&) noexcept=default;
        ReadLease& operator=(ReadLease&& other) noexcept {
            if (this!=&other) {
                release();
                state_=std::move(other.state_);
                first_=other.first_;
                count_=other.count_;
                serial_=other.serial_;
            }
            return *this;
        }
        ~ReadLease() { release(); }

        explicit operator bool() const noexcept {
            return state_ && state_->root_alive && state_->leased && state_->serial==serial_;
        }

        std::size_t size() const { require_active(); return count_; }

        std::int32_t read_at(SampleIndex index) const {
            require_active();
            const auto offset=TypedSequenceLayout::range(index,1,count_);
            return state_->values[first_+offset];
        }

        void copy_into(std::int32_t* out,std::size_t count) const {
            require_active();
            if (count!=count_ || (count && !out)) throw std::invalid_argument("Int32 sequence lease extent");
            if (count) std::copy_n(state_->values.data()+first_,count,out);
        }

    private:
        friend class Int32SequenceSample;
        ReadLease(std::shared_ptr<Storage> state,std::size_t first,std::size_t count) noexcept
            : state_(std::move(state)),first_(first),count_(count),serial_(state_->serial) {}

        void require_active() const {
            if (!*this) throw std::logic_error("inactive Int32 sequence lease");
        }
        void release() noexcept {
            if (state_ && state_->serial==serial_) state_->leased=false;
            state_.reset();
        }

        std::shared_ptr<Storage> state_;
        std::size_t first_=0,count_=0;
        std::uint64_t serial_=0;
    };

    explicit Int32SequenceSample(TypeRef type,Int32SequenceLimits limits={})
        : layout_(std::move(type),Kind::Int32,limits),
          state_(std::make_shared<Storage>(limits.storage_bytes)) {}

    Int32SequenceSample(const Int32SequenceSample&)=delete;
    Int32SequenceSample& operator=(const Int32SequenceSample&)=delete;
    ~Int32SequenceSample() { state_->root_alive=false; }

    TypeRef model_type() const { return layout_.model_type(); }
    std::size_t size() const noexcept { return state_->values.size(); }
    std::size_t element_limit() const noexcept { return layout_.element_limit(); }

    void read_into(SampleIndex first,std::int32_t* out,std::size_t count) const {
        const auto pos=layout_.range(first,count,state_->values.size());
        require_buffer(out,count);
        if (count) std::copy_n(state_->values.data()+pos,count,out);
    }

    void write_from(SampleIndex first,const std::int32_t* input,std::size_t count) {
        require_unleased();
        const auto pos=layout_.range(first,count,state_->values.size());
        require_buffer(input,count);
        if (count) std::copy_n(input,count,state_->values.data()+pos);
    }

    void append_from(const std::int32_t* input,std::size_t count) {
        require_unleased();
        require_buffer(input,count);
        (void)layout_.grown_size(state_->values.size(),count,state_->values.max_size());
        if (count) state_->values.insert(state_->values.end(),input,input+count);
    }

    void resize(std::size_t size,std::size_t steps=1000000) {
        require_unleased();
        layout_.check_size(size,state_->values.max_size());
        if (size<=state_->values.size()) {
            state_->values.resize(size);
            return;
        }
        const auto value=std::get<std::int32_t>(ScalarSample(layout_.element_type(),{},steps).read());
        state_->values.resize(size,value);
    }

    ReadLease loan_read(SampleIndex first,std::size_t count) {
        require_unleased();
        const auto offset=layout_.range(first,count,state_->values.size());
        if (state_->serial==(std::numeric_limits<std::uint64_t>::max)())
            throw std::length_error("Int32 sequence lease serial");
        ++state_->serial;
        state_->leased=true;
        return ReadLease(state_,offset,count);
    }

    void return_loan(ReadLease& lease) {
        if (lease.state_!=state_ || !lease) throw std::logic_error("Int32 sequence lease owner or serial");
        lease.release();
    }

private:
    friend class Int32SequenceReadAccess;
    friend class Int32SequenceWriteAccess;

    static void require_buffer(const std::int32_t* data,std::size_t count) {
        if (count && !data) throw std::invalid_argument("Int32 sequence buffer");
    }

    void require_unleased() const {
        if (state_->leased) throw std::logic_error("Int32 sequence has an active read lease");
    }

    TypedSequenceLayout layout_;
    std::shared_ptr<Storage> state_;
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
        return std::forward<Consumer>(consume)(sample.state_->values.data(),sample.state_->values.size());
    }
};

// A new typed block is charged to the same owner as the published values.
class Int32SequenceWriteAccess final {
public:
    template<class Reader>
    static void replace(Int32SequenceSample& sample,std::size_t count,Reader&& read) {
        sample.require_unleased();
        sample.layout_.check_size(count,sample.state_->values.max_size());
        Int32SequenceSample::Values candidate(count,sample.state_->values.get_allocator());
        std::forward<Reader>(read)(candidate.data());
        sample.state_->values.swap(candidate);
    }
};

} // namespace dds::xtypes::detail
