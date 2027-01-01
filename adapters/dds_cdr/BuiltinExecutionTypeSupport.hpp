// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "DynamicTypeSupport.hpp"
#include <array>

namespace dds::xtypes::detail {

// 참가자 enable의 전체 내장 타입 세트와 구분하여, 지원되는 String 한 건만 실행 등록한다.
Status register_builtin_string(TypeRegistry& registry,std::string_view physical_name,
                                      const OrdinaryRegistrationEvidence& evidence,const DynamicSupportOptions& options,
                                      OperationBudget& budget,RegistrationToken& out) noexcept;
enum class BuiltinTypeKind {String,KeyedString,Bytes,KeyedBytes};
struct BuiltinTypeDefinition {
    BuiltinTypeKind kind;
    RegistrationRequest registration;
};
using BuiltinTypeSet=std::array<BuiltinTypeDefinition,4>;
// Metadata only. Executable registrations require independently bound supports.
Status register_builtin_types(TypeRegistry&,const BuiltinTypeSet&,OperationBudget&,
                              std::vector<RegistrationToken>&) noexcept;
} // namespace dds::xtypes::detail
