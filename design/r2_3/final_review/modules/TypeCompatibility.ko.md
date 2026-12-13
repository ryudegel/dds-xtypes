# TypeCompatibility — R2.3 final-review candidate
Basis 1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4; exact contract extracts; lexical class inventory not AST, class diagrams indicate declarations and include relationships, not ownership proof. One product, group is compile/test responsibility.

## WIRE_SCHEMA

Direct includes: COMMON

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

~~~mermaid
classDiagram
namespace WIRE_SCHEMA {
 class WIRE_SCHEMA_WireKind
 class WIRE_SCHEMA_WireExt
 class WIRE_SCHEMA_DefaultKnowledge
 class WIRE_SCHEMA_WireDefault
 class WIRE_SCHEMA_NameKnowledge
 class WIRE_SCHEMA_WireName
 class WIRE_SCHEMA_FlagKnowledge
 class WIRE_SCHEMA_WireFlags
 class WIRE_SCHEMA_BranchDefaultKnowledge
 class WIRE_SCHEMA_WireCaseLabel
 class WIRE_SCHEMA_WireMember
 class WIRE_SCHEMA_WireLiteral
 class WIRE_SCHEMA_WireBitflag
 class WIRE_SCHEMA_WireBitfield
 class WIRE_SCHEMA_WireNode
 class WIRE_SCHEMA_WireSchema
 class WIRE_SCHEMA_State
}
~~~

## SCHEMA_NATIVE

Direct includes: WIRE_SCHEMA, VIEW

```cpp
Status schema_from_type(const TypeRef&, OperationBudget&, WireSchema&) noexcept;
```

~~~mermaid
classDiagram
namespace SCHEMA_NATIVE {

}
~~~

## SCHEMA_EVIDENCE

Direct includes: WIRE_SCHEMA, TYPEID

```cpp
Status schema_from_evidence(const VerifiedTypeEvidence&, const TypeIdentifier&, OperationBudget&, WireSchema&) noexcept;
```

~~~mermaid
classDiagram
namespace SCHEMA_EVIDENCE {

}
~~~

## COMP_NATIVE

Direct includes: WIRE_SCHEMA, VIEW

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
struct TargetSchema { const WireSchema& ref; explicit constexpr TargetSchema(const WireSchema& value) noexcept : ref(value) {} TargetSchema(const WireSchema&&) = delete; };
struct SourceSchema { const WireSchema& ref; explicit constexpr SourceSchema(const WireSchema& value) noexcept : ref(value) {} SourceSchema(const WireSchema&&) = delete; };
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

~~~mermaid
classDiagram
namespace COMP_NATIVE {
 class COMP_NATIVE_Verdict
 class COMP_NATIVE_AssignabilityPolicy
 class COMP_NATIVE_CompatibilityResult
 class COMP_NATIVE_RelationView
 class COMP_NATIVE_RelationStrength
 class COMP_NATIVE_CompatibilityContext
 class COMP_NATIVE_TargetSchema
 class COMP_NATIVE_SourceSchema
 class COMP_NATIVE_ConvertAction
 class COMP_NATIVE_ConstructionPolicy
 class COMP_NATIVE_ConversionEdgeKind
 class COMP_NATIVE_ConversionStep
 class COMP_NATIVE_ConversionNode
 class COMP_NATIVE_ConversionPlan
 class COMP_NATIVE_State
}
~~~

## COMP_EVIDENCE

Direct includes: COMP_NATIVE, SCHEMA_EVIDENCE

```cpp
// Each evidence role binds an exact root; references are call-local, never retained.
struct TargetEvidence { const VerifiedTypeEvidence& evidence; const TypeIdentifier& root; explicit TargetEvidence(const VerifiedTypeEvidence& e, const TypeIdentifier& r) noexcept : evidence(e), root(r) {} TargetEvidence(const VerifiedTypeEvidence&&, const TypeIdentifier&) = delete; TargetEvidence(const VerifiedTypeEvidence&, const TypeIdentifier&&) = delete; };
struct SourceEvidence { const VerifiedTypeEvidence& evidence; const TypeIdentifier& root; explicit SourceEvidence(const VerifiedTypeEvidence& e, const TypeIdentifier& r) noexcept : evidence(e), root(r) {} SourceEvidence(const VerifiedTypeEvidence&&, const TypeIdentifier&) = delete; SourceEvidence(const VerifiedTypeEvidence&, const TypeIdentifier&&) = delete; };
Status check_evidence(const TypeRef& target, SourceEvidence source, const CompatibilityContext&, OperationBudget&, CompatibilityResult&) noexcept;
Status check_evidence_pair(TargetEvidence target, SourceEvidence source, const CompatibilityContext&, OperationBudget&, CompatibilityResult&) noexcept;
```

~~~mermaid
classDiagram
namespace COMP_EVIDENCE {
 class COMP_EVIDENCE_TargetEvidence
 class COMP_EVIDENCE_SourceEvidence
}
~~~

