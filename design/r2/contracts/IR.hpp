#pragma once
// R2 DESIGN ONLY: Shared semantic lowering; not byte algorithm
#include "WIRE_SCHEMA.hpp"
#include "COMMON.hpp"
namespace dds::xtypes::design_r2 {
enum class IROp { Primitive, String, Enum, Bitmask, Bitset, Struct, Union, Array, Sequence, Map, Alias, RecursiveRef };
struct IRMember { MemberId id; std::uint32_t source_declaration_index, child; WireFlags flags; bool default_branch; std::vector<WireCaseLabel> labels; BranchDefaultKnowledge default_knowledge = BranchDefaultKnowledge::Unknown; };
struct IRNode { IROp op; std::uint32_t source_node; std::vector<IRMember> members; std::optional<std::uint32_t> base, discriminator, element, key, related, recursive_target; std::vector<std::uint32_t> bounds; bool bounds_known = false; }; // source_node retains remaining semantic knowledge
class SerializationIR final {
public:
    static Status lower(const WireSchema&, SampleProjection, OperationBudget&, SerializationIR&) noexcept;
    explicit operator bool() const noexcept;
    WireSchema schema() const noexcept;
    SampleProjection projection() const noexcept;
    bool same_snapshot(const SerializationIR&) const noexcept;
    std::uint32_t root() const noexcept;
    // Null on empty handle; borrow only while the immutable snapshot is retained.
    const std::vector<IRNode>* nodes() const & noexcept;
    const std::vector<IRNode>* nodes() const && = delete;
private:
    struct State { WireSchema schema; SampleProjection projection; std::uint32_t root; std::vector<IRNode> nodes; };
    std::shared_ptr<const State> state_;
};
class KeyProjection final {
public:
    // Canonical KeyHash projection (1.3 §7.6.8), not a general KeyHolder type.
    // Preserve source bounds; selected nested aggregate with no explicit keys retains its members.
    // Root keyless remains distinct. Do not infer collection/union/inheritance rules from scalar fixtures.
    static Status lower(const WireSchema&, OperationBudget&, KeyProjection&) noexcept;
    explicit operator bool() const noexcept;
    bool keyless() const noexcept;
    SerializationIR ir() const noexcept;
private:
    struct State { bool keyless; SerializationIR ir; };
    std::shared_ptr<const State> state_;
};
}
