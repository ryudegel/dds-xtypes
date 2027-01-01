// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/TypeObjectImport.hpp>
#include <algorithm>
#include <limits>
#include <new>

namespace dds::xtypes::detail {
Status import_complete(const VerifiedTypeEvidence& evidence,const TypeIdentifier& root,
                       OperationBudget& budget,TypeRef& out) noexcept {
    using X=CompleteObjectImport;
    namespace wire=type_object_preview;
    const auto fail=[&](Status status){
        ErrorContext error{};error.code=status;error.stage=ErrorStage::Binding;
        budget.record_failure(error);return status;
    };
    if(!evidence)return fail(Status::Precondition);
    const auto* requested=std::get_if<wire::CompleteHash>(&root.value);
    if(!requested || evidence.scope().selection!=EquivalenceSelection::Complete)
        return fail(Status::Unsupported);
    auto status=budget.charge(evidence.graph()->roots.size(),1,0);
    if(status!=Status::Ok)return fail(status);
    bool admitted=false;
    status=evidence.contains_root(root,admitted);
    if(status!=Status::Ok)return fail(status);
    if(!admitted)return fail(Status::NotFound);
    try{
        // The immutable graph owns its DTOs. Index borrowed pointers only,
        // retaining the proof until the existing importer has finished.
        const auto pin=evidence;
        const auto* graph=pin.graph();
        X::BorrowedDependencies dependencies;
        const X::Object* root_object=nullptr;
        const auto admit_record=[&](const auto& record)->Status {
            auto st=budget.charge(1,1,0);if(st!=Status::Ok)return st;
            const auto* id=std::get_if<wire::CompleteHash>(&record.id.value);
            const auto* object=std::get_if<wire::CompleteTypeObject>(&record.object);
            if(!id || !object)return Status::Unsupported;
            if(id->bytes==requested->bytes){root_object=object;return Status::Ok;}
            st=budget.charge(binary_lookup_steps(dependencies.size()),1,
                                  sizeof(X::BorrowedDependencies::value_type));
            if(st!=Status::Ok)return st;
            dependencies.emplace(id->bytes,object);
            return Status::Ok;
        };
        if(graph->roots.size()==1){
            for(const auto& record:graph->records){
                status=admit_record(record);if(status!=Status::Ok)return fail(status);
            }
        }else{
            // Do not index unrelated root closures as native dependencies.
            std::vector<OrdinaryRecordExtent> selected;
            std::vector<OrdinaryReferenceEdge> edges;
            status=pin.ordinary_closure(root,budget,selected,edges);
            if(status!=Status::Ok)return fail(status);
            for(const auto& extent:selected){
                status=admit_record(graph->records.at(extent.record));
                if(status!=Status::Ok)return fail(status);
            }
        }
        if(!root_object)return fail(Status::InsufficientInformation);
        DepthGuard root_depth(budget);
        if(root_depth.status()!=Status::Ok)return fail(root_depth.status());
        const auto left=budget.remaining();
        ArenaLimits limits{{(std::min)(left.items,static_cast<std::size_t>((std::numeric_limits<NodeId>::max)())),
                            left.items},left.steps,left.items,left.bytes};
        const wire::CompleteComponents no_components;
        X session(nullptr,&dependencies,no_components,limits,
                  {wire::SccReferenceForm::Resolved,true,true,true},&budget);
        struct Settle {
            OperationBudget& budget;std::size_t initial;const std::size_t& remaining;
            ~Settle() noexcept {(void)budget.charge(initial-remaining,0,0);}
        } settle{budget,left.steps,session.steps_};
        auto candidate=session.finish(session.define_object(*root_object,0,nullptr));
        out=std::move(candidate);return Status::Ok;
    }catch(const X::MissingSourceWitness&){return fail(Status::InsufficientInformation);}
     catch(const X::ImportBudgetFailure&){return fail(Status::BudgetExceeded);}
     catch(const ValidationStepsExceeded&){return fail(Status::BudgetExceeded);}
     catch(const std::bad_alloc&){return fail(Status::NoMemory);}
     catch(const std::length_error&){return fail(Status::LimitExceeded);}
     catch(const std::invalid_argument&){return fail(Status::Malformed);}
     catch(const std::out_of_range&){return fail(Status::Malformed);}
     catch(...){return fail(Status::Error);}
}
} // namespace dds::xtypes::detail
