# TypeCompatibility — R2.2 current contract declarations

Basis c0b4d1ac88dbc5a455a992d9f733b1f4ea2ef3d2, manifest blob 08cb23ec318539020b475dd6658d2ce630437409. Exact bodies copied; aliases refer existing production types, not new classes. Lexical diagrams [DOT](../diagrams/TypeCompatibility.dot) show declaration/nested structure, not inferred ownership. Explicit logical edges in runtime_modules.dot; detailed lifetime flows separate. No AST/render/compile.

## WIRE_SCHEMA — Immutable name-independent wire semantic projection

Direct dependencies: COMMON; [header](../../../r2/contracts/WIRE_SCHEMA.hpp) blob cf0e1a9f0a82018c07cdbea39d39dd0bb7e906ef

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
```

## SCHEMA_NATIVE — Native TypeRef to wire-only view

Direct dependencies: WIRE_SCHEMA,VIEW; [header](../../../r2/contracts/SCHEMA_NATIVE.hpp) blob 602550a1d664c041b405baba8ce1e1be2ac6855b

```cpp
Status schema_from_type(const TypeRef&, OperationBudget&, WireSchema&) noexcept;
```

## SCHEMA_EVIDENCE — Verified remote evidence to wire-only view

Direct dependencies: WIRE_SCHEMA,TYPEID; [header](../../../r2/contracts/SCHEMA_EVIDENCE.hpp) blob 91a2b658a04a27095df662cabe58cb4a668d4ac9

```cpp
Status schema_from_evidence(const VerifiedTypeEvidence&, const TypeIdentifier&, OperationBudget&, WireSchema&) noexcept;
```

## COMP_NATIVE — Assignability and target<-source conversion plan

Direct dependencies: WIRE_SCHEMA,VIEW; [header](../../../r2/contracts/COMP_NATIVE.hpp) blob d470a30053159a726ea4bc48c57c311b860a7f31

```cpp
enum class Verdict { Assignable, NotAssignable, Indeterminate };
struct AssignabilityPolicy { bool ignore_member_names, ignore_string_bounds, ignore_sequence_bounds, prevent_type_widening; };
// Keep the historical bool for legacy consumers: true iff strong_verdict == Assignable.
struct CompatibilityResult { Verdict verdict; bool strong; std::vector<MemberId> path; Verdict strong_verdict = Verdict::Indeterminate; };
enum class RelationView { Normal, KeyErased, KeyHolder };
enum class RelationStrength { Base, Strong };
// Explicit writer encoding is required to prove representation-dependent delimitability.
struct CompatibilityContext { AssignabilityPolicy policy; std::optional<Encoding> writer_encoding; };
// Explicit non-owning roles, call-local. No implicit conversion from WireSchema.
struct TargetSchema { const WireSchema& ref; };
struct SourceSchema { const WireSchema& ref; };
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
    // Null on empty handle; borrow only while the immutable snapshot is retained.
    const std::vector<ConversionNode>* nodes() const & noexcept;
    const std::vector<ConversionNode>* nodes() const && = delete;
private:
    struct State { WireSchema source; TypeRef target; AssignabilityPolicy policy; std::uint32_t root; std::vector<ConversionNode> nodes; std::optional<Encoding> writer_encoding; };
    std::shared_ptr<const State> state_;
    friend Status compile_conversion(const TypeRef&, SourceSchema, const CompatibilityContext&, OperationBudget&, ConversionPlan&) noexcept;
};
// Reader/target first, writer/source second; one context-aware entry per operation.
// Missing writer encoding can yield Indeterminate; never infer a positive strong relation.
Status check_wire_assignability(TargetSchema target, SourceSchema source, const CompatibilityContext&, OperationBudget&, CompatibilityResult&) noexcept;
Status check_assignability(const TypeRef& target, SourceSchema source, const CompatibilityContext&, OperationBudget&, CompatibilityResult&) noexcept;
Status compile_conversion(const TypeRef& target, SourceSchema source, const CompatibilityContext&, OperationBudget&, ConversionPlan&) noexcept;
```

## COMP_EVIDENCE — Remote evidence matching; not data execution

Direct dependencies: COMP_NATIVE,SCHEMA_EVIDENCE; [header](../../../r2/contracts/COMP_EVIDENCE.hpp) blob b9537faa8d65ebb7543c7cfb178a9372a0dd0e99

```cpp
// Each evidence role binds an exact root; references are call-local, never retained.
struct TargetEvidence { const VerifiedTypeEvidence& evidence; const TypeIdentifier& root; };
struct SourceEvidence { const VerifiedTypeEvidence& evidence; const TypeIdentifier& root; };
Status check_evidence(const TypeRef& target, SourceEvidence source, const CompatibilityContext&, OperationBudget&, CompatibilityResult&) noexcept;
Status check_evidence_pair(TargetEvidence target, SourceEvidence source, const CompatibilityContext&, OperationBudget&, CompatibilityResult&) noexcept;
```
