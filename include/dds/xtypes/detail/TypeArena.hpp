#pragma once
#include "TypeGraph.hpp"
#include "TypeMetadata.hpp"
#include "MemberId.hpp"
#include "UnionCases.hpp"
#include "UnionMemberIds.hpp"
#include "BitsetLayout.hpp"
#include <unordered_map>
#include <variant>
#include <type_traits>
#include "NameValidation.hpp"
#include <array>

namespace dds::xtypes::detail {
// Internal resolved metadata. No wire identity or public binding contract.
enum class AggregateExt { Final, Appendable, Mutable };
struct PrimitiveSpec { Kind kind; };
struct StringSpec {
    Kind kind;
    std::uint32_t bound;
    // Strings carry their character kind implicitly; no extra graph node.
    Kind element_kind() const {
        if (kind == Kind::String8) return Kind::Char8;
        if (kind == Kind::String16) return Kind::Char16;
        throw std::invalid_argument("string kind");
    }
};
struct SequenceSpec { NodeId element; std::uint32_t bound; CollectionFlags element_flags = {}; };
struct ArraySpec {
    NodeId element;
    std::vector<std::uint32_t> dimensions;
    CollectionFlags element_flags = {};
    // Storage planning only, not a restriction on representable type metadata.
    std::uint64_t array_extent() const {
        if (dimensions.empty()) throw std::invalid_argument("empty dimensions");
        std::uint64_t count = 1;
        for (auto d : dimensions) {
            if (!d) throw std::invalid_argument("zero dimension");
            if (count > (std::numeric_limits<std::uint64_t>::max)() / d)
                throw std::overflow_error("array extent overflow");
            count *= d;
        }
        return count;
    }
};
struct MapSpec {
    NodeId key, element;
    std::uint32_t bound;
    CollectionFlags key_flags = {}, element_flags = {};
};
struct AliasSpec { std::string name; NodeId base; };
struct EnumSpec { std::string name; std::uint32_t bound; Extensibility ext; std::vector<EnumLiteral> literals; };
struct BitmaskSpec { std::string name; std::uint32_t bound; Extensibility ext; std::vector<BitFlag> flags; };
struct StructMember {
    std::uint32_t id;
    std::string name;
    NodeId type;
    bool key = false, optional = false, must_understand = false;
    bool external = false;
    TryConstruct try_construct = TryConstruct::Discard;
    bool non_serialized = false;
};
struct StructSpec {
    std::string name;
    AggregateExt ext;
    std::optional<NodeId> base;
    std::vector<StructMember> members;
    bool nested = false;
    AutoId autoid = AutoId::Sequential;
};
// Branch presence is controlled by the discriminator; it is not a struct optional.
// The discriminator is a separate logical member. Its wire MemberId is deferred.
struct UnionBranch {
    std::uint32_t id;
    std::string name;
    NodeId type;
    UnionCaseLabels cases;
    bool external = false, must_understand = false;
    TryConstruct try_construct = TryConstruct::Discard;
};
struct UnionSpec {
    std::string name;
    AggregateExt ext;
    NodeId discriminator;
    std::vector<UnionBranch> branches;
    bool discriminator_key = false, nested = false;
    AutoId autoid = AutoId::Sequential;
    TryConstruct discriminator_try_construct = TryConstruct::Discard;
    std::optional<NodeId> base = {};
    UnionIdPolicy id_policy = UnionIdPolicy::SeparateDiscriminator;
};
// Local bit positions are relative to the end of the base bitset.
// Anonymous reserved bits are represented by gaps and local_extent.
struct BitsetSpec {
    std::string name;
    std::uint32_t local_extent;
    std::vector<BitfieldSpec> fields;
    std::optional<NodeId> base = {};
};
// Resolved constants, not IDL expressions or Annex B wire discriminants.
// Char8/16, Byte and unsigned integers use uint64_t; enum uses int64_t.
// Float128 is canonical MSB-first binary128 bits, not native long double.
using AnnotationValue = std::variant<bool, std::int64_t, std::uint64_t, float, double,
    std::array<std::uint8_t,16>, std::string, std::u16string>;
// Construct the held alternative directly, rather than copy-constructing a
// variant containing an allocating string. This also avoids a reproduced
// libstdc++ 14 variant-copy unwinding failure on std::bad_alloc.
inline AnnotationValue clone_annotation_value(const AnnotationValue& value) {
    return std::visit([](const auto& v) -> AnnotationValue {
        using T=std::decay_t<decltype(v)>;
        return AnnotationValue(std::in_place_type<T>,v);
    },value);
}
struct AnnotationParameter {
    std::string name;
    NodeId type;
    std::optional<AnnotationValue> default_value;
    // Native dynamic identity; absent for declarations with no known MemberId.
    // Annex B annotation parameters do not carry this field.
    std::optional<std::uint32_t> member_id={};
    AnnotationParameter(std::string n,NodeId t,const std::optional<AnnotationValue>& v={},
            std::optional<std::uint32_t> id={}) :name(std::move(n)),type(t),member_id(id) {
        if (v) default_value.emplace(clone_annotation_value(*v));
    }
    AnnotationParameter(const AnnotationParameter& p):AnnotationParameter(p.name,p.type,p.default_value,p.member_id) {}
    AnnotationParameter(AnnotationParameter&&) noexcept=default;
    AnnotationParameter& operator=(AnnotationParameter&&) noexcept=default;
    AnnotationParameter& operator=(const AnnotationParameter& p) {
        if (this!=&p) {AnnotationParameter next(p);*this=std::move(next);}return *this;
    }
};
// Annotation is a semantic type node, not a serializable data aggregate.
struct AnnotationSpec { std::string name; std::vector<AnnotationParameter> parameters; };
using TypeSpec = std::variant<PrimitiveSpec, StringSpec, SequenceSpec, ArraySpec,
                              MapSpec, AliasSpec, EnumSpec, BitmaskSpec, StructSpec, UnionSpec, BitsetSpec, AnnotationSpec>;
// XTypes 1.3 §7.3.1.2.1.15 is an explicit exception to the ordinary
// user-defined annotation constant domain. Admit only the specified builtin
// signature and bitmask, never arbitrary user annotation bitmask parameters.
inline bool representation_mask_parameter(std::string_view annotation,std::size_t parameter_count,
        std::string_view parameter,const TypeSpec& type) noexcept {
    if (annotation!="data_representation" || parameter_count!=1 || parameter!="allowed_kinds") return false;
    const auto* mask=std::get_if<BitmaskSpec>(&type);
    return mask && mask->name=="DataRepresentationMask" && mask->bound==32 && mask->ext==Extensibility::Appendable &&
        mask->flags.size()==3 && mask->flags[0].name=="XCDR1" && mask->flags[0].position==0 &&
        mask->flags[1].name=="XML" && mask->flags[1].position==1 &&
        mask->flags[2].name=="XCDR2" && mask->flags[2].position==2;
}
// Shared constant validation, used by both arena publication and annotation application.
struct AnnotationConstant {
    static void debit(std::size_t& remaining,std::size_t n) {
        if (n>remaining) throw std::length_error("annotation budget");
        remaining-=n;
    }
    static void charge_value(const AnnotationValue& v,std::size_t& bytes) {
        if (const auto* s=std::get_if<std::string>(&v)) debit(bytes,s->size());
        else if (const auto* w=std::get_if<std::u16string>(&v)) {
            if (w->size()>bytes/2) throw std::length_error("annotation value budget");
            debit(bytes,w->size()*2);
        } else debit(bytes,16); // conservative logical scalar charge
    }
    static bool signed_kind(Kind k) noexcept {
        return k==Kind::Int8 || k==Kind::Int16 || k==Kind::Int32 || k==Kind::Int64;
    }
    static AnnotationValue implicit_default(const TypeSpec& type,std::size_t& steps) {
        if (const auto* p=std::get_if<PrimitiveSpec>(&type)) {
            switch(p->kind) {
            case Kind::Boolean: return false;
            case Kind::Float32: return 0.0f;
            case Kind::Float64: return 0.0;
            case Kind::Float128: return std::array<std::uint8_t,16>{};
            default: return signed_kind(p->kind)?AnnotationValue{std::int64_t{0}}:AnnotationValue{std::uint64_t{0}};
            }
        }
        if (const auto* s=std::get_if<StringSpec>(&type))
            return s->kind==Kind::String8?AnnotationValue{std::string{}}:AnnotationValue{std::u16string{}};
        if (const auto* e=std::get_if<EnumSpec>(&type)) {
            debit(steps,e->literals.size());
            return std::int64_t(e->literals[default_literal_index(e->literals)].value);
        }
        throw std::invalid_argument("unsupported annotation parameter type");
    }
    static AnnotationValue parameter_default(const TypeSpec& type,bool representation,std::size_t& steps) {
        return representation?AnnotationValue{std::uint64_t{0}}:implicit_default(type,steps);
    }
    static void validate_parameter(const TypeSpec& type,bool representation,const AnnotationValue& v,std::size_t& steps) {
        if (representation) {
            const auto* mask=std::get_if<std::uint64_t>(&v);
            if (!mask || *mask>(std::numeric_limits<std::uint32_t>::max)()) throw std::invalid_argument("representation mask constant");
            return;
        }
        validate(type,v,steps);
    }
    static void validate(const TypeSpec& type,const AnnotationValue& v,std::size_t& steps) {
        bool ok=false;
        if (const auto* p=std::get_if<PrimitiveSpec>(&type)) {
            switch(p->kind) {
            case Kind::Boolean: ok=std::holds_alternative<bool>(v); break;
            case Kind::Float32: ok=std::holds_alternative<float>(v); break;
            case Kind::Float64: ok=std::holds_alternative<double>(v); break;
            case Kind::Float128: ok=std::holds_alternative<std::array<std::uint8_t,16>>(v); break;
            default:
                if (signed_kind(p->kind)) {
                    if (const auto* x=std::get_if<std::int64_t>(&v)) {
                        DiscriminatorDomain::primitive(p->kind).normalize(*x); ok=true;
                    }
                } else if (const auto* x=std::get_if<std::uint64_t>(&v)) {
                    DiscriminatorDomain::primitive(p->kind).normalize(*x); ok=true;
                }
            }
        } else if (const auto* s=std::get_if<StringSpec>(&type)) {
            // Local UTF-8 octet / UTF-16 code-unit bounds; validate encoded scalars.
            if (s->kind==Kind::String8) {
                if (const auto* x=std::get_if<std::string>(&v))
                    ok=(!s->bound || x->size()<=s->bound) && valid_utf8_no_nul(*x);
            } else if (const auto* x=std::get_if<std::u16string>(&v))
                ok=(!s->bound || x->size()<=s->bound) && valid_utf16_no_nul(*x);
        } else if (const auto* e=std::get_if<EnumSpec>(&type)) {
            if (const auto* x=std::get_if<std::int64_t>(&v)) {
                debit(steps,e->literals.size());
                for (const auto& l : e->literals) if (*x==l.value) { ok=true; break; }
            }
        }
        if (!ok) throw std::invalid_argument("annotation value type or range");
    }
 };

// Shared bounded alias walk over the actual descriptor storage.
template<class Read>
inline NodeId resolve_alias_node(NodeId id, Read read, std::size_t& budget) {
    for (;;) {
        if (!budget) throw std::length_error("validation budget");
        --budget;
        const auto* alias = std::get_if<AliasSpec>(&read(id));
        if (!alias) return id;
        id = alias->base;
    }
}
struct ArenaLimits {
    GraphLimits graph;
    std::size_t validation_steps;
    // Logical retained metadata limits, not exact allocation/RSS limits.
    std::size_t metadata_items = 1000000;
    std::size_t name_bytes = 64u * 1024u * 1024u;
    MemberIdRange member_id_range = MemberIdRange::StrictV13;
    std::uint32_t bitset_bits = 65536;
};

struct UnionBranchRef { NodeId owner; std::size_t index; };
struct EffectiveUnion {
    UnionCases cases;
    std::vector<UnionBranchRef> branches;
    bool keyed;
};

// Structural diagnostic only: does not predict encoded byte count, runtime
// constructibility, key uniqueness or the DDS KeyHash value.
enum class KeyProjectionStatus { NoKey, EmptyProjection, ValueProjection };

class TypeArena final {
public:
    using Ref = std::shared_ptr<const TypeArena>;
    const TypeSpec& at(NodeId id) const { return specs_.at(id); }
    std::size_t size() const noexcept { return specs_.size(); }
    const TypeGraph& graph() const noexcept { return *graph_; }
    // Local node IDs only; count each visited descriptor including the leaf.
    NodeId resolve_alias(NodeId id, std::size_t steps = 1000000) const {
        return resolve_alias_node(id, [&](NodeId node) -> const TypeSpec& { return at(node); }, steps);
    }
    // Explicit/inherited top-level key designation, distinct from the implicit
    // all-member projection of a keyless nested aggregate. Aliases are resolved.
    KeyProjectionStatus key_projection_status(NodeId id, std::size_t steps = 1000000) const {
        const auto root = resolve_alias_node(id, [&](NodeId node) -> const TypeSpec& {
            return at(node);
        }, steps);
        const auto& type = at(root);
        if (std::holds_alternative<UnionSpec>(type))
            return union_cases_.at(root).keyed ? KeyProjectionStatus::ValueProjection : KeyProjectionStatus::NoKey;
        if (!std::holds_alternative<StructSpec>(type))
            throw std::invalid_argument("key projection requires aggregate");
        if (!struct_keyed_.at(root)) return KeyProjectionStatus::NoKey;
        // Successful freeze already checked every selected key path. Traverse
        // structural contributions once, rather than expanding arrays or values.
        std::vector<bool> seen(size(), false);
        std::vector<NodeId> work;
        const auto charge = [&] {
            if (!steps) throw std::length_error("key projection work budget");
            --steps;
        };
        const auto enqueue = [&](NodeId node) {
            charge();
            if (!seen[node]) { work.push_back(node); seen[node] = true; }
        };
        enqueue(root);
        while (!work.empty()) {
            const auto node = work.back(); work.pop_back();
            const auto& spec = at(node);
            if (const auto* a = std::get_if<AliasSpec>(&spec)) enqueue(a->base);
            else if (const auto* array = std::get_if<ArraySpec>(&spec)) enqueue(array->element);
            else if (const auto* st = std::get_if<StructSpec>(&spec)) {
                if (st->base) enqueue(*st->base);
                for (const auto& m : st->members) {
                    charge();
                    if (!m.non_serialized && (!struct_keyed_[node] || m.key)) enqueue(m.type);
                }
            } else {
                // A sequence contributes its length, a union its discriminator,
                // even when all selected nested member projections are empty.
                return KeyProjectionStatus::ValueProjection;
            }
        }
        return KeyProjectionStatus::EmptyProjection;
    }
    // Exact union node only; effective order is base-first, not MemberId.
    std::optional<std::size_t> select_union_branch(NodeId id, DiscriminatorValue value) const {
        return union_cases_.at(id).cases.select(value);
    }
    // Source-profile validation of the already normalized, effective case table.
    void require_idl_union_default_reachable(NodeId id) const {
        union_cases_.at(id).cases.require_idl_default_reachable();
    }
    DiscriminatorValue union_default_discriminator(NodeId id) const {
        return union_cases_.at(id).cases.default_discriminator();
    }
    std::optional<std::size_t> union_default_selection(NodeId id) const {
        return union_cases_.at(id).cases.default_selection();
    }
    std::vector<std::int32_t> union_checked_v13_labels(NodeId id, std::size_t index) const {
        return union_cases_.at(id).cases.checked_v13_labels(union_branch_at(id, index).cases);
    }
    // Exact bitset node; base extent is the origin for local fields.
    std::uint32_t bitset_extent(NodeId id) const {
        return bitset_extents_.at(id);
    }
    std::uint32_t bitfield_position(NodeId id, std::size_t index) const {
        const auto& b = std::get<BitsetSpec>(at(id));
        return bitset_extent(id) - b.local_extent + b.fields.at(index).position;
    }
    std::size_t union_branch_count(NodeId id) const { return union_cases_.at(id).branches.size(); }
    bool union_discriminator_is_key(NodeId id) const { return union_cases_.at(id).keyed; }
    const UnionBranch& union_branch_at(NodeId id, std::size_t index) const {
        const auto ref = union_cases_.at(id).branches.at(index);
        return std::get<UnionSpec>(at(ref.owner)).branches.at(ref.index);
    }
private:
    friend class TypeArenaBuilder;
    TypeArena(std::vector<TypeSpec> specs, TypeGraph::Ref graph,
              std::unordered_map<NodeId, EffectiveUnion> cases,
              std::unordered_map<NodeId, std::uint32_t> extents, std::vector<bool> struct_keyed)
        : specs_(std::move(specs)), graph_(std::move(graph)), union_cases_(std::move(cases)),
          bitset_extents_(std::move(extents)), struct_keyed_(std::move(struct_keyed)) {}
    const std::vector<TypeSpec> specs_;
    const TypeGraph::Ref graph_;
    const std::unordered_map<NodeId, EffectiveUnion> union_cases_;
    const std::unordered_map<NodeId, std::uint32_t> bitset_extents_;
    const std::vector<bool> struct_keyed_;
};

class TypeArenaBuilder final {
public:
    explicit TypeArenaBuilder(ArenaLimits limits) : limits_(limits), graph_(limits.graph) {
        if (!valid_member_id_range(limits.member_id_range))
            throw std::invalid_argument("member id range policy");
    }
    // Read-only source resolution; reference valid until builder mutation.
    const TypeSpec& defined_at(NodeId id) const {
        const auto& spec = specs_.at(id);
        if (!spec) throw std::logic_error("unresolved source type");
        return *spec;
    }
    std::size_t size() const noexcept { return specs_.size(); }
    const TypeSpec* try_defined_at(NodeId id) const {
        const auto& spec = specs_.at(id);
        return spec ? &*spec : nullptr;
    }
    const Dependencies& defined_dependencies(NodeId id) const { return graph_.defined_dependencies(id); }
    MemberIdRange member_id_range() const noexcept { return limits_.member_id_range; }
    NodeId reserve_node() {
        // Keep graph and payload indices synchronized even on allocation failure.
        specs_.emplace_back();
        try { return graph_.reserve_node(); }
        catch (...) { specs_.pop_back(); throw; }
    }
    // Shared logical storage accounting for unpublished graph drafts.
    static void charge_descriptor(const TypeSpec& spec,std::size_t& items,std::size_t& bytes) {
        std::visit([&](const auto& s){charge(s,items,bytes);},spec);
    }
    void define_node(NodeId id, TypeSpec spec) {
        define_node_impl(id, std::move(spec), nullptr);
    }
    // Optional exact dependency witnesses for a provenance-aware frontend.
    // Uses the same validated dependency list as the graph; no duplicate traversal.
    // Order is the descriptor's dependency order (base before struct members;
    // discriminator, base, branches for union; key then element for map).
    void define_node_checked(NodeId id, TypeSpec spec, const std::vector<NodeId>& expected) {
        define_node_impl(id, std::move(spec), &expected);
    }
    TypeArena::Ref freeze() const {
        auto graph = graph_.freeze();
        if (graph->has_inline_cycle()) throw std::invalid_argument("inline type dependency cycle");
        validate_recursive_shapes(*graph);
        std::size_t budget = limits_.validation_steps;
        std::vector<NodeId> key_roots;
        auto keyed = validate_inheritance(budget, key_roots);
        std::unordered_map<NodeId, EffectiveUnion> cases;
        std::vector<TypeSpec> snapshot;
        snapshot.reserve(specs_.size());
        const bool contains_annotation=std::any_of(specs_.begin(),specs_.end(),[](const auto& s){
            return s && std::holds_alternative<AnnotationSpec>(*s);
        });
        for (const auto& spec : specs_) {
            consume(budget);
            if (!spec) throw std::logic_error("unresolved type");
            if (const auto* m = std::get_if<MapSpec>(&*spec)) {
                const auto& key = resolve(m->key, budget);
                const auto* p = std::get_if<PrimitiveSpec>(&key);
                if (!std::holds_alternative<StringSpec>(key) && (!p || !integer(p->kind)))
                    throw std::invalid_argument("unsupported map key");
            }
            if (std::holds_alternative<UnionSpec>(*spec)) {
                const auto id = static_cast<NodeId>(snapshot.size());
                cases.emplace(id, validate_union(id, budget));
            }
            if (const auto* a=std::get_if<AnnotationSpec>(&*spec)) {
                for (const auto& p:a->parameters) {
                    consume(budget);
                    const auto& type=resolve(p.type,budget);
                    const bool representation=representation_mask_parameter(a->name,a->parameters.size(),p.name,type);
                    if (representation && p.default_value) throw std::invalid_argument("fixed representation mask annotation signature");
                    auto implicit=AnnotationConstant::parameter_default(type,representation,budget);
                    AnnotationConstant::validate_parameter(type,representation,p.default_value?*p.default_value:implicit,budget);
                }
            }
            // Annotation schemas are metadata roots, never ordinary data dependencies.
            if (contains_annotation) for (const auto& dep:graph->dependencies(static_cast<NodeId>(snapshot.size()))) {
                consume(budget);
                if (std::holds_alternative<AnnotationSpec>(defined_at(dep.target)))
                    throw std::invalid_argument("annotation used as data type");
            }
            snapshot.push_back(std::visit([](const auto& s)->TypeSpec {
                return TypeSpec(std::in_place_type<std::decay_t<decltype(s)>>,s);
            },*spec));
        }
        auto extents = validate_bitset_inheritance(budget);
        validate_key_shapes(keyed, key_roots, cases, budget);
        return TypeArena::Ref(new TypeArena(std::move(snapshot), std::move(graph), std::move(cases),
                                            std::move(extents), std::move(keyed)));
    }
private:
    void define_node_impl(NodeId id, TypeSpec spec, const std::vector<NodeId>* expected) {
        auto& dest = specs_.at(id);
        if (dest) throw std::logic_error("node already defined");
        auto items = limits_.metadata_items - metadata_items_;
        auto bytes = limits_.name_bytes - name_bytes_;
        std::visit([&](const auto& s) { charge(s, items, bytes); }, spec);
        Dependencies deps;
        std::visit([&](const auto& s) { validate_local(s, deps); }, spec);
        if (expected) {
            if (expected->size() != deps.size()) throw std::invalid_argument("dependency witness count");
            for (std::size_t i = 0; i < deps.size(); ++i)
                if ((*expected)[i] != deps[i].target) throw std::invalid_argument("dependency witness mismatch");
        }
        static_assert(std::is_nothrow_move_constructible_v<TypeSpec>);
        graph_.define_node(id, std::move(deps));
        dest.emplace(std::move(spec));
        metadata_items_ = limits_.metadata_items - items;
        name_bytes_ = limits_.name_bytes - bytes;
    }
    static void debit(std::size_t& remaining, std::size_t amount) {
        if (amount > remaining) throw std::length_error("metadata budget");
        remaining -= amount;
    }
    template<class T>
    static void charge(const T& s, std::size_t& items, std::size_t& bytes) {
        if constexpr (std::is_same_v<T, ArraySpec>) {
            debit(items, s.dimensions.size());
        } else if constexpr (std::is_same_v<T, AliasSpec>) {
            debit(bytes, s.name.size());
        } else if constexpr (std::is_same_v<T, EnumSpec>) {
            debit(items, s.literals.size());
            debit(bytes, s.name.size());
            for (const auto& l : s.literals) debit(bytes, l.name.size());
        } else if constexpr (std::is_same_v<T, BitmaskSpec>) {
            debit(items, s.flags.size());
            debit(bytes, s.name.size());
            for (const auto& f : s.flags) debit(bytes, f.name.size());
        } else if constexpr (std::is_same_v<T, StructSpec>) {
            debit(items, s.members.size());
            debit(bytes, s.name.size());
            for (const auto& m : s.members) debit(bytes, m.name.size());
        } else if constexpr (std::is_same_v<T, UnionSpec>) {
            debit(items, s.branches.size());
            debit(bytes, s.name.size());
            for (const auto& b : s.branches) {
                debit(items, b.cases.labels.size());
                debit(bytes, b.name.size());
            }
        } else if constexpr (std::is_same_v<T, AnnotationSpec>) {
            debit(items,s.parameters.size());debit(bytes,s.name.size());
            for (const auto& p:s.parameters) {
                debit(bytes,p.name.size());
                if (p.default_value) AnnotationConstant::charge_value(*p.default_value,bytes);
            }
        } else if constexpr (std::is_same_v<T, BitsetSpec>) {
            debit(items, s.fields.size());
            debit(bytes, s.name.size());
            for (const auto& f : s.fields) debit(bytes, f.name.size());
        }
    }
    // Every dependency cycle must pass through a named aggregate. Check the
    // induced non-aggregate graph, not merely the membership of each SCC.
    // Node/edge limits bound this O(V+E) pass independently of semantic steps.
    void validate_recursive_shapes(const TypeGraph& graph) const {
        const auto n = graph.size();
        std::vector<bool> included(n);
        std::vector<std::size_t> incoming(n, 0);
        std::size_t count = 0;
        for (std::size_t i = 0; i < n; ++i) {
            included[i] = !std::holds_alternative<StructSpec>(specs_[i].value()) &&
                          !std::holds_alternative<UnionSpec>(specs_[i].value());
            if (included[i]) ++count;
        }
        for (std::size_t i = 0; i < n; ++i) {
            if (!included[i]) continue;
            for (const auto& edge : graph.dependencies(static_cast<NodeId>(i)))
                if (included[edge.target]) ++incoming[edge.target];
        }
        std::vector<NodeId> ready;
        for (std::size_t i = 0; i < n; ++i)
            if (included[i] && !incoming[i]) ready.push_back(static_cast<NodeId>(i));
        for (std::size_t i = 0; i < ready.size(); ++i)
            for (const auto& edge : graph.dependencies(ready[i]))
                if (included[edge.target] && --incoming[edge.target] == 0)
                    ready.push_back(edge.target);
        if (ready.size() != count) throw std::invalid_argument("non-aggregate recursive type");
    }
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
        validate_try_construct(s.element_flags.try_construct);
        d.push_back({s.element, DependencyKind::Indirect});
    }
    static void validate_local(const ArraySpec& s, Dependencies& d) {
        if (s.dimensions.empty()) throw std::invalid_argument("empty dimensions");
        for (auto n : s.dimensions) if (!n) throw std::invalid_argument("zero dimension");
        validate_try_construct(s.element_flags.try_construct);
        d.push_back({s.element, s.element_flags.external ? DependencyKind::Indirect : DependencyKind::Inline});
    }
    static void validate_local(const MapSpec& s, Dependencies& d) {
        validate_try_construct(s.key_flags.try_construct);
        validate_try_construct(s.element_flags.try_construct);
        d.push_back({s.key, DependencyKind::Indirect});
        d.push_back({s.element, DependencyKind::Indirect});
    }
    static void validate_local(const AliasSpec& s, Dependencies& d) {
        if (!valid_complete_name(s.name)) throw std::invalid_argument("empty alias name");
        d.push_back({s.base, DependencyKind::Inline});
    }
    static void validate_local(const EnumSpec& s, Dependencies&) {
        validate_enum(s.name, s.bound, s.ext, s.literals);
    }
    static void validate_local(const BitmaskSpec& s, Dependencies&) {
        validate_bitmask(s.name, s.bound, s.ext, s.flags);
    }
    void validate_local(const StructSpec& s, Dependencies& d) const {
        if (!valid_complete_name(s.name) || (s.ext != AggregateExt::Final && s.ext != AggregateExt::Appendable &&
                              s.ext != AggregateExt::Mutable)) throw std::invalid_argument("structure descriptor");
        if (s.autoid != AutoId::Sequential && s.autoid != AutoId::Hash)
            throw std::invalid_argument("invalid autoid");
        if (s.base) d.push_back({*s.base, DependencyKind::Inline});
        std::unordered_set<std::uint32_t> ids;
        std::unordered_set<std::string> names;
        for (const auto& m : s.members) {
            if (!valid_member_id(m.id, limits_.member_id_range) || !valid_complete_name(m.name) || !ids.insert(m.id).second ||
                !names.insert(m.name).second || (m.key && (m.optional || !m.must_understand || s.base || m.non_serialized)))
                throw std::invalid_argument("invalid structure member");
            validate_try_construct(m.try_construct);
            d.push_back({m.type, (m.optional || m.external) ? DependencyKind::Indirect : DependencyKind::Inline});
        }
    }
    void validate_local(const UnionSpec& s, Dependencies& d) const {
        if (!valid_complete_name(s.name) || s.branches.empty() ||
            (s.ext != AggregateExt::Final && s.ext != AggregateExt::Appendable &&
             s.ext != AggregateExt::Mutable)) throw std::invalid_argument("union descriptor");
        if (s.autoid != AutoId::Sequential && s.autoid != AutoId::Hash)
            throw std::invalid_argument("invalid autoid");
        if (s.id_policy != UnionIdPolicy::SeparateDiscriminator && s.id_policy != UnionIdPolicy::ReserveZero)
            throw std::invalid_argument("invalid union ID policy");
        validate_try_construct(s.discriminator_try_construct);
        if (s.discriminator_try_construct == TryConstruct::Trim)
            throw std::invalid_argument("trim on union discriminator");
        d.push_back({s.discriminator, DependencyKind::Inline});
        if (s.base) {
            if (s.discriminator_key) throw std::invalid_argument("derived union declares key");
            d.push_back({*s.base, DependencyKind::Inline});
        }
        std::unordered_set<std::uint32_t> ids;
        std::unordered_set<std::string_view> names;
        for (const auto& b : s.branches) {
            if (!valid_member_id(b.id, limits_.member_id_range) || !valid_complete_name(b.name) ||
                ascii_iequals(b.name, "discriminator") || b.must_understand || (s.id_policy == UnionIdPolicy::ReserveZero && b.id == 0) ||
                !ids.insert(b.id).second || !names.insert(b.name).second)
                throw std::invalid_argument("invalid union branch");
            validate_try_construct(b.try_construct);
            d.push_back({b.type, b.external ? DependencyKind::Indirect : DependencyKind::Inline});
        }
    }
    void validate_local(const BitsetSpec& s, Dependencies& d) const {
        validate_bitset_layout(s.name, s.local_extent, s.fields,
                               {limits_.metadata_items, limits_.bitset_bits});
        if (s.base) d.push_back({*s.base, DependencyKind::Inline});
    }
    static void validate_local(const AnnotationSpec& s,Dependencies& d) {
        if (!valid_complete_name(s.name)) throw std::invalid_argument("annotation name");
        std::unordered_set<std::string> names;std::unordered_set<std::uint32_t> ids;
        for (const auto& p:s.parameters) {
            if (!valid_complete_name(p.name) || !names.insert(ascii_fold(p.name)).second ||
                (p.member_id && (!valid_member_id(*p.member_id,MemberIdRange::StrictV13) || !ids.insert(*p.member_id).second)))
                throw std::invalid_argument("annotation parameter name/ID");
            d.push_back({p.type,DependencyKind::Inline});
        }
    }
    // Explicitly resolved discriminator identity: primitive kind or identical
    // enum node after alias resolution. No structural equivalence/assignability.
    static bool same_discriminator(const TypeSpec& a, const TypeSpec& b) {
        if (&a == &b) return true;
        const auto* p = std::get_if<PrimitiveSpec>(&a);
        const auto* q = std::get_if<PrimitiveSpec>(&b);
        return p && q && p->kind == q->kind;
    }
    NodeId resolve_id(NodeId id, std::size_t& budget) const {
        return resolve_alias_node(id, [&](NodeId node) -> const TypeSpec& {
            return specs_.at(node).value();
        }, budget);
    }
    const TypeSpec& resolve(NodeId id, std::size_t& budget) const {
        return specs_.at(resolve_id(id, budget)).value();
    }
    EffectiveUnion validate_union(NodeId id, std::size_t& budget) const {
        const auto& s = std::get<UnionSpec>(specs_[id].value());
        const auto& disc = resolve(s.discriminator, budget);
        const auto domain = [&]() {
            if (const auto* p = std::get_if<PrimitiveSpec>(&disc))
                return DiscriminatorDomain::primitive(p->kind);
            if (const auto* e = std::get_if<EnumSpec>(&disc)) {
                debit(budget, e->literals.size());
                return DiscriminatorDomain::enumeration(e->literals, e->literals.size());
            }
            throw std::invalid_argument("invalid union discriminator type");
        };
        // Inline graph cycle check has already run. Walk ancestors iteratively.
        // Each derived cache is flattened; repeated ancestor work is budgeted.
        std::vector<NodeId> chain;
        auto current = id;
        for (;;) {
            consume(budget);
            const auto* b = std::get_if<UnionSpec>(&specs_[current].value());
            if (!b || b->ext != s.ext || b->id_policy != s.id_policy ||
                !same_discriminator(disc, resolve(b->discriminator, budget)))
                throw std::invalid_argument("incompatible union base");
            chain.push_back(current);
            if (!b->base) break;
            current = resolve_id(*b->base, budget);
        }
        const bool keyed = std::get<UnionSpec>(specs_[chain.back()].value()).discriminator_key;
        std::unordered_set<std::uint32_t> ids;
        std::unordered_set<std::string_view> names;
        std::size_t labels = 0;
        std::vector<UnionCaseLabels> branches;
        std::vector<UnionBranchRef> refs;
        for (auto it = chain.rbegin(); it != chain.rend(); ++it) {
            const auto& b = std::get<UnionSpec>(specs_[*it].value());
            debit(budget, b.branches.size());
            for (std::size_t i = 0; i < b.branches.size(); ++i) {
                const auto& m = b.branches[i];
                if (*it != id && m.cases.is_default)
                    throw std::invalid_argument("default in union ancestor");
                if (!ids.insert(m.id).second || !names.insert(m.name).second)
                    throw std::invalid_argument("inherited union member collision");
                debit(budget, m.cases.labels.size());
                labels += m.cases.labels.size(); // bounded by the debited budget
                branches.push_back(m.cases);
                refs.push_back({*it, i});
            }
        }
        return {UnionCases(domain(), branches, {branches.size(), labels}), std::move(refs), keyed};
    }
    // Walk the single-inheritance forest once. Active sets contain only the
    // current ancestor path: siblings may reuse each other's IDs and names.
    std::vector<bool> validate_inheritance(std::size_t& budget, std::vector<NodeId>& key_roots) const {
        std::vector<bool> keyed(specs_.size(), false);
        std::vector<std::vector<NodeId>> children(specs_.size());
        std::vector<NodeId> roots;
        std::vector<std::optional<NodeId>> aliases(specs_.size());
        std::vector<NodeId> path;
        for (std::size_t i = 0; i < specs_.size(); ++i) {
            consume(budget);
            const auto* s = std::get_if<StructSpec>(&specs_[i].value());
            if (!s) continue;
            const auto id = static_cast<NodeId>(i);
            if (!s->base) { roots.push_back(id); continue; }
            auto base = *s->base;
            // Inline cycle rejection precedes this pass; cache alias endpoints.
            path.clear();
            for (;;) {
                consume(budget);
                if (aliases[base]) { base = *aliases[base]; break; }
                const auto* a = std::get_if<AliasSpec>(&specs_[base].value());
                if (!a) break;
                path.push_back(base);
                base = a->base;
            }
            for (auto alias : path) aliases[alias] = base;
            const auto* b = std::get_if<StructSpec>(&specs_[base].value());
            if (!b || b->ext != s->ext) throw std::invalid_argument("incompatible base type");
            children[base].push_back(id);
        }
        std::unordered_set<std::uint32_t> ids;
        std::unordered_set<std::string_view> names;
        struct Frame { NodeId id; std::size_t next; };
        std::vector<Frame> stack;
        const auto enter = [&](NodeId id) {
            consume(budget);
            const auto& s = std::get<StructSpec>(specs_[id].value());
            keyed[id] = !stack.empty() && keyed[stack.back().id];
            for (const auto& m : s.members) {
                consume(budget);
                if (m.key) { keyed[id] = true; key_roots.push_back(m.type); }
                if (!ids.insert(m.id).second || !names.insert(m.name).second)
                    throw std::invalid_argument("inherited member collision");
            }
            stack.push_back({id, 0});
        };
        for (auto root : roots) {
            enter(root);
            while (!stack.empty()) {
                auto& frame = stack.back();
                if (frame.next < children[frame.id].size()) {
                    const auto child = children[frame.id][frame.next++];
                    enter(child);
                } else {
                    const auto& s = std::get<StructSpec>(specs_[frame.id].value());
                    for (const auto& m : s.members) { ids.erase(m.id); names.erase(m.name); }
                    stack.pop_back();
                }
            }
        }
        return keyed;
    }
    // The base is a prefix, including its reserved bits. Validate each
    // inheritance path without copying inherited fields into each child.
    // Alias resolution and all visits are charged to the freeze work budget.
    std::unordered_map<NodeId, std::uint32_t> validate_bitset_inheritance(std::size_t& budget) const {
        std::unordered_map<NodeId, std::uint32_t> extents;
        std::unordered_map<NodeId, std::vector<NodeId>> children;
        std::vector<NodeId> roots;
        for (std::size_t i = 0; i < specs_.size(); ++i) {
            // Already visited by the snapshot pass; charge this pass as well.
            // Preserve the previous budget cost when no bitsets exist.
            const auto* b = std::get_if<BitsetSpec>(&specs_[i].value());
            if (!b) continue;
            consume(budget);
            const auto id = static_cast<NodeId>(i);
            if (!b->base) { roots.push_back(id); continue; }
            const auto base = resolve_id(*b->base, budget);
            if (!std::holds_alternative<BitsetSpec>(specs_[base].value()))
                throw std::invalid_argument("invalid bitset base");
            children[base].push_back(id);
        }
        struct Frame { NodeId id; std::size_t next; };
        std::vector<Frame> stack;
        std::unordered_set<std::string_view> names;
        const auto enter = [&](NodeId id, std::uint32_t prefix) {
            consume(budget);
            const auto& b = std::get<BitsetSpec>(specs_[id].value());
            if (b.local_extent > limits_.bitset_bits - prefix)
                throw std::length_error("inherited bitset extent budget");
            for (const auto& f : b.fields) {
                consume(budget);
                if (prefix + f.position > (std::numeric_limits<std::uint16_t>::max)())
                    throw std::invalid_argument("inherited bitfield position");
                if (!names.insert(f.name).second)
                    throw std::invalid_argument("inherited bitfield name collision");
            }
            extents.emplace(id, prefix + b.local_extent);
            stack.push_back({id, 0});
        };
        for (auto root : roots) {
            enter(root, 0);
            while (!stack.empty()) {
                auto& f = stack.back();
                const auto it = children.find(f.id);
                if (it != children.end() && f.next < it->second.size()) {
                    const auto child = it->second[f.next++];
                    const auto prefix = extents.at(f.id);
                    enter(child, prefix);
                } else {
                    for (const auto& m : std::get<BitsetSpec>(specs_[f.id].value()).fields)
                        names.erase(m.name);
                    stack.pop_back();
                }
            }
        }
        return extents;
    }
    // Selected key paths only. A nested structure with explicit/inherited
    // keys contributes those keys; a keyless structure contributes its
    // serialized members. Visit each projected type at most once.
    // Reject optional members selected by implicit key projection. Finite
    // recursive key values still require a separate serialization audit.
    void validate_key_shapes(const std::vector<bool>& keyed,
                             const std::vector<NodeId>& roots,
                             const std::unordered_map<NodeId, EffectiveUnion>& cases,
                             std::size_t& budget) const {
        if (roots.empty()) return;
        std::vector<bool> seen(specs_.size(), false);
        std::vector<NodeId> work;
        const auto enqueue = [&](NodeId id) {
            consume(budget);
            if (!seen[id]) { seen[id] = true; work.push_back(id); }
        };
        for (auto id : roots) enqueue(id);
        while (!work.empty()) {
            const auto id = work.back(); work.pop_back();
            const auto& spec = specs_[id].value();
            if (std::holds_alternative<MapSpec>(spec))
                throw std::invalid_argument("map in key projection");
            // Local conservative gate until a bitset key wire profile exists.
            if (std::holds_alternative<BitsetSpec>(spec))
                throw std::invalid_argument("unsupported bitset key projection");
            if (const auto* alias = std::get_if<AliasSpec>(&spec)) enqueue(alias->base);
            else if (const auto* array = std::get_if<ArraySpec>(&spec)) enqueue(array->element);
            else if (const auto* seq = std::get_if<SequenceSpec>(&spec)) enqueue(seq->element);
            else if (const auto* st = std::get_if<StructSpec>(&spec)) {
                if (st->base) enqueue(*st->base);
                for (const auto& m : st->members) {
                    consume(budget);
                    if (!m.non_serialized && (!keyed[id] || m.key)) {
                        if (m.optional) throw std::invalid_argument("optional member in key projection");
                        enqueue(m.type);
                    }
                }
            } else if (const auto* u = std::get_if<UnionSpec>(&spec)) {
                enqueue(u->discriminator);
                if (!cases.at(id).keyed) {
                    if (u->base) enqueue(*u->base);
                    for (const auto& b : u->branches) enqueue(b.type);
                }
            }
        }
    }
    std::size_t metadata_items_ = 0, name_bytes_ = 0;
    ArenaLimits limits_;
    TypeGraphBuilder graph_;
    std::vector<std::optional<TypeSpec>> specs_;
};
} // namespace dds::xtypes::detail
