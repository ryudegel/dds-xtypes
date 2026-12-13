# Serialization — R2.3 final-review candidate
Basis 1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4; exact contract extracts; lexical class inventory not AST, class diagrams indicate declarations and include relationships, not ownership proof. One product, group is compile/test responsibility.

## CDR

Direct includes: none

```cpp
// External CdrBuffer, CdrSizeCalculator, ValueCodec, AggregateCodec, CollectionCodec, Xcdr1Codec, Xcdr2Codec, Encapsulation.
// Core framing and opcode mapping: DCR-017. No runtime byte engine here.
```

~~~mermaid
classDiagram
namespace CDR {

}
~~~

## IR

Direct includes: WIRE_SCHEMA, COMMON

```cpp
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
```

~~~mermaid
classDiagram
namespace IR {
 class IR_IROp
 class IR_IRMember
 class IR_IRNode
 class IR_SerializationIR
 class IR_State
 class IR_KeyProjection
}
~~~

## SIZE

Direct includes: IR, CDR

```cpp
Status maximum_serialized_size(const SerializationIR&, const ValidatedProfile&, OperationBudget&, SizeBound&) noexcept;
// Both operations use bare canonical XCDR2 BE projection, not writer representation.
// Legal threshold witness may establish MD5 without an exact maximum; no guessed bound.
Status maximum_key_size(const KeyProjection&, OperationBudget&, SizeBound&) noexcept;
// Decision is descriptive; executable key bindings retain the exact immutable projection and proof together.
Status decide_key_hash(const KeyProjection&, OperationBudget&, KeySizeDecision&) noexcept;
// Exact maximum and threshold proof are separate. Overflow is not Unbounded.
class SizeProof final {
public:
    SizeProof() noexcept = default;
    explicit operator bool() const noexcept;
    SerializationIR ir() const noexcept;
    ValidatedProfile profile() const noexcept;
    SizeBound maximum() const noexcept;
private:
    struct State { SerializationIR ir; ValidatedProfile profile; SizeBound maximum; };
    std::shared_ptr<const State> state_;
    friend Status prove_size(const SerializationIR&, const ValidatedProfile&, OperationBudget&, SizeProof&) noexcept;
};
Status prove_size(const SerializationIR&, const ValidatedProfile&, OperationBudget&, SizeProof&) noexcept;
```

~~~mermaid
classDiagram
namespace SIZE {
 class SIZE_SizeProof
 class SIZE_State
}
~~~

## DYN

Direct includes: IR, DAT, COMP_NATIVE, CDR, SIZE

```cpp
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
```

~~~mermaid
classDiagram
namespace DYN {
 class DYN_Opcode
 class DYN_MemberHeaderForm
 class DYN_CollectionWireForm
 class DYN_InstructionWireRules
 class DYN_Instruction
 class DYN_WireEntry
 class DYN_BranchTarget
 class DYN_BranchTable
 class DYN_ValueAccessKind
 class DYN_SlotBinding
 class DYN_BoundAction
 class DYN_BoundCall
 class DYN_BindingContextNode
 class DYN_ExecutionFrame
 class DYN_WirePlan
 class DYN_State
 class DYN_DynamicEncoder
 class DYN_DynamicDecoder
 class DYN_BoundKeyHash
}
~~~

## STAT

Direct includes: COMMON, CDR

```cpp
template<class T> struct TypeTraits;
// Opt-in only: a generated or reviewed specialization proves the concrete candidate/publication pair.
// A specialization provides Status preflight(const T&, const T&) noexcept and
// void publish(T& target, T& candidate) noexcept; no allocation, no alias, compatible allocators.
// noexcept expression is necessary, not sufficient; unsupported T rejected before target mutation.
// First concrete candidates: bool/int32_t, independent local scalar, no-throw assignment and trivial destruction.
// Bare scalar decode uses borrowed Core input and validates complete extent before assignment.
// Extend by type-specific construction, destruction,
// allocation domain, internal nonalias and no-throw publish evidence; no arbitrary T or staging.
// Candidate only until full framing and semantic checks; publish before consumed/output success.
// Generated composite preflight validates all members and allocator domains before any target write.
// Publish uses only reviewed nonthrowing swaps/assignments; optional/union transitions require
// nonthrowing move/destruction of all participating alternatives. No generic arbitrary T swap.
template<class T> struct StaticPublishTraits { static constexpr bool supported = false; };
template<class T, MemberId Id> struct MemberTraits;
template<class T> struct StaticCodec {
    static Status size(const T&, const ValidatedProfile&, OperationBudget&, std::size_t&) noexcept;
    static Status encode_direct(const T&, const ValidatedProfile&, MutableByteView, OperationBudget&, std::size_t&) noexcept;
    static Status encode_atomic(const T&, const ValidatedProfile&, OperationBudget&, Bytes&) noexcept;
    static Status decode_exact(ByteView, const DecodePolicy&, T&, OperationBudget&) noexcept;
    static Status decode_bare_exact(ByteView, const ValidatedProfile&, T&, OperationBudget&) noexcept;
    static Status decode_framed_prefix(ByteView, FramedExtent, const DecodePolicy&, T&, OperationBudget&, std::size_t&) noexcept;
    static Status decode_bare_prefix(ByteView, const ValidatedProfile&, T&, OperationBudget&, std::size_t&) noexcept;
    // Optional reusable typed staging only for reviewed same-account, independent candidate traits.
    // Unsupported until preflight proves allocator compatibility and no alias; target unchanged.
    static Status decode_with_staging(ByteView, const DecodePolicy&, T& target, T& staging, OperationBudget&) noexcept;
};
template<class T> Status calculate_static_key_hash(const T&, OperationBudget&, KeyHash&) noexcept;
```

~~~mermaid
classDiagram
namespace STAT {
 class STAT_StaticPublishTraits
 class STAT_StaticCodec
}
~~~

