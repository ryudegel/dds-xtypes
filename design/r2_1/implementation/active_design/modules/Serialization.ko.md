# Serialization — current class and interface design

기준 `1eaf3d2a62c90a266e13f57cf403e81594e6b32e`. 계약 원본 [CONTRACTS.md](../../../../r2/CONTRACTS.md), existing source [Serialization.tsv](../source/Serialization.tsv). 설계 선언과 실제 source ledger는 별도. 기존 source record가 없는 책임도 미구현/보강으로 유지. [전체 모듈 클래스 관계 DOT](../diagrams/Serialization.dot), [관계 인덱스](../CLASS_RELATIONS.tsv). 

## IR

Shared semantic lowering; not byte algorithm. Direct dependencies: WIRE_SCHEMA, COMMON. Design disposition: `PARTIAL_REUSE`.

- 기존 재사용 근거: FixedScalarKeyLayout.hpp; RelatedKeyView.hpp
- 잔여 구현 계약: General semantic IR and canonical key projection; preserve fixed path
- 검토 차단: S07
- [계약 헤더](../../../../r2/contracts/IR.hpp), blob `5dc84a66dd9f982de57284025337f180fa13fcc3` (manifest body match).

```mermaid
classDiagram
  class C195["IROp"]
  class C195 {
    <<enumeration>>
  }
  class C196["IRMember"]
  class C196 {
    <<struct>>
  }
  class C197["IRNode"]
  class C197 {
    <<struct>>
  }
  class C198["SerializationIR"]
  class C198 {
    <<design>>
  }
  class C199["SerializationIR::State"]
  class C199 {
    <<struct>>
  }
  class C200["KeyProjection"]
  class C200 {
    <<design>>
  }
  class C201["KeyProjection::State"]
  class C201 {
    <<struct>>
  }
  C199 ..> C198 : nested declaration
  C201 ..> C200 : nested declaration
```

### Exact contract declarations (design only)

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
    const std::vector<IRNode>& nodes() const &;
    const std::vector<IRNode>& nodes() const && = delete;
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

## SIZE

Shared maximum size and key-hash branch decision; no DAT or PSM. Direct dependencies: IR, CDR. Design disposition: `PARTIAL_REUSE`.

- 기존 재사용 근거: dds-cdr CdrSizeCalculator; FixedScalarKeyHash.hpp
- 잔여 구현 계약: General exact/unknown/unbounded maximum and legal key witness
- 검토 차단: S07
- [계약 헤더](../../../../r2/contracts/SIZE.hpp), blob `bead0217d6d551692c2a1805a5087c94aae959da` (manifest body match).

```mermaid
classDiagram
  class C202["SizeProof"]
  class C202 {
    <<design>>
  }
  class C203["SizeProof::State"]
  class C203 {
    <<struct>>
  }
  C203 ..> C202 : nested declaration
```

### Exact contract declarations (design only)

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

## DYN

Compiled writer plan and reader layout; CDR orchestration. Direct dependencies: IR, DAT, COMP_NATIVE, CDR, SIZE. Design disposition: `PARTIAL_REUSE`.

- 기존 재사용 근거: FixedScalarKeyHash.hpp; Boolean/Int32 Xcdr2Binding.hpp
- 잔여 구현 계약: General bound WirePlan, conversion, exact/prefix, BoundKeyHash
- 검토 차단: A09/S02/S07/S10
- [계약 헤더](../../../../r2/contracts/DYN.hpp), blob `9d92c6920188a96ce18eb7402e2493623704cb6c` (manifest body match).

