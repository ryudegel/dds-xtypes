// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "OperationBudget.hpp"
#include <cstdint>
#include <stdexcept>

namespace dds::xtypes::detail::binding_candidate {
enum class Status { Ok, BadParameter, Precondition, Unsupported, OutOfResources, Error, NoData };
// Called only from an active catch handler; the success path stays inline.
Status classify_active_exception() noexcept;
template<class F> Status boundary(F&& f) noexcept {
    try {return f();}
    catch (...) {return classify_active_exception();}
}
// 선언 lookup 실패와 선언은 존재하지만 값이 없는 경우를 구분한다.
// operation 별 nil/exception 계약은 각 preview/PSM 진입점이 책임진다.
enum class BindingOperation {General,MemberLookup};
// Native COMMON status translation belongs to the mapping layer, not DAT.
// Method-specific nil/throw/return policy stays in each facade.
inline constexpr Status common_status(::dds::xtypes::detail::Status status) noexcept {
    using Native=::dds::xtypes::detail::Status;
    switch(status) {
    case Native::Ok:return Status::Ok;
    case Native::InvalidArgument:case Native::Malformed:return Status::BadParameter;
    case Native::NotFound:return Status::NoData;
    case Native::Precondition:return Status::Precondition;
    case Native::Unsupported:case Native::InsufficientInformation:return Status::Unsupported;
    case Native::BudgetExceeded:case Native::LimitExceeded:case Native::NoMemory:return Status::OutOfResources;
    default:return Status::Error;
    }
}
inline constexpr Status classify_operation(Status status,BindingOperation operation) noexcept {
    return operation==BindingOperation::MemberLookup && status==Status::NoData?Status::BadParameter:status;
}
// Internal language-mapping adapter. DDS 1.4 IDL numeric ReturnCode_t values;
// not an installed DDS namespace or an ABI declaration.
namespace traditional {
using ReturnCode=std::int32_t;
inline constexpr ReturnCode return_code(Status status) noexcept {
    switch (status) {
    case Status::Ok:return 0;
    case Status::Error:return 1;
    case Status::Unsupported:return 2;
    case Status::BadParameter:return 3;
    case Status::Precondition:return 4;
    case Status::OutOfResources:return 5;
    case Status::NoData:return 11;
    }
    return 1;
}
// Only failure codes are admitted here: an exception carrying OK is an error.
// Derive the reverse mapping from the existing numeric authority.
inline constexpr Status failure_status(ReturnCode code) noexcept {
    switch(code) {
    case return_code(Status::Unsupported):return Status::Unsupported;
    case return_code(Status::BadParameter):return Status::BadParameter;
    case return_code(Status::Precondition):return Status::Precondition;
    case return_code(Status::OutOfResources):return Status::OutOfResources;
    case return_code(Status::NoData):return Status::NoData;
    default:return Status::Error;
    }
}
inline constexpr ReturnCode member_lookup_code(Status status) noexcept {
    return return_code(classify_operation(status,BindingOperation::MemberLookup));
}
} // traditional
namespace modern {
struct Error : std::runtime_error {using std::runtime_error::runtime_error;};
struct InvalidArgumentError : Error {using Error::Error;};
struct UnsupportedError : Error {using Error::Error;};
struct PreconditionNotMetError : Error {using Error::Error;};
struct OutOfResourcesError : Error {using Error::Error;};
[[noreturn]] void throw_binding_error(Status status);
inline void require(Status status,BindingOperation operation) {
    if (status==Status::Ok) return;
    throw_binding_error(classify_operation(status,operation));
}
inline void require(Status status,bool member_lookup=false) {
    require(status,member_lookup?BindingOperation::MemberLookup:BindingOperation::General);
}
} // modern
} // namespace dds::xtypes::detail::binding_candidate
