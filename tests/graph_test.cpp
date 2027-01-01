// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/TypeGraph.hpp>
#include <cstdlib>
#include <iostream>
using namespace dds::xtypes::detail;
void check(bool ok) { if (!ok) { std::cerr << "graph check failed\n"; std::exit(1); } }
template<class E, class F> void rejects(F f) {
    try { f(); } catch (const E&) { return; }
    check(false);
}
int main() {
    constexpr auto in = DependencyKind::Inline;
    constexpr auto ind = DependencyKind::Indirect;
    TypeGraphBuilder b({4, 4});
    check(b.freeze()->size() == 0 && !b.freeze()->has_inline_cycle());
    const auto a = b.reserve_node();
    const auto c = b.reserve_node();
    rejects<std::logic_error>([&]{ b.freeze(); });
    rejects<std::out_of_range>([&]{ b.define_node(a, {{2, in}}); });
    rejects<std::invalid_argument>([&]{ b.define_node(a, {{c, static_cast<DependencyKind>(9)}}); });
    rejects<std::length_error>([&]{ b.define_node(a, {{c,in},{c,in},{c,in},{c,in},{c,in}}); });
    Dependencies edges{{c,in}};
    b.define_node(a, edges);
    edges[0].target = a;
    b.define_node(c, {{a,ind}});
    rejects<std::logic_error>([&]{ b.define_node(c, {}); });
    const auto graph = b.freeze();
    check(graph->dependencies(a)[0].target == c && !graph->has_inline_cycle());
    const auto scc = graph->components();
    check(scc.count == 1 && scc.label[a] == scc.label[c]);
    rejects<std::out_of_range>([&]{ graph->dependencies(2); });
    const auto d = b.reserve_node();
    const auto e = b.reserve_node();
    rejects<std::length_error>([&]{ b.reserve_node(); });
    b.define_node(d, {{d,in}});
    b.define_node(e, {{d,in}});
    check(graph->size() == 2 && b.freeze()->has_inline_cycle());
    check(b.freeze()->components().count == 3);
    // 같은 대상의 중복 역방향 edge와 고립 노드가 SCC partition을 바꾸지 않는다.
    {
        TypeGraphBuilder h({4,6});
        for(unsigned i=0;i<4;++i)h.reserve_node();
        h.define_node(0,{{1,ind},{1,ind},{2,in}});
        h.define_node(1,{{0,in}});
        h.define_node(2,{{2,ind}});
        h.define_node(3,{});
        const auto grouped=h.freeze()->components();
        check(grouped.count==3 && grouped.label[0]==grouped.label[1] &&
            grouped.label[0]!=grouped.label[2] && grouped.label[2]!=grouped.label[3] &&
            grouped.label[0]!=grouped.label[3]);
    }
    // Parallel inline edges must balance their indegrees independently.
    // The indirect return edge is excluded only by the inline-cycle policy.
    {
        TypeGraphBuilder g({3,4});
        for (unsigned i=0;i<3;++i) g.reserve_node();
        g.define_node(0,{{1,in},{1,in}});
        g.define_node(1,{{0,ind}});
        g.define_node(2,{{1,in}});
        const auto x=g.freeze();
        check(!x->has_inline_cycle());
        const auto cc=x->components();
        check(cc.count==2 && cc.label[0]==cc.label[1] && cc.label[0]!=cc.label[2]);
    }
    // Exhaustive three-node directed graphs; independent transitive closure
    // checks SCC partition, and all-inline cycle detection, including loops.
    for (unsigned mask = 0; mask < 512; ++mask) {
        TypeGraphBuilder g({3, 9});
        for (unsigned i = 0; i < 3; ++i) g.reserve_node();
        bool reach[3][3]{};
        for (unsigned i = 0; i < 3; ++i) {
            Dependencies list;
            for (unsigned j = 0; j < 3; ++j) {
                if (mask & (1u << (3*i+j))) {
                    list.push_back({j,in});
                    reach[i][j] = true;
                }
            }
            g.define_node(i, std::move(list));
        }
        for (unsigned k = 0; k < 3; ++k)
            for (unsigned i = 0; i < 3; ++i)
                for (unsigned j = 0; j < 3; ++j)
                    reach[i][j] = reach[i][j] || (reach[i][k] && reach[k][j]);
        auto x = g.freeze();
        auto cc = x->components();
        check(x->has_inline_cycle() == (reach[0][0] || reach[1][1] || reach[2][2]));
        unsigned count = 0;
        for (unsigned i = 0; i < 3; ++i) {
            bool first = true;
            for (unsigned j = 0; j < 3; ++j) {
                check((cc.label[i] == cc.label[j]) == (i == j || (reach[i][j] && reach[j][i])));
                if (j < i && cc.label[i] == cc.label[j]) first = false;
            }
            if (first) ++count;
        }
        check(cc.count == count);
    }
    // Large forward chain and indirect back-edge; no recursive call stack.
    constexpr NodeId n = 100000;
    TypeGraph::Ref deep;
    {
        TypeGraphBuilder g({n,n});
        for (NodeId i = 0; i < n; ++i) g.reserve_node();
        for (NodeId i = 0; i < n-1; ++i) g.define_node(i, {{i+1,in}});
        g.define_node(n-1, {{0,ind}});
        deep = g.freeze();
    }
    check(deep->size() == n && !deep->has_inline_cycle());
    check(deep->components().count == 1);
}
