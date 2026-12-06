#pragma once
#include "TypeGraph.hpp"
#include "TypeNode.hpp"
#include <variant>
#include <type_traits>

namespace dds::xtypes::detail {
// Internal resolved metadata. No wire identity or public binding contract.
enum class AggregateExt { Final, Appendable, Mutable };
struct PrimitiveSpec { Kind kind; };
struct StringSpec { Kind kind; std::uint32_t bound; };
struct SequenceSpec { NodeId element; std::uint32_t bound; };
struct ArraySpec { NodeId element; std::vector<std::uint32_t> dimensions; };
struct MapSpec { NodeId key, element; std::uint32_t bound; };
struct AliasSpec { std::string name; NodeId base; };
struct EnumSpec { std::string name; std::uint32_t bound; Extensibility ext; std::vector<EnumLiteral> literals; };
struct BitmaskSpec { std::string name; std::uint32_t bound; Extensibility ext; std::vector<BitFlag> flags; };
struct StructMember {
    std::uint32_t id;
    std::string name;
    NodeId type;
    bool key = false, optional = false, must_understand = false;
};
struct StructSpec {
    std::string name;
    AggregateExt ext;
    std::optional<NodeId> base;
    std::vector<StructMember> members;
};
using TypeSpec = std::variant<PrimitiveSpec, StringSpec, SequenceSpec, ArraySpec,
                              MapSpec, AliasSpec, EnumSpec, BitmaskSpec, StructSpec>;
struct ArenaLimits { GraphLimits graph; std::size_t validation_steps; };

class TypeArena final {
public:
    using Ref = std::shared_ptr<const TypeArena>;
    const TypeSpec& at(NodeId id) const { return specs_.at(id); }
    std::size_t size() const noexcept { return specs_.size(); }
    const TypeGraph& graph() const noexcept { return *graph_; }
private:
    friend class TypeArenaBuilder;
    TypeArena(std::vector<TypeSpec> specs, TypeGraph::Ref graph)
        : specs_(std::move(specs)), graph_(std::move(graph)) {}
    const std::vector<TypeSpec> specs_;
    const TypeGraph::Ref graph_;
};

class TypeArenaBuilder final {
public:
    explicit TypeArenaBuilder(ArenaLimits limits) : limits_(limits), graph_(limits.graph) {}
    NodeId reserve_node() {
        // Keep graph and payload indices synchronized even on allocation failure.
        specs_.emplace_back();
        try { return graph_.reserve_node(); }
        catch (...) { specs_.pop_back(); throw; }
    }
    void define_node(NodeId id, TypeSpec spec) {
        auto& dest = specs_.at(id);
        if (dest) throw std::logic_error("node already defined");
        Dependencies deps;
        std::visit([&](const auto& s) { validate_local(s, deps); }, spec);
        static_assert(std::is_nothrow_move_constructible_v<TypeSpec>);
        graph_.define_node(id, std::move(deps));
        dest.emplace(std::move(spec));
    }
    TypeArena::Ref freeze() const {
        auto graph = graph_.freeze();
        if (graph->has_inline_cycle()) throw std::invalid_argument("inline type dependency cycle");
        std::size_t budget = limits_.validation_steps;
        std::vector<TypeSpec> snapshot;
        snapshot.reserve(specs_.size());
        for (const auto& spec : specs_) {
            consume(budget);
            if (!spec) throw std::logic_error("unresolved type");
            if (const auto* m = std::get_if<MapSpec>(&*spec)) {
                const auto& key = resolve(m->key, budget);
                const auto* p = std::get_if<PrimitiveSpec>(&key);
                if (!std::holds_alternative<StringSpec>(key) && (!p || !integer(p->kind)))
                    throw std::invalid_argument("unsupported map key");
            }
            if (const auto* s = std::get_if<StructSpec>(&*spec)) validate_base(*s, budget);
            snapshot.push_back(*spec);
        }
        return TypeArena::Ref(new TypeArena(std::move(snapshot), std::move(graph)));
    }
private:
    static void consume(std::size_t& budget) {
        if (!budget) throw std::length_error("validation budget");
        --budget;
    }
    static bool integer(Kind k) noexcept {
        switch (k) {
        case Kind::Int8: case Kind::UInt8: case Kind::Int16: case Kind::UInt16:
        case Kind::Int32: case Kind::UInt32: case Kind::Int64: case Kind::UInt64: return true;
        default: return false;
        }
    }
    static void validate_local(const PrimitiveSpec& s, Dependencies&) {
        if (!is_primitive(s.kind)) throw std::invalid_argument("primitive kind");
    }
    static void validate_local(const StringSpec& s, Dependencies&) {
        if (s.kind != Kind::String8 && s.kind != Kind::String16) throw std::invalid_argument("string kind");
    }
    static void validate_local(const SequenceSpec& s, Dependencies& d) {
        d.push_back({s.element, DependencyKind::Indirect});
    }
    static void validate_local(const ArraySpec& s, Dependencies& d) {
        if (s.dimensions.empty()) throw std::invalid_argument("empty dimensions");
        for (auto n : s.dimensions) if (!n) throw std::invalid_argument("zero dimension");
        d.push_back({s.element, DependencyKind::Inline});
    }
    static void validate_local(const MapSpec& s, Dependencies& d) {
        d.push_back({s.key, DependencyKind::Indirect});
        d.push_back({s.element, DependencyKind::Indirect});
    }
    static void validate_local(const AliasSpec& s, Dependencies& d) {
        if (s.name.empty()) throw std::invalid_argument("empty alias name");
        d.push_back({s.base, DependencyKind::Inline});
    }
    static void validate_local(const EnumSpec& s, Dependencies&) {
        // Reuse R0.2 checks during migration; no TypeNode retained in the arena.
        TypeNode::enumeration(s.name, s.bound, s.ext, s.literals);
    }
    static void validate_local(const BitmaskSpec& s, Dependencies&) {
        TypeNode::bitmask(s.name, s.bound, s.ext, s.flags);
    }
    static void validate_local(const StructSpec& s, Dependencies& d) {
        if (s.name.empty() || (s.ext != AggregateExt::Final && s.ext != AggregateExt::Appendable &&
                              s.ext != AggregateExt::Mutable)) throw std::invalid_argument("structure descriptor");
        if (s.base) d.push_back({*s.base, DependencyKind::Inline});
        std::unordered_set<std::uint32_t> ids;
        std::unordered_set<std::string> names;
        for (const auto& m : s.members) {
            if (m.id > 0x0FFFBFFFu || m.name.empty() || !ids.insert(m.id).second ||
                !names.insert(m.name).second || (m.key && (m.optional || !m.must_understand || s.base)))
                throw std::invalid_argument("invalid structure member");
            d.push_back({m.type, m.optional ? DependencyKind::Indirect : DependencyKind::Inline});
        }
    }
    const TypeSpec& resolve(NodeId id, std::size_t& budget) const {
        for (;;) {
            consume(budget);
            const auto& s = specs_.at(id).value();
            const auto* a = std::get_if<AliasSpec>(&s);
            if (!a) return s;
            id = a->base;
        }
    }
    void validate_base(const StructSpec& s, std::size_t& budget) const {
        if (!s.base) return;
        std::unordered_set<std::uint32_t> ids;
        std::unordered_set<std::string> names;
        for (const auto& m : s.members) { consume(budget); ids.insert(m.id); names.insert(m.name); }
        auto base = s.base;
        while (base) {
            const auto& spec = resolve(*base, budget);
            const auto* b = std::get_if<StructSpec>(&spec);
            if (!b || b->ext != s.ext) throw std::invalid_argument("incompatible base type");
            for (const auto& m : b->members) {
                consume(budget);
                if (!ids.insert(m.id).second || !names.insert(m.name).second)
                    throw std::invalid_argument("inherited member collision");
            }
            base = b->base;
        }
    }
    ArenaLimits limits_;
    TypeGraphBuilder graph_;
    std::vector<std::optional<TypeSpec>> specs_;
};
} // namespace dds::xtypes::detail
