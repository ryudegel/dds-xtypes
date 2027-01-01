// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <cstddef>
#include <string>

namespace dds::xtypes::draft {
// Shared text input and diagnostics; no parser dependency.
enum class Severity { Error, Warning };
struct SourceText { std::string name; std::string text; };
struct Diagnostic { Severity severity; std::string source; std::size_t line=0, column=0; std::string message; };
} // namespace dds::xtypes::draft
