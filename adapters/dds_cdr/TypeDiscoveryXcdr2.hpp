#pragma once
#include "CompleteXcdr2.hpp"
#include "OrdinaryTypeInformation.hpp"
#include <dds/xtypes/detail/WireSchema.hpp>
#include <dds/xtypes/detail/NativeSchema.hpp>
#include <dds/xtypes/detail/WireAssignability.hpp>
#include <dds/xtypes/detail/TypeConsistency.hpp>
#include <dds/xtypes/detail/EndpointMatch.hpp>
#include <dds/xtypes/detail/UnionCases.hpp>
#include <map>
#include <set>
#include <dds/xtypes/detail/TypeLookupStore.hpp>
#include <dds/xtypes/detail/TypeRegistry.hpp>
#include <dds/xtypes/detail/TypeObjectImport.hpp>

namespace dds::xtypes::type_object_preview {

// TypeInformation의 closed SCC group index 0과 내부 조회의 실제 본문을 연결한다.
// 외부 의존성 및 advertised extent의 의미는 추정하지 않는다. 전송/등록 권한이 아니다.
inline detail::Status resolve_closed_scc_pair(const detail::TypeLookupStore& store,
        detail::LookupDeadline deadline,const TypeInformationAdvertisement& advertisement,
        detail::ArenaLimits limits,std::size_t suboperation_bytes,std::size_t suboperation_steps,
        detail::OperationBudget& budget,std::optional<ClosedSccPairEvidence>& out) noexcept {
    using detail::Status;
    const auto& c=advertisement.complete;const auto& m=advertisement.minimal;
    if(c.dependent_typeid_count!=0 || m.dependent_typeid_count!=0 ||
       !c.dependent_typeids.empty() || !m.dependent_typeids.empty())return Status::InsufficientInformation;
    const auto* ci=std::get_if<CompleteComponentMemberId>(&c.root.id.value);
    const auto* mi=std::get_if<MinimalComponentMemberId>(&m.root.id.value);
    if(!ci || !mi || ci->index || mi->index || ci->length<2 || ci->length!=mi->length ||
       !c.root.serialized_body_size || !m.root.serialized_body_size)return Status::InvalidArgument;
    try {
        detail::SccGroupReply reply;
        auto st=budget.charge(2,2,2*sizeof(TypeIdentifier));if(st!=Status::Ok)return st;
        st=store.get_components_before({{c.root.id,m.root.id}},deadline,budget,reply);if(st!=Status::Ok)return st;
        if(reply.groups.size()!=2)return Status::Malformed;
        const auto body=[](const detail::ObjectRecord& r){return std::string_view(
            reinterpret_cast<const char*>(r.body.data()),r.body.size());};
        std::optional<ClosedSccPairEvidence> candidate;
        st=ClosedSccPairEvidence::verify_received(c.root,body(reply.groups[0]),m.root,body(reply.groups[1]),
            limits,suboperation_bytes,suboperation_steps,budget,candidate);
        if(st!=Status::Ok)return st;
        st=store.check_deadline(deadline);if(st!=Status::Ok)return st;
        out=std::move(candidate);return Status::Ok;
    }catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(const std::length_error&){return Status::LimitExceeded;}
     catch(...){return Status::Error;}
}

// 실제 양쪽 원본 증거의 MINIMAL group/length/index가 같은 경우만 SCC member의 QoS 동등성을 판단한다.
inline detail::Status assess_verified_scc_members(const ClosedSccPairEvidence& reader_evidence,
        const CompleteComponentMemberId& reader,const ClosedSccPairEvidence& writer_evidence,
        const CompleteComponentMemberId& writer,const detail::TypeConsistencyPolicy& policy,
        detail::OperationBudget& budget,detail::TypeConsistencyVerdict& out,
        std::optional<detail::RepresentationId> encoding={}) noexcept;

// SCC member의 verified identity는 양쪽 표현 및 reader의 QoS를 통과한 advisory에만 사용한다.
inline detail::Status match_scc_endpoints(const detail::ReaderEndpoint& reader,
        const CompleteComponentMemberId& reader_member,const ClosedSccPairEvidence* reader_evidence,
        const detail::WriterEndpoint& writer,const CompleteComponentMemberId& writer_member,
        const ClosedSccPairEvidence* writer_evidence,detail::OperationBudget& budget,
        detail::MatchDecision& out) noexcept {
    return detail::match_endpoints_using(reader,writer,budget,out,[&](auto& verdict,auto encoding) noexcept {
        if(!reader_evidence || !writer_evidence){
            verdict=detail::TypeConsistencyVerdict::MissingEvidence;
            return detail::Status::Ok;
        }
        return assess_verified_scc_members(*reader_evidence,reader_member,*writer_evidence,writer_member,
            reader.policy,budget,verdict,encoding);
    });
}

// Snapshot의 실제 body를 빌린 뷰. 호출자 소유의 snapshot 수명 안에서만 사용한다.
struct MixedLookupCatalog {
    using Bodies=OrdinarySccPairEvidence::ReceivedBodies;
    Bodies complete_raw,complete_groups_raw,minimal_raw,minimal_groups_raw;
    CompleteDependencies complete;
    CompleteComponents complete_groups;
    MinimalDependencies minimal;
    MinimalComponents minimal_groups;
    std::string_view complete_body,minimal_body;
};

inline detail::Status decode_mixed_lookup_catalog(const detail::MixedLookupReply& snapshot,
        const TypeIdentifier& complete,const TypeIdentifier& minimal,std::size_t bytes,std::size_t steps,
        detail::OperationBudget& budget,MixedLookupCatalog& out) noexcept {
    using detail::Status;
    if(!bytes || !steps)return Status::InvalidArgument;
    const auto* complete_id=std::get_if<CompleteHash>(&complete.value);
    const auto* minimal_id=std::get_if<MinimalHash>(&minimal.value);
    const auto* complete_group=std::get_if<CompleteComponentMemberId>(&complete.value);
    const auto* minimal_group=std::get_if<MinimalComponentMemberId>(&minimal.value);
    try {
        auto st=budget.charge(steps,0,bytes);if(st!=Status::Ok)return st;
        std::size_t raw_remaining=bytes,decode_steps=steps;
        MixedLookupCatalog candidate;
        for(const auto& record:snapshot.records) {
            st=budget.charge(1,2,sizeof(MixedLookupCatalog::Bodies::value_type));if(st!=Status::Ok)return st;
            if(record.body.empty())return Status::Malformed;
            if(record.body.size()>raw_remaining)return Status::LimitExceeded;
            raw_remaining-=record.body.size();
            const std::string_view body(reinterpret_cast<const char*>(record.body.data()),record.body.size());
            if(const auto* c=std::get_if<CompleteHash>(&record.id.value)) {
                if(complete_id && complete_id->bytes==c->bytes){
                    if(!candidate.complete_body.empty())return Status::Malformed;
                    candidate.complete_body=body;
                } else {
                    if(!candidate.complete_raw.emplace(c->bytes,body).second)return Status::Malformed;
                    candidate.complete.emplace(c->bytes,CompleteXcdr2Wire::decode_object_candidate(body,body.size(),decode_steps));
                }
            } else if(const auto* m=std::get_if<MinimalHash>(&record.id.value)) {
                if(minimal_id && minimal_id->bytes==m->bytes){
                    if(!candidate.minimal_body.empty())return Status::Malformed;
                    candidate.minimal_body=body;
                } else {
                    if(!candidate.minimal_raw.emplace(m->bytes,body).second)return Status::Malformed;
                    candidate.minimal.emplace(m->bytes,MinimalXcdr2Wire::decode_object_candidate(body,body.size(),decode_steps));
                }
            } else if(const auto* cg=std::get_if<CompleteComponentMemberId>(&record.id.value)) {
                if(cg->index)return Status::Malformed;
                if(complete_group && cg->component.bytes==complete_group->component.bytes) {
                    if(!candidate.complete_body.empty() || cg->length!=complete_group->length)return Status::Malformed;
                    candidate.complete_body=body;
                } else {
                    if(!candidate.complete_groups_raw.emplace(cg->component.bytes,body).second)return Status::Malformed;
                    candidate.complete_groups.emplace(cg->component.bytes,CompleteXcdr2Wire::decode_component_candidate(
                        *cg,body,body.size(),decode_steps));
                }
            } else if(const auto* mg=std::get_if<MinimalComponentMemberId>(&record.id.value)) {
                // SCC proof는 Minimal root까지 같은 component catalogue에서 투영한다.
                if(!candidate.minimal_groups_raw.emplace(mg->component.bytes,body).second)return Status::Malformed;
                candidate.minimal_groups.emplace(mg->component.bytes,MinimalXcdr2Wire::decode_component_candidate(
                    *mg,body,body.size(),decode_steps));
                if(minimal_group && mg->component.bytes==minimal_group->component.bytes){
                    if(mg->length!=minimal_group->length)return Status::Malformed;
                    candidate.minimal_body=body;
                }
            } else return Status::Malformed;
        }
        if(candidate.complete_body.empty() || candidate.minimal_body.empty())return Status::InsufficientInformation;
        out=std::move(candidate);
        return Status::Ok;
    }catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(const std::length_error&){return Status::LimitExceeded;}
     catch(const std::invalid_argument&){return Status::Malformed;}
     catch(...){return Status::Error;}
}

// advertised extent를 실제 SCC sequence 길이로 해석하지 않는다.
inline detail::Status verify_mixed_scc_snapshot(const detail::MixedLookupReply& snapshot,
        const detail::TypeIdentifierWithSize& complete,const detail::TypeIdentifierWithSize& minimal,
        const CompleteToMinimalIds& mapping,detail::ArenaLimits limits,std::size_t bytes,std::size_t steps,
        detail::OperationBudget& budget,std::optional<ClosedSccPairEvidence>& out) noexcept {
    using detail::Status;
    const auto* root=std::get_if<CompleteComponentMemberId>(&complete.id.value);
    const auto* peer=std::get_if<MinimalComponentMemberId>(&minimal.id.value);
    if(!root || !peer || root->index || peer->index || root->length<2 || root->length!=peer->length ||
       !complete.serialized_body_size || !minimal.serialized_body_size)return Status::InvalidArgument;
    MixedLookupCatalog catalog;
    const auto st=decode_mixed_lookup_catalog(snapshot,complete.id,minimal.id,bytes,steps,budget,catalog);
    if(st!=Status::Ok)return st;
    return ClosedSccPairEvidence::verify_received_with_dependencies(complete,catalog.complete_body,minimal,
        catalog.complete,catalog.complete_groups,catalog.minimal,catalog.minimal_groups,mapping,
        catalog.complete_raw,catalog.complete_groups_raw,catalog.minimal_raw,catalog.minimal_groups_raw,
        limits,bytes,steps,budget,out);
}

inline detail::Status verify_mixed_ordinary_catalog(const MixedLookupCatalog& catalog,
        CompleteHash complete,MinimalHash minimal,const CompleteToMinimalIds& mapping,
        detail::ArenaLimits limits,std::size_t bytes,std::size_t steps,detail::OperationBudget& budget,
        std::optional<OrdinarySccPairEvidence>& out) noexcept {
    return OrdinarySccPairEvidence::verify_received(complete,catalog.complete_body,minimal,catalog.minimal_body,
        catalog.complete,catalog.complete_groups,catalog.minimal,catalog.minimal_groups,mapping,
        catalog.complete_raw,catalog.complete_groups_raw,catalog.minimal_raw,catalog.minimal_groups_raw,
        limits,bytes,steps,budget,out);
}

inline detail::Status verify_mixed_ordinary_snapshot(const detail::MixedLookupReply& snapshot,
        CompleteHash complete,MinimalHash minimal,const CompleteToMinimalIds& mapping,
        detail::ArenaLimits limits,std::size_t bytes,std::size_t steps,detail::OperationBudget& budget,
        std::optional<OrdinarySccPairEvidence>& out) noexcept {
    MixedLookupCatalog catalog;
    const auto st=decode_mixed_lookup_catalog(snapshot,{complete},{minimal},bytes,steps,budget,catalog);
    if(st!=detail::Status::Ok)return st;
    return verify_mixed_ordinary_catalog(catalog,complete,minimal,mapping,limits,bytes,steps,budget,out);
}

class MixedSccLookupAdmission final {
public:
    // Reuse the sealed group path for a locally projected component.
    static detail::Status publish_native(detail::TypeLookupStore& store,const detail::TypeRef& root,
            detail::ArenaLimits limits,std::size_t bytes,std::size_t steps,detail::OperationBudget& budget,
            CompleteComponentMemberId& complete,MinimalComponentMemberId& minimal) noexcept {
        using detail::Status;
        NativeComponentPublication next{};
        auto st=project_native_component(root,bytes,steps,budget,next);
        if(st!=Status::Ok)return st;
        const auto& records=next.snapshot.records;
        if(records.size()<2)return Status::Error;
        if(records[0].body.size()>UINT32_MAX || records[1].body.size()>UINT32_MAX)return Status::LimitExceeded;
        auto c=next.complete;auto m=next.minimal;c.index=m.index=0;
        const detail::TypeIdentifierWithSize ca{{c},static_cast<std::uint32_t>(records[0].body.size())};
        const detail::TypeIdentifierWithSize ma{{m},static_cast<std::uint32_t>(records[1].body.size())};
        st=insert(store,std::move(next.snapshot),ca,ma,next.mapping,limits,bytes,steps,budget);
        if(st==Status::Ok){complete=next.complete;minimal=next.minimal;}
        return st;
    }
    // 후보 snapshot을 소유한 뒤 원본과 전체 폐쇄를 검증한다.
    // 같은 소유 벡터를 등록하며 실패해도 저장소는 유지한다.
    static detail::Status insert(detail::TypeLookupStore& store,detail::MixedLookupReply&& received,
            const detail::TypeIdentifierWithSize& complete,const detail::TypeIdentifierWithSize& minimal,
            const CompleteToMinimalIds& mapping,detail::ArenaLimits limits,std::size_t bytes,std::size_t steps,
            detail::OperationBudget& budget,const detail::LookupDeadline* deadline=nullptr) noexcept {
        using detail::Status;
        auto snapshot=std::move(received);
        std::optional<ClosedSccPairEvidence> proof;
        const auto st=verify_mixed_scc_snapshot(snapshot,complete,minimal,mapping,limits,bytes,steps,budget,proof);
        if(st!=Status::Ok)return st;
        if(!proof || !proof->all_received())return Status::InsufficientInformation;
        return publish(store,std::move(snapshot),budget,deadline);
    }

