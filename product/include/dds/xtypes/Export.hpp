// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#if defined(_WIN32)
# ifdef DDS_XTYPES_BUILD
#  define DDS_XTYPES_API __declspec(dllexport)
# else
#  define DDS_XTYPES_API __declspec(dllimport)
# endif
#else
# define DDS_XTYPES_API __attribute__((visibility("default")))
#endif
