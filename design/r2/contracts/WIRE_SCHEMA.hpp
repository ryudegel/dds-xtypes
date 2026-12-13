#pragma once
// R2 DESIGN ONLY: Immutable name-independent wire semantic projection
#include "COMMON.hpp"
namespace dds::xtypes::design_r2 {
enum class WireKind : std::uint8_t { Primitive, String, Enum, Bitmask, Bitset, Array, Sequence, Map, Structure, Union, Alias, Unsupported };
enum class WireExt { Final, Appendable, Mutable };
enum class DefaultKnowledge { Absent, Explicit, TypeDefault, Unknown };
struct WireDefault { DefaultKnowledge knowledge; std::optional<ScalarValue> value; };
enum class NameKnowledge { Absent, FullName, HashOnly };
struct WireName { NameKnowledge knowledge; std::string full_name; std::array<std::uint8_t,4> hash; };
// False is not Unknown. Preserve source knowledge independently of raw flags.
// Existing five-field aggregate callers must explicitly populate known_mask.
enum class FlagKnowledge : std::uint8_t { Key=1, Optional=2, MustUnderstand=4, External=8, TryConstruct=16 };
struct WireFlags { bool key, optional, must_understand, external; std::uint8_t try_construct; std::uint8_t known_mask = 0; };
enum class BranchDefaultKnowledge { Absent, Present, Unknown };
struct WireCaseLabel { std::uint8_t type_kind; ScalarValue value; };
struct WireMember { MemberId id; std::uint32_t child, declaration_index; WireFlags flags; bool default_branch; std::vector<WireCaseLabel> labels; WireName name; WireDefault initial; BranchDefaultKnowledge default_knowledge = BranchDefaultKnowledge::Unknown; }; // default_branch is valid only with known provenance
struct WireLiteral { std::int32_t value; bool is_default; WireName name; BranchDefaultKnowledge default_knowledge = BranchDefaultKnowledge::Unknown; };
struct WireBitflag { std::uint32_t position; WireName name; };
struct WireBitfield { std::uint32_t position, width; std::uint8_t holder_kind; WireName name; };
struct WireNode {
    WireKind kind; std::uint8_t type_kind; WireExt extensibility;
    bool extensibility_known; WireName name;
    std::optional<std::uint32_t> base, discriminator, element, key, related;
    WireFlags discriminator_flags, element_flags, key_flags;
    std::vector<WireMember> members; std::vector<WireLiteral> literals;
    std::vector<WireBitflag> bitflags; std::vector<WireBitfield> bitfields;
    std::vector<std::uint32_t> bounds; std::uint32_t bit_bound;
    bool declaration_order_known; WireDefault initial;
    bool bounds_known = false; // zero bound means unbounded only when known
};
class WireSchema final {
public:
    explicit operator bool() const noexcept;
    // Null on empty handle; borrow only while the immutable snapshot is retained.
    const std::vector<WireNode>* nodes() const & noexcept;
    const std::vector<WireNode>* nodes() const && = delete;
    std::uint32_t root() const noexcept;
    bool same_snapshot(const WireSchema&) const noexcept; // identity of immutable validated state, not semantic equality
    // Copy/allocate only inside the Status boundary. Caller input and output preserved on failure.
    static Status validate_graph(const std::vector<WireNode>&, std::uint32_t, OperationBudget&, WireSchema&) noexcept;
private:
    struct State { std::uint32_t root; std::vector<WireNode> nodes; };
    std::shared_ptr<const State> state_;
};
}
