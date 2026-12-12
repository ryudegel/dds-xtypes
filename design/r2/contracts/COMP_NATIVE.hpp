#pragma once
// R2 DESIGN ONLY: Assignability and target<-source conversion plan
#include "WIRE_SCHEMA.hpp"
#include "VIEW.hpp"
namespace dds::xtypes::design_r2 {
enum class Verdict { Assignable, NotAssignable, Indeterminate };
struct AssignabilityPolicy { bool ignore_member_names, ignore_string_bounds, ignore_sequence_bounds, prevent_type_widening; };
struct CompatibilityResult { Verdict verdict; bool strong; std::vector<MemberId> path; };
enum class ConvertAction { Copy, Promote, Recurse, Default, Trim, Discard, Reject };
struct ConversionStep { std::optional<std::uint32_t> source_node, target_node; std::optional<MemberId> source_member, target_member; ConvertAction action; std::optional<std::uint32_t> nested_plan; std::uint8_t try_construct; };
struct ConversionNode { std::uint32_t source_node; TypeRef target_type; std::vector<ConversionStep> steps; };
class ConversionPlan final {
public:
    explicit operator bool() const noexcept;
    WireSchema source() const noexcept;
    TypeRef target() const noexcept;
    std::uint32_t root() const noexcept;
    const std::vector<ConversionNode>& nodes() const &;
    const std::vector<ConversionNode>& nodes() const && = delete;
private:
    struct State { WireSchema source; TypeRef target; AssignabilityPolicy policy; std::uint32_t root; std::vector<ConversionNode> nodes; };
    std::shared_ptr<const State> state_;
    friend Status compile_conversion(const WireSchema&,const TypeRef&,const AssignabilityPolicy&,OperationBudget&,ConversionPlan&) noexcept;
};
Status check_wire_assignability(const WireSchema& target, const WireSchema& source, const AssignabilityPolicy&, OperationBudget&, CompatibilityResult&) noexcept;
Status check_assignability(const WireSchema&, const TypeRef&, const AssignabilityPolicy&, OperationBudget&, CompatibilityResult&) noexcept;
Status compile_conversion(const WireSchema&, const TypeRef&, const AssignabilityPolicy&, OperationBudget&, ConversionPlan&) noexcept;
}
