// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {
// Internal graph indices, never DDS MemberIds or TypeIdentifiers.
using NodeId = std::uint32_t;
enum class DependencyKind { Inline, Indirect };
struct Dependency { NodeId target; DependencyKind kind; };
using Dependencies = std::vector<Dependency>;
struct GraphLimits { std::size_t nodes; std::size_t edges; };
struct Components { std::vector<NodeId> label; std::size_t count = 0; };

// The caller classifies edges after type-semantic validation. Neither an
// indirect edge nor an SCC alone proves a recursive DDS type is legal.
class TypeGraph final {
public:
    using Ref = std::shared_ptr<const TypeGraph>;
    std::size_t size() const noexcept { return edges_.size(); }
    const Dependencies& dependencies(NodeId id) const { return edges_.at(id); }

    // Iterative Kahn traversal of only inline dependencies.
    bool has_inline_cycle() const {
        CycleScratch scratch;
        return has_inline_cycle(scratch);
    }

    // Iterative Kosaraju on all dependencies, O(V+E). Labels are local
    // traversal results, NOT canonical DDS SCC identifiers or ordering.
    Components components() const {
        // 역방향 edge는 대상별 연속 범위로 저장한다. 노드마다 별도 할당하지
        // 않으며 입력 edge 순서와 기존 local SCC label 계약을 유지한다.
        if(size()==(std::numeric_limits<std::size_t>::max)())
            throw std::length_error("reverse graph offset space");
        std::vector<std::size_t> offsets(size()+1,0);
        for(const auto& edges:edges_)
            for(const auto& edge:edges)
                ++offsets[static_cast<std::size_t>(edge.target)+1];
        for(std::size_t i=1;i<offsets.size();++i)
            offsets[i]+=offsets[i-1];
        std::vector<NodeId> reverse(offsets.back());
        {
            auto cursor=offsets;
            for(std::size_t i=0;i<size();++i)
                for(const auto& edge:edges_[i])
                    reverse[cursor[edge.target]++]=static_cast<NodeId>(i);
        }
        struct Frame { NodeId id; std::size_t next; };
        std::vector<Frame> stack;
        std::vector<NodeId> order;
        std::vector<bool> visited(size(), false);
        for (std::size_t i = 0; i < size(); ++i) {
            if (visited[i]) continue;
            visited[i] = true;
            stack.push_back({static_cast<NodeId>(i), 0});
            while (!stack.empty()) {
                auto& frame = stack.back();
                const auto& list = edges_[frame.id];
                if (frame.next == list.size()) {
                    order.push_back(frame.id);
                    stack.pop_back();
                } else {
                    const auto target = list[frame.next++].target;
                    if (!visited[target]) {
                        visited[target] = true;
                        stack.push_back({target, 0});
                    }
                }
            }
        }
        constexpr auto unset = (std::numeric_limits<NodeId>::max)();
        Components result{std::vector<NodeId>(size(), unset), 0};
        std::vector<NodeId> work;
        for (auto it = order.rbegin(); it != order.rend(); ++it) {
            if (result.label[*it] != unset) continue;
            const auto label = static_cast<NodeId>(result.count++);
            result.label[*it] = label;
            work.push_back(*it);
            while (!work.empty()) {
                const auto id = work.back();
                work.pop_back();
                for(std::size_t i=offsets[id];i<offsets[static_cast<std::size_t>(id)+1];++i){
                    const auto target=reverse[i];
                    if (result.label[target] != unset) continue;
                    result.label[target] = label;
                    work.push_back(target);
                }
            }
        }
        return result;
    }
private:
    friend class TypeGraphBuilder;
    friend class TypeArenaBuilder;
    struct CycleScratch {
        std::vector<std::size_t> incoming;
        std::vector<NodeId> ready;
    };
    bool has_inline_cycle(CycleScratch& scratch) const {
        return has_filtered_cycle(scratch,[](NodeId) { return true; },
                                  [](const Dependency& edge) {
                                      return edge.kind == DependencyKind::Inline;
                                  });
    }