    // ordinary root의 양쪽 SCC 의존성도 같은 실제 폐쇄에서 한 번에 등록한다.
    static detail::Status insert_ordinary(detail::TypeLookupStore& store,detail::MixedLookupReply&& received,
            CompleteHash complete,MinimalHash minimal,const CompleteToMinimalIds& mapping,
            detail::ArenaLimits limits,std::size_t bytes,std::size_t steps,detail::OperationBudget& budget,const detail::LookupDeadline* deadline=nullptr) noexcept {
        using detail::Status;
        auto snapshot=std::move(received);
        std::optional<OrdinarySccPairEvidence> proof;
        const auto st=verify_mixed_ordinary_snapshot(snapshot,complete,minimal,mapping,limits,bytes,steps,budget,proof);
        if(st!=Status::Ok)return st;
        if(!proof || !proof->all_received())return Status::InsufficientInformation;
        return publish(store,std::move(snapshot),budget,deadline);
    }

private:
    static detail::Status publish(detail::TypeLookupStore& store,detail::MixedLookupReply&& snapshot,
            detail::OperationBudget& budget,const detail::LookupDeadline* deadline) noexcept {
        using detail::Status;
        try {
            const auto count=snapshot.records.size();
            if(count>(std::numeric_limits<std::size_t>::max)()/sizeof(detail::VerifiedLookupObject))
                return Status::LimitExceeded;
            const auto work=budget.charge(count,count,count*sizeof(detail::VerifiedLookupObject));
            if(work!=Status::Ok)return work;
            std::vector<detail::VerifiedLookupObject> records;
            records.reserve(count);
            // 도달 폐쇄가 원본과 일치했으므로 소유한 ordinary와 SCC 레코드를
            // 함께 밀봉한다. root만 등록해 의존 레코드가 빠지는 상태를 피한다.
            for(auto& record:snapshot.records)
                records.push_back(detail::VerifiedLookupObject(std::move(record.id),std::move(record.body)));
            return deadline?store.insert_before(records,*deadline,budget):store.insert_verified_snapshot(records,budget);
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }
};

// 호출자가 확보한 전체 후보 ID를 한 조회로 읽는다. 두 root 형식 모두
// 완성된 proof 발행 직전에 같은 저장소 시한을 다시 확인한다.
template<class Evidence,class Verify>
detail::Status resolve_mixed_lookup_evidence(const detail::TypeLookupStore& store,
        detail::LookupDeadline deadline,const detail::TypeObjectQuery& query,detail::OperationBudget& budget,
        std::optional<Evidence>& out,Verify&& verify) noexcept {
    using detail::Status;
    detail::MixedLookupReply snapshot;
    auto st=store.get_mixed_before(query,deadline,budget,snapshot);
    if(st!=Status::Ok)return st;
    std::optional<Evidence> candidate;
    st=verify(snapshot,candidate);
    if(st!=Status::Ok)return st;
    st=store.check_deadline(deadline);
    if(st!=Status::Ok)return st;
    out=std::move(candidate);
    return Status::Ok;
}

inline detail::Status resolve_mixed_scc_pair(const detail::TypeLookupStore& store,detail::LookupDeadline deadline,
        const detail::TypeObjectQuery& query,const detail::TypeIdentifierWithSize& complete,
        const detail::TypeIdentifierWithSize& minimal,const CompleteToMinimalIds& mapping,
        detail::ArenaLimits limits,std::size_t bytes,std::size_t steps,detail::OperationBudget& budget,
        std::optional<ClosedSccPairEvidence>& out) noexcept {
    return resolve_mixed_lookup_evidence(store,deadline,query,budget,out,[&](const auto& snapshot,auto& candidate) {
        return verify_mixed_scc_snapshot(snapshot,complete,minimal,mapping,limits,bytes,steps,budget,candidate);
    });
}

inline detail::Status resolve_mixed_ordinary_pair(const detail::TypeLookupStore& store,detail::LookupDeadline deadline,
        const detail::TypeObjectQuery& query,CompleteHash complete,MinimalHash minimal,const CompleteToMinimalIds& mapping,
        detail::ArenaLimits limits,std::size_t bytes,std::size_t steps,detail::OperationBudget& budget,
        std::optional<OrdinarySccPairEvidence>& out) noexcept {
    return resolve_mixed_lookup_evidence(store,deadline,query,budget,out,[&](const auto& snapshot,auto& candidate) {
        return verify_mixed_ordinary_snapshot(snapshot,complete,minimal,mapping,limits,bytes,steps,budget,candidate);
    });
}

// 일반 root 두 개의 advertised extent만 실제 바이트 길이와 대조한다.
// 의존 SCC의 advertised extent나 전체 TypeInformation 광고는 이 경계에서 판단하지 않는다.
inline detail::Status resolve_mixed_ordinary_roots(const detail::TypeLookupStore& store,
        detail::LookupDeadline deadline,const detail::TypeObjectQuery& query,
        const detail::TypeIdentifierWithSize& complete,const detail::TypeIdentifierWithSize& minimal,
        const CompleteToMinimalIds& mapping,detail::ArenaLimits limits,std::size_t bytes,std::size_t steps,
        detail::OperationBudget& budget,std::optional<OrdinarySccPairEvidence>& out) noexcept {
    using detail::Status;
    const auto* c=std::get_if<CompleteHash>(&complete.id.value);
    const auto* m=std::get_if<MinimalHash>(&minimal.id.value);
    if(!c || !m)return Status::Unsupported;
    if(!complete.serialized_body_size || !minimal.serialized_body_size)return Status::Malformed;
    return resolve_mixed_lookup_evidence(store,deadline,query,budget,out,
        [&](const auto& snapshot,auto& candidate) noexcept {
            const auto st=verify_mixed_ordinary_snapshot(snapshot,*c,*m,mapping,limits,bytes,steps,budget,candidate);
            if(st!=Status::Ok)return st;
            if(candidate->complete_received_size()!=complete.serialized_body_size ||
               candidate->minimal_received_size()!=minimal.serialized_body_size)
                return Status::InsufficientInformation;
            return Status::Ok;
        });
}

// 등록 authority는 내부 discovery composition에 두고 wire/설치 preview header에 노출하지 않는다.
class OrdinaryCompleteRegistration final {
public:
    // 일반 Complete의 hash·정규 바이트·의미 import가 모두 성공해야 참가자 등록 증거를 발급한다.
    static detail::OrdinaryRegistrationEvidence registration_evidence(const CompleteHash& id,std::string_view received,
            detail::ArenaLimits limits,const CompleteDependencies& dependencies={},
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        return detail::OrdinaryRegistrationEvidence(CompleteXcdr2::decode_type_ref(id,received,limits,dependencies,max_bytes,steps),id);
    }

