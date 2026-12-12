#pragma once
// R2 DESIGN ONLY: Immutable name-independent wire semantic projection
#include "COMMON.hpp"
namespace dds::xtypes::design_r2 {
enum class WireKind : std::uint8_t { Primitive, String, Enum, Bitmask, Bitset, Array, Sequence, Map, Structure, Union, Alias, Unsupported };
enum class WireExt { Final, Appendable, Mutable };
enum class DefaultKnowledge { Absent, Explicit, TypeDefault, Unknown };
struct WireDefault { DefaultKnowledge knowledge; std::optional<ScalarValue> value; };
struct WireMember { MemberId id; std::uint32_t child, declaration_index; bool key, optional, must_understand, default_branch; std::uint8_t try_construct; std::vector<std::int64_t> labels; std::optional<std::array<std::uint8_t,4>> name_hash; WireDefault initial; };
struct WireBitfield { std::uint32_t position, width; std::uint8_t holder_kind; };
struct WireNode { WireKind kind; std::uint8_t type_kind; WireExt extensibility; std::vector<WireMember> members; std::vector<WireBitfield> bitfields; std::vector<std::uint32_t> children, bounds; std::uint32_t bit_bound; WireDefault initial; };
class WireSchema final {
public:
    explicit operator bool() const noexcept;
    const std::vector<WireNode>& nodes() const &;
    const std::vector<WireNode>& nodes() const && = delete;
    std::uint32_t root() const noexcept;
    static Status validate_graph(std::vector<WireNode>, std::uint32_t, OperationBudget&, WireSchema&) noexcept;
private:
    struct State; std::shared_ptr<const State> state_;
};
}
