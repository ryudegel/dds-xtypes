// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/frontend/IdlTypeIndex.hpp>
#include <dds/xtypes/traditional/DynamicType.hpp>
#include <iostream>
#include <chrono>
#include <algorithm>
#include <array>

namespace fs = std::filesystem;
namespace f = dds::xtypes::frontend;
namespace t = dds::xtypes::traditional;
using Clock = std::chrono::steady_clock;

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const auto root = fs::canonical(argv[1]);
    f::IdlTypeIndex index;
    if (!index.set_root_directory(root)) return 3;
    f::ScopedIdlImport source(root);
    const auto url = f::file_url(root);
    std::string name, kind, path;
    unsigned total = 0, failures = 0;
    std::cout << "type,kind,expected,actual,path_ok,build_ok,lookup_median_ns\n";
    while (std::cin >> name >> kind >> path) {
        ++total;
        auto file = index.find_file(name);
        bool found = file && *file == root / path;
        bool built = false;
        if (file) {
            auto builder = t::DynamicTypeBuilderFactory::create_type_w_uri(
                f::file_url(*file), name, {url});
            auto type = builder ? builder->build() : t::DynamicTypeRef{};
            auto expected = kind == "struct" ? t::TK_STRUCTURE : kind == "union" ? t::TK_UNION :
                            kind == "enum" ? t::TK_ENUM : t::TK_ALIAS;
            built = type && type->get_name() == name && type->get_kind() == expected;
        }
        std::array<double, 11> times{};
        volatile std::size_t sink = 0;
        for (auto& ns : times) {
            const auto start = Clock::now();
            for (int i = 0; i < 1000; ++i) {
                auto p = index.find_file(name);
                if (p) sink += p->native().size();
            }
            ns = std::chrono::duration<double, std::nano>(Clock::now()-start).count()/1000;
        }
        std::sort(times.begin(), times.end());
        if (!found || !built || !sink) ++failures;
        std::cout << name << ',' << kind << ',' << path << ','
                  << (file ? file->lexically_relative(root).generic_string() : "") << ','
                  << found << ',' << built << ',' << times[5] << '\n';
    }
    std::cerr << "types=" << total << " failures=" << failures << '\n';
    return total == 858 && !failures ? 0 : 1;
}
