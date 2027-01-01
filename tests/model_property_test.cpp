// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/TypeGraph.hpp>
#include <dds/xtypes/detail/UnionCases.hpp>
#include <array>
#include <cstdlib>
#include <random>
using namespace dds::xtypes::detail;
static void check(bool ok) { if (!ok) std::abort(); }
static void exercise(const std::uint8_t* data, std::size_t size) {
    if (!size) return;
    std::size_t pos = 0;
    const auto next = [&] { const auto value = data[pos]; pos = (pos + 1) % size; return value; };
    const NodeId n = 1u + next() % 8u;
    TypeGraphBuilder b({n, 2u*n*n});
    for (NodeId i=0;i<n;++i) b.reserve_node();
    bool reach[8][8]{}, direct[8][8]{};
    for (NodeId i=0;i<n;++i) {
        Dependencies edges;
        for (NodeId j=0;j<n;++j) {
            const auto bits=next();
            if (bits&1u) { edges.push_back({j,DependencyKind::Inline}); direct[i][j]=true; }
            if (bits&2u) edges.push_back({j,DependencyKind::Indirect});
            reach[i][j]=(bits&3u)!=0;
        }
        b.define_node(i,std::move(edges));
    }
    for (NodeId k=0;k<n;++k) for (NodeId i=0;i<n;++i) for (NodeId j=0;j<n;++j) {
        reach[i][j]=reach[i][j] || (reach[i][k] && reach[k][j]);
        direct[i][j]=direct[i][j] || (direct[i][k] && direct[k][j]);
    }
    const auto graph=b.freeze();
    const auto components=graph->components();
    bool cycle=false; std::size_t count=0;
    for (NodeId i=0;i<n;++i) {
        cycle=cycle || direct[i][i]; bool first=true;
        for (NodeId j=0;j<n;++j) {
            const bool same=i==j || (reach[i][j] && reach[j][i]);
            check((components.label[i]==components.label[j])==same);
            if (j<i && same) first=false;
        }
        if (first) ++count;
    }
    check(graph->has_inline_cycle()==cycle && components.count==count);
    const bool signed_domain=(next()&1u)!=0;
    const std::size_t branches=1u+next()%8u;
    std::vector<UnionCaseLabels> labels;
    std::array<std::optional<std::size_t>,256> selected{};
    std::optional<std::size_t> fallback;
    bool valid=true;
    const auto value=[&](unsigned index)->DiscriminatorValue {
        if (signed_domain) return static_cast<std::int64_t>(index)-128;
        return static_cast<std::uint64_t>(index);
    };
    for (std::size_t i=0;i<branches;++i) {
        UnionCaseLabels branch;
        branch.is_default=(next()%4u)==0;
        if (branch.is_default) { if (fallback) valid=false; fallback=i; }
        const unsigned label_count=next()%4u;
        if (!label_count && !branch.is_default) valid=false;
        for (unsigned j=0;j<label_count;++j) {
            const auto index=next();
            if (selected[index]) valid=false;
            selected[index]=i; branch.labels.push_back(value(index));
        }
        labels.push_back(std::move(branch));
    }
    try {
        UnionCases cases(DiscriminatorDomain::primitive(signed_domain?Kind::Int8:Kind::Byte),labels,{branches,24});
        check(valid);
        for (unsigned i=0;i<256;++i) check(cases.select(value(i))==(selected[i]?selected[i]:fallback));
    } catch (const std::invalid_argument&) { check(!valid); }
}
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    exercise(data,size); return 0;
}
#ifndef XTYPES_LIBFUZZER
int main() {
    std::mt19937 random(0x032033u);
    std::array<std::uint8_t,128> bytes{};
    for (unsigned i=0;i<4096;++i) {
        for (auto& byte:bytes) byte=static_cast<std::uint8_t>(random()&0xffu);
        exercise(bytes.data(),1u+random()%bytes.size());
    }
}
#endif
