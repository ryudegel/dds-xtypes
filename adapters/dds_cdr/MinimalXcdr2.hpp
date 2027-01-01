// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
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
    // 단일 SCC + ordinary DAG의 strict importer/Minimal projection 증거.
    // Complete group과 ordinary 해시는 상위에서 별도 검증한 뒤 호출한다.
    static void verify_component_with_ordinary_projection(
            const CompleteComponentMemberId& cm,const CompleteComponents& cc,
            const CompleteDependencies& cd,const MinimalComponentMemberId& mm,
            const MinimalComponents& mc,const MinimalDependencies& md,
            const CompleteToMinimalIds& ids,detail::ArenaLimits limits,
            std::size_t max_bytes,std::size_t steps) {
        require_valid_wire(cm.length>=2 && cm.index>=1 && cm.index<=cm.length &&
            cm.length==mm.length && cm.index==mm.index && cc.size()==1 && mc.size()==1 &&
            ids.components.size()==1 && ids.objects.size()==cd.size());
        const auto c=cc.find(cm.component.bytes);const auto m=mc.find(mm.component.bytes);
        const auto mapping=ids.components.find(cm.component.bytes);
        require_valid_wire(c!=cc.end() && m!=mc.end() && mapping!=ids.components.end() &&
            mapping->second.bytes==mm.component.bytes &&
            c->second.size()==static_cast<std::size_t>(cm.length) && m->second.size()==c->second.size());
        limits.validation_steps=(std::min)(limits.validation_steps,steps);
        (void)detail::CompleteObjectImport::import_component(cm,cc,cd,limits,{SccReferenceForm::Resolved,true,true});
        // exact ordinary closure와 Minimal group의 정규 hash를 함께 확인한다.
        verify_ordered_component_checked(mm,md,mc,steps,max_bytes,true,true);
        std::set<EquivalenceHash> covered;
        for(const auto& dependency:cd){
            debit_read(steps,1);
            const auto pair=ids.objects.find(dependency.first);
            require_valid_wire(pair!=ids.objects.end());
            const auto object=md.find(pair->second.bytes);
            require_valid_wire(object!=md.end());
            const auto projected=MinimalProjection::project(dependency.second,ids,steps);
            const auto a=encode_object(projected,md,max_bytes,steps);
            const auto b=encode_object(object->second,md,max_bytes,steps);
            debit_read(steps,a.size());debit_read(steps,b.size());
            require_valid_wire(a==b);
            covered.insert(pair->second.bytes);
        }
        require_valid_wire(covered.size()==md.size());
        const auto projected=MinimalProjection::project_ordered_component(c->second,ids,steps);
        const auto expected=encode_component_metered(projected,nullptr,max_bytes,steps);
        const auto actual=encode_component_metered(m->second,nullptr,max_bytes,steps);
        require_valid_wire(expected==actual);
    }

    // Complete root 수신 및 전체 의존 hash 검증이 끝난 카탈로그를 받는다.
    // 동일 TypeArena의 strict importer가 모든 SCC 구성/FQN 순서를 검사하고,
    // Minimal 도메인의 exact closure 및 각 resolved projection의 bytes를 대조한다.
    // 이 함수는 raw Complete bytes나 등록 권한을 독립 증명하지 않는다.
    static void verify_dependency_projection(
            const CompleteComponentMemberId& cm,const CompleteComponents& cc,
            const CompleteDependencies& cd,const MinimalComponentMemberId& mm,
            const MinimalComponents& mc,const MinimalDependencies& md,
            const CompleteToMinimalIds& ids,detail::ArenaLimits limits,
            std::size_t max_bytes,std::size_t steps) {
        require_valid_wire(cm.length>=2 && cm.index>=1 && cm.index<=cm.length &&
            cm.length==mm.length && cm.index==mm.index && ids.components.size()==cc.size() &&
            ids.objects.size()==cd.size() && cm.component.bytes!=EquivalenceHash{} &&
            mm.component.bytes!=EquivalenceHash{});
        const auto c=cc.find(cm.component.bytes);const auto m=mc.find(mm.component.bytes);
        const auto root_mapping=ids.components.find(cm.component.bytes);
        require_valid_wire(c!=cc.end() && m!=mc.end() && root_mapping!=ids.components.end() &&
            root_mapping->second.bytes==mm.component.bytes &&
            c->second.size()==static_cast<std::size_t>(cm.length) && m->second.size()==c->second.size());
        limits.validation_steps=(std::min)(limits.validation_steps,steps);
        (void)detail::CompleteObjectImport::import_component(cm,cc,cd,limits,{SccReferenceForm::Resolved,true,true});
        verify_ordered_component_checked(mm,md,mc,steps,max_bytes,true,true,true);
        verify_catalog_projection(cc,cd,mc,md,ids,max_bytes,steps);
    }

    /** @brief 검증된 ordinary root 쌍과 혼합 의존 카탈로그를 의미/투영으로 대조한다.
     * @note 두 root 및 도달 해시는 상위 수신 경계에서 먼저 검사해야 한다.
     *       원본 bytes나 등록 권한을 독립 발급하지 않는다.
     */
    static void verify_ordinary_projection(const CompleteTypeObject& complete,const MinimalTypeObject& minimal,
            const CompleteDependencies& cd,const CompleteComponents& cc,
            const MinimalDependencies& md,const MinimalComponents& mc,
            const CompleteToMinimalIds& ids,detail::ArenaLimits limits,std::size_t max_bytes,std::size_t steps) {
        require_valid_wire(ids.objects.size()==cd.size() && ids.components.size()==cc.size());
        limits.validation_steps=(std::min)(limits.validation_steps,steps);
        (void)detail::CompleteObjectImport::import(complete,cd,limits,cc,{SccReferenceForm::Resolved,true,true});
        const auto projected=MinimalProjection::project(complete,ids,steps);
        const auto expected=encode_ordinary_checked(projected,max_bytes,steps);
        const auto actual=encode_ordinary_checked(minimal,max_bytes,steps);
        debit_read(steps,chunks(expected.size()));debit_read(steps,chunks(actual.size()));
        require_valid_wire(expected==actual);
        verify_catalog_projection(cc,cd,mc,md,ids,max_bytes,steps);
    }

