#pragma once
#include "DynamicTypeSupport.hpp"

namespace dds::xtypes::detail {

// 참가자 enable의 전체 내장 타입 세트와 구분하여, 지원되는 String 한 건만 실행 등록한다.
Status register_builtin_string(TypeRegistry& registry,std::string_view physical_name,
                                      const OrdinaryRegistrationEvidence& evidence,const DynamicSupportOptions& options,
                                      OperationBudget& budget,RegistrationToken& out) noexcept;
} // namespace dds::xtypes::detail
