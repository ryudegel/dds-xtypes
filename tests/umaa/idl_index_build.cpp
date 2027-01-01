// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
// Standalone, single-threaded benchmark. Measure ordinary C++ allocations separately
// from timing so the allocation counters do not affect the timed executable.
#include <dds/xtypes/frontend/IdlTypeIndex.hpp>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <new>

#ifdef XTYPES_INDEX_TRACK_HEAP
namespace {
struct alignas(std::max_align_t) Header { std::size_t bytes; };
std::size_t live = 0, peak = 0;
}
void* operator new(std::size_t n) {
    if (n > SIZE_MAX - sizeof(Header)) throw std::bad_alloc();
    auto p = static_cast<Header*>(std::malloc(sizeof(Header) + n));
    if (!p) throw std::bad_alloc();
    ::new(p) Header{n};
    live += n;
    if (live > peak) peak = live;
    return p + 1;
}
void operator delete(void* ptr) noexcept {
    if (!ptr) return;
    auto p = static_cast<Header*>(ptr) - 1;
    live -= p->bytes;
    std::free(p);
}
void operator delete(void* ptr, std::size_t) noexcept { ::operator delete(ptr); }
void* operator new[](std::size_t n) { return ::operator new(n); }
void operator delete[](void* ptr) noexcept { ::operator delete(ptr); }
void operator delete[](void* ptr, std::size_t) noexcept { ::operator delete(ptr); }
#endif

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const auto root = std::filesystem::canonical(argv[1]);
    for (int i = 0; i < 31; ++i) {
        dds::xtypes::frontend::IdlTypeIndex index;
#ifdef XTYPES_INDEX_TRACK_HEAP
        const auto base = live;
        peak = base;
#else
        using Clock = std::chrono::steady_clock;
        const auto start = Clock::now();
#endif
        if (!index.set_root_directory(root)) return 1;
#ifdef XTYPES_INDEX_TRACK_HEAP
        const auto retained = live - base, high = peak - base;
        std::cout << retained << ',' << high << '\n';
#else
        std::cout << std::chrono::duration<double, std::milli>(Clock::now()-start).count() << '\n';
#endif
    }
}
