// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "OperationBudget.hpp"
#include <cstddef>
#include <stdexcept>

namespace dds::xtypes::detail {
// Target arena identity, not DDS type equivalence. A null sidecar denotes
// absence; a different snapshot of the same builder is a different target.
// Custom annotation declarations can retain their own parameter arena.
template<class ArenaRef, class... SidecarRefs>
inline void require_metadata_arena(const ArenaRef& arena, const SidecarRefs&... sidecars) {
    if (!arena) throw std::invalid_argument("null metadata target arena");
    if (!((!sidecars || sidecars->arena().get() == arena.get()) && ...))
        throw std::invalid_argument("metadata target arena mismatch");
}

// Sparse explicit values only. Do not materialize implicit defaults or turn
// an optional member's absence into a numeric value. The range validator
// consumes the same remaining work budget for every declaration site.
template<class Defaults, class Ranges>
inline void validate_explicit_default_ranges_with_budget(const Defaults& defaults,const Ranges& ranges,
                                                         std::size_t& steps) {
    defaults.visit_explicit([&](const auto& site, const auto& value) {
        debit_validation_steps(steps,1,"metadata consistency work budget");
        ranges.validate_explicit_default(site, value, steps);
    });
}
template<class Defaults, class Ranges>
inline void validate_explicit_default_ranges(const Defaults& defaults,const Ranges& ranges,
                                             std::size_t steps) {
    validate_explicit_default_ranges_with_budget(defaults,ranges,steps);
}

} // namespace dds::xtypes::detail