private:
    // 두 root 형태에서 동일한 전체 매핑과 canonical projection을 검사한다.
    static void verify_catalog_projection(const CompleteComponents& cc,const CompleteDependencies& cd,
            const MinimalComponents& mc,const MinimalDependencies& md,const CompleteToMinimalIds& ids,
            std::size_t max_bytes,std::size_t& steps) {
        std::set<EquivalenceHash> covered_objects,covered_components;
        for(const auto& dependency:cd){
            debit_read(steps,1);
            const auto mapping=ids.objects.find(dependency.first);
            require_valid_wire(mapping!=ids.objects.end());
            const auto object=md.find(mapping->second.bytes);
            require_valid_wire(object!=md.end());
            const auto projected=MinimalProjection::project(dependency.second,ids,steps);
            const auto expected=encode_ordinary_checked(projected,max_bytes,steps);
            const auto actual=encode_ordinary_checked(object->second,max_bytes,steps);
            debit_read(steps,chunks(expected.size()));debit_read(steps,chunks(actual.size()));
            require_valid_wire(expected==actual);
            covered_objects.insert(mapping->second.bytes);
        }
        for(const auto& group:cc){
            debit_read(steps,1);
            const auto mapping=ids.components.find(group.first);
            require_valid_wire(mapping!=ids.components.end());
            const auto target=mc.find(mapping->second.bytes);
            require_valid_wire(target!=mc.end() && target->second.size()==group.second.size());
            const auto projected=MinimalProjection::project_ordered_component(group.second,ids,steps);
            const auto expected=encode_component_metered(projected,nullptr,max_bytes,steps);
            const auto actual=encode_component_metered(target->second,nullptr,max_bytes,steps);
            debit_read(steps,chunks(expected.size()));debit_read(steps,chunks(actual.size()));
            require_valid_wire(expected==actual);
            covered_components.insert(mapping->second.bytes);
        }
        require_valid_wire(covered_objects.size()==md.size() && covered_components.size()==mc.size());
    }

public:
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
