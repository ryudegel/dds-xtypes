// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <intrin.h>

// x64 MSVC has no GNU inline-assembly memory operand. Escape the addresses
// before timing, then use only a compiler barrier in each measured iteration.
// The sink is never dereferenced and takes no ownership.
namespace bench_msvc {
__declspec(noinline) inline void expose(const void* address) {
    static const void* volatile sink;
    sink = address;
    (void)sink;
}
}
