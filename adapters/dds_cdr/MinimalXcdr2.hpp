#pragma once
#include "MinimalXcdr2Wire.hpp"
#include <dds/xtypes/detail/TypeObjectImport.hpp>

namespace dds::xtypes::type_object_preview {
// 기존 native 검증 진입점을 유지한다. 바이트 코덱은 wire leaf에 있다.
class MinimalXcdr2 final : public MinimalXcdr2Wire {
public:
    // 외부 TypeObject 의존성이 없는 resolved SCC만 대상으로 한다.
    // Complete 입력의 출처/해시는 호출자가 별도로 검증해야 한다.
    // 기존 importer의 정렬/재귀 검사 및 Minimal projection/정규 바이트를
    // 연결하며 Complete identity 또는 SCC equivalence를 승격하지 않는다.
    // 각 단계의 작업 예산은 독립 상한이며 카탈로그는 수정하지 않는다.
    static void verify_closed_component_projection(const CompleteComponentMemberId& complete_member,
            const CompleteComponents& complete_components,const MinimalComponentMemberId& minimal_member,
            const MinimalComponents& minimal_components,detail::ArenaLimits limits,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        require_valid_wire(complete_member.length>=2 && complete_member.index>=1 &&
            complete_member.index<=complete_member.length && complete_member.length==minimal_member.length &&
            complete_member.index==minimal_member.index && complete_member.component.bytes!=EquivalenceHash{} &&
            minimal_member.component.bytes!=EquivalenceHash{} && complete_components.size()==1);
        const auto complete=complete_components.find(complete_member.component.bytes);
        const auto minimal=minimal_components.find(minimal_member.component.bytes);
        require_valid_wire(complete!=complete_components.end() && minimal!=minimal_components.end() &&
            complete->second.size()==static_cast<std::size_t>(complete_member.length) &&
            minimal->second.size()==complete->second.size());
        limits.validation_steps=(std::min)(limits.validation_steps,steps);
        // Strict known order rejects ambiguous anonymous names. TypeArena also
        // checks inline cycles using the retained Complete member attributes.
        (void)detail::CompleteObjectImport::import_component(complete_member,complete_components,{},limits,
            {SccReferenceForm::Resolved,true,true});
        CompleteToMinimalIds ids;
        ids.components.emplace(complete_member.component.bytes,minimal_member.component);
        const auto projected=MinimalProjection::project_ordered_component(complete->second,ids,steps);
        verify_ordered_component(minimal_member,{},minimal_components,steps,max_bytes,true);
        // Resolved bytes include actual SCC references; do not merely compare
        // two digest prefixes or the zero-hash calculation representation.
        const auto expected=encode_component(projected,nullptr,max_bytes);
        const auto actual=encode_component(minimal->second,nullptr,max_bytes);
        require_valid_wire(expected==actual);
    }
};
} // namespace dds::xtypes::type_object_preview
