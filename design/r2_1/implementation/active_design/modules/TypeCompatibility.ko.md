# TypeCompatibility — current class and interface design

기준 `1eaf3d2a62c90a266e13f57cf403e81594e6b32e`. 계약 원본 [CONTRACTS.md](../../../../r2/CONTRACTS.md), existing source [TypeCompatibility.tsv](../source/TypeCompatibility.tsv). 설계 선언과 실제 source ledger는 별도. 기존 source record가 없는 책임도 미구현/보강으로 유지. [전체 모듈 클래스 관계 DOT](../diagrams/TypeCompatibility.dot), [관계 인덱스](../CLASS_RELATIONS.tsv). 

## WIRE_SCHEMA

Immutable name-independent wire semantic projection. Direct dependencies: COMMON. Design disposition: `NEW_CONTRACT`.

- 기존 재사용 근거: Existing TypeView and DTO source algorithms as reference
- 잔여 구현 계약: Immutable neutral schema/knowledge, no second native graph
- 검토 차단: A06/S06
- [계약 헤더](../../../../r2/contracts/WIRE_SCHEMA.hpp), blob `ca25ac8e7d2d56fbfd588a08073b1864ec5082f4` (manifest body match).

```mermaid
classDiagram
  class C165["WireKind"]
  class C165 {
    <<enumeration>>
  }
  class C166["WireExt"]
  class C166 {
    <<enumeration>>
  }
  class C167["DefaultKnowledge"]
  class C167 {
    <<enumeration>>
  }
  class C168["WireDefault"]
  class C168 {
    <<struct>>
  }
  class C169["NameKnowledge"]
  class C169 {
    <<enumeration>>
  }
  class C170["WireName"]
  class C170 {
    <<struct>>
  }
  class C171["FlagKnowledge"]
  class C171 {
    <<enumeration>>
  }
  class C172["WireFlags"]
  class C172 {
    <<struct>>
  }
  class C173["BranchDefaultKnowledge"]
  class C173 {
    <<enumeration>>
  }
  class C174["WireCaseLabel"]
  class C174 {
    <<struct>>
  }
  class C175["WireMember"]
  class C175 {
    <<struct>>
  }
  class C176["WireLiteral"]
  class C176 {
    <<struct>>
  }
  class C177["WireBitflag"]
  class C177 {
    <<struct>>
  }
  class C178["WireBitfield"]
  class C178 {
    <<struct>>
  }
  class C179["WireNode"]
  class C179 {
    <<struct>>
  }
  class C180["WireSchema"]
  class C180 {
    <<design>>
  }
  class C181["WireSchema::State"]
  class C181 {
    <<struct>>
  }
  C181 ..> C180 : nested declaration
```

### Exact contract declarations (design only)

```cpp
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
    const std::vector<WireNode>& nodes() const &;
    const std::vector<WireNode>& nodes() const && = delete;
    std::uint32_t root() const noexcept;
    bool same_snapshot(const WireSchema&) const noexcept; // identity of immutable validated state, not semantic equality
    static Status validate_graph(std::vector<WireNode>, std::uint32_t, OperationBudget&, WireSchema&) noexcept;
private:
    struct State { std::uint32_t root; std::vector<WireNode> nodes; };
    std::shared_ptr<const State> state_;
};
```

## SCHEMA_NATIVE

Native TypeRef to wire-only view. Direct dependencies: WIRE_SCHEMA, VIEW. Design disposition: `PARTIAL_REUSE`.

- 기존 재사용 근거: TypeView.hpp; RelatedKeyView.hpp
- 잔여 구현 계약: Native schema projection with exact snapshot provenance
- 검토 차단: S08
- [계약 헤더](../../../../r2/contracts/SCHEMA_NATIVE.hpp), blob `602550a1d664c041b405baba8ce1e1be2ac6855b` (manifest body match).

No class definition in this responsibility block; free-function/alias interface below remains authoritative.

### Exact contract declarations (design only)

```cpp
Status schema_from_type(const TypeRef&, OperationBudget&, WireSchema&) noexcept;
```

## SCHEMA_EVIDENCE

