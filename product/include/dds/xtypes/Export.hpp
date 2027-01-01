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

// High 16 bits identify the ABI major, low 16 bits the SDK revision.
inline constexpr unsigned DDS_XTYPES_SDK_ABI = 0x00020004u;
extern "C" DDS_XTYPES_API unsigned dds_xtypes_abi_version() noexcept;
