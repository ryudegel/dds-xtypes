// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "CompleteXcdr2.hpp"
#include <dds/xtypes/extensions/BindingInterop.hpp>

// 선택적 XTypes 확장. OMG PSM의 표준 팩터리 ABI가 아니다.
// XCDR2 LE 본문(캡슐화 헤더 제외), 일반 Complete root와 decoded 의존성의
// 정규 바이트/hash 및 의미 검증을 완료한 뒤 불변 타입을 공개한다.
namespace dds::xtypes::extensions {
class VerifiedCompleteType final {
public:
    VerifiedCompleteType() noexcept=default;
    static detail::Status receive(const detail::ParsedTypeObjectSet& input,
            const detail::TypeIdentifier& root,const detail::IdentityPolicy& policy,
            detail::OperationBudget& budget,VerifiedCompleteType& out) noexcept {
        detail::VerifiedTypeEvidence proof;
        auto status=detail::verify_closure(input,policy,budget,proof);
        if(status!=detail::Status::Ok)return status;
        detail::TypeRef native;
        status=detail::import_complete(proof,root,budget,native);
        if(status!=detail::Status::Ok)return status;
        VerifiedCompleteType candidate(std::move(native));
        candidate.evidence_=std::move(proof);
        out=std::move(candidate);return detail::Status::Ok;
    }
    detail::TypeRef model_type() const noexcept {return ref_;}
    explicit operator bool() const noexcept {return bool(ref_);}
    // Historical DTO overloads do not issue the received-graph proof.
    detail::VerifiedTypeEvidence evidence() const noexcept {return evidence_;}
    static VerifiedCompleteType receive(const type_object_preview::CompleteHash& id,
            std::string_view body,detail::ArenaLimits limits,
            const type_object_preview::CompleteDependencies& dependencies={},
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        return VerifiedCompleteType(type_object_preview::CompleteXcdr2::decode_type_ref(
            id,body,limits,dependencies,max_bytes,steps));
    }
    // 명시적 원본 증거가 필요한 선언의 wire 필드를 대조한다. 증거 중
    // wire에 없는 속성은 호출자가 책임지며 hash로 인증되지 않는다.
    static VerifiedCompleteType receive_projected(const type_object_preview::CompleteHash& id,
            std::string_view body,const type_object_preview::CompleteTypeObject& witnessed,detail::ArenaLimits limits,
            const type_object_preview::CompleteDependencies& dependencies={},
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        return VerifiedCompleteType(type_object_preview::CompleteXcdr2::verify_projected_type_ref(
            id,body,witnessed,limits,dependencies,max_bytes,steps));
    }
    // 같은 snapshot으로 Traditional 참조를 만든다. 수정은 독립 copy builder로 수행한다.
    classic::DynamicTypeRef traditional_type() const {
        return classic::preview_detail::Access::wrap_model(ref_);
    }
    modern::DynamicType modern_type() const {return BindingInteropAccess::project_modern(ref_);}
    modern::StructType modern_struct() const {return BindingInteropAccess::project_struct(ref_);}
    modern::SequenceType modern_sequence() const {return BindingInteropAccess::project_sequence(ref_);}
    modern::MapType modern_map() const {return BindingInteropAccess::project_map(ref_);}
    template<class T> modern::UnionType<T> modern_union() const {return BindingInteropAccess::project_union<T>(ref_);}
private:
    explicit VerifiedCompleteType(detail::TypeRef ref):ref_(std::move(ref)) {}
    detail::TypeRef ref_;
    detail::VerifiedTypeEvidence evidence_;
};
} // namespace dds::xtypes::extensions
