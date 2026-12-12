#pragma once
// R2 DESIGN ONLY: Shared semantic lowering; not byte algorithm
#include "WIRE_SCHEMA.hpp"
#include "COMMON.hpp"
namespace dds::xtypes::design_r2 {
enum class IROp { Primitive, String, Enum, Bitmask, Bitset, Struct, Union, Array, Sequence, Map, Alias, RecursiveRef };
struct IRNode { IROp op; std::uint32_t source_node; std::vector<std::uint32_t> children; std::vector<MemberId> members; };
class SerializationIR final {
public:
    static Status lower(const WireSchema&, SampleProjection, OperationBudget&, SerializationIR&) noexcept;
    explicit operator bool() const noexcept;
private:
    struct State; std::shared_ptr<const State> state_;
};
class KeyProjection final {
public:
    static Status lower(const WireSchema&, OperationBudget&, KeyProjection&) noexcept;
    explicit operator bool() const noexcept;
    bool keyless() const noexcept;
private:
    struct State; std::shared_ptr<const State> state_;
};
}
