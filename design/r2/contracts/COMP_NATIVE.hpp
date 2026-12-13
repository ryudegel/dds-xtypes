#pragma once
// R2 DESIGN ONLY: Assignability and target<-source conversion plan
#include "WIRE_SCHEMA.hpp"
#include "VIEW.hpp"
namespace dds::xtypes::design_r2 {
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
}
