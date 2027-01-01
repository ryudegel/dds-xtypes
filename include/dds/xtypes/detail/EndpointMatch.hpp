// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "Representation.hpp"
#include "TypeConsistency.hpp"
#include <string_view>

namespace dds::xtypes::detail {

enum class AdvertisementState {Absent,Advertised,Invalid};
enum class MatchOutcome {Compatible,Incompatible,PendingEvidence,Indeterminate};
enum class MatchReason {Equivalent,Assignable,LegacyName,MissingEvidence,InvalidEvidence,
                        InconsistentType,IncompatibleRepresentation,UnsupportedProfile};

struct EndpointTypeView {
    std::string_view type_name;
    AdvertisementState state;
    TypeRef verified_type;
    RepresentationRestriction representations;
};
struct ReaderEndpoint {
    EndpointTypeView type;
    std::vector<std::int16_t> accepted;
    TypeConsistencyPolicy policy;
};
struct WriterEndpoint {
    EndpointTypeView type;
    std::int16_t offered;
    RepresentationMask codec_admitted;
};
struct MatchDecision {
    MatchOutcome outcome=MatchOutcome::Indeterminate;
    MatchReason reason=MatchReason::UnsupportedProfile;
    std::optional<RepresentationId> representation;
};

// 동일 Topic에서 Core가 소집한 endpoint snapshot의 내부 판정이다.
// type 증거를 받기 전에는 같은 이름으로 광고된 증거를 대신하지 않는다.
template<class Assess>
Status match_endpoints_using(const ReaderEndpoint& reader,const WriterEndpoint& writer,
        OperationBudget& budget,MatchDecision& out,Assess&& assess) noexcept {
    if(reader.policy.kind!=TypeConsistencyKind::AllowCoercion &&
       reader.policy.kind!=TypeConsistencyKind::DisallowCoercion)return Status::InvalidArgument;
    RepresentationSelection selected;
    const auto selection=select_representation(writer.offered,reader.accepted,reader.type.representations,
        writer.type.representations,writer.codec_admitted,budget,selected);
    if(selection!=Status::Ok) return selection;
    if(selected.compatibility==RepresentationCompatibility::Incompatible) {
        out={MatchOutcome::Incompatible,MatchReason::IncompatibleRepresentation,{}};
        return Status::Ok;
    }
    if(selected.compatibility==RepresentationCompatibility::Unsupported) {
        out={MatchOutcome::Indeterminate,MatchReason::UnsupportedProfile,{}};
        return Status::Ok;
    }
    MatchDecision decision{MatchOutcome::Incompatible,MatchReason::InconsistentType,selected.selected};
    if(reader.type.state==AdvertisementState::Invalid || writer.type.state==AdvertisementState::Invalid) {
        decision.reason=MatchReason::InvalidEvidence;
    } else if(reader.type.state==AdvertisementState::Absent || writer.type.state==AdvertisementState::Absent) {
        if(reader.policy.force_validation) decision.reason=MatchReason::MissingEvidence;
        else {
            const auto work=budget.charge(1,0,(std::min)(reader.type.type_name.size(),writer.type.type_name.size()));
            if(work!=Status::Ok) return work;
            if(!reader.type.type_name.empty() && reader.type.type_name==writer.type.type_name)
                decision={MatchOutcome::Compatible,MatchReason::LegacyName,selected.selected};
        }
    } else {
        TypeConsistencyVerdict verdict;
        // 타입 판정은 이미 양쪽 표현 계약으로 허용된 동일 encoding만 사용한다.
        const auto status=assess(verdict,selected.selected);
        if(status!=Status::Ok) return status;
        switch(verdict) {
        case TypeConsistencyVerdict::Equivalent:
            decision={MatchOutcome::Compatible,MatchReason::Equivalent,selected.selected};break;
        case TypeConsistencyVerdict::Assignable:
            decision={MatchOutcome::Compatible,MatchReason::Assignable,selected.selected};break;
        case TypeConsistencyVerdict::MissingEvidence:
            decision={MatchOutcome::PendingEvidence,MatchReason::MissingEvidence,selected.selected};break;
        case TypeConsistencyVerdict::Indeterminate:
            decision={MatchOutcome::Indeterminate,MatchReason::UnsupportedProfile,selected.selected};break;
        case TypeConsistencyVerdict::Incompatible:break;
        }
    }
    out=decision;
    return Status::Ok;
}

inline Status match_endpoints(const ReaderEndpoint& reader,const WriterEndpoint& writer,
                              OperationBudget& budget,MatchDecision& out) noexcept {
    return match_endpoints_using(reader,writer,budget,out,[&](auto& verdict,auto encoding) noexcept {
        return assess_type_consistency(reader.type.verified_type,writer.type.verified_type,
            reader.policy,budget,verdict,encoding);
    });
}
} // namespace dds::xtypes::detail