Verified remote evidence to wire-only view. Direct dependencies: WIRE_SCHEMA, TYPEID. Design disposition: `NEW_CONTRACT`.

- 기존 재사용 근거: Existing MinimalTypeObject.hpp evidence relations
- 잔여 구현 계약: Verified neutral schema projection and explicit unknown facts
- 검토 차단: S01/S04/S09
- [계약 헤더](../../../../r2/contracts/SCHEMA_EVIDENCE.hpp), blob `91a2b658a04a27095df662cabe58cb4a668d4ac9` (manifest body match).

No class definition in this responsibility block; free-function/alias interface below remains authoritative.

### Exact contract declarations (design only)

```cpp
Status schema_from_evidence(const VerifiedTypeEvidence&, const TypeIdentifier&, OperationBudget&, WireSchema&) noexcept;
```

## COMP_NATIVE

Assignability and target<-source conversion plan. Direct dependencies: WIRE_SCHEMA, VIEW. Design disposition: `PARTIAL_REUSE`.

- 기존 재사용 근거: TypeEquality.hpp; MinimalTypeObject.hpp; RelatedKeyView.hpp
- 잔여 구현 계약: General directed assignability/strong verdict and conversion plan
- 검토 차단: S13
- [계약 헤더](../../../../r2/contracts/COMP_NATIVE.hpp), blob `8e34d0cba7b3daf70cd06980520bd80823ffcd03` (manifest body match).

```mermaid
classDiagram
  class C182["Verdict"]
  class C182 {
    <<enumeration>>
  }
  class C183["AssignabilityPolicy"]
  class C183 {
    <<struct>>
  }
  class C184["CompatibilityResult"]
  class C184 {
    <<struct>>
  }
  class C185["RelationView"]
  class C185 {
    <<enumeration>>
  }
  class C186["RelationStrength"]
  class C186 {
    <<enumeration>>
  }
  class C187["CompatibilityContext"]
  class C187 {
    <<struct>>
  }
  class C188["ConvertAction"]
  class C188 {
    <<enumeration>>
  }
  class C189["ConstructionPolicy"]
  class C189 {
    <<enumeration>>
  }
  class C190["ConversionEdgeKind"]
  class C190 {
    <<enumeration>>
  }
  class C191["ConversionStep"]
  class C191 {
    <<struct>>
  }
  class C192["ConversionNode"]
  class C192 {
    <<struct>>
  }
  class C193["ConversionPlan"]
  class C193 {
    <<design>>
  }
  class C194["ConversionPlan::State"]
  class C194 {
    <<struct>>
  }
  C194 ..> C193 : nested declaration
```

### Exact contract declarations (design only)

