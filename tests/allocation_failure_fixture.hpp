// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "test_check.hpp"
#include <cstdlib>
#include <iostream>
#include <new>

// Test-only replacement of ordinary global allocation. The tested model
// uses normally aligned types. Do not change production allocator behavior.
namespace {
thread_local bool injecting = false;
thread_local std::size_t countdown = 0;
struct FailAllocation {
    explicit FailAllocation(std::size_t index) { countdown=index; injecting=true; }
    ~FailAllocation() { injecting=false; }
    FailAllocation(const FailAllocation&) = delete;
    FailAllocation& operator=(const FailAllocation&) = delete;
};
}
#if defined(_MSC_VER)
#define XTYPES_TEST_NOINLINE __declspec(noinline)
#elif defined(__GNUC__) || defined(__clang__)
#define XTYPES_TEST_NOINLINE __attribute__((noinline))
#else
#define XTYPES_TEST_NOINLINE
#endif
XTYPES_TEST_NOINLINE void* operator new(std::size_t size) {
    if (injecting && countdown-- == 0) { injecting=false; throw std::bad_alloc(); }
    if (auto* p=std::malloc(size ? size : 1)) return p;
    throw std::bad_alloc();
}
XTYPES_TEST_NOINLINE void* operator new[](std::size_t size) { return ::operator new(size); }
XTYPES_TEST_NOINLINE void operator delete(void* p) noexcept { std::free(p); }
XTYPES_TEST_NOINLINE void operator delete[](void* p) noexcept { std::free(p); }
XTYPES_TEST_NOINLINE void operator delete(void* p,std::size_t) noexcept { std::free(p); }
XTYPES_TEST_NOINLINE void operator delete[](void* p,std::size_t) noexcept { std::free(p); }
#undef XTYPES_TEST_NOINLINE

namespace {
template<class Operation>
bool fail_at(std::size_t index, Operation&& operation) {
    try { FailAllocation guard(index); operation(); }
    catch (const std::bad_alloc&) { return true; }
    return false;
}
template<class Attempt>
std::size_t sweep(Attempt&& attempt) {
    for (std::size_t n=0;n<512;++n) if (!attempt(n)) { check(n>0); return n; }
    std::abort(); // the complete allocation sequence must be exhausted
}
} // namespace

#if defined(_MSC_VER)
// The white-box DLL and its test executable have distinct operator new symbols.
// Use the executable's counter so allocation sweeps include both modules.
extern "C" __declspec(dllexport) bool xtypes_test_deny_allocation() noexcept {
    if (!injecting || countdown-- != 0) return false;
    injecting = false;
    return true;
}
#endif
