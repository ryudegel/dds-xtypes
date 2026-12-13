# Serialization — R2.2 current contract declarations

Basis c0b4d1ac88dbc5a455a992d9f733b1f4ea2ef3d2, manifest blob 08cb23ec318539020b475dd6658d2ce630437409. Exact bodies copied; aliases refer existing production types, not new classes. Lexical diagrams [DOT](../diagrams/Serialization.dot) show declaration/nested structure, not inferred ownership. Explicit logical edges in runtime_modules.dot; detailed lifetime flows separate. No AST/render/compile.

## IR — Shared semantic lowering; not byte algorithm

Direct dependencies: WIRE_SCHEMA,COMMON; [header](../../../r2/contracts/IR.hpp) blob 8a08e75fa340cfc12ff7818cb5604c1c4216c160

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

## SIZE — Shared maximum size and key-hash branch decision; no DAT or PSM

Direct dependencies: IR,CDR; [header](../../../r2/contracts/SIZE.hpp) blob bead0217d6d551692c2a1805a5087c94aae959da

```cpp
Status maximum_serialized_size(const SerializationIR&, const ValidatedProfile&, OperationBudget&, SizeBound&) noexcept;
// Both operations use bare canonical XCDR2 BE projection, not writer representation.
// Legal threshold witness may establish MD5 without an exact maximum; no guessed bound.
Status maximum_key_size(const KeyProjection&, OperationBudget&, SizeBound&) noexcept;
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

## DYN — Compiled writer plan and reader layout; CDR orchestration

Direct dependencies: IR,DAT,COMP_NATIVE,CDR,SIZE; [header](../../../r2/contracts/DYN.hpp) blob 862c35ef5050b0cefdc69912900001e72bb40064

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
class DynamicDecoder final {
public:
    static Status bind(const WirePlan&, const ValueLayout&, const std::optional<ConversionPlan>&, ReceiveCompatibility, OperationBudget&, DynamicDecoder&) noexcept;
    Status decode_exact(ByteView, NativeData&, OperationBudget&) const noexcept;
    Status decode_bare_prefix(ByteView, NativeData&, OperationBudget&, std::size_t& consumed) const noexcept;
    Status decode_framed_prefix(ByteView, FramedExtent, NativeData&, OperationBudget&, std::size_t& consumed) const noexcept;
    // No arbitrary external NativeData staging: decoder uses target-account StagedWrite.
    // A future reusable staging capability must prove same owner/account and is not part of first scope.
private:
    struct State { WirePlan writer_plan; ValueLayout reader_layout; std::optional<ConversionPlan> conversion; ReceiveCompatibility compatibility; std::uint32_t root_context; std::vector<BindingContextNode> contexts; };
    std::shared_ptr<const State> state_;
};
// Immutable per-layout key binding. No per-sample projection or schema maximum calculation.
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
// Historical convenience seam; hot path uses BoundKeyHash.
Status calculate_key_hash(const KeyProjection&, const NativeData&, OperationBudget&, KeyHash&) noexcept;
```

## STAT — Host-generated typed direct CDR; no TypeRef

Direct dependencies: COMMON,CDR; [header](../../../r2/contracts/STAT.hpp) blob ec9650ae9ca9b8be1efdcc59afc1d1d0dd0daa5e

```cpp
template<class T> struct TypeTraits;
// Opt-in only: a generated or reviewed specialization proves the concrete candidate/publication pair.
// A specialization provides Status preflight(const T&, const T&) noexcept and
// void publish(T& target, T& candidate) noexcept; no allocation, no alias, compatible allocators.
// noexcept expression is necessary, not sufficient; unsupported T rejected before target mutation.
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

## TXT — Optional typed sample text exchange

Direct dependencies: DAT; [header](../../../r2/contracts/TXT.hpp) blob 314aedc3e7f91561f7dec8d807d3cb76f270df80

```cpp
enum class DataSyntax { Xml, Json };
Status read_text(DataSyntax, std::string_view, NativeData&, OperationBudget&) noexcept;
Status write_text(DataSyntax, const NativeData&, OperationBudget&, std::string&) noexcept;
```
