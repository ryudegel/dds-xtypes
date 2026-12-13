#pragma once

#include <atomic>
#include <cstddef>
#include <limits>
#include <memory>
#include <new>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {

class SampleStorageByteBudget final {
public:
    explicit SampleStorageByteBudget(std::size_t limit) noexcept : limit_(limit) {}

private:
    template<class> friend class SampleStorageAllocator;

    void reserve(std::size_t bytes) {
        auto used=used_.load(std::memory_order_relaxed);
        do {
            if (bytes>limit_-used) throw std::length_error("sample storage byte limit");
        } while (!used_.compare_exchange_weak(used,used+bytes,std::memory_order_relaxed));
    }

    void release(std::size_t bytes) noexcept {
        used_.fetch_sub(bytes,std::memory_order_relaxed);
    }

    const std::size_t limit_;
    std::atomic<std::size_t> used_{0};
};

// Same-owner allocator copies share an account. Allocated payload capacity is
// charged until deallocation, including storage retained by an old pin.
template<class T>
class SampleStorageAllocator {
public:
    using value_type=T;

    SampleStorageAllocator() noexcept=default;
    explicit SampleStorageAllocator(std::optional<std::size_t> limit)
        : budget_(limit?std::make_shared<SampleStorageByteBudget>(*limit):nullptr) {}

    template<class U>
    SampleStorageAllocator(const SampleStorageAllocator<U>& other) noexcept : budget_(other.budget_) {}

    T* allocate(std::size_t count) {
        if (count>(std::numeric_limits<std::size_t>::max)()/sizeof(T))
            throw std::bad_array_new_length();
        const auto bytes=count*sizeof(T);
        if (budget_) budget_->reserve(bytes);
        try {
            return std::allocator<T>{}.allocate(count);
        } catch (...) {
            if (budget_) budget_->release(bytes);
            throw;
        }
    }

    void deallocate(T* pointer,std::size_t count) noexcept {
        std::allocator<T>{}.deallocate(pointer,count);
        if (budget_) budget_->release(count*sizeof(T));
    }

    std::optional<std::size_t> limit() const noexcept {
        return budget_?std::optional<std::size_t>{budget_->limit_}:std::nullopt;
    }

    // 같은 장부에 예약·청구된 allocator 요청 바이트의 순간값이다.
    // 무제한 allocator에는 장부가 없으므로 0이 아닌 nullopt를 반환한다.
    // 실제 heap/RSS나 다른 allocator의 점유량은 포함하지 않는다.
    std::optional<std::size_t> requested_bytes() const noexcept {
        if (!budget_) return std::nullopt;
        return budget_->used_.load(std::memory_order_relaxed);
    }

    template<class U>
    bool operator==(const SampleStorageAllocator<U>& other) const noexcept {
        return budget_==other.budget_;
    }

    template<class U>
    bool operator!=(const SampleStorageAllocator<U>& other) const noexcept {
        return !(*this==other);
    }

private:
    template<class> friend class SampleStorageAllocator;
    std::shared_ptr<SampleStorageByteBudget> budget_;
};

// 기존 저장의 allocator로 후보를 준비한다. 양쪽 할당은 같은 장부에
// 남으며 read 실패 시 후보만 해제된다. 이 함수에서 기존 값은 교체하지 않는다.
template<class T,class Reader>
std::vector<T,SampleStorageAllocator<T>> prepare_sample_storage(
        const std::vector<T,SampleStorageAllocator<T>>& values,std::size_t count,Reader&& read) {
    std::vector<T,SampleStorageAllocator<T>> candidate(count,values.get_allocator());
    std::forward<Reader>(read)(candidate.data());
    return candidate;
}

} // namespace dds::xtypes::detail
