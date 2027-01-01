// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
// MSVC white-box tests only. Never link this archive to the installed SDK.
#include <windows.h>
#include <cstdlib>
#include <new>

void* operator new(std::size_t size) {
    using Deny = bool (*)() noexcept;
    static const auto deny = reinterpret_cast<Deny>(
        GetProcAddress(GetModuleHandleW(nullptr), "xtypes_test_deny_allocation"));
    if (deny && deny()) throw std::bad_alloc();
    if (auto* p = std::malloc(size ? size : 1)) return p;
    throw std::bad_alloc();
}
void* operator new[](std::size_t n) { return ::operator new(n); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
void operator delete[](void* p, std::size_t) noexcept { std::free(p); }
