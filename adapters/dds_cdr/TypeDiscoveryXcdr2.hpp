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
        const detail::MixedLookupReply* assembled=nullptr,detail::TypeLookupStore* destination=nullptr,
        std::optional<MinimalOrdinaryWireEvidence>* minimal_out=nullptr) noexcept {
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
        auto m=MinimalXcdr2Wire::decode_ordinary_evidence(*minimal,body(reply.objects[1].body),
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
            // Only verified root and dependency pairs can populate the reverse
            // lookup. Neither reply hints nor annotation-only objects qualify.
            detail::TypeLookupStore::Mappings pairs;
            const auto pair_count=candidates.objects.size()+1;
            if(pair_count>pairs.max_size())return Status::LimitExceeded;
            st=budget.charge(pair_count,pair_count,pair_count*sizeof(detail::TypeLookupStore::Mappings::value_type));
            if(st!=Status::Ok)return st;
            pairs.emplace(complete->bytes,*minimal);
            for(const auto& mapping:candidates.objects)pairs.emplace(mapping.first,mapping.second);
            st=destination->insert_batch(sealed,budget,[](const auto& record){return &record;},&deadline,&pairs);
            if(st!=Status::Ok)return st;
        }
        static_assert(std::is_nothrow_move_assignable_v<std::optional<MinimalOrdinaryWireEvidence>>);
        if(minimal_out)*minimal_out=std::move(m);
        out=std::move(next);
        return Status::Ok;
    }catch(const std::length_error&){return Status::LimitExceeded;}
    catch(const std::bad_alloc&){return Status::LimitExceeded;}
    catch(const std::invalid_argument&){return Status::InsufficientInformation;}
    catch(...){return Status::Malformed;}
}

};

