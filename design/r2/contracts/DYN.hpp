#pragma once
// R2 DESIGN ONLY: Compiled writer plan and reader layout; CDR orchestration
#include "IR.hpp"
#include "DAT.hpp"
#include "COMP_NATIVE.hpp"
#include "CDR.hpp"
namespace dds::xtypes::design_r2 {
enum class Opcode { Value, AggregateBegin, AggregateEnd, Member, Optional, UnionBranch, CollectionBegin, CollectionEnd, RecursiveCall };
struct Instruction { Opcode op; std::uint32_t ir_node, next, failure_exit; MemberId id; std::optional<std::uint32_t> child_entry, branch_table, fixed_wire_size; std::uint8_t length_code; };
struct BranchTarget { std::vector<WireCaseLabel> labels; std::uint32_t entry; bool is_default; };
struct BranchTable { std::vector<BranchTarget> entries; std::optional<std::uint32_t> no_match_exit; };
struct SlotBinding { std::uint32_t instruction, layout_node; std::optional<LayoutAddress> address; std::optional<std::uint32_t> conversion_node; };
class WirePlan final {
public:
    static Status compile(const SerializationIR&, const ValidatedProfile&, OperationBudget&, WirePlan&) noexcept;
    SizeBound maximum_size() const noexcept;
    explicit operator bool() const noexcept;
    ValidatedProfile profile() const noexcept;
    SerializationIR ir() const noexcept;
private:
    struct State { SerializationIR ir; ValidatedProfile profile; SizeBound maximum; std::uint32_t entry; std::vector<Instruction> instructions; std::vector<BranchTable> branches; };
    std::shared_ptr<const State> state_;
};
class DynamicEncoder final {
public:
    static Status bind(const WirePlan&, const ValueLayout&, OperationBudget&, DynamicEncoder&) noexcept;
    Status size(const NativeData&, OperationBudget&, std::size_t&) const noexcept;
    Status encode_atomic(const NativeData&, OperationBudget&, Bytes&) const noexcept;
    Status encode_direct(const NativeData&, MutableByteView, OperationBudget&, std::size_t& written) const noexcept;
private:
    struct State { WirePlan plan; ValueLayout layout; std::vector<SlotBinding> bindings; };
    std::shared_ptr<const State> state_;
};
class DynamicDecoder final {
public:
    static Status bind(const WirePlan&, const ValueLayout&, const std::optional<ConversionPlan>&, OperationBudget&, DynamicDecoder&) noexcept;
    Status decode_exact(ByteView, NativeData&, OperationBudget&) const noexcept;
    Status decode_prefix(ByteView, NativeData&, OperationBudget&, std::size_t& consumed) const noexcept;
    Status decode_with_staging(ByteView, NativeData&, NativeData& staging, OperationBudget&) const noexcept;
private:
    struct State { WirePlan writer_plan; ValueLayout reader_layout; std::optional<ConversionPlan> conversion; std::vector<SlotBinding> bindings; };
    std::shared_ptr<const State> state_;
};
Status maximum_key_size(const KeyProjection&, OperationBudget&, SizeBound&) noexcept;
Status calculate_key_hash(const KeyProjection&, const NativeData&, OperationBudget&, KeyHash&) noexcept;
}
