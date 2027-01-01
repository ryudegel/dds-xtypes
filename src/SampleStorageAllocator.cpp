// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/SampleStorageAllocator.hpp>

namespace dds::xtypes::detail {

void* SampleStorageMemoryResource::do_allocate(std::size_t bytes,std::size_t alignment) {
        budget_->reserve(bytes);
        try {
            return std::pmr::new_delete_resource()->allocate(bytes,alignment);
        } catch (...) {
            // 실제 할당이 실패하면 이번 요청만 원복한다.
            budget_->release(bytes);
            throw;
        }
    }
void SampleStorageMemoryResource::do_deallocate(void* address,std::size_t bytes,std::size_t alignment) {
        std::pmr::new_delete_resource()->deallocate(address,bytes,alignment);
        budget_->release(bytes);
    }
    // 동일 객체의 컨테이너만 상호 deallocate 가능한 것으로 인정한다.
bool SampleStorageMemoryResource::do_is_equal(const std::pmr::memory_resource& other) const noexcept {
        return this==&other;
    }

} // namespace dds::xtypes::detail
