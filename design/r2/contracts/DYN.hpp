#pragma once
// R2 DESIGN ONLY: Compiled writer plan and reader layout; CDR orchestration
#include "IR.hpp"
#include "DAT.hpp"
#include "COMP_NATIVE.hpp"
#include "CDR.hpp"
#include "SIZE.hpp"
namespace dds::xtypes::design_r2 {
enum class Opcode { Value, AggregateBegin, AggregateEnd, Member, Optional, UnionBranch, CollectionBegin, CollectionEnd, Call, Return };
enum class MemberHeaderForm { None, Xcdr1KnownLength, Xcdr1SizedExtended, Xcdr2ExplicitLength, Xcdr2Compact, Xcdr2Sized, Xcdr2ReusedNextInt };
enum class CollectionWireForm { None, FixedArray, CountedSequence, CountedMap, DelimitedArray, DelimitedSequence, DelimitedMapPrinted, DelimitedMapCounted };
struct InstructionWireRules {
    MemberHeaderForm member_header = MemberHeaderForm::None;
    CollectionWireForm collection = CollectionWireForm::None;
    bool primitive_collection = false;
    std::size_t min_element_bytes = 0; // conservative lower bound
};
using InstructionIndex = std::uint32_t;
using EntryIndex = std::uint32_t;
struct Instruction { Opcode op; std::uint32_t ir_node; std::optional<InstructionIndex> next; std::optional<MemberId> id; std::optional<EntryIndex> child_entry; std::optional<std::uint32_t> branch_table, fixed_wire_size; std::optional<std::uint8_t> length_code; InstructionWireRules rules; };
struct WireEntry { std::uint32_t ir_node; InstructionIndex first; };
struct BranchTarget { std::vector<WireCaseLabel> labels; InstructionIndex entry; bool is_default; }; // instruction in the current WireEntry
struct BranchTable { std::vector<BranchTarget> entries; std::optional<std::uint32_t> no_match_exit; };
enum class ValueAccessKind { None, RootScalar, MemberScalar, CompoundRecord, ScalarCollectionElement, PrimitiveBlock, ScalarMapEntry, CompoundMapEntry, UnionScalar, UnionDiscriminator };
struct SlotBinding { InstructionIndex instruction; std::optional<LayoutAddress> address; std::optional<std::uint32_t> conversion_node; ValueAccessKind access; std::optional<std::uint32_t> conversion_step; }; // step index scoped to conversion_node
enum class BoundAction { Access, SkipWriterValue, DefaultReaderValue };
struct BoundCall { InstructionIndex instruction; std::uint32_t target_context; };
struct BindingContextNode { EntryIndex entry; std::optional<std::uint32_t> layout_node, conversion_node; BoundAction action; std::vector<SlotBinding> slots; std::vector<BoundCall> calls; };
// Frame holds a real containing record, not a fake ID for a primitive element.
// Member/union slot is immutable binding data; collection index is call-local.
struct ExecutionFrame { std::uint32_t context; InstructionIndex pc; std::optional<std::uint64_t> instance; std::size_t collection_index, collection_count; std::optional<InstructionIndex> return_pc; };
class WirePlan final {
public:
    static Status compile(const SerializationIR&, const ValidatedProfile&, OperationBudget&, WirePlan&) noexcept;
    SizeBound maximum_size() const noexcept;
    SizeProof size_proof() const noexcept;
    explicit operator bool() const noexcept;
    ValidatedProfile profile() const noexcept;
    SerializationIR ir() const noexcept;
private:
    struct State { SerializationIR ir; ValidatedProfile profile; SizeProof proof; EntryIndex entry; std::vector<WireEntry> entries; std::vector<Instruction> instructions; std::vector<BranchTable> branches; };
    std::shared_ptr<const State> state_;
};
class DynamicEncoder final {
public:
    static Status bind(const WirePlan&, const ValueLayout&, OperationBudget&, DynamicEncoder&) noexcept;
    Status size(const NativeData&, OperationBudget&, std::size_t&) const noexcept;
    Status encode_atomic(const NativeData&, OperationBudget&, Bytes&) const noexcept;
    // Failure: written=0, bytes unspecified. External-buffer direct write requires Core support.
    Status encode_direct(const NativeData&, MutableByteView, OperationBudget&, std::size_t& written) const noexcept;
private:
    struct State { WirePlan plan; ValueLayout layout; std::uint32_t root_context; std::vector<BindingContextNode> contexts; };
    std::shared_ptr<const State> state_;
};
class DynamicTypeSupport;
class DynamicDecoder final {
public:
    Status decode_exact(ByteView, NativeData&, OperationBudget&) const noexcept;
    Status decode_bare_prefix(ByteView, NativeData&, OperationBudget&, std::size_t& consumed) const noexcept;
    Status decode_framed_prefix(ByteView, FramedExtent, NativeData&, OperationBudget&, std::size_t& consumed) const noexcept;
    // No arbitrary external NativeData staging: decoder uses target-account StagedWrite.
    // A future reusable staging capability must prove same owner/account and is not part of first scope.
private:
    friend class DynamicTypeSupport;
    // Only the support facade binds a validated writer plan admitted by its independent RX policy.
    static Status bind(const WirePlan&, const ValueLayout&, const std::optional<ConversionPlan>&, ReceiveCompatibility, OperationBudget&, DynamicDecoder&) noexcept;
    // Execution: begin_decode -> fill -> complete framing/semantic checks -> seal -> commit -> consumed.
    struct State { WirePlan writer_plan; ValueLayout reader_layout; std::optional<ConversionPlan> conversion; ReceiveCompatibility compatibility; std::uint32_t root_context; std::vector<BindingContextNode> contexts; };
    std::shared_ptr<const State> state_;
};
// Immutable per-layout key binding. No per-sample projection or schema maximum calculation.
// calculate uses only its own projection/decision/plan; no caller-supplied decision.
class BoundKeyHash final {
public:
    BoundKeyHash() noexcept = default;
    explicit operator bool() const noexcept;
    static Status bind(const KeyProjection&, const ValueLayout&, OperationBudget&, BoundKeyHash&) noexcept;
    KeySizeDecision decision() const noexcept; // valid handle precondition
    Status calculate(const NativeData&, OperationBudget&, KeyHash&) const noexcept;
private:
    struct State { KeyProjection projection; ValueLayout layout; KeySizeDecision decision; DynamicEncoder encoder; };
    std::shared_ptr<const State> state_;
};
// Historical convenience seam; not a second key engine. If retained, bind then calculate only.
// No new public exposure; consumer audit required before removal.
Status calculate_key_hash(const KeyProjection&, const NativeData&, OperationBudget&, KeyHash&) noexcept;
}
