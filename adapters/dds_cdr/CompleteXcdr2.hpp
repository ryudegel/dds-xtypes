#pragma once
#include <dds/xtypes/detail/TypeRegistry.hpp>
#include "CompleteXcdr2Wire.hpp"
#include "MinimalXcdr2.hpp"

namespace dds::xtypes::type_object_preview {
// 기존 native 발행 진입점. 정규 wire 본문과 hash를 검증한 뒤 import한다.
class CompleteXcdr2 final : public CompleteXcdr2Wire {
public:
    // Hash closure를 확인한 뒤 기존 TypeArena importer로 root 의미를 검증한다.
    // 전체 supplied ordinary 카탈로그의 wire/hash는 검사하지만, root에서
    // 도달하지 않는 객체의 semantic import까지 보증하는 계약은 아니다.
    static std::vector<std::uint8_t> encode_object(const CompleteTypeObject& object,
            detail::ArenaLimits limits,const CompleteDependencies& dependencies={},
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        auto bytes=encode_body(object,max_bytes,steps);
        max_bytes-=bytes.size();
        verify_dependencies(dependencies,max_bytes,steps);
        validate_semantics(object,dependencies,limits,steps);
        return bytes;
    }

    static CompleteTypeObject decode_object(const CompleteHash& id,std::string_view received,
            detail::ArenaLimits limits,const CompleteDependencies& dependencies={},
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        return decode_verified(id,received,limits,dependencies,max_bytes,steps).first;
    }

    // 검증과 의미 import를 한 번만 수행한다. 공개 바인딩은 동일한 불변
    // TypeRef를 공유하고, 검증되지 않은 decoded DTO를 다시 import하지 않는다.
    static detail::TypeRef decode_type_ref(const CompleteHash& id,std::string_view received,
            detail::ArenaLimits limits,const CompleteDependencies& dependencies={},
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        return decode_verified(id,received,limits,dependencies,max_bytes,steps).second;
    }

    // 일반 Complete의 hash·정규 바이트·의미 import가 모두 성공해야 참가자 등록 증거를 발급한다.
    static detail::OrdinaryRegistrationEvidence registration_evidence(const CompleteHash& id,std::string_view received,
            detail::ArenaLimits limits,const CompleteDependencies& dependencies={},
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        return detail::OrdinaryRegistrationEvidence(decode_type_ref(id,received,limits,dependencies,max_bytes,steps),id);
    }

    // Opt-in native entry for ordinary named collections. The default
    // preview and all wire-only entry points keep their existing policy.
    static detail::TypeRef decode_type_ref_with_named_collections(const CompleteHash& id,std::string_view received,
            detail::ArenaLimits limits,const CompleteDependencies& dependencies={},
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        return decode_verified(id,received,limits,dependencies,max_bytes,steps,true).second;
    }

    // 원본 선언 증거를 가진 DTO를 호출자가 제공하는 경우에만 해당 정보까지
    // import한다. 바이트/hash는 증거의 wire 필드와 대조하지만 wire에 없는
    // projection 정보의 진위를 인증하지 않는다. 전달된 steps에서 해시,
    // 정규 대조 및 의존성 검증 비용을 차감하고 나머지로 native import를 제한한다.
    static detail::TypeRef verify_projected_type_ref(const CompleteHash& id,std::string_view received,
            const CompleteTypeObject& witnessed,detail::ArenaLimits limits,
            const CompleteDependencies& dependencies={},std::size_t max_bytes=64u*1024u*1024u,
            std::size_t steps=1000000) {
        if (received.size()>max_bytes) throw std::length_error("Complete XCDR2 received byte limit");
        verify_hash(id.bytes,received,steps);
        const auto canonical=encode_body(witnessed,max_bytes,steps);
        verify_canonical(canonical,received,steps);
        max_bytes-=canonical.size();
        verify_dependencies(dependencies,max_bytes,steps);
        return validate_semantics(witnessed,dependencies,limits,steps);
    }

private:
    static std::pair<CompleteTypeObject,detail::TypeRef> decode_verified(const CompleteHash& id,
            std::string_view received,detail::ArenaLimits limits,const CompleteDependencies& dependencies,
            std::size_t max_bytes,std::size_t steps,bool accept_named_collections=false) {
        auto object=decode_canonical(id,received,max_bytes,steps);
        verify_dependencies(dependencies,max_bytes,steps);
        auto ref=validate_semantics(object,dependencies,limits,steps,accept_named_collections);
        return {std::move(object),std::move(ref)};
    }

    static detail::TypeRef validate_semantics(const CompleteTypeObject& object,const CompleteDependencies& dependencies,
            detail::ArenaLimits limits,std::size_t steps,bool accept_named_collections=false) {
        limits.validation_steps=(std::min)(limits.validation_steps,steps);
        return detail::CompleteObjectImport::import(object,dependencies,limits,{},
            {SccReferenceForm::Resolved,true,true,accept_named_collections});
    }
};
} // namespace dds::xtypes::type_object_preview
