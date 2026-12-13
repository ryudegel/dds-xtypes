#pragma once
#include "CompleteXcdr2.hpp"
#include <dds/xtypes/detail/TypeLookupStore.hpp>
#include <dds/xtypes/detail/TypeRegistry.hpp>

namespace dds::xtypes::type_object_preview {

// 등록 authority는 내부 discovery composition에 두고 wire/설치 preview header에 노출하지 않는다.
class OrdinaryCompleteRegistration final {
public:
    // 일반 Complete의 hash·정규 바이트·의미 import가 모두 성공해야 참가자 등록 증거를 발급한다.
    static detail::OrdinaryRegistrationEvidence registration_evidence(const CompleteHash& id,std::string_view received,
            detail::ArenaLimits limits,const CompleteDependencies& dependencies={},
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        return detail::OrdinaryRegistrationEvidence(CompleteXcdr2::decode_type_ref(id,received,limits,dependencies,max_bytes,steps),id);
    }
};

// lookup의 ordinary Complete 레코드를 기존 canonical decode/native import로 연결한다.
// 외부 닫힘·endpoint revision·Core commit에 대한 권한은 이 함수의 결과에 포함되지 않는다.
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
} // namespace dds::xtypes::type_object_preview