    static detail::Status resolve_with_minimal_identity(const detail::TypeLookupStore&,detail::LookupDeadline,
        const TypeInformationAdvertisement&,const CompleteToMinimalIds&,detail::ArenaLimits,
        std::size_t bytes,std::size_t steps,detail::OperationBudget&,
        std::optional<detail::OrdinaryRegistrationEvidence>&) noexcept;
};

// 광고 목록은 부분적일 수 있다. 후보 매핑은 조회 힌트일 뿐이며
// 실제 Complete/Minimal 양쪽 폐쇄와 투영, 광고의 모든 알려진 필드를 검증한다.
// SCC는 별도 증거 경계로 남긴다. 실패 시 기존 out을 보존한다.
struct VerifiedOrdinaryLookupSnapshot {
    OrdinaryTypeInformation information;
    CompleteOrdinaryWireEvidence complete;
    CompleteDependencies catalog;
};

// Only this verifier can bind freshly decoded roots to their exact catalogs.
// Callers supplying independently obtained catalogs still go through describe_closure.
class OrdinarySnapshotVerifier final {
public:
static detail::Status verify_ordinary_lookup_snapshot(const detail::TypeLookupStore& store,
        detail::LookupDeadline deadline,const TypeInformationAdvertisement& advertisement,
        const CompleteToMinimalIds& candidates,std::size_t suboperation_bytes,
        std::size_t suboperation_steps,detail::OperationBudget& budget,
        std::optional<VerifiedOrdinaryLookupSnapshot>& out,
        const std::vector<CompleteHash>& annotation_candidates={},
        const std::optional<detail::ArenaLimits>& annotation_limits={},
        const detail::MixedLookupReply* assembled=nullptr,detail::TypeLookupStore* destination=nullptr) noexcept {
    using detail::Status;
    if((assembled!=nullptr)!=(destination!=nullptr) || (destination && destination!=&store))
        return Status::InvalidArgument;
    if(!suboperation_bytes || !suboperation_steps ||
       (!annotation_candidates.empty() && !annotation_limits))return Status::InvalidArgument;
    if(!candidates.components.empty())return Status::Unsupported;
    const auto* complete=std::get_if<CompleteHash>(&advertisement.complete.root.id.value);
    const auto* minimal=std::get_if<MinimalHash>(&advertisement.minimal.root.id.value);
    if(!complete || !minimal)return Status::Unsupported;
    try {
        const auto n=candidates.objects.size();
        const auto max=(std::numeric_limits<std::size_t>::max)();
        if(n>(max-2)/2 || annotation_candidates.size()>max-(2+2*n))
            return Status::LimitExceeded;
        const auto count=2+2*n+annotation_candidates.size();
        if(count>max/sizeof(TypeIdentifier))return Status::LimitExceeded;
        auto st=budget.charge(count,count,count*sizeof(TypeIdentifier));
        if(st!=Status::Ok)return st;
        detail::TypeObjectQuery query;
        query.roots.reserve(count);
        query.roots.push_back(TypeIdentifier{*complete});
        query.roots.push_back(TypeIdentifier{*minimal});
        std::set<EquivalenceHash> minimal_ids;
        for(const auto& entry:candidates.objects){
            if(entry.first==complete->bytes || entry.second.bytes==minimal->bytes)
                return Status::InsufficientInformation;
            query.roots.push_back(TypeIdentifier{CompleteHash{entry.first}});
            minimal_ids.insert(entry.second.bytes);
        }
        // Complete-only 후보는 별도의 명시적 조회 힌트다. 중복/매핑 충돌은 거부.
        std::set<EquivalenceHash> annotation_ids;
        for(const auto& id:annotation_candidates){
            if(id.bytes==complete->bytes || candidates.objects.count(id.bytes) ||
               !annotation_ids.insert(id.bytes).second)return Status::InsufficientInformation;
            query.roots.push_back(TypeIdentifier{id});
        }
        for(const auto& id:minimal_ids)query.roots.push_back(TypeIdentifier{MinimalHash{id}});
        detail::TypeObjectReply reply;
        if(assembled){
            st=store.check_deadline(deadline);if(st!=Status::Ok)return st;
            if(assembled->records.size()!=query.roots.size())return Status::InsufficientInformation;
            st=budget.charge(count,count,count*sizeof(detail::ObjectRecord));if(st!=Status::Ok)return st;
            reply.objects.reserve(query.roots.size());
            for(const auto& wanted:query.roots){
                const detail::ObjectRecord* match=nullptr;
                for(const auto& item:assembled->records){
                    st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
                    if(item.id.value.index()!=wanted.value.index())continue;
                    const bool same=std::holds_alternative<CompleteHash>(wanted.value)?
                        std::get<CompleteHash>(item.id.value).bytes==std::get<CompleteHash>(wanted.value).bytes:
                        std::get<MinimalHash>(item.id.value).bytes==std::get<MinimalHash>(wanted.value).bytes;
                    if(same){if(match)return Status::Malformed;match=&item;}
                }
                if(!match)return Status::InsufficientInformation;
                st=budget.charge(1,1,match->body.size());if(st!=Status::Ok)return st;
                reply.objects.push_back(*match);
            }
        }else{
            st=store.get_types_before(query,deadline,budget,reply);if(st!=Status::Ok)return st;
        }
        if(reply.objects.size()!=query.roots.size())return Status::Malformed;
        const auto body=[](const auto& bytes){
            return std::string_view(reinterpret_cast<const char*>(bytes.data()),bytes.size());
        };
        const auto reserve=[&]{return budget.charge(suboperation_steps,0,suboperation_bytes);};
        CompleteDependencies cd;
        MinimalDependencies md;
        for(std::size_t i=0;i<reply.objects.size();++i){
            const auto& record=reply.objects[i];
            if(record.body.empty())return Status::Malformed;
            if(const auto* cid=std::get_if<CompleteHash>(&query.roots[i].value)){
                const auto* got=std::get_if<CompleteHash>(&record.id.value);
                if(!got || got->bytes!=cid->bytes)return Status::Malformed;
                if(i>=2){
                    st=reserve();if(st!=Status::Ok)return st;
                    cd.emplace(cid->bytes,CompleteXcdr2Wire::decode_wire_object(*cid,body(record.body),
                        suboperation_bytes,suboperation_steps));
                }
            }else{
                const auto* mid=std::get_if<MinimalHash>(&query.roots[i].value);
                const auto* got=std::get_if<MinimalHash>(&record.id.value);
                if(!mid || !got || got->bytes!=mid->bytes)return Status::Malformed;
                if(i>=2){
                    st=reserve();if(st!=Status::Ok)return st;
                    md.emplace(mid->bytes,MinimalXcdr2Wire::decode_wire_object(*mid,body(record.body),
                        suboperation_bytes,suboperation_steps));
                }
            }
        }
        st=reserve();if(st!=Status::Ok)return st;
        auto c=CompleteXcdr2Wire::decode_ordinary_evidence(*complete,body(reply.objects[0].body),
            cd,suboperation_bytes,suboperation_steps);
        st=reserve();if(st!=Status::Ok)return st;
        const auto m=MinimalXcdr2Wire::decode_ordinary_evidence(*minimal,body(reply.objects[1].body),
            md,suboperation_bytes,suboperation_steps);
        std::optional<OrdinaryTypeInformation> candidate;
        if(c.dependencies().size()!=cd.size() || m.dependencies().size()!=md.size())
            return Status::InsufficientInformation;
        st=OrdinaryTypeInformation::describe_verified_closure(c,m,cd,md,candidates,
            suboperation_bytes,suboperation_steps,budget,candidate,annotation_limits?&*annotation_limits:nullptr);
        if(st!=Status::Ok)return st;
        if(annotation_limits){
            if(candidate->annotation_only_dependencies().size()!=annotation_ids.size())return Status::InsufficientInformation;
            for(const auto& id:candidate->annotation_only_dependencies()){
                st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
                if(!annotation_ids.count(id.bytes))return Status::InsufficientInformation;
            }
        }
        st=TypeInformationWire::check_ordinary_advertisement(advertisement,*candidate,budget);
        if(st!=Status::Ok)return st;
        st=store.check_deadline(deadline);if(st!=Status::Ok)return st;
        // 두 domain을 검증한 조회의 소유 DTO를 재조회 없이 상위 투영에 전달한다.
        VerifiedOrdinaryLookupSnapshot next{std::move(*candidate),std::move(c),std::move(cd)};
        static_assert(std::is_nothrow_move_assignable_v<VerifiedOrdinaryLookupSnapshot>);
        if(destination){
            std::vector<detail::VerifiedLookupObject> sealed;
            st=budget.charge(count,count,count*sizeof(detail::VerifiedLookupObject));if(st!=Status::Ok)return st;
            sealed.reserve(reply.objects.size());
            for(auto& item:reply.objects)
                sealed.push_back(detail::VerifiedLookupObject(std::move(item.id),std::move(item.body)));
            st=destination->insert_before(sealed,deadline,budget);if(st!=Status::Ok)return st;
        }
        out=std::move(next);
        return Status::Ok;
    }catch(const std::length_error&){return Status::LimitExceeded;}
    catch(const std::bad_alloc&){return Status::LimitExceeded;}
    catch(const std::invalid_argument&){return Status::InsufficientInformation;}
    catch(...){return Status::Malformed;}
}

};

inline detail::Status verify_ordinary_lookup_snapshot(const detail::TypeLookupStore& store,
        detail::LookupDeadline deadline,const TypeInformationAdvertisement& advertisement,
        const CompleteToMinimalIds& candidates,std::size_t bytes,std::size_t steps,
        detail::OperationBudget& budget,std::optional<VerifiedOrdinaryLookupSnapshot>& out,
        const std::vector<CompleteHash>& annotations={},
        const std::optional<detail::ArenaLimits>& limits={}) noexcept {
    return OrdinarySnapshotVerifier::verify_ordinary_lookup_snapshot(store,deadline,advertisement,
        candidates,bytes,steps,budget,out,annotations,limits);
}

inline detail::Status resolve_ordinary_information(const detail::TypeLookupStore& store,
        detail::LookupDeadline deadline,const TypeInformationAdvertisement& advertisement,
        const CompleteToMinimalIds& candidates,std::size_t suboperation_bytes,
        std::size_t suboperation_steps,detail::OperationBudget& budget,
        std::optional<OrdinaryTypeInformation>& out,
        const std::vector<CompleteHash>& annotation_candidates={},
        const std::optional<detail::ArenaLimits>& annotation_limits={}) noexcept {
    std::optional<VerifiedOrdinaryLookupSnapshot> snapshot;
    const auto st=verify_ordinary_lookup_snapshot(store,deadline,advertisement,candidates,
        suboperation_bytes,suboperation_steps,budget,snapshot,annotation_candidates,annotation_limits);
    if(st==detail::Status::Ok)out=std::move(snapshot->information);
    return st;
}

// native 선언을 같은 paired snapshot의 확인된 Complete bytes에서만 만든다.
inline detail::Status OrdinaryCompleteRegistration::resolve_with_minimal_identity(
        const detail::TypeLookupStore& store,detail::LookupDeadline deadline,
        const TypeInformationAdvertisement& advertisement,const CompleteToMinimalIds& mapping,
        detail::ArenaLimits limits,std::size_t bytes,std::size_t steps,detail::OperationBudget& budget,
        std::optional<detail::OrdinaryRegistrationEvidence>& out) noexcept {
    using detail::Status;
    std::optional<VerifiedOrdinaryLookupSnapshot> snapshot;
    auto st=verify_ordinary_lookup_snapshot(store,deadline,advertisement,mapping,bytes,steps,budget,snapshot);
    if(st!=Status::Ok)return st;
    st=budget.charge(steps,0,bytes);if(st!=Status::Ok)return st;
    try {
        const auto root=snapshot->information.complete().id;
        limits.validation_steps=(std::min)(limits.validation_steps,steps);
        // Both root and catalog belong to the freshly verified local snapshot.
        // Only semantic import remains. No second hash pass or root decode.
        auto native=detail::CompleteObjectImport::import(snapshot->complete.root(),snapshot->catalog,limits,{},
            {SccReferenceForm::Resolved,true,true,false});
        st=store.check_deadline(deadline);if(st!=Status::Ok)return st;
        out=detail::OrdinaryRegistrationEvidence(std::move(native),root,snapshot->information.minimal().id);
        return Status::Ok;
    }catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(const std::length_error&){return Status::LimitExceeded;}
     catch(const std::invalid_argument&){return Status::InsufficientInformation;}
     catch(...){return Status::Error;}
}

// 검증된 Complete TypeInformation과 저장소의 실제 정규 본문을 결합한
// 원격 wire-only 증거. Native TypeRef, 등록 권한, endpoint commit 권한은 없다.
class OrdinaryRemoteSchema final {
    using Status=detail::Status;
    using Kind=detail::Kind;
    using Node=detail::WireSchemaNode;
    using Index=std::uint32_t;
public:
    CompleteHash root_id() const noexcept {return id_;}
    detail::WireSchema schema() const noexcept {return schema_;}
    // paired TypeInformation에서 이미 검증된 MINIMAL wire identity를 보존한다.
    // enum 원본 extensibility/implicit default 등 Annex B에 없는 선언 의미의
    // 복원이나 endpoint 권한을 뜻하지 않는다.
    MinimalHash minimal_root_id() const noexcept {return minimal_id_;}
    bool same_minimal_wire_identity(const OrdinaryRemoteSchema& other) const noexcept {
        return bool(schema_) && bool(other.schema_) && minimal_id_.bytes==other.minimal_id_.bytes;
    }

