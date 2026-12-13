#pragma once
#include "NativeSchema.hpp"
#include "WireAssignability.hpp"

namespace dds::xtypes::detail {

enum class TypeConsistencyKind {DisallowCoercion,AllowCoercion};
struct TypeConsistencyPolicy {
    TypeConsistencyKind kind=TypeConsistencyKind::AllowCoercion;
    bool ignore_sequence_bounds=true;
    bool ignore_string_bounds=true;
    bool ignore_member_names=false;
    bool prevent_type_widening=false;
    bool force_validation=false;
};

enum class TypeConsistencyVerdict {Equivalent,Assignable,Incompatible,MissingEvidence,Indeterminate};

inline Status assess_type_consistency(const TypeRef& reader,const TypeRef& writer,const TypeConsistencyPolicy& policy,
                                      OperationBudget& budget,TypeConsistencyVerdict& out) noexcept {
    if(policy.kind!=TypeConsistencyKind::AllowCoercion && policy.kind!=TypeConsistencyKind::DisallowCoercion)
        return Status::InvalidArgument;
    if(const auto work=budget.charge(1,0,0);work!=Status::Ok) return work;
    if(!reader || !writer) {
        out=TypeConsistencyVerdict::MissingEvidence;
        return Status::Ok;
    }
    if(reader.same_snapshot(writer)) {
        out=TypeConsistencyVerdict::Equivalent;
        return Status::Ok;
    }
    const auto read_kind=binding_kind(reader.spec()),write_kind=binding_kind(writer.spec());
    auto verdict=TypeConsistencyVerdict::Indeterminate;
    if(!wire_leaf_kind(read_kind) || !wire_leaf_kind(write_kind)) {
        // 구조체·유니온·컬렉션 정책의 재귀 적용과 완전 TypeIdentifier 동등성은 별도 근거가 필요하다.
        out=verdict;
        return Status::Ok;
    }
    if(read_kind!=write_kind) {
        out=TypeConsistencyVerdict::Incompatible;
        return Status::Ok;
    }
    if(is_primitive(read_kind)) {
        out=TypeConsistencyVerdict::Equivalent;
        return Status::Ok;
    }
    const auto read_bound=std::get<StringSpec>(reader.spec()).bound;
    const auto write_bound=std::get<StringSpec>(writer.spec()).bound;
    if(read_bound==write_bound) {
        out=TypeConsistencyVerdict::Equivalent;
        return Status::Ok;
    }
    if(policy.kind==TypeConsistencyKind::DisallowCoercion) {
        out=TypeConsistencyVerdict::Incompatible;
        return Status::Ok;
    }
    WireSchema target,source;
    auto status=NativeSchema::from_type(reader,budget,target);
    if(status!=Status::Ok) return status;
    status=NativeSchema::from_type(writer,budget,source);
    if(status!=Status::Ok) return status;
    WireAssignment assignment;
    status=WireAssignability::compare(target,source,budget,assignment);
    if(status!=Status::Ok) return status;
    if(assignment.verdict==WireAssignmentVerdict::NotAssignable) verdict=TypeConsistencyVerdict::Incompatible;
    else if(assignment.verdict==WireAssignmentVerdict::Assignable) {
        if(policy.ignore_string_bounds || assignment.all_source_string_lengths_fit==true)
            verdict=TypeConsistencyVerdict::Assignable;
        else if(assignment.all_source_string_lengths_fit==false)
            verdict=TypeConsistencyVerdict::Incompatible;
    }
    out=verdict;
    return Status::Ok;
}
} // namespace dds::xtypes::detail
