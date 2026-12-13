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

// WireSchema는 MINIMAL identity 증거가 아니다. 복합 정책이 아직
// 증명되지 않은 경우 보수적으로 Indeterminate를 유지한다.
inline Status assess_wire_consistency(const WireSchema& reader,const WireSchema& writer,
        const TypeConsistencyPolicy& policy,OperationBudget& budget,TypeConsistencyVerdict& out,
        std::optional<RepresentationId> encoding={}) noexcept {
    if(policy.kind!=TypeConsistencyKind::AllowCoercion && policy.kind!=TypeConsistencyKind::DisallowCoercion)
        return Status::InvalidArgument;
    const auto work=budget.charge(1,0,0);if(work!=Status::Ok)return work;
    if(!reader || !writer){out=TypeConsistencyVerdict::MissingEvidence;return Status::Ok;}
    // strict equivalence, name-erased matching 및 widening 방지의 일반
    // 복합 판정에는 별도 증거가 필요하다. 기본 정책으로 대체하지 않는다.
    if(policy.kind==TypeConsistencyKind::DisallowCoercion ||
       policy.ignore_member_names || policy.prevent_type_widening){
        out=TypeConsistencyVerdict::Indeterminate;return Status::Ok;
    }
    WireAssignment result;
    const auto st=WireAssignability::compare(reader,writer,budget,result,encoding);
    if(st!=Status::Ok)return st;
    auto verdict=TypeConsistencyVerdict::Indeterminate;
    if(result.verdict==WireAssignmentVerdict::NotAssignable)verdict=TypeConsistencyVerdict::Incompatible;
    else if(result.verdict==WireAssignmentVerdict::Assignable){
        // 현재 bound evidence는 root에 한정된다. strict bound 정책이면
        // primitive/text root 또는 leaf-element sequence에만 양의 판정.
        const auto resolve=[&](const WireSchema& schema,std::uint32_t& index){
            for(;;){
                const auto b=budget.charge(1,0,0);if(b!=Status::Ok)return b;
                const auto& node=(*schema.nodes())[index];
                if(!node.related)return Status::Ok;
                index=*node.related;
            }
        };
        auto index=writer.root();
        auto b=resolve(writer,index);if(b!=Status::Ok)return b;
        const auto& root=(*writer.nodes())[index];
        if(policy.ignore_sequence_bounds && policy.ignore_string_bounds)
            verdict=TypeConsistencyVerdict::Assignable;
        else if(is_primitive(root.kind))verdict=TypeConsistencyVerdict::Assignable;
        else if(root.kind==Kind::String8 || root.kind==Kind::String16){
            if(policy.ignore_string_bounds || result.all_source_string_lengths_fit==true)
                verdict=TypeConsistencyVerdict::Assignable;
            else if(result.all_source_string_lengths_fit==false)
                verdict=TypeConsistencyVerdict::Incompatible;
        }else if(root.kind==Kind::Sequence && root.element){
            auto element=*root.element;
            b=resolve(writer,element);if(b!=Status::Ok)return b;
            const auto kind=(*writer.nodes())[element].kind;
            if(!policy.ignore_sequence_bounds && result.all_source_collection_lengths_fit==false)
                verdict=TypeConsistencyVerdict::Incompatible;
            else if((policy.ignore_sequence_bounds || result.all_source_collection_lengths_fit==true) &&
                    (is_primitive(kind) || (policy.ignore_string_bounds &&
                       (kind==Kind::String8 || kind==Kind::String16))))
                verdict=TypeConsistencyVerdict::Assignable;
        }
    }
    out=verdict;
    return Status::Ok;
}

inline Status assess_type_consistency(const TypeRef& reader,const TypeRef& writer,const TypeConsistencyPolicy& policy,
                                      OperationBudget& budget,TypeConsistencyVerdict& out,
                                      std::optional<RepresentationId> encoding={}) noexcept {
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
        WireSchema target,source;
        auto st=NativeSchema::from_type(reader,budget,target);
        if(st==Status::Unsupported){out=verdict;return Status::Ok;}
        if(st!=Status::Ok)return st;
        st=NativeSchema::from_type(writer,budget,source);
        if(st==Status::Unsupported){out=verdict;return Status::Ok;}
        if(st!=Status::Ok)return st;
        return assess_wire_consistency(target,source,policy,budget,out,encoding);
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