    // paired MINIMAL identity는 strict policy에서도 직접 사용한다.
    // 서로 다른 identity의 coercion은 graph 정책 판정으로 넘기며 endpoint 권한은 없다.
    Status assess_remote_writer(const OrdinaryRemoteSchema& writer,
            const detail::TypeConsistencyPolicy& policy,detail::OperationBudget& budget,
            detail::TypeConsistencyVerdict& out,
            std::optional<detail::RepresentationId> encoding={}) const noexcept {
        if(policy.kind!=detail::TypeConsistencyKind::AllowCoercion &&
           policy.kind!=detail::TypeConsistencyKind::DisallowCoercion)return Status::InvalidArgument;
        const auto st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
        if(encoding && *encoding!=detail::RepresentationId::Xcdr1 &&
           *encoding!=detail::RepresentationId::Xcdr2)return Status::Unsupported;
        if(same_minimal_wire_identity(writer)){
            out=detail::TypeConsistencyVerdict::Equivalent;return Status::Ok;
        }
        // 검증된 ordinary MINIMAL hash가 다를 때에만 strict 비동등을 확정한다.
        if(schema_ && writer.schema_ && policy.kind==detail::TypeConsistencyKind::DisallowCoercion){
            out=detail::TypeConsistencyVerdict::Incompatible;return Status::Ok;
        }
        return detail::assess_wire_consistency(schema_,writer.schema_,policy,budget,out,encoding);
    }

    // 방향성 assignability의 reader←writer 계약. native는 기존 ValueLayout
    // projection을 사용한다. 이 결과는 QoS·endpoint admission 증거가 아니다.
    Status compare_native_reader(const detail::TypeRef& reader,detail::OperationBudget& budget,
                                 detail::WireAssignment& out,
                                 std::optional<detail::RepresentationId> encoding={}) const noexcept {
        detail::WireSchema target;
        const auto st=detail::NativeSchema::from_type(reader,budget,target);
        return st==Status::Ok?detail::WireAssignability::compare(target,schema_,budget,out,encoding):st;
    }

    // 원격 스키마의 QoS 판정은 endpoint commit 권한을 부여하지 않는다.
    Status assess_native_reader(const detail::TypeRef& reader,const detail::TypeConsistencyPolicy& policy,
            detail::OperationBudget& budget,detail::TypeConsistencyVerdict& out,
            std::optional<detail::RepresentationId> encoding={}) const noexcept {
        if(!reader){out=detail::TypeConsistencyVerdict::MissingEvidence;return Status::Ok;}
        detail::WireSchema target;
        const auto st=detail::NativeSchema::from_type(reader,budget,target);
        if(st==Status::Unsupported){out=detail::TypeConsistencyVerdict::Indeterminate;return Status::Ok;}
        if(st!=Status::Ok)return st;
        return detail::assess_wire_consistency(target,schema_,policy,budget,out,encoding);
    }
    Status assess_native_writer(const detail::TypeRef& writer,const detail::TypeConsistencyPolicy& policy,
            detail::OperationBudget& budget,detail::TypeConsistencyVerdict& out,
            std::optional<detail::RepresentationId> encoding={}) const noexcept {
        if(!writer){out=detail::TypeConsistencyVerdict::MissingEvidence;return Status::Ok;}
        detail::WireSchema source;
        const auto st=detail::NativeSchema::from_type(writer,budget,source);
        if(st==Status::Unsupported){out=detail::TypeConsistencyVerdict::Indeterminate;return Status::Ok;}
        if(st!=Status::Ok)return st;
        return detail::assess_wire_consistency(schema_,source,policy,budget,out,encoding);
    }

    // 검증된 paired native 입력에만 strict MINIMAL identity 판정을 적용한다.
    Status assess_paired_native(const detail::OrdinaryRegistrationEvidence& native,bool native_is_reader,
            const detail::TypeConsistencyPolicy& policy,detail::OperationBudget& budget,
            detail::TypeConsistencyVerdict& out,std::optional<detail::RepresentationId> encoding={}) const noexcept {
        if(policy.kind!=detail::TypeConsistencyKind::AllowCoercion &&
           policy.kind!=detail::TypeConsistencyKind::DisallowCoercion)return Status::InvalidArgument;
        if(encoding && *encoding!=detail::RepresentationId::Xcdr1 &&
           *encoding!=detail::RepresentationId::Xcdr2)return Status::Unsupported;
        const auto work=budget.charge(1,0,0);if(work!=Status::Ok)return work;
        if(const auto id=native.paired_minimal();schema_ && native.native() && id) {
            if(id->bytes==minimal_id_.bytes){
                out=detail::TypeConsistencyVerdict::Equivalent;
                return Status::Ok;
            }
            if(policy.kind==detail::TypeConsistencyKind::DisallowCoercion){
                out=detail::TypeConsistencyVerdict::Incompatible;
                return Status::Ok;
            }
        }
        return native_is_reader?assess_native_reader(native.native(),policy,budget,out,encoding)
                               :assess_native_writer(native.native(),policy,budget,out,encoding);
    }

    Status compare_native_writer(const detail::TypeRef& writer,detail::OperationBudget& budget,
                                 detail::WireAssignment& out,
                                 std::optional<detail::RepresentationId> encoding={}) const noexcept {
        detail::WireSchema source;
        const auto st=detail::NativeSchema::from_type(writer,budget,source);
        return st==Status::Ok?detail::WireAssignability::compare(schema_,source,budget,out,encoding):st;
    }

    // 검증된 단일 SCC의 무상속 구조체/시퀀스/alias와 제한 union을 투영한다.
    // 출력은 해당 Complete member의 shape이며 native TypeRef 또는 등록 권한을 주지 않는다.
    static Status project_closed_component(const detail::TypeIdentifierWithSize& complete,
            std::string_view complete_received,const detail::TypeIdentifierWithSize& minimal,
            std::string_view minimal_received,std::int32_t member_index,detail::ArenaLimits limits,
            std::size_t bytes,std::size_t steps,detail::OperationBudget& budget,detail::WireSchema& out) noexcept {
        const auto* group=std::get_if<CompleteComponentMemberId>(&complete.id.value);
        if(!group || member_index<1 || member_index>group->length)return Status::InvalidArgument;
        std::optional<ClosedSccPairEvidence> proof;
        auto st=ClosedSccPairEvidence::verify_received(complete,complete_received,minimal,minimal_received,
            limits,bytes,steps,budget,proof);
        if(st!=Status::Ok)return st;
        return project_verified_component(*proof,member_index,budget,out);
    }