    // 두 순환 검사의 공통 Kahn 순회. 노드와 edge 선택 정책은 호출자가
    // 결정하며, 제외된 노드에 연결된 edge는 진입 차수에 포함하지 않는다.
    // 중복 edge도 각각 증가/감소시켜 기존 그래프 의미를 보존한다.
    template<class IncludeNode, class IncludeEdge>
    bool has_filtered_cycle(CycleScratch& scratch,IncludeNode include_node, IncludeEdge include_edge) const {
        auto& incoming=scratch.incoming;
        incoming.assign(size(),0);
        auto& ready=scratch.ready;
        ready.clear();
        for (std::size_t i = 0; i < size(); ++i) {
            if (!include_node(static_cast<NodeId>(i))) continue;
            for (const auto& edge : edges_[i])
                if (include_edge(edge) && include_node(edge.target))
                    ++incoming[edge.target];
        }
        std::size_t count = 0;
        for (std::size_t i = 0; i < size(); ++i) {
            const auto id = static_cast<NodeId>(i);
            if (!include_node(id)) continue;
            ++count;
            if (incoming[i] == 0) ready.push_back(id);
        }
        for (std::size_t i = 0; i < ready.size(); ++i)
            for (const auto& edge : edges_[ready[i]])
                if (include_edge(edge) && include_node(edge.target) &&
                    --incoming[edge.target] == 0)
                    ready.push_back(edge.target);
        return ready.size() != count;
    }

    explicit TypeGraph(std::vector<Dependencies> edges) : edges_(std::move(edges)) {}
    const std::vector<Dependencies> edges_;
};

class TypeGraphBuilder final {
public:
    explicit TypeGraphBuilder(GraphLimits limits) : limits_(limits) {
        if (limits.nodes > (std::numeric_limits<NodeId>::max)())
            throw std::invalid_argument("node limit exceeds index space");
    }
    TypeGraphBuilder(const TypeGraphBuilder&) = delete;
    TypeGraphBuilder& operator=(const TypeGraphBuilder&) = delete;
    TypeGraphBuilder(TypeGraphBuilder&&) = delete;
    TypeGraphBuilder& operator=(TypeGraphBuilder&&) = delete;
    NodeId reserve_node() {
        if (nodes_.size() >= limits_.nodes) throw std::length_error("node budget");
        const auto id = static_cast<NodeId>(nodes_.size());
        nodes_.emplace_back();
        return id;
    }
    void define_node(NodeId id, Dependencies edges) {
        auto& node = nodes_.at(id);
        if (node) throw std::logic_error("node already defined");
        if (edges.size() > limits_.edges - edge_count_) throw std::length_error("edge budget");
        for (const auto& edge : edges) {
            if (edge.target >= nodes_.size()) throw std::out_of_range("dependency index");
            if (edge.kind != DependencyKind::Inline && edge.kind != DependencyKind::Indirect)
                throw std::invalid_argument("dependency kind");
        }
        const auto count = edges.size();
        node.emplace(std::move(edges));
        edge_count_ += count;
    }
    // Read-only construction-time graph observation; reference until mutation.
    const Dependencies& defined_dependencies(NodeId id) const {
        const auto& node = nodes_.at(id);
        if (!node) throw std::logic_error("unresolved graph node");
        return *node;
    }
    TypeGraph::Ref freeze() const {
        std::vector<Dependencies> snapshot;
        snapshot.reserve(nodes_.size());
        for (const auto& node : nodes_) {
            if (!node) throw std::logic_error("unresolved node");
            snapshot.push_back(*node);
        }
        return TypeGraph::Ref(new TypeGraph(std::move(snapshot)));
    }
private:
    GraphLimits limits_;
    std::size_t edge_count_ = 0;
    std::vector<std::optional<Dependencies>> nodes_;
};
} // namespace dds::xtypes::detail
