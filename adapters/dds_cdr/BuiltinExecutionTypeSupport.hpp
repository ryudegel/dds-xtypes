#pragma once
#include "DynamicExecutionTypeSupport.hpp"

namespace dds::xtypes::detail {

// 참가자 enable의 전체 내장 타입 세트와 구분하여, 지원되는 String 한 건만 실행 등록한다.
inline Status register_builtin_string(TypeRegistry& registry,std::string_view physical_name,
                                      const OrdinaryRegistrationEvidence& evidence,const DynamicSupportOptions& options,
                                      OperationBudget& budget,RegistrationToken& out) noexcept {
    if(physical_name.empty() || !evidence.native()) return Status::InvalidArgument;
    try {
        auto string_type=evidence.native();
        for(;;) {
            const auto work=budget.charge(1,0,0);
            if(work!=Status::Ok) return work;
            const auto* alias=std::get_if<AliasSpec>(&string_type.spec());
            if(!alias) break;
            string_type=string_type.related(alias->base);
        }
        if(binding_kind(string_type.spec())!=Kind::String8) return Status::Unsupported;
        std::shared_ptr<const DynamicExecutionTypeSupport> support;
        const auto status=DynamicExecutionTypeSupport::create(physical_name,evidence.native(),options,budget,support);
        if(status!=Status::Ok) return status;
        return DynamicExecutionTypeSupport::register_execution(registry,physical_name,evidence,std::move(support),budget,out);
    } catch(const std::bad_alloc&) {return Status::NoMemory;}
      catch(const std::length_error&) {return Status::LimitExceeded;}
      catch(...) {return Status::Error;}
}
} // namespace dds::xtypes::detail