```mermaid
classDiagram
  class C204["Opcode"]
  class C204 {
    <<enumeration>>
  }
  class C205["MemberHeaderForm"]
  class C205 {
    <<enumeration>>
  }
  class C206["CollectionWireForm"]
  class C206 {
    <<enumeration>>
  }
  class C207["InstructionWireRules"]
  class C207 {
    <<struct>>
  }
  class C208["Instruction"]
  class C208 {
    <<struct>>
  }
  class C209["WireEntry"]
  class C209 {
    <<struct>>
  }
  class C210["BranchTarget"]
  class C210 {
    <<struct>>
  }
  class C211["BranchTable"]
  class C211 {
    <<struct>>
  }
  class C212["ValueAccessKind"]
  class C212 {
    <<enumeration>>
  }
  class C213["SlotBinding"]
  class C213 {
    <<struct>>
  }
  class C214["BoundAction"]
  class C214 {
    <<enumeration>>
  }
  class C215["BoundCall"]
  class C215 {
    <<struct>>
  }
  class C216["BindingContextNode"]
  class C216 {
    <<struct>>
  }
  class C217["ExecutionFrame"]
  class C217 {
    <<struct>>
  }
  class C218["WirePlan"]
  class C218 {
    <<design>>
  }
  class C219["WirePlan::State"]
  class C219 {
    <<struct>>
  }
  class C220["DynamicEncoder"]
  class C220 {
    <<design>>
  }
  class C221["DynamicEncoder::State"]
  class C221 {
    <<struct>>
  }
  class C222["DynamicDecoder"]
  class C222 {
    <<design>>
  }
  class C223["DynamicDecoder::State"]
  class C223 {
    <<struct>>
  }
  class C224["BoundKeyHash"]
  class C224 {
    <<design>>
  }
  class C225["BoundKeyHash::State"]
  class C225 {
    <<struct>>
  }
  C219 ..> C218 : nested declaration
  C221 ..> C220 : nested declaration
  C223 ..> C222 : nested declaration
  C225 ..> C224 : nested declaration
```

### Exact contract declarations (design only)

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
    Status decode_with_staging(ByteView, NativeData&, NativeData& staging, OperationBudget&) const noexcept;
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

## STAT

Host-generated typed direct CDR; no TypeRef. Direct dependencies: COMMON, CDR. Design disposition: `PARTIAL_REUSE`.

- 기존 재사용 근거: PrimitiveArrayXcdr2.hpp; PrimitiveSequenceXcdr2.hpp; FixedScalarKeyWriter.hpp
- 잔여 구현 계약: Typed static codec contract, independent direct calls and fixtures
- 검토 차단: A04/S02/S07
- [계약 헤더](../../../../r2/contracts/STAT.hpp), blob `6716363772cc5928864288dff658291ecc3801eb` (manifest body match).

```mermaid
classDiagram
  class C226["StaticCodec"]
  class C226 {
    <<struct>>
  }

```

### Exact contract declarations (design only)

```cpp
template<class T> struct TypeTraits;
template<class T, MemberId Id> struct MemberTraits;
template<class T> struct StaticCodec {
    static Status size(const T&, const ValidatedProfile&, OperationBudget&, std::size_t&) noexcept;
    static Status encode_direct(const T&, const ValidatedProfile&, MutableByteView, OperationBudget&, std::size_t&) noexcept;
    static Status encode_atomic(const T&, const ValidatedProfile&, OperationBudget&, Bytes&) noexcept;
    static Status decode_exact(ByteView, const DecodePolicy&, T&, OperationBudget&) noexcept;
    static Status decode_bare_exact(ByteView, const ValidatedProfile&, T&, OperationBudget&) noexcept;
    static Status decode_framed_prefix(ByteView, FramedExtent, const DecodePolicy&, T&, OperationBudget&, std::size_t&) noexcept;
    static Status decode_bare_prefix(ByteView, const ValidatedProfile&, T&, OperationBudget&, std::size_t&) noexcept;
    static Status decode_with_staging(ByteView, const DecodePolicy&, T&, T&, OperationBudget&) noexcept;
};
template<class T> Status calculate_static_key_hash(const T&, OperationBudget&, KeyHash&) noexcept;
```

## TXT

Optional typed sample text exchange. Direct dependencies: DAT. Design disposition: `OPTIONAL_SCOPE`.

- 기존 재사용 근거: No confirmed general sample text codec
- 잔여 구현 계약: Explicit optional XML/JSON data profile; diagnostic print not same
- 검토 차단: S11
- [계약 헤더](../../../../r2/contracts/TXT.hpp), blob `314aedc3e7f91561f7dec8d807d3cb76f270df80` (manifest body match).

```mermaid
classDiagram
  class C246["DataSyntax"]
  class C246 {
    <<enumeration>>
  }

```

### Exact contract declarations (design only)

```cpp
enum class DataSyntax { Xml, Json };
Status read_text(DataSyntax, std::string_view, NativeData&, OperationBudget&) noexcept;
Status write_text(DataSyntax, const NativeData&, OperationBudget&, std::string&) noexcept;
```

## Boundary links

56 cross-group declaration-reference links (lexical candidates except explicit bases/nesting); full rows and ambiguous names in global tables. No claim of C++ semantic resolution, ownership or build success. Existing source method descriptions remain in I01 ledger; declarations in this document are exact contract text, not implemented code.
