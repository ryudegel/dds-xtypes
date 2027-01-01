// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/FullBindingContext.hpp>
#include <dds/xtypes/detail/TypeObjectImport.hpp>

namespace dds::xtypes::detail {
// A separate archive object preserves the wire-only and native-only
// link boundaries: only callers of this member need the context runtime.
Status FullBindingContext::import_type(const VerifiedTypeEvidence& evidence,
        const type_object_preview::TypeIdentifier& root,OperationBudget& budget,TypeRef& out) const noexcept {
    BindingContext admitted{};
    auto status=admit(admitted,budget,nullptr);
    if(status!=Status::Ok)return status;
    OperationBudget::LimitScope scope(budget,admitted.limits);
    status=budget.charge(1,1,0);
    if(status!=Status::Ok){
        ErrorContext error{};error.code=status;error.stage=ErrorStage::Binding;
        budget.record_failure(error);return status;
    }
    return import_complete(evidence,root,budget,out);
}
} // namespace dds::xtypes::detail