```cpp
enum class Verdict { Assignable, NotAssignable, Indeterminate };
struct AssignabilityPolicy { bool ignore_member_names, ignore_string_bounds, ignore_sequence_bounds, prevent_type_widening; };
// Keep the historical bool for legacy consumers: true iff strong_verdict == Assignable.
struct CompatibilityResult { Verdict verdict; bool strong; std::vector<MemberId> path; Verdict strong_verdict = Verdict::Indeterminate; };
enum class RelationView { Normal, KeyErased, KeyHolder };
enum class RelationStrength { Base, Strong };
// Explicit writer encoding is required to prove representation-dependent delimitability.
struct CompatibilityContext { AssignabilityPolicy policy; std::optional<Encoding> writer_encoding; };
// Plan action and sample-failure recovery are distinct. No implicit narrowing.
enum class ConvertAction { Copy, Promote, Recurse, Default, Trim, Discard, Reject };
enum class ConstructionPolicy { Discard, UseDefault, Trim, Unknown };
enum class ConversionEdgeKind { Root, Member, Element, MapKey, MapValue, Discriminator, UnionBranch, MissingTarget, SkipSource };
struct ConversionStep { std::optional<std::uint32_t> source_node, target_node; std::optional<MemberId> source_member, target_member; ConvertAction action; std::optional<std::uint32_t> nested_plan; std::uint8_t try_construct; ConversionEdgeKind edge = ConversionEdgeKind::Member; ConstructionPolicy on_failure = ConstructionPolicy::Unknown; };
struct ConversionNode { std::uint32_t source_node; TypeRef target_type; std::vector<ConversionStep> steps; };
class ConversionPlan final {
public:
    explicit operator bool() const noexcept;
    WireSchema source() const noexcept;
    TypeRef target() const noexcept;
    std::uint32_t root() const noexcept;
    CompatibilityContext context() const noexcept;
    const std::vector<ConversionNode>& nodes() const &;
    const std::vector<ConversionNode>& nodes() const && = delete;
private:
    struct State { WireSchema source; TypeRef target; AssignabilityPolicy policy; std::uint32_t root; std::vector<ConversionNode> nodes; std::optional<Encoding> writer_encoding; };
    std::shared_ptr<const State> state_;
    friend Status compile_conversion(const WireSchema&,const TypeRef&,const AssignabilityPolicy&,OperationBudget&,ConversionPlan&) noexcept;
    friend Status compile_conversion(const WireSchema&,const TypeRef&,const CompatibilityContext&,OperationBudget&,ConversionPlan&) noexcept;
};
Status check_wire_assignability(const WireSchema& target, const WireSchema& source, const AssignabilityPolicy&, OperationBudget&, CompatibilityResult&) noexcept;
Status check_assignability(const WireSchema&, const TypeRef&, const AssignabilityPolicy&, OperationBudget&, CompatibilityResult&) noexcept;
Status compile_conversion(const WireSchema&, const TypeRef&, const AssignabilityPolicy&, OperationBudget&, ConversionPlan&) noexcept;
// Target/reader <- source/writer. Legacy policy-only overloads may not infer encoding.
Status check_wire_assignability(const WireSchema& target, const WireSchema& source, const CompatibilityContext&, OperationBudget&, CompatibilityResult&) noexcept;
Status check_assignability(const WireSchema& source, const TypeRef& target, const CompatibilityContext&, OperationBudget&, CompatibilityResult&) noexcept;
Status compile_conversion(const WireSchema& source, const TypeRef& target, const CompatibilityContext&, OperationBudget&, ConversionPlan&) noexcept;
```

## COMP_EVIDENCE

Remote evidence matching; not data execution. Direct dependencies: COMP_NATIVE, SCHEMA_EVIDENCE. Design disposition: `PARTIAL_REUSE`.

- 기존 재사용 근거: MinimalTypeObject.hpp
- 잔여 구현 계약: Verified source/target matching, no DTO hash-only proof
- 검토 차단: S13
- [계약 헤더](../../../../r2/contracts/COMP_EVIDENCE.hpp), blob `e83006d72e506db936f91ce877f6f3341e015ba5` (manifest body match).

No class definition in this responsibility block; free-function/alias interface below remains authoritative.

### Exact contract declarations (design only)

```cpp
Status check_evidence(const VerifiedTypeEvidence&, const TypeIdentifier&, const TypeRef&, const AssignabilityPolicy&, OperationBudget&, CompatibilityResult&) noexcept;
Status check_evidence_pair(const VerifiedTypeEvidence& target, const TypeIdentifier& target_id, const VerifiedTypeEvidence& source, const TypeIdentifier& source_id, const AssignabilityPolicy&, OperationBudget&, CompatibilityResult&) noexcept;
// Verify the requested root and profile on each side before semantic comparison.
Status check_evidence(const VerifiedTypeEvidence& source, const TypeIdentifier& source_id, const TypeRef& target, const CompatibilityContext&, OperationBudget&, CompatibilityResult&) noexcept;
Status check_evidence_pair(const VerifiedTypeEvidence& target, const TypeIdentifier& target_id, const VerifiedTypeEvidence& source, const TypeIdentifier& source_id, const CompatibilityContext&, OperationBudget&, CompatibilityResult&) noexcept;
```

## Boundary links

10 cross-group declaration-reference links (lexical candidates except explicit bases/nesting); full rows and ambiguous names in global tables. No claim of C++ semantic resolution, ownership or build success. Existing source method descriptions remain in I01 ledger; declarations in this document are exact contract text, not implemented code.
