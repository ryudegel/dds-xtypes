// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/MetadataContracts.hpp>
#include <cstdlib>
#include <memory>
#include <vector>
#include <utility>
using namespace dds::xtypes::detail;
static void check(bool ok) { if (!ok) std::abort(); }
template<class E, class F> static void fails(F f) {
    try { f(); } catch (const E&) { return; }
    std::abort();
}
// Deliberately small contract fixtures. Actual TypeArena integration belongs
// to declaration_metadata_test; this unit test has no dependency on the arena.
struct Arena { int descriptor; };
using ArenaRef = std::shared_ptr<const Arena>;
struct Sidecar {
    ArenaRef target;
    const ArenaRef& arena() const noexcept { return target; }
};
struct Defaults {
    std::vector<std::pair<unsigned, int>> explicit_values;
    template<class Visitor> void visit_explicit(Visitor visitor) const {
        for (const auto& entry : explicit_values) visitor(entry.first, entry.second);
    }
};
struct Ranges {
    mutable std::vector<unsigned> visited;
    void validate_explicit_default(unsigned site, int value, std::size_t& steps) const {
        if (steps < 2) throw std::length_error("range work");
        steps -= 2;
        visited.push_back(site);
        if (value < 1 || value > 10) throw std::invalid_argument("outside range");
    }
};
int main() {
    const auto a = std::make_shared<const Arena>(Arena{7});
    const auto b = std::make_shared<const Arena>(Arena{7});
    const auto first = std::make_shared<const Sidecar>(Sidecar{a});
    const auto second = std::make_shared<const Sidecar>(Sidecar{a});
    const auto foreign = std::make_shared<const Sidecar>(Sidecar{b});
    const auto unbound = std::make_shared<const Sidecar>(Sidecar{});
    const std::shared_ptr<const Sidecar> absent;
    require_metadata_arena(a);
    require_metadata_arena(a, first, absent, second);
    fails<std::invalid_argument>([&]{ require_metadata_arena(ArenaRef{}, absent); });
    fails<std::invalid_argument>([&]{ require_metadata_arena(a, absent, foreign); });
    fails<std::invalid_argument>([&]{ require_metadata_arena(a, first, unbound); });
    const Defaults empty{};
    Ranges ranges;
    validate_explicit_default_ranges(empty, ranges, 0);
    check(ranges.visited.empty());
    const Defaults valid{{{2, 1}, {8, 10}}};
    validate_explicit_default_ranges(valid, ranges, 6);
    check(ranges.visited == std::vector<unsigned>({2, 8}));
    ranges.visited.clear();
    fails<std::length_error>([&]{ validate_explicit_default_ranges(valid, ranges, 5); });
    check(ranges.visited == std::vector<unsigned>({2}));
    ranges.visited.clear();
    fails<std::length_error>([&]{ validate_explicit_default_ranges(valid, ranges, 0); });
    check(ranges.visited.empty());
    const Defaults invalid{{{2, 1}, {8, 11}, {9, 3}}};
    fails<std::invalid_argument>([&]{ validate_explicit_default_ranges(invalid, ranges, 9); });
    check(ranges.visited == std::vector<unsigned>({2, 8}));
    ranges.visited.clear();
    validate_explicit_default_ranges(valid, ranges, 6);
    check(ranges.visited.size() == 2);
    ranges.visited.clear();
    std::size_t remaining=6;
    validate_explicit_default_ranges_with_budget(valid,ranges,remaining);
    check(remaining==0 && ranges.visited.size()==2);
}
