// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <cstdio>
#include <cstdlib>

namespace {
#if defined(__clang__) || defined(__GNUC__) || (defined(_MSC_VER) && _MSC_VER >= 1926)
#define XTYPES_TEST_LOCATION const char* file=__builtin_FILE(),unsigned line=__builtin_LINE()
#else
#define XTYPES_TEST_LOCATION const char* file="test",unsigned line=0
#endif
inline void check(bool ok,XTYPES_TEST_LOCATION) {
    if (ok) return;
    std::fprintf(stderr,"%s:%u: check failed\n",file,line);
    std::fflush(stderr);
    std::abort();
}
namespace xtypes_test {
template<class E,class F> void rejects(F operation,XTYPES_TEST_LOCATION) {
    try {operation();} catch (const E&) {return;}
    check(false,file,line);
}
}
#undef XTYPES_TEST_LOCATION
}
