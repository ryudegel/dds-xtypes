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

// NativeData와 기존 typed sample이 사용하는 동일한 연속 값 저장 형식.
// 별도 loan/control 객체 없이 기존 allocator의 owner 장부를 주입할 수 있다.
template<class Stored>
using TypedCollectionValues=std::vector<Stored,SampleStorageAllocator<Stored>>;

// The owning sample serializes access. Leases pin charged payload storage and
// expose copies after validating both the owner lifetime and the loan serial.
template<class Stored,class Value,class Index>
class TypedCollectionReadStorage final {
public:
    using Values=TypedCollectionValues<Stored>;
    // 제어 블록도 기존 owner 장부에 포함시키는 내부 선택자다.
    struct AccountedState {};

private:
    struct State {
        explicit State(const SampleStorageAllocator<Stored>& allocator)
            : values(allocator) {}

        Values values;
        std::uint64_t serial=0;
        bool root_alive=true;
        bool leased=false;
    };

    static std::shared_ptr<State> make_accounted_state(const SampleStorageAllocator<Stored>& owner) {
        // 장부가 없으면 계측 대상으로 가장하지 않는다. 0 한도는 유효하다.
        if (!owner.limit()) throw std::invalid_argument("collection owner budget required");
        return std::allocate_shared<State>(SampleStorageAllocator<State>(owner),owner);
    }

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

    // 기존 호출자는 값 저장에만 한도를 적용한다.
    explicit TypedCollectionReadStorage(std::optional<std::size_t> limit)
        : TypedCollectionReadStorage(limit,false) {}

    // 한 장부를 만들어 제어 블록까지 연결한다. 명시 모드에서 한도가 없으면
    // make_accounted_state가 생성 전 거부한다. 기존 모드는 원소 바이트만 청구한다.
    TypedCollectionReadStorage(std::optional<std::size_t> limit,bool account_control_block)
        : state_(account_control_block ?
            make_accounted_state(SampleStorageAllocator<Stored>(limit)) :
            std::make_shared<State>(SampleStorageAllocator<Stored>(limit))) {}

    // 제어 블록과 값 벡터를 같은 장부에 청구한다. 대여가 살아 있으면
    // root 소멸 후에도 실제 deallocate까지 기존 청구가 남는다.
    // 예산 부족 시 State나 값 벡터를 발행하지 않고 실패한다.
    TypedCollectionReadStorage(AccountedState,const SampleStorageAllocator<Stored>& owner)
        : state_(make_accounted_state(owner)) {}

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

// Exact primitive collection의 검증 완료 후보를 호출 안에서 보관한다.
// 해당 typed access만 후보를 만들고 지정된 binding이 decoder 반환 뒤
// 발행한다. 크기/범위 검사는 각 layout이 맡으며 저장 allocator를 공유한다.
template<class Storage,class PrepareAccess,class Binding>
class TypedCollectionDecodeStage final {
public:
    ~TypedCollectionDecodeStage()=default;
    TypedCollectionDecodeStage(const TypedCollectionDecodeStage&)=delete;
    TypedCollectionDecodeStage& operator=(const TypedCollectionDecodeStage&)=delete;

private:
    friend PrepareAccess;
    friend Binding;

    template<class Reader>
    TypedCollectionDecodeStage(Storage& target,std::size_t count,Reader&& read)
        : target_(&target),
          candidate_(prepare_sample_storage(target.mutable_values(),count,std::forward<Reader>(read))) {}

    // 같은 owner의 loan 상태를 다시 확인하고 검증된 후보를 한 번 교체한다.
    // 이전 값은 후보의 소멸 시 해제되므로 교체 전후의 allocation 청구를 유지한다.
    void commit() & {
        if (!target_) throw std::logic_error("collection decode stage already committed");
        target_->mutable_values().swap(candidate_);
        target_=nullptr;
    }

    Storage* target_;
    typename Storage::Values candidate_;
};

} // namespace dds::xtypes::detail