    static Status project_verified_component(const ClosedSccPairEvidence& proof,std::int32_t member_index,
            detail::OperationBudget& budget,detail::WireSchema& out) noexcept {
        if(!proof.all_received() || !proof.groups_ || !proof.ordinary_)return Status::InsufficientInformation;
        if(member_index<1 || member_index>proof.complete_.length)return Status::InvalidArgument;
        try {
            const auto& groups=*proof.groups_;
            const auto root=groups.find(proof.complete_.component.bytes);
            if(root==groups.end())return Status::Malformed;
            const std::vector<CompleteHash> annotations;
            Projection projection(*proof.ordinary_,budget,annotations,false);
            auto st=projection.reserve_component(proof.complete_,root->second);
            if(st!=Status::Ok)return st;
            for(const auto& entry:groups){
                if(entry.first==root->first)continue;
                if(entry.second.size()>static_cast<std::size_t>((std::numeric_limits<std::int32_t>::max)()))
                    return Status::LimitExceeded;
                st=projection.reserve_component({{entry.first},static_cast<std::int32_t>(entry.second.size()),0},entry.second);
                if(st!=Status::Ok)return st;
            }
            st=projection.fill_components(groups);if(st!=Status::Ok)return st;
            if(projection.resolved_count()!=proof.ordinary_->size())return Status::InsufficientInformation;
            return projection.finish(static_cast<Index>(member_index-1),out);
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(const std::invalid_argument&){return Status::Malformed;}
         catch(...){return Status::Error;}
    }

    // 검증된 ordinary root의 외부 SCC/ordinary 폐쇄를 같은 wire graph에 넣는다.
    // SCC의 지원 shape만 기존 슬롯에 놓고 원본 DTO를 재사용한다.
    static Status project_mixed_ordinary(const detail::MixedLookupReply& snapshot,CompleteHash complete,
            MinimalHash minimal,const CompleteToMinimalIds& mapping,detail::ArenaLimits limits,
            std::size_t bytes,std::size_t steps,detail::OperationBudget& budget,detail::WireSchema& out) noexcept {
        MixedLookupCatalog catalog;
        auto st=decode_mixed_lookup_catalog(snapshot,{complete},{minimal},bytes,steps,budget,catalog);
        if(st!=Status::Ok)return st;
        if(catalog.complete_groups.empty() || catalog.minimal_groups.empty())return Status::Unsupported;
        std::optional<OrdinarySccPairEvidence> proof;
        st=verify_mixed_ordinary_catalog(catalog,complete,minimal,mapping,limits,bytes,steps,budget,proof);
        if(st!=Status::Ok)return st;
        st=budget.charge(steps,0,bytes);if(st!=Status::Ok)return st;
        try {
            auto remaining=steps;
            const auto root=CompleteXcdr2Wire::decode_object_candidate(catalog.complete_body,bytes,remaining);
            const std::vector<CompleteHash> annotations;
            Projection projection(catalog.complete,budget,annotations,false);
            st=projection.reserve_components(catalog.complete_groups);if(st!=Status::Ok)return st;
            st=projection.fill_components(catalog.complete_groups);if(st!=Status::Ok)return st;
            Index index=0;
            st=projection.object(root,index);if(st!=Status::Ok)return st;
            if(projection.resolved_count()!=catalog.complete.size())return Status::InsufficientInformation;
            return projection.finish(index,out);
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(const std::invalid_argument&){return Status::Malformed;}
         catch(...){return Status::Error;}
    }

    // SCC root, 외부 SCC 및 ordinary 객체를 같은 graph에 연결한다.
    // 선할당 slot은 무상속 구조체·시퀀스·alias·primitive discriminator union에 적용한다.
    static Status project_mixed_components(const detail::MixedLookupReply& snapshot,
            const detail::TypeIdentifierWithSize& complete,const detail::TypeIdentifierWithSize& minimal,
            std::int32_t member_index,const CompleteToMinimalIds& mapping,detail::ArenaLimits limits,
            std::size_t bytes,std::size_t steps,detail::OperationBudget& budget,detail::WireSchema& out) noexcept {
        const auto* group=std::get_if<CompleteComponentMemberId>(&complete.id.value);
        const auto* peer=std::get_if<MinimalComponentMemberId>(&minimal.id.value);
        if(!group || !peer || group->index || peer->index || member_index<1 || member_index>group->length ||
           group->length!=peer->length || !complete.serialized_body_size || !minimal.serialized_body_size)
            return Status::InvalidArgument;
        MixedLookupCatalog catalog;
        auto st=decode_mixed_lookup_catalog(snapshot,complete.id,minimal.id,bytes,steps,budget,catalog);
        if(st!=Status::Ok)return st;
        std::optional<ClosedSccPairEvidence> proof;
        st=ClosedSccPairEvidence::verify_received_with_dependencies(complete,catalog.complete_body,minimal,
            catalog.complete,catalog.complete_groups,catalog.minimal,catalog.minimal_groups,mapping,
            catalog.complete_raw,catalog.complete_groups_raw,catalog.minimal_raw,catalog.minimal_groups_raw,
            limits,bytes,steps,budget,proof);
        if(st!=Status::Ok)return st;
        return project_verified_component(*proof,member_index,budget,out);
    }

    // 혼합 snapshot의 wire-only 투영도 원본 paired 증거와 같은 deadline을 사용한다.
    static Status resolve_mixed_ordinary(const detail::TypeLookupStore& store,detail::LookupDeadline deadline,
            const detail::TypeObjectQuery& query,CompleteHash complete,MinimalHash minimal,
            const CompleteToMinimalIds& mapping,detail::ArenaLimits limits,std::size_t bytes,std::size_t steps,
            detail::OperationBudget& budget,detail::WireSchema& out) noexcept {
        return resolve_mixed_schema_using(store,deadline,query,budget,out,
            [&](const auto& snapshot,auto& shape) noexcept {
                return project_mixed_ordinary(snapshot,complete,minimal,mapping,limits,bytes,steps,budget,shape);
            });
    }

    static Status resolve_mixed_components(const detail::TypeLookupStore& store,detail::LookupDeadline deadline,
            const detail::TypeObjectQuery& query,const detail::TypeIdentifierWithSize& complete,
            const detail::TypeIdentifierWithSize& minimal,std::int32_t member_index,const CompleteToMinimalIds& mapping,
            detail::ArenaLimits limits,std::size_t bytes,std::size_t steps,detail::OperationBudget& budget,
            detail::WireSchema& out) noexcept {
        return resolve_mixed_schema_using(store,deadline,query,budget,out,
            [&](const auto& snapshot,auto& shape) noexcept {
                return project_mixed_components(snapshot,complete,minimal,member_index,mapping,limits,bytes,steps,budget,shape);
            });
    }

    // 같은 시한에서 조회한 명시 closed 두 그룹의 실제 body만 구조로 투영한다.
    // 알려지지 않은 advertised extent나 외부 의존을 이 경로에서 해석하지 않는다.
    static Status resolve_closed_component(const detail::TypeLookupStore& store,detail::LookupDeadline deadline,
            const TypeInformationAdvertisement& advertisement,const CompleteComponentMemberId& member,
            detail::ArenaLimits limits,std::size_t bytes,std::size_t steps,detail::OperationBudget& budget,
            detail::WireSchema& out) noexcept {
        const auto& c=advertisement.complete;const auto& m=advertisement.minimal;
        if(c.dependent_typeid_count!=0 || m.dependent_typeid_count!=0 ||
           !c.dependent_typeids.empty() || !m.dependent_typeids.empty())return Status::InsufficientInformation;
        const auto* complete_group=std::get_if<CompleteComponentMemberId>(&c.root.id.value);
        const auto* minimal_group=std::get_if<MinimalComponentMemberId>(&m.root.id.value);
        if(!complete_group || !minimal_group || complete_group->index || minimal_group->index ||
           member.index<1 || member.index>member.length || member.length!=complete_group->length ||
           member.component.bytes!=complete_group->component.bytes)return Status::InvalidArgument;
        try {
            auto st=budget.charge(2,2,2*sizeof(TypeIdentifier));if(st!=Status::Ok)return st;
            detail::SccGroupReply reply;
            st=store.get_components_before({{c.root.id,m.root.id}},deadline,budget,reply);if(st!=Status::Ok)return st;
            if(reply.groups.size()!=2)return Status::Malformed;
            const auto body=[](const detail::ObjectRecord& record){return std::string_view(
                reinterpret_cast<const char*>(record.body.data()),record.body.size());};
            detail::WireSchema candidate;
            st=project_closed_component(c.root,body(reply.groups[0]),m.root,body(reply.groups[1]),member.index,
                limits,bytes,steps,budget,candidate);
            if(st!=Status::Ok)return st;
            st=store.check_deadline(deadline);if(st!=Status::Ok)return st;
            out=std::move(candidate);
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }

    /** @brief paired TypeInformation의 Complete 폐쇄를 조회하고 직접 투영한다.
     * @note alias/primitive/text/collection, ordinary structure, 제한된 FINAL union 및 enum/bitmask wire 필드를 지원한다. SCC, 기타 aggregate,
     *       annotation과 미확인 의존성은 양의 증거로 발행하지 않는다.
     *       조회·정규 검증·투영·시한 재검사 모두 성공한 뒤 out을 교체한다.
     */
    // 수신 광고에서 검증된 두 도메인의 폐쇄를 거쳐 원격 wire schema로 연결한다.
    static Status resolve_advertised(const detail::TypeLookupStore& store,detail::LookupDeadline deadline,
            const TypeInformationAdvertisement& advertisement,const CompleteToMinimalIds& candidates,
            std::size_t suboperation_bytes,std::size_t suboperation_steps,detail::OperationBudget& budget,
            std::optional<OrdinaryRemoteSchema>& out) noexcept {
        std::optional<VerifiedOrdinaryLookupSnapshot> snapshot;
        const auto st=verify_ordinary_lookup_snapshot(store,deadline,advertisement,candidates,
            suboperation_bytes,suboperation_steps,budget,snapshot);
        if(st!=Status::Ok)return st;
        return project_verified(store,deadline,snapshot->information,snapshot->complete,snapshot->catalog,budget,out);
    }

    // annotation-only 검증을 선택한 광고도 동일한 저장소 시한 및 실패 보존 경로를 사용한다.
    static Status resolve_advertised_with_annotations(const detail::TypeLookupStore& store,
            detail::LookupDeadline deadline,const TypeInformationAdvertisement& advertisement,
            const CompleteToMinimalIds& candidates,const std::vector<CompleteHash>& annotations,
            detail::ArenaLimits limits,std::size_t suboperation_bytes,std::size_t suboperation_steps,
            detail::OperationBudget& budget,std::optional<OrdinaryRemoteSchema>& out) noexcept {
        std::optional<VerifiedOrdinaryLookupSnapshot> snapshot;
        const auto st=verify_ordinary_lookup_snapshot(store,deadline,advertisement,candidates,
            suboperation_bytes,suboperation_steps,budget,snapshot,annotations,limits);
        if(st!=Status::Ok)return st;
        return project_verified(store,deadline,snapshot->information,snapshot->complete,snapshot->catalog,budget,out);
    }

    static Status resolve(const detail::TypeLookupStore& store,detail::LookupDeadline deadline,
            const OrdinaryTypeInformation& info,std::size_t suboperation_bytes,
            std::size_t suboperation_steps,detail::OperationBudget& budget,
            std::optional<OrdinaryRemoteSchema>& out) noexcept {
        if(!suboperation_bytes || !suboperation_steps)return Status::InvalidArgument;
        const auto root=info.complete();
        const auto minimal_root=info.minimal();
        const auto& expected=info.complete_dependencies();
        if(root.dependent_typeid_count<0 || minimal_root.dependent_typeid_count<0 ||
           static_cast<std::size_t>(root.dependent_typeid_count)!=expected.size() ||
           static_cast<std::size_t>(minimal_root.dependent_typeid_count)!=info.minimal_dependencies().size())
            return Status::InsufficientInformation;
        try {
            if(expected.size()>=(std::numeric_limits<std::size_t>::max)()/sizeof(TypeIdentifier))
                return Status::LimitExceeded;
            const auto count=expected.size()+1;
            auto st=budget.charge(count,count,count*sizeof(TypeIdentifier));if(st!=Status::Ok)return st;
            detail::TypeObjectQuery query;
            query.roots.reserve(count);
            query.roots.push_back(TypeIdentifier{root.id});
            for(const auto& dep:expected)query.roots.push_back(TypeIdentifier{dep.id});
            detail::TypeObjectReply reply;
            st=store.get_types_before(query,deadline,budget,reply);if(st!=Status::Ok)return st;
            if(reply.objects.size()!=count)return Status::Malformed;
            const auto matches=[](const detail::ObjectRecord& record,CompleteHash id,std::uint32_t extent) {
                const auto* hash=std::get_if<CompleteHash>(&record.id.value);
                return hash && hash->bytes==id.bytes && extent && record.body.size()==extent;
            };
            if(!matches(reply.objects.front(),root.id,root.serialized_body_size))return Status::Malformed;
            const auto body=[](const auto& bytes) {
                return std::string_view(reinterpret_cast<const char*>(bytes.data()),bytes.size());
            };
            // 카탈로그는 호출자가 제공한 DTO가 아니라 같은 조회의 실제 본문에서
            // 만든다. 각 하위 codec 허용량을 호출자 누적 장부에 선차감한다.
            CompleteDependencies catalog;
            for(std::size_t i=0;i<expected.size();++i){
                const auto& dep=expected[i];const auto& record=reply.objects[i+1];
                if(!matches(record,dep.id,dep.serialized_body_size))return Status::Malformed;
                st=budget.charge(suboperation_steps,1,suboperation_bytes);if(st!=Status::Ok)return st;
                auto object=CompleteXcdr2Wire::decode_wire_object(dep.id,body(record.body),
                    suboperation_bytes,suboperation_steps);
                if(!catalog.emplace(dep.id.bytes,std::move(object)).second)return Status::Malformed;
            }
            st=budget.charge(suboperation_steps,0,suboperation_bytes);if(st!=Status::Ok)return st;
            const auto verified=CompleteXcdr2Wire::decode_ordinary_evidence(root.id,body(reply.objects.front().body),
                catalog,suboperation_bytes,suboperation_steps);
            return project_verified(store,deadline,info,verified,catalog,budget,out);
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(const std::invalid_argument&){return Status::Malformed;}
         catch(...){return Status::Error;}
    }

private:
    template<class Project>
    static Status resolve_mixed_schema_using(const detail::TypeLookupStore& store,detail::LookupDeadline deadline,
            const detail::TypeObjectQuery& query,detail::OperationBudget& budget,detail::WireSchema& out,
            Project&& project) noexcept {
        std::optional<detail::WireSchema> verified;
        const auto st=resolve_mixed_lookup_evidence(store,deadline,query,budget,verified,
            [&](const auto& snapshot,auto& candidate) noexcept {
                detail::WireSchema shape;
                const auto status=project(snapshot,shape);
                if(status==Status::Ok)candidate=std::move(shape);
                return status;
            });
        // verifier와 최종 시한 검사 이후에만 호출자 shape를 교체한다.
        if(st==Status::Ok)out=std::move(*verified);
        return st;
    }

    static Status project_verified(const detail::TypeLookupStore& store,detail::LookupDeadline deadline,
            const OrdinaryTypeInformation& info,const CompleteOrdinaryWireEvidence& verified,
            const CompleteDependencies& catalog,detail::OperationBudget& budget,
            std::optional<OrdinaryRemoteSchema>& out) noexcept {
        const auto root=info.complete();
        const auto minimal_root=info.minimal();
        const auto& expected=info.complete_dependencies();
        if(verified.root_id().bytes!=root.id.bytes ||
           verified.root_serialized_body_size()!=root.serialized_body_size)return Status::Malformed;
        try {
            Status st;
            if(verified.dependencies().size()!=expected.size())return Status::InsufficientInformation;
            for(std::size_t i=0;i<expected.size();++i){
                st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
                const auto& dep=verified.dependencies()[i];
                if(dep.id.bytes!=expected[i].id.bytes || dep.serialized_body_size!=expected[i].serialized_body_size)
                    return Status::InsufficientInformation;
            }
            Projection projection(catalog,budget,info.annotation_only_dependencies(),info.annotation_semantics_verified());
            Index index=0;
            st=projection.object(verified.root(),index);if(st!=Status::Ok)return st;
            if(projection.resolved_count()>catalog.size() ||
               projection.annotation_count()!=info.annotation_only_dependencies().size() ||
               projection.annotation_count()!=catalog.size()-projection.resolved_count())
                return Status::InsufficientInformation;
            detail::WireSchema schema;
            st=projection.finish(index,schema);if(st!=Status::Ok)return st;
            st=store.check_deadline(deadline);if(st!=Status::Ok)return st;
            out=OrdinaryRemoteSchema(root.id,minimal_root.id,std::move(schema));return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(const std::invalid_argument&){return Status::Malformed;}
         catch(...){return Status::Error;}
    }

    // 이미 정규 검증을 끝낸 DTO에서 wire 필드만 읽는다. 임시 graph는
    // 한 번 성공한 hash 노드를 공유하고 native arena를 만들지 않는다.
    class Projection final {
        struct ComponentSlots {Index first;std::int32_t length;};
    public:
        Projection(const CompleteDependencies& catalog,detail::OperationBudget& budget,
                   const std::vector<CompleteHash>& annotations,bool verified_annotation_context)
            :catalog_(catalog),budget_(budget),annotations_(annotations),
             verified_annotation_context_(verified_annotation_context){}
        std::size_t resolved_count() const noexcept {return resolved_.size();}
        std::size_t annotation_count() const noexcept {return annotation_seen_.size();}
        Status finish(Index root,detail::WireSchema& out) {
            // 검증된 원격 projection만 aggregate 허용 경계를 사용한다.
            auto st=detail::WireSchema::validate(nodes_,root,budget_,true,true);if(st!=Status::Ok)return st;
            st=detail::WireSchema::charge_nodes(nodes_.size(),budget_);if(st!=Status::Ok)return st;
            out.state_=std::make_shared<detail::WireSchema::State>(
                detail::WireSchema::State{root,std::move(nodes_),false,!components_.empty()});
            return Status::Ok;
        }
        Status closed_component(const CompleteComponentMemberId& group,
                                const std::vector<CompleteTypeObject>& declarations) {
            const auto st=reserve_component(group,declarations);
            return st==Status::Ok?fill_component(group.component.bytes,declarations):st;
        }
        Status reserve_components(const CompleteComponents& groups) {
            for(const auto& group:groups){
                if(group.second.size()>static_cast<std::size_t>((std::numeric_limits<std::int32_t>::max)()))
                    return Status::LimitExceeded;
                const CompleteComponentMemberId id{{group.first},static_cast<std::int32_t>(group.second.size()),0};
                const auto st=reserve_component(id,group.second);if(st!=Status::Ok)return st;
            }
            return Status::Ok;
        }
        Status fill_components(const CompleteComponents& groups) {
            for(const auto& group:groups){
                const auto st=fill_component(group.first,group.second);if(st!=Status::Ok)return st;
            }
            return Status::Ok;
        }
        Status reserve_component(const CompleteComponentMemberId& group,
                                 const std::vector<CompleteTypeObject>& declarations) {
            if(group.length<2 || declarations.size()!=static_cast<std::size_t>(group.length) ||
               components_.count(group.component.bytes))return Status::InvalidArgument;
            if(nodes_.size()>=(std::numeric_limits<Index>::max)())return Status::LimitExceeded;
            const auto first=static_cast<Index>(nodes_.size());
            for(const auto& declaration:declarations){
                if(const auto* structure=std::get_if<CompleteStructType>(&declaration)){
                    const auto* base=std::get_if<Kind>(&structure->base.value);
                    if(!base || *base!=Kind::None)return Status::Unsupported;
                }else if(const auto* variant=std::get_if<CompleteUnionType>(&declaration)){
                    // discriminator는 미완성 SCC slot을 읽지 않는다. branch edge만 재귀 슬롯을 사용한다.
                    const auto* kind=std::get_if<Kind>(&variant->discriminator.value);
                    if(!kind || !detail::is_primitive(*kind))return Status::Unsupported;
                }else if(!std::holds_alternative<CompleteSequenceType>(declaration) &&
                         !std::holds_alternative<CompleteAliasType>(declaration))return Status::Unsupported;
                // 이미 canonical SCC 증거로 검사한 alias edge도 같은 슬롯으로 연결한다.
                Index index=0;
                const auto st=append(Node{},index);if(st!=Status::Ok)return st;
            }
            const auto st=budget_.charge(1,1,sizeof(EquivalenceHash)+sizeof(ComponentSlots));
            if(st!=Status::Ok)return st;
            components_.emplace(group.component.bytes,ComponentSlots{first,group.length});
            return Status::Ok;
        }
        Status fill_component(const EquivalenceHash& id,const std::vector<CompleteTypeObject>& declarations) {
            const auto found=components_.find(id);
            if(found==components_.end() || declarations.size()!=static_cast<std::size_t>(found->second.length))
                return Status::Malformed;
            // 모든 group을 예약한 뒤 실제 순서의 slot을 채우므로 내부·외부 edge가 같은 graph를 사용한다.
            for(Index i=0;i<declarations.size();++i){
                const auto index=found->second.first+i;
                auto result=index;
                const auto st=object(declarations[i],result,index);if(st!=Status::Ok)return st;
            }
            return Status::Ok;
        }
        Status object(const CompleteTypeObject& input,Index& out,std::optional<Index> slot={}) {
            detail::DepthGuard depth(budget_);if(depth.status()!=Status::Ok)return depth.status();
            auto st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
            Node node;
            if(const auto* a=std::get_if<CompleteAliasType>(&input)){
                if(a->detail.ann_builtin || a->related_ann_builtin)return Status::Unsupported;
                st=annotation_sites(a->ann_custom);if(st!=Status::Ok)return st;
                st=annotation_sites(a->related_ann_custom);if(st!=Status::Ok)return st;
                Index child=0;st=identifier(a->related_type,child);if(st!=Status::Ok)return st;
                node.kind=Kind::Alias;node.related=child;
            }else if(const auto* s=std::get_if<CompleteSequenceType>(&input)){
                if((s->detail && s->detail->ann_builtin) || !s->ann_custom.empty() ||
                   s->element_ann_builtin)return Status::Unsupported;
                st=annotation_sites(s->element_ann_custom);if(st!=Status::Ok)return st;
                node.kind=Kind::Sequence;node.bound=s->bound;
                st=element(node,s->element,s->element_flags);if(st!=Status::Ok)return st;
            }else if(const auto* a=std::get_if<CompleteArrayType>(&input)){
                if(a->detail.ann_builtin || a->element_ann_builtin)return Status::Unsupported;
                st=annotation_sites(a->ann_custom);if(st!=Status::Ok)return st;
                st=annotation_sites(a->element_ann_custom);if(st!=Status::Ok)return st;
                node.kind=Kind::Array;
                st=dimensions(node,a->dimensions);if(st!=Status::Ok)return st;
                st=element(node,a->element,a->element_flags);if(st!=Status::Ok)return st;
            }else if(const auto* m=std::get_if<CompleteMapType>(&input)){
                if((m->detail && m->detail->ann_builtin) || !m->ann_custom.empty() ||
                   m->element_ann_builtin || m->key_ann_builtin)return Status::Unsupported;
                st=annotation_sites(m->element_ann_custom);if(st!=Status::Ok)return st;
                st=annotation_sites(m->key_ann_custom);if(st!=Status::Ok)return st;
                node.kind=Kind::Map;node.bound=m->bound;
                st=element(node,m->element,m->element_flags);if(st!=Status::Ok)return st;
                st=key(node,m->key,m->key_flags);if(st!=Status::Ok)return st;
            }else if(const auto* structure=std::get_if<CompleteStructType>(&input)){
                st=structure_node(*structure,node);if(st!=Status::Ok)return st;
            }else if(const auto* choice=std::get_if<CompleteUnionType>(&input)){
                st=union_node(*choice,node);if(st!=Status::Ok)return st;
            }else if(const auto* enumeration=std::get_if<CompleteEnumeratedType>(&input)){
                if(enumeration->detail.ann_builtin || !enumeration->ann_custom.empty())return Status::Unsupported;
                node.kind=Kind::Enum;node.bit_bound=enumeration->bit_bound;
                for(const auto& literal:enumeration->literals){
                    if(literal.ann_builtin || !literal.ann_custom.empty())return Status::Unsupported;
                    st=enumerated_entry(node,literal.value,literal.flags,literal.name);if(st!=Status::Ok)return st;
                }
            }else if(const auto* mask=std::get_if<CompleteBitmaskType>(&input)){
                if(mask->detail.ann_builtin || !mask->ann_custom.empty())return Status::Unsupported;
                node.kind=Kind::Bitmask;node.bit_bound=mask->bit_bound;
                for(const auto& bit:mask->bits){
                    if(bit.ann_builtin || !bit.ann_custom.empty())return Status::Unsupported;
                    st=enumerated_entry(node,bit.position,bit.flags,bit.name);if(st!=Status::Ok)return st;
                }
            }else if(const auto* bits=std::get_if<CompleteBitsetType>(&input)){
                if(bits->detail.ann_builtin || !bits->ann_custom.empty())return Status::Unsupported;
                node.kind=Kind::Bitset;
                // 정규 Complete bitfield의 위치/폭/holder/name만 보존한다.
                // 마지막 field 끝을 선언 extent로 해석하지 않는다.
                for(const auto& field:bits->fields){
                    if(field.ann_builtin || !field.ann_custom.empty())return Status::Unsupported;
                    st=budget_.charge(1,1,sizeof(detail::BitfieldSpec));if(st!=Status::Ok)return st;
                    st=budget_.charge(field.name.size(),0,field.name.size());if(st!=Status::Ok)return st;
                    node.bitfields.push_back({field.name,field.position,field.bitcount,field.holder_type});
                }
            }else return Status::Unsupported;
            if(slot){nodes_[*slot]=std::move(node);out=*slot;return Status::Ok;}
            return append(std::move(node),out);
        }

    private:
        // Table 19의 base-first expansion: 검증된 base 노드를 해소하고
        // 같은 extensibility의 멤버를 먼저 복사한다. ID/name 충돌과
        // 파생 타입의 새 key 선언을 거부하며 native TypeArena는 만들지 않는다.
        // custom annotation의 값/선언은 paired semantic 검증에서 이미 확인했다.
        // 검증된 구조체/union/alias/collection custom 사이트를 별도 추적한다.
        // builtin 및 다른 사이트의 의미는 임의로 지우지 않는다.
        Status annotation_known(const EquivalenceHash& id,bool& known) {
            // Check ordering once per projection. Never reorder the evidence itself.
            if(!ordered_annotations_.has_value()){
                auto st=budget_.charge(annotations_.size(),0,0);if(st!=Status::Ok)return st;
                ordered_annotations_=std::is_sorted(annotations_.begin(),annotations_.end(),
                    [](const auto& a,const auto& b){return a.bytes<b.bytes;});
            }
            if(!*ordered_annotations_){
                auto st=budget_.charge(annotations_.size(),0,0);if(st!=Status::Ok)return st;
                known=std::any_of(annotations_.begin(),annotations_.end(),[&](const auto& a){return a.bytes==id;});
                return Status::Ok;
            }
            std::size_t steps=1;
            for(auto n=annotations_.size();n;n>>=1)++steps;
            auto st=budget_.charge(steps,0,0);if(st!=Status::Ok)return st;
            const auto it=std::lower_bound(annotations_.begin(),annotations_.end(),id,
                [](const auto& a,const auto& key){return a.bytes<key;});
            known=it!=annotations_.end() && it->bytes==id;
            return Status::Ok;
        }
        template<class Applications>
        Status annotation_sites(const Applications& applications) {
            for(const auto& application:applications){
                auto st=budget_.charge(0,1,0);if(st!=Status::Ok)return st;
                const auto& id=application.annotation_typeid.bytes;
                bool known=false;
                st=annotation_known(id,known);if(st!=Status::Ok)return st;
                if(!known)return Status::Unsupported;
                const auto found=catalog_.find(id);
                if(found==catalog_.end() || !std::holds_alternative<CompleteAnnotationType>(found->second))
                    return Status::InsufficientInformation;
                if(!annotation_seen_.count(id)){
                    st=budget_.charge(1,1,sizeof(EquivalenceHash));if(st!=Status::Ok)return st;
                    annotation_seen_.insert(id);
                }
                // annotation parameter의 metadata-only alias 경로도 도달성에 포함.
                const auto& declaration=std::get<CompleteAnnotationType>(found->second);
                for(const auto& parameter:declaration.parameters){
                    const auto* type=&parameter.type;
                    for(std::size_t depth=0;;++depth){
                        if(depth>=64)return Status::LimitExceeded;
                        st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
                        const auto* hash=std::get_if<CompleteHash>(&type->value);
                        if(!hash)break;
                        const auto alias=catalog_.find(hash->bytes);
                        if(alias==catalog_.end())return Status::InsufficientInformation;
                        const auto* value=std::get_if<CompleteAliasType>(&alias->second);
                        if(!value)return Status::Unsupported;
                        st=annotation_known(hash->bytes,known);if(st!=Status::Ok)return st;
                        if(known && !annotation_seen_.count(hash->bytes)){
                            st=budget_.charge(1,1,sizeof(EquivalenceHash));if(st!=Status::Ok)return st;
                            annotation_seen_.insert(hash->bytes);
                        }
                        type=&value->related_type;
                    }
                }
            }
            return Status::Ok;
        }
        Status structure_node(const CompleteStructType& input,Node& node) {
            // type-level verbatim은 wire 구조를 바꾸지 않는다. 같은 원본의
            // annotation 의미 검증을 끝낸 경우에만 projection에서 제외한다.
            if(input.detail.ann_builtin &&
                (!verified_annotation_context_ || !input.detail.ann_builtin->verbatim))return Status::Unsupported;
            auto annotations=annotation_sites(input.ann_custom);if(annotations!=Status::Ok)return annotations;
            node.kind=Kind::Structure;
            // Annex B type flags를 공통 wire extensibility로 보존한다.
            // 형식 투영 성공과 assignability 성공은 독립된 결과다.
            switch(input.flags&7u){
            case 1:node.extensibility=detail::WireAggregateExt::Final;break;
            case 2:node.extensibility=detail::WireAggregateExt::Appendable;break;
            case 4:node.extensibility=detail::WireAggregateExt::Mutable;break;
            default:return Status::Malformed;
            }
            const auto* base_kind=std::get_if<Kind>(&input.base.value);
            const bool derived=!base_kind || *base_kind!=Kind::None;
            if(derived){
                Index base=0;auto st=identifier(input.base,base);if(st!=Status::Ok)return st;
                while(nodes_[base].related){
                    st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;base=*nodes_[base].related;
                }
                const auto& parent=nodes_[base];
                if(parent.kind!=Kind::Structure || parent.extensibility!=node.extensibility)
                    return Status::Malformed;
                for(const auto& member:parent.members){
                    st=budget_.charge(1,1,sizeof(detail::WireAggregateMember));if(st!=Status::Ok)return st;
                    st=budget_.charge(member.name.size(),0,member.name.size());if(st!=Status::Ok)return st;
                    node.members.push_back(member);
                }
            }
            for(const auto& member:input.members){
                if(member.ann_builtin)return Status::Unsupported;
                annotations=annotation_sites(member.ann_custom);if(annotations!=Status::Ok)return annotations;
                const bool key_member=(member.flags&0x20u)!=0,optional=(member.flags&8u)!=0;
                const bool must_understand=(member.flags&0x10u)!=0;
                if(key_member && (optional || !must_understand || derived))return Status::Malformed;
                // 로컬 검증은 직접 선언만 검사하므로 상속된 ID/name도 대조한다.
                for(const auto& previous:node.members){
                    auto work=budget_.charge(1,0,0);if(work!=Status::Ok)return work;
                    if(previous.id==member.id)return Status::Malformed;
                    work=budget_.charge((std::min)(previous.name.size(),member.name.size()),0,0);
                    if(work!=Status::Ok)return work;
                    if(previous.name==member.name)return Status::Malformed;
                }
                // 비키 MU도 손실 없이 보존한다. 실제 비교 정책은
                // WireAssignability가 optional 및 상대 멤버 존재와 함께 판단한다.
                detail::WireCollectionFlags f;
                auto st=flags(member.flags&7u,f);if(st!=Status::Ok)return st;
                Index child=0;st=identifier(member.type,child);if(st!=Status::Ok)return st;
                if(key_member){
                    auto k=child;
                    while(nodes_[k].related){
                        st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;k=*nodes_[k].related;
                    }
                    const auto kind=nodes_[k].kind;
                    if(!detail::is_primitive(kind) && kind!=Kind::String8 && kind!=Kind::String16 &&
                       kind!=Kind::Enum && kind!=Kind::Bitmask && kind!=Kind::Structure &&
                       kind!=Kind::Union && kind!=Kind::Sequence && kind!=Kind::Array)
                        return Status::Unsupported;
                }
                st=budget_.charge(1,1,sizeof(detail::WireAggregateMember));if(st!=Status::Ok)return st;
                st=budget_.charge(member.name.size(),0,member.name.size());if(st!=Status::Ok)return st;
                node.members.push_back({member.id,child,member.name,key_member,optional,*f.external,*f.try_construct});
                node.members.back().must_understand=must_understand;
            }
            return Status::Ok;
        }

        // ordinary DTO의 signed long 라벨을 primitive domain 또는 검증된
        // enum literal membership에서 검사한다. implicit enum default는
        // 추정하지 않고 명시 case의 합만으로 default branch 도달성을 계산한다.
        Status union_node(const CompleteUnionType& input,Node& node) {
            if(input.detail.ann_builtin || input.discriminator_ann_builtin)return Status::Unsupported;
            auto annotations=annotation_sites(input.ann_custom);if(annotations!=Status::Ok)return annotations;
            annotations=annotation_sites(input.discriminator_ann_custom);if(annotations!=Status::Ok)return annotations;
            Index discriminator=0;
            auto st=identifier(input.discriminator,discriminator);if(st!=Status::Ok)return st;
            auto resolved=discriminator;
            while(nodes_[resolved].related){
                st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;resolved=*nodes_[resolved].related;
            }
            const auto kind=nodes_[resolved].kind;
            const bool enumeration=kind==Kind::Enum;
            if(!enumeration && !detail::is_primitive(kind))return Status::Unsupported;
            std::optional<detail::DiscriminatorDomain> domain;
            if(!enumeration)domain=detail::DiscriminatorDomain::primitive(kind);
            node.kind=Kind::Union;
            switch(input.flags&7u){
            case 1:node.extensibility=detail::WireAggregateExt::Final;break;
            case 2:node.extensibility=detail::WireAggregateExt::Appendable;break;
            case 4:node.extensibility=detail::WireAggregateExt::Mutable;break;
            default:return Status::Malformed;
            }
            node.discriminator=discriminator;node.discriminator_key=bool(input.discriminator_flags&0x20u);
            // Complete discriminator flags에서 확인 가능한 action만 보존한다.
            // canonical member 순서나 branch ID에서 native source allocation policy를 추정하지 않는다.
            if(input.discriminator_flags&~0x23u)return Status::Malformed;
            detail::WireCollectionFlags discriminator_flags;
            st=flags(input.discriminator_flags&3u,discriminator_flags);if(st!=Status::Ok)return st;
            if(discriminator_flags.try_construct==detail::TryConstruct::Trim)return Status::Malformed;
            node.discriminator_try_construct=discriminator_flags.try_construct;
            std::size_t total=0;
            for(const auto& member:input.members){
                annotations=annotation_sites(member.ann_custom);if(annotations!=Status::Ok)return annotations;
                if(member.ann_builtin ||
                   detail::ascii_iequals(member.name,"discriminator"))return Status::Unsupported;
                if(member.labels.size()>(std::numeric_limits<std::size_t>::max)()-total)
                    return Status::LimitExceeded;
                total+=member.labels.size();
            }
            const auto all_covered=enumeration?total==nodes_[resolved].enumerated.size():
                domain->all_values_covered(total);
            for(const auto& member:input.members){
                detail::WireCollectionFlags f;
                st=flags(member.flags&7u,f);if(st!=Status::Ok)return st;
                Index child=0;st=identifier(member.type,child);if(st!=Status::Ok)return st;
                st=budget_.charge(1,1,sizeof(detail::WireAggregateMember));if(st!=Status::Ok)return st;
                st=budget_.charge(member.name.size(),0,member.name.size());if(st!=Status::Ok)return st;
                detail::WireAggregateMember projected{member.id,child,member.name,false,false,*f.external,*f.try_construct};
                projected.default_branch=bool(member.flags&0x40u);
                projected.reachable=!member.labels.empty() || (projected.default_branch && !all_covered);
                if(member.labels.size()>(std::numeric_limits<std::size_t>::max)()/sizeof(std::uint64_t))
                    return Status::LimitExceeded;
                st=budget_.charge(member.labels.size(),member.labels.size(),member.labels.size()*sizeof(std::uint64_t));
                if(st!=Status::Ok)return st;
                projected.labels.reserve(member.labels.size());
                for(const auto label:member.labels){
                    if(enumeration){
                        // identifier(child)가 nodes_를 확장할 수 있으므로
                        // discriminator index로 다시 접근하며 포인터를 보존하지 않는다.
                        const auto& literals=nodes_[resolved].enumerated;
                        st=budget_.charge(literals.size(),0,0);if(st!=Status::Ok)return st;
                        if(std::none_of(literals.begin(),literals.end(),[&](const auto& literal){
                            return literal.value==label;
                        }))return Status::Malformed;
                        projected.labels.push_back(static_cast<std::uint64_t>(static_cast<std::int64_t>(label)));
                    }else projected.labels.push_back(domain->normalize(std::int64_t{label}));
                }
                node.members.push_back(std::move(projected));
            }
            return Status::Ok;
        }

        // 정규 wire에서 읽은 값/위치와 명시 flags만 보존한다.
        // 선언 순서, enum implicit default, extensibility는 복원하지 않는다.
        Status enumerated_entry(Node& node,std::int32_t value,std::uint16_t flags,const std::string& name) {
            auto st=budget_.charge(1,1,sizeof(detail::WireEnumeratedEntry));if(st!=Status::Ok)return st;
            st=budget_.charge(name.size(),0,name.size());if(st!=Status::Ok)return st;
            node.enumerated.push_back({value,flags,name});return Status::Ok;
        }

        Status append(Node node,Index& out) {
            if(nodes_.size()>=(std::numeric_limits<Index>::max)())return Status::LimitExceeded;
            const auto st=budget_.charge(1,1,sizeof(Node));if(st!=Status::Ok)return st;
            const auto index=static_cast<Index>(nodes_.size());
            nodes_.push_back(std::move(node));out=index;return Status::Ok;
        }
        Status dimensions(Node& node,const std::vector<std::uint32_t>& values) {
            if(values.empty() || values.size()>32)return Status::Malformed;
            const auto st=budget_.charge(values.size(),0,values.size()*sizeof(std::uint32_t));
            if(st!=Status::Ok)return st;
            node.dimensions=values;return Status::Ok;
        }
        static Status flags(std::uint16_t bits,detail::WireCollectionFlags& out) noexcept {
            if((bits&~7u) || !(bits&3u))return Status::Malformed;
            out.external=bool(bits&4u);
            out.try_construct=(bits&3u)==1?detail::TryConstruct::Discard:
                (bits&3u)==2?detail::TryConstruct::UseDefault:detail::TryConstruct::Trim;
            return Status::Ok;
        }
        Status element(Node& node,const TypeIdentifier& id,std::uint16_t bits) {
            auto st=flags(bits,node.element_flags);if(st!=Status::Ok)return st;
            Index child=0;st=identifier(id,child);if(st!=Status::Ok)return st;
            node.element=child;return Status::Ok;
        }
        Status key(Node& node,const TypeIdentifier& id,std::uint16_t bits) {
            auto st=flags(bits,node.key_flags);if(st!=Status::Ok)return st;
            Index child=0;st=identifier(id,child);if(st!=Status::Ok)return st;
            node.key=child;
            // 현재 지원되는 map key의 alias 해소 결과만 수용한다.
            for(;;){
                st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
                const auto& n=nodes_[child];
                if(!n.related){
                    switch(n.kind){
                    case Kind::Int8:case Kind::UInt8:case Kind::Int16:case Kind::UInt16:
                    case Kind::Int32:case Kind::UInt32:case Kind::Int64:case Kind::UInt64:
                    case Kind::String8:case Kind::String16:return Status::Ok;
                    default:return Status::Unsupported;
                    }
                }
                child=*n.related;
            }
        }
        Status identifier(const TypeIdentifier& id,Index& out) {
            detail::DepthGuard depth(budget_);if(depth.status()!=Status::Ok)return depth.status();
            auto st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
            Node node;
            if(const auto* kind=std::get_if<Kind>(&id.value)){
                if(!detail::is_primitive(*kind))return Status::Unsupported;
                node.kind=*kind;
            }else if(const auto* text=std::get_if<StringIdentifier>(&id.value)){
                if(text->discriminator<0x70 || text->discriminator>0x73)return Status::Malformed;
                node.kind=text->discriminator<=0x71?Kind::String8:Kind::String16;
                node.bound=text->bound;
            }else if(const auto* c=std::get_if<TypeIdentifier::PlainCollection>(&id.value)){
                const auto d=c->discriminator;
                const bool array=d==0x90 || d==0x91,map=d==0xa0 || d==0xa1;
                if(!array && !map && d!=0x80 && d!=0x81)return Status::Unsupported;
                if(c->children.size()!=(map?2u:1u) || (!array && c->bounds.size()!=1))
                    return Status::Malformed;
                node.kind=array?Kind::Array:map?Kind::Map:Kind::Sequence;
                if(array){st=dimensions(node,c->bounds);if(st!=Status::Ok)return st;}
                else node.bound=c->bounds.front();
                st=element(node,c->children.front(),c->element_flags);if(st!=Status::Ok)return st;
                if(map){st=key(node,c->children[1],c->key_flags);if(st!=Status::Ok)return st;}
            }else if(const auto* member=std::get_if<CompleteComponentMemberId>(&id.value)){
                const auto found=components_.find(member->component.bytes);
                if(found==components_.end())return Status::Unsupported;
                if(member->length!=found->second.length || member->index<1 || member->index>member->length)
                    return Status::Malformed;
                out=found->second.first+static_cast<Index>(member->index-1);
                return Status::Ok;
            }else if(const auto* hash=std::get_if<CompleteHash>(&id.value)){
                const auto existing=resolved_.find(hash->bytes);
                if(existing!=resolved_.end()){out=existing->second;return Status::Ok;}
                const auto found=catalog_.find(hash->bytes);
                if(found==catalog_.end())return Status::InsufficientInformation;
                // ordinary closure의 cycle 거부가 선행한다. 완료한 노드만 등록.
                st=budget_.charge(1,1,sizeof(EquivalenceHash)+sizeof(Index));if(st!=Status::Ok)return st;
                st=object(found->second,out);if(st!=Status::Ok)return st;
                resolved_.emplace(hash->bytes,out);return Status::Ok;
            }else return Status::Unsupported;
            return append(std::move(node),out);
        }
        const CompleteDependencies& catalog_;
        detail::OperationBudget& budget_;
        std::vector<Node> nodes_;
        std::map<EquivalenceHash,ComponentSlots> components_;
        std::map<EquivalenceHash,Index> resolved_;
        const std::vector<CompleteHash>& annotations_;
        bool verified_annotation_context_;
        std::optional<bool> ordered_annotations_;
        std::set<EquivalenceHash> annotation_seen_;
    };

    OrdinaryRemoteSchema(CompleteHash id,MinimalHash minimal_id,detail::WireSchema schema) noexcept
        :id_(id),minimal_id_(minimal_id),schema_(std::move(schema)){}
    CompleteHash id_;
    MinimalHash minimal_id_;
    detail::WireSchema schema_;
};

// lookup의 ordinary Complete 레코드를 기존 canonical decode/native import로 연결한다.
// 외부 닫힘·endpoint revision·Core commit에 대한 권한은 이 함수의 결과에 포함되지 않는다.
// 조회된 원격 증거는 실제 광고 root에 묶고, native/remote의 읽기·쓰기 역할을 분리한다.
// 공용 endpoint 표현/이름 정책을 재사용하되 Core commit 권한은 발행하지 않는다.
// Repeat a pending decision against the exact registration generation. The
// caller still owns the RTPS endpoint revision and the actual match commit.
inline detail::Status rematch_after_lookup(const detail::TypeRegistry& registry,
        detail::RegistrationToken token,bool local_reader,const detail::ReaderEndpoint& reader,
        const detail::WriterEndpoint& writer,const detail::TypeLookupStore& store,
        detail::LookupDeadline deadline,const TypeInformationAdvertisement& advertised,
        const CompleteToMinimalIds& mapping,std::size_t bytes,std::size_t steps,
        detail::OperationBudget& budget,detail::MatchDecision& out) noexcept {
    using detail::Status;
    using Verdict=detail::TypeConsistencyVerdict;
    std::optional<detail::EndpointSupportLease> pin;
    auto st=registry.pin_endpoint(token,budget,pin);if(st!=Status::Ok)return st;
    const auto& local=local_reader?reader.type:writer.type;
    const auto& remote=local_reader?writer.type:reader.type;
    if(local.state!=detail::AdvertisementState::Advertised ||
       remote.state!=detail::AdvertisementState::Advertised ||
       local.type_name!=pin->registration.name ||
       !local.verified_type.same_snapshot(pin->registration.evidence.native()))return Status::Precondition;
    detail::MatchDecision next;
    st=detail::match_endpoints_using(reader,writer,budget,next,[&](Verdict& verdict,auto encoding) noexcept {
        std::optional<OrdinaryRemoteSchema> schema;
        auto result=OrdinaryRemoteSchema::resolve_advertised(store,deadline,advertised,mapping,
            bytes,steps,budget,schema);
        if(result==Status::NotFound){verdict=Verdict::MissingEvidence;return Status::Ok;}
        if(result!=Status::Ok)return result;
        return schema->assess_paired_native(pin->registration.evidence,local_reader,reader.policy,
                                            budget,verdict,encoding);
    });
    if(st!=Status::Ok)return st;
    st=registry.pin_endpoint(token,budget,pin);if(st!=Status::Ok)return st;
    st=store.check_deadline(deadline);if(st!=Status::Ok)return st;
    out=next;return Status::Ok;
}

inline detail::Status match_native_reader_remote_writer(const detail::ReaderEndpoint& reader,
        const detail::WriterEndpoint& writer,CompleteHash advertised,const OrdinaryRemoteSchema* remote,
        detail::OperationBudget& budget,detail::MatchDecision& out) noexcept {
    if(remote && (!remote->schema() || remote->root_id().bytes!=advertised.bytes))return detail::Status::InvalidArgument;
    return detail::match_endpoints_using(reader,writer,budget,out,[&](auto& verdict,auto encoding) noexcept {
        if(!remote){verdict=detail::TypeConsistencyVerdict::MissingEvidence;return detail::Status::Ok;}
        return remote->assess_native_reader(reader.type.verified_type,reader.policy,budget,verdict,encoding);
    });
}

inline detail::Status match_remote_reader_native_writer(const detail::ReaderEndpoint& reader,
        const detail::WriterEndpoint& writer,CompleteHash advertised,const OrdinaryRemoteSchema* remote,
        detail::OperationBudget& budget,detail::MatchDecision& out) noexcept {
    if(remote && (!remote->schema() || remote->root_id().bytes!=advertised.bytes))return detail::Status::InvalidArgument;
    return detail::match_endpoints_using(reader,writer,budget,out,[&](auto& verdict,auto encoding) noexcept {
        if(!remote){verdict=detail::TypeConsistencyVerdict::MissingEvidence;return detail::Status::Ok;}
        return remote->assess_native_writer(writer.type.verified_type,reader.policy,budget,verdict,encoding);
    });
}

inline detail::Status resolve_ordinary_complete(const detail::TypeLookupStore& store,detail::LookupDeadline deadline,
        CompleteHash root,const CompleteDependencies& dependencies,detail::ArenaLimits arena,
        std::size_t suboperation_bytes,std::size_t suboperation_steps,detail::OperationBudget& budget,
        detail::TypeRef& out) noexcept {
    using detail::Status;
    if(!suboperation_bytes || !suboperation_steps) return Status::InvalidArgument;
    try {
        detail::TypeObjectReply reply;
        const auto retrieved=store.get_types_before({{TypeIdentifier{root}}},deadline,budget,reply);
        if(retrieved!=Status::Ok) return retrieved;
        if(reply.objects.size()!=1 || reply.objects.front().body.empty()) return Status::Malformed;
        // 기존 import는 별도 steps/bytes를 소비하므로 하위 작업 전체 허용량을 먼저 차감한다.
        const auto charged=budget.charge(suboperation_steps,0,suboperation_bytes);
        if(charged!=Status::Ok) return charged;
        const auto& bytes=reply.objects.front().body;
        const std::string_view body(reinterpret_cast<const char*>(bytes.data()),bytes.size());
        auto candidate=CompleteXcdr2::decode_type_ref(root,body,arena,dependencies,suboperation_bytes,suboperation_steps);
        const auto ready=store.check_deadline(deadline);
        if(ready!=Status::Ok) return ready;
        out=std::move(candidate);
        return Status::Ok;
    } catch(const std::bad_alloc&) {return Status::NoMemory;}
      catch(const std::length_error&) {return Status::LimitExceeded;}
      catch(const std::invalid_argument&) {return Status::Malformed;}
      catch(...) {return Status::Error;}
}
inline detail::Status assess_verified_scc_members(const ClosedSccPairEvidence& reader_evidence,
        const CompleteComponentMemberId& reader,const ClosedSccPairEvidence& writer_evidence,
        const CompleteComponentMemberId& writer,const detail::TypeConsistencyPolicy& policy,
        detail::OperationBudget& budget,detail::TypeConsistencyVerdict& out,
        std::optional<detail::RepresentationId> encoding) noexcept {
    using detail::Status;
    using detail::TypeConsistencyKind;
    using detail::TypeConsistencyVerdict;
    if(policy.kind!=TypeConsistencyKind::DisallowCoercion && policy.kind!=TypeConsistencyKind::AllowCoercion)
        return Status::InvalidArgument;
    if(encoding && *encoding!=detail::RepresentationId::Xcdr1 && *encoding!=detail::RepresentationId::Xcdr2)
        return Status::Unsupported;
    if(!reader_evidence.all_received() || !writer_evidence.all_received()){
        const auto st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
        out=TypeConsistencyVerdict::MissingEvidence;
        return Status::Ok;
    }
    MinimalEquivalenceResult decision;
    const auto st=reader_evidence.strongly_assignable_member(reader,writer_evidence,writer,budget,decision);
    if(st!=Status::Ok)return st;
    if(decision==MinimalEquivalenceResult::Equivalent){out=TypeConsistencyVerdict::Equivalent;return Status::Ok;}
    if(policy.kind==TypeConsistencyKind::DisallowCoercion){out=TypeConsistencyVerdict::Indeterminate;return Status::Ok;}
    detail::WireSchema r,w;
    auto result=OrdinaryRemoteSchema::project_verified_component(reader_evidence,reader.index,budget,r);
    if(result==Status::Ok)result=OrdinaryRemoteSchema::project_verified_component(writer_evidence,writer.index,budget,w);
    if(result==Status::Unsupported || result==Status::InsufficientInformation){
        out=TypeConsistencyVerdict::Indeterminate;return Status::Ok;
    }
    if(result!=Status::Ok)return result;
    return detail::assess_wire_consistency(r,w,policy,budget,out,encoding);
}

} // namespace dds::xtypes::type_object_preview
