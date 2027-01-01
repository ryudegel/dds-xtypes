// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once

#include <atomic>
#include <cstddef>
#include <limits>
#include <memory>
#include <memory_resource>
#include <new>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {

class SampleStorageByteBudget final {
public:
    explicit SampleStorageByteBudget(std::size_t limit,
            std::shared_ptr<SampleStorageByteBudget> parent={}) noexcept
        : limit_(limit),parent_(std::move(parent)) {}

private:
    template<class> friend class SampleStorageAllocator;
    friend class SampleStorageMemoryResource;

    void reserve(std::size_t bytes) {
        // 0-byte 요청도 upstream에 전달하되 장부 변경이 없으면 RMW 불필요.
        if (bytes==0) return;
        auto used=used_.load(std::memory_order_relaxed);
        do {
            if (bytes>limit_-used) throw std::length_error("sample storage byte limit");
        } while (!used_.compare_exchange_weak(used,used+bytes,std::memory_order_relaxed));
        if(parent_){
            try {parent_->reserve(bytes);}
            catch(...){used_.fetch_sub(bytes,std::memory_order_relaxed);throw;}
        }
        // 예약을 포함한 동일 장부의 최고 요청량. RSS 또는 upstream 실측이 아니다.
        const auto total=used+bytes;
        auto peak=peak_.load(std::memory_order_relaxed);
        while(peak<total && !peak_.compare_exchange_weak(peak,total,std::memory_order_relaxed)) {}
    }

    void release(std::size_t bytes) noexcept {
        if(!bytes)return;
        used_.fetch_sub(bytes,std::memory_order_relaxed);
        if(parent_)parent_->release(bytes);
    }

    const std::size_t limit_;
    const std::shared_ptr<SampleStorageByteBudget> parent_;
    std::atomic<std::size_t> used_{0},peak_{0};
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

    // Writer scratch has its own cap and shares the reader's total live-byte cap.
    SampleStorageAllocator scratch(std::size_t limit) const {
        if(!budget_ || budget_->parent_)throw std::invalid_argument("scratch requires root owner");
        SampleStorageAllocator child;
        child.budget_=std::make_shared<SampleStorageByteBudget>(limit,budget_);
        return child;
    }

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

    std::optional<std::size_t> peak_requested_bytes() const noexcept {
        if(!budget_)return std::nullopt;
        return budget_->peak_.load(std::memory_order_relaxed);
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
    friend class SampleStorageMemoryResource;
    std::shared_ptr<SampleStorageByteBudget> budget_;
};

// 기존 owner 장부를 PMR 컨테이너에 연결한다. 별도의 할당량 장부는 만들지 않는다.
// bytes는 allocator 요청 크기이며 upstream의 부가 관리 비용/RSS는 포함하지 않는다.
// alignment는 upstream에 그대로 전달하여 over-aligned 요청도 올바르게 처리한다.
class SampleStorageMemoryResource final : public std::pmr::memory_resource {
public:
    template<class T>
    explicit SampleStorageMemoryResource(const SampleStorageAllocator<T>& owner)
        : budget_(owner.budget_) {
        if (!budget_) throw std::invalid_argument("memory resource owner budget required");
    }
private:
    void* do_allocate(std::size_t bytes,std::size_t alignment) override;
    void do_deallocate(void* address,std::size_t bytes,std::size_t alignment) override;
    // 동일 객체의 컨테이너만 상호 deallocate 가능한 것으로 인정한다.
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override;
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