// The mapping can only be issued by verifying both complete closures. It never
// accepts the publicly constructible snapshot DTO as proof.
class VerifiedOrdinaryMapping final {
    using Status=detail::Status;
    using Budget=detail::OperationBudget;
    struct State {
        std::optional<VerifiedOrdinaryLookupSnapshot> snapshot;
        std::optional<MinimalOrdinaryWireEvidence> minimal;
        std::map<EquivalenceHash,MinimalHash> pairs;
    };
    std::shared_ptr<const State> state_;
public:
    VerifiedOrdinaryMapping() noexcept=default;
    explicit operator bool() const noexcept {return bool(state_);}
    static Status verify_complete_minimal_mapping(const detail::TypeLookupStore& store,
            detail::LookupDeadline deadline,const TypeInformationAdvertisement& advertisement,
            const CompleteToMinimalIds& candidates,std::size_t bytes,std::size_t steps,
            Budget& budget,VerifiedOrdinaryMapping& out) noexcept {
        try{
            auto st=budget.charge(1,1,sizeof(State));if(st!=Status::Ok)return st;
            auto next=std::make_shared<State>();
            st=OrdinarySnapshotVerifier::verify_ordinary_lookup_snapshot(store,deadline,advertisement,
                candidates,bytes,steps,budget,next->snapshot,{}, {},nullptr,nullptr,&next->minimal);
            if(st!=Status::Ok)return st;
            if(!next->minimal || !next->snapshot)return Status::Error;
            const auto& info=next->snapshot->information;
            if(candidates.objects.size()>=next->pairs.max_size())return Status::LimitExceeded;
            const auto count=candidates.objects.size()+1;
            st=budget.charge(count,count,count*sizeof(decltype(next->pairs)::value_type));
            if(st!=Status::Ok)return st;
            next->pairs.emplace(info.complete().id.bytes,info.minimal().id);
            for(const auto& pair:candidates.objects)
                if(!next->pairs.emplace(pair.first,pair.second).second)return Status::InvalidArgument;
            st=store.check_deadline(deadline);if(st!=Status::Ok)return st;
            out.state_=std::move(next);
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }
    Status roots(Budget& budget,CompleteHash& complete,MinimalHash& minimal) const noexcept {
        if(!state_)return Status::Precondition;
        const auto st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
        complete=state_->snapshot->information.complete().id;
        minimal=state_->snapshot->information.minimal().id;
        return Status::Ok;
    }
    Status evidence(std::shared_ptr<const CompleteOrdinaryWireEvidence>& complete,
                    std::shared_ptr<const MinimalOrdinaryWireEvidence>& minimal) const noexcept {
        if(!state_)return Status::Precondition;
        complete={state_,&state_->snapshot->complete};
        minimal={state_,&*state_->minimal};
        return Status::Ok;
    }
    Status find_minimal(const TypeIdentifier& complete,Budget& budget,TypeIdentifier& out) const noexcept {
        if(!state_)return Status::Precondition;
        const auto* id=std::get_if<CompleteHash>(&complete.value);
        if(!id)return Status::Unsupported;
        const auto st=budget.charge(detail::binary_lookup_steps(state_->pairs.size()),0,0);
        if(st!=Status::Ok)return st;
        const auto it=state_->pairs.find(id->bytes);
        if(it==state_->pairs.end())return Status::NotFound;
        out=TypeIdentifier{it->second};
        return Status::Ok;
    }
    Status describe_information(std::shared_ptr<const OrdinaryTypeInformation>& out) const noexcept {
        if(!state_)return Status::Precondition;
        out={state_,&state_->snapshot->information};
        return Status::Ok;
    }
    Status project_static_type(detail::ArenaLimits limits,std::size_t steps,Budget& budget,
                               detail::TypeRef& out) const noexcept {
        if(!state_)return Status::Precondition;
        if(!steps)return Status::InvalidArgument;
        const auto st=budget.charge(steps,0,0);if(st!=Status::Ok)return st;
        try{
            limits.validation_steps=(std::min)(limits.validation_steps,steps);
            const auto& snapshot=*state_->snapshot;
            out=detail::CompleteObjectImport::import(snapshot.complete.root(),snapshot.catalog,limits,{},
                {SccReferenceForm::Resolved,true,true,false});
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::InsufficientInformation;}
    }
    Status prepare_static_advertisement(std::size_t dependencies,std::size_t bytes,std::size_t steps,
            Budget& budget,std::vector<std::uint8_t>& out) const noexcept {
        if(!state_)return Status::Precondition;
        const auto st=budget.charge(steps,1,bytes);if(st!=Status::Ok)return st;
        try{
            auto next=TypeInformationWire::encode_partial(state_->snapshot->information,
                dependencies,dependencies,false,false,bytes,steps);
            out.swap(next);
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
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
            std::optional<detail::RepresentationId> encoding={}) const noexcept;

    // 방향성 assignability의 reader←writer 계약. native는 기존 ValueLayout
    // projection을 사용한다. 이 결과는 QoS·endpoint admission 증거가 아니다.
    Status compare_native_reader(const detail::TypeRef& reader,detail::OperationBudget& budget,
                                 detail::WireAssignment& out,
                                 std::optional<detail::RepresentationId> encoding={}) const noexcept;

    // 원격 스키마의 QoS 판정은 endpoint commit 권한을 부여하지 않는다.
    Status assess_native_reader(const detail::TypeRef& reader,const detail::TypeConsistencyPolicy& policy,
            detail::OperationBudget& budget,detail::TypeConsistencyVerdict& out,
            std::optional<detail::RepresentationId> encoding={}) const noexcept;
    Status assess_native_writer(const detail::TypeRef& writer,const detail::TypeConsistencyPolicy& policy,
            detail::OperationBudget& budget,detail::TypeConsistencyVerdict& out,
            std::optional<detail::RepresentationId> encoding={}) const noexcept;

    // 검증된 paired native 입력에만 strict MINIMAL identity 판정을 적용한다.
    Status assess_paired_native(const detail::OrdinaryRegistrationEvidence& native,bool native_is_reader,
            const detail::TypeConsistencyPolicy& policy,detail::OperationBudget& budget,
            detail::TypeConsistencyVerdict& out,std::optional<detail::RepresentationId> encoding={}) const noexcept;

    Status compare_native_writer(const detail::TypeRef& writer,detail::OperationBudget& budget,
                                 detail::WireAssignment& out,
                                 std::optional<detail::RepresentationId> encoding={}) const noexcept;

    // 검증된 단일 SCC의 무상속 구조체/시퀀스/alias와 제한 union을 투영한다.
    // 출력은 해당 Complete member의 shape이며 native TypeRef 또는 등록 권한을 주지 않는다.
    static Status project_closed_component(const detail::TypeIdentifierWithSize& complete,
            std::string_view complete_received,const detail::TypeIdentifierWithSize& minimal,
            std::string_view minimal_received,std::int32_t member_index,detail::ArenaLimits limits,
            std::size_t bytes,std::size_t steps,detail::OperationBudget& budget,detail::WireSchema& out) noexcept;

    static Status project_verified_component(const ClosedSccPairEvidence& proof,std::int32_t member_index,
            detail::OperationBudget& budget,detail::WireSchema& out) noexcept;

    // 검증된 ordinary root의 외부 SCC/ordinary 폐쇄를 같은 wire graph에 넣는다.
    // SCC의 지원 shape만 기존 슬롯에 놓고 원본 DTO를 재사용한다.
    static Status project_mixed_ordinary(const detail::MixedLookupReply& snapshot,CompleteHash complete,
            MinimalHash minimal,const CompleteToMinimalIds& mapping,detail::ArenaLimits limits,
            std::size_t bytes,std::size_t steps,detail::OperationBudget& budget,detail::WireSchema& out) noexcept;

    // SCC root, 외부 SCC 및 ordinary 객체를 같은 graph에 연결한다.
    // 선할당 slot은 무상속 구조체·시퀀스·alias·primitive discriminator union에 적용한다.
    static Status project_mixed_components(const detail::MixedLookupReply& snapshot,
            const detail::TypeIdentifierWithSize& complete,const detail::TypeIdentifierWithSize& minimal,
            std::int32_t member_index,const CompleteToMinimalIds& mapping,detail::ArenaLimits limits,
            std::size_t bytes,std::size_t steps,detail::OperationBudget& budget,detail::WireSchema& out) noexcept;

    // 혼합 snapshot의 wire-only 투영도 원본 paired 증거와 같은 deadline을 사용한다.
    static Status resolve_mixed_ordinary(const detail::TypeLookupStore& store,detail::LookupDeadline deadline,
            const detail::TypeObjectQuery& query,CompleteHash complete,MinimalHash minimal,
            const CompleteToMinimalIds& mapping,detail::ArenaLimits limits,std::size_t bytes,std::size_t steps,
            detail::OperationBudget& budget,detail::WireSchema& out) noexcept;

    static Status resolve_mixed_components(const detail::TypeLookupStore& store,detail::LookupDeadline deadline,
            const detail::TypeObjectQuery& query,const detail::TypeIdentifierWithSize& complete,
            const detail::TypeIdentifierWithSize& minimal,std::int32_t member_index,const CompleteToMinimalIds& mapping,
            detail::ArenaLimits limits,std::size_t bytes,std::size_t steps,detail::OperationBudget& budget,
            detail::WireSchema& out) noexcept;

    // 같은 시한에서 조회한 명시 closed 두 그룹의 실제 body만 구조로 투영한다.
    // 알려지지 않은 advertised extent나 외부 의존을 이 경로에서 해석하지 않는다.
    static Status resolve_closed_component(const detail::TypeLookupStore& store,detail::LookupDeadline deadline,
            const TypeInformationAdvertisement& advertisement,const CompleteComponentMemberId& member,
            detail::ArenaLimits limits,std::size_t bytes,std::size_t steps,detail::OperationBudget& budget,
            detail::WireSchema& out) noexcept;

    /** @brief paired TypeInformation의 Complete 폐쇄를 조회하고 직접 투영한다.
     * @note alias/primitive/text/collection, ordinary structure, 제한된 FINAL union 및 enum/bitmask wire 필드를 지원한다. SCC, 기타 aggregate,
     *       annotation과 미확인 의존성은 양의 증거로 발행하지 않는다.
     *       조회·정규 검증·투영·시한 재검사 모두 성공한 뒤 out을 교체한다.
     */
    // 수신 광고에서 검증된 두 도메인의 폐쇄를 거쳐 원격 wire schema로 연결한다.
    static Status resolve_advertised(const detail::TypeLookupStore& store,detail::LookupDeadline deadline,
            const TypeInformationAdvertisement& advertisement,const CompleteToMinimalIds& candidates,
            std::size_t suboperation_bytes,std::size_t suboperation_steps,detail::OperationBudget& budget,
            std::optional<OrdinaryRemoteSchema>& out) noexcept;

    // annotation-only 검증을 선택한 광고도 동일한 저장소 시한 및 실패 보존 경로를 사용한다.
    static Status resolve_advertised_with_annotations(const detail::TypeLookupStore& store,
            detail::LookupDeadline deadline,const TypeInformationAdvertisement& advertisement,
            const CompleteToMinimalIds& candidates,const std::vector<CompleteHash>& annotations,
            detail::ArenaLimits limits,std::size_t suboperation_bytes,std::size_t suboperation_steps,
            detail::OperationBudget& budget,std::optional<OrdinaryRemoteSchema>& out) noexcept;

    static Status resolve(const detail::TypeLookupStore& store,detail::LookupDeadline deadline,
            const OrdinaryTypeInformation& info,std::size_t suboperation_bytes,
            std::size_t suboperation_steps,detail::OperationBudget& budget,
            std::optional<OrdinaryRemoteSchema>& out) noexcept;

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
            std::optional<OrdinaryRemoteSchema>& out) noexcept;

    class Projection;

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
