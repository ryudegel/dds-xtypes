#pragma once

#include "SampleStorageAllocator.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {

// The owning sample serializes access. Leases pin charged payload storage and
// expose copies after validating both the owner lifetime and the loan serial.
template<class Stored,class Value,class Index>
class TypedCollectionReadStorage final {
public:
    using Values=std::vector<Stored,SampleStorageAllocator<Stored>>;

private:
    struct State {
        explicit State(std::optional<std::size_t> limit)
            : values(SampleStorageAllocator<Stored>(limit)) {}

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

        Value read_at(Index index) const {
            require_active();
            const auto offset=checked_range(index,1,count_);
            return static_cast<Value>(state_->values[first_+offset]);
        }

        void copy_into(Value* out,std::size_t count) const {
            require_active();
            if (count!=count_ || (count && !out)) throw std::invalid_argument("collection lease extent");
            if (count) std::copy_n(state_->values.data()+first_,count,out);
        }

    private:
        friend class TypedCollectionReadStorage;
        ReadLease(std::shared_ptr<State> state,std::size_t first,std::size_t count) noexcept
            : state_(std::move(state)),first_(first),count_(count),serial_(state_->serial) {}

        void require_active() const {
            if (!*this) throw std::logic_error("inactive collection lease");
        }

        void release() noexcept {
            if (state_ && state_->serial==serial_) state_->leased=false;
            state_.reset();
        }

        std::shared_ptr<State> state_;
        std::size_t first_=0,count_=0;
        std::uint64_t serial_=0;
    };

    explicit TypedCollectionReadStorage(std::optional<std::size_t> limit)
        : state_(std::make_shared<State>(limit)) {}

    TypedCollectionReadStorage(const TypedCollectionReadStorage&)=delete;
    TypedCollectionReadStorage& operator=(const TypedCollectionReadStorage&)=delete;
    ~TypedCollectionReadStorage() { state_->root_alive=false; }

    const Values& values() const noexcept { return state_->values; }

    Values& mutable_values() {
        require_unleased();
        return state_->values;
    }

    ReadLease loan_read(Index first,std::size_t count) {
        require_unleased();
        const auto offset=checked_range(first,count,state_->values.size());
        if (state_->serial==(std::numeric_limits<std::uint64_t>::max)())
            throw std::length_error("collection lease serial");
        ++state_->serial;
        state_->leased=true;
        return ReadLease(state_,offset,count);
    }

    void return_loan(ReadLease& lease) {
        if (lease.state_!=state_ || !lease) throw std::logic_error("collection lease owner or serial");
        lease.release();
    }

private:
    static std::size_t checked_range(Index first,std::size_t count,std::size_t current) {
        if (first.value>current) throw std::out_of_range("typed collection index");
        const auto pos=static_cast<std::size_t>(first.value);
        if (count>current-pos) throw std::out_of_range("typed collection range");
        return pos;
    }

    void require_unleased() const {
        if (state_->leased) throw std::logic_error("collection has an active read lease");
    }

    std::shared_ptr<State> state_;
};

} // namespace dds::xtypes::detail
