#pragma once

#include "MinimalXcdr2Wire.hpp"
#include <dds/xtypes/detail/CompleteAggregateValidation.hpp>
#include <map>
#include <optional>
#include <utility>
#include <vector>

namespace dds::xtypes::type_object_preview {

// Annex B Complete 도메인의 정규 XCDR2 LE 본문. 현재 ordinary alias,
// struct, union, collection 및 enumerated/bitset/annotation 선언의
// 지원되는 builtin/custom 적용 주석을 포함한다. SCC identifier는 읽고
// 쓸 수 있지만 SCC TypeObject 그룹의 검증은 별도 계약이다.
// 동일한 Core 및 기존 identifier/framing 경로를 사용한다.
class CompleteXcdr2Wire {
    using Kind=detail::Kind;
    using Wire=MinimalXcdr2Wire;
public:
    static std::vector<std::uint8_t> encode_identifier(const TypeIdentifier& id,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        return encode_identifier(id,TypeIdentifierEdition::PdfAnnexB13,max_bytes,steps);
    }

    static std::vector<std::uint8_t> encode_identifier(const TypeIdentifier& id,TypeIdentifierEdition edition,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        require(Wire::valid_identifier_edition(edition));
        Wire::validate_identifier_shape(id,steps,0,true,false,true,edition);
        Wire writer(max_bytes);
        writer.identifier(id,true);
        return writer.output();
    }

    static TypeIdentifier decode_identifier(std::string_view received,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        return decode_identifier(received,TypeIdentifierEdition::PdfAnnexB13,max_bytes,steps);
    }

    static TypeIdentifier decode_identifier(std::string_view received,TypeIdentifierEdition edition,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        require(Wire::valid_identifier_edition(edition));
        Wire reader(max_bytes);
        borrow(reader,received,max_bytes);
        auto id=reader.read_identifier(0,steps,false,true,edition).id;
        require(reader.buffer_.remaining()==0);
        Wire writer(max_bytes);
        writer.identifier(id,true);
        require(Wire::matches_received(writer.output(),received));
        return id;
    }

    static DecodedTypeIdentifierPrefix decode_identifier_prefix(std::string_view received,std::size_t extent,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        const auto prefix=type_identifier_prefix(received,extent);
        return {decode_identifier(prefix,max_bytes,steps),extent};
    }

    // Wire에 없는 선언 정보는 추정하지 않는다. 아래 두 함수는 정규
    // XCDR2 및 root hash만 확인하며, 의존성/TypeArena 의미 검증은 보증하지 않는다.
    // 수신 검증의 steps는 해시, 읽기, 정규 재인코딩, exact 비교에 공용이다.
    static std::vector<std::uint8_t> encode_wire_object(const CompleteTypeObject& object,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        return encode_body(object,max_bytes,steps);
    }
    // Complete root hash는 검증된 로컬 DTO의 canonical 본문에만 적용한다.
    static CompleteHash canonical_hash(const CompleteTypeObject& object,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        detail::CompleteAggregateValidation::validate(object,detail::MemberIdRange::StrictV13,steps);
        const auto bytes=encode_body(object,max_bytes,steps);
        return {hash_body(range(bytes),steps)};
    }

    // 외부 참조를 아직 해소하지 않은 ordinary 본문을 읽는다. 해시 증거는 발행하지 않는다.
    static CompleteTypeObject decode_object_candidate(std::string_view received,
            std::size_t max_bytes,std::size_t& steps) {
        Wire reader(max_bytes);
        borrow(reader,received,max_bytes);
        auto object=read_body(reader,steps);
        require(reader.buffer_.remaining()==0);
        return object;
    }

    static CompleteTypeObject decode_wire_object(const CompleteHash& id,std::string_view received,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        return decode_canonical(id,received,max_bytes,steps);
    }

    // 도달 가능한 의존성에도 root 이후 남은 작업량과 정규 본문 바이트 한도를
    // 전달한다. root와 각 의존성의 DTO 로컬 의미 검사까지 끝나야 증거를
    // 발행한다. 상속 및 해소된 discriminator 도메인 검증은 native 경로다.
    static CompleteOrdinaryWireEvidence decode_ordinary_evidence(const CompleteHash& id,
            std::string_view received,const CompleteDependencies& dependencies={},
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        std::vector<EquivalenceHash> references;
        std::vector<std::uint8_t> canonical;
        auto object=decode_canonical(id,received,max_bytes,steps,&references,&dependencies,&canonical);
        detail::CompleteAggregateValidation::validate(object,detail::MemberIdRange::StrictV13,steps);
        VisitStates states{{id.bytes,std::nullopt}};
        for (const auto& child:references)
            verify_ordinary(child,dependencies,states,max_bytes,steps,1);
        std::vector<CompleteOrdinaryWireEvidence::Dependency> reachable;
        reachable.reserve(states.size()-1);
        for (const auto& entry:states)
            if (entry.first!=id.bytes) reachable.push_back({CompleteHash{entry.first},entry.second.value()});
        return CompleteOrdinaryWireEvidence(id,std::move(canonical),std::move(object),std::move(reachable));
    }

    // §7.3.4.9.2: TypeObjectSeq의 내부 group hash를 0으로 치환한
    // 정규 XCDR2 본문. 이 함수는 해시 계산용이며 자체로 증거를 발급하지 않는다.
    static std::vector<std::uint8_t> encode_closed_component_for_hash(
            const CompleteComponentMemberId& group,const std::vector<CompleteTypeObject>& objects,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        return encode_closed_group(group,objects,true,max_bytes,steps);
    }

    // 실제 전송 후보는 모든 내부 참조가 resolved 상태인 group 본문이다.
    static std::vector<std::uint8_t> encode_closed_component(
            const CompleteComponentMemberId& group,const std::vector<CompleteTypeObject>& objects,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        return encode_closed_group(group,objects,false,max_bytes,steps);
    }

    // 혼합 조회에서 받은 본문을 아직 검증되지 않은 DTO 카탈로그 후보로 해석한다.
    // group hash와 도달 폐쇄 검증은 별도로 수행하며 이 결과는 증거가 아니다.
    static std::vector<CompleteTypeObject> decode_component_candidate(
            const CompleteComponentMemberId& group,std::string_view received,
            std::size_t max_bytes,std::size_t& steps) {
        require_group(group);
        Wire reader(max_bytes);borrow(reader,received,max_bytes);
        std::vector<CompleteTypeObject> objects;
        reader.read_frame([&] {
            const auto count=reader.read_sequence_count(steps);
            require(count==static_cast<std::uint32_t>(group.length));
            objects.reserve(count);
            for(std::uint32_t i=0;i<count;++i)objects.push_back(read_body(reader,steps));
        });
        require(reader.buffer_.remaining()==0);
        return objects;
    }

    // 수신 전체 group의 canonical bytes와 zero-local-hash digest를 검증한다.
    // 닫힌 단일 SCC만 수용하며, 실제 강연결성/FQN 순서/타입 의미는
    // 상위 closed pair verifier가 기존 importer에서 검사한다.
    static std::vector<CompleteTypeObject> decode_closed_component(
            const CompleteComponentMemberId& group,std::string_view received,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        return decode_group(group,received,max_bytes,steps,nullptr);
    }

    // 단일 SCC에서 도달하는 외부 ordinary 의존성을 허용한다.
    // 다른 SCC 그룹의 참조는 아직 지원하지 않는다.
    static std::vector<std::uint8_t> encode_component_with_ordinary(
            const CompleteComponentMemberId& group,const std::vector<CompleteTypeObject>& objects,
            const CompleteDependencies& dependencies,bool for_hash,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        return encode_closed_group(group,objects,for_hash,max_bytes,steps,&dependencies);
    }

    // 그룹 digest/정규 본문과 외부 ordinary의 정확한 도달 폐쇄를 확인한다.
    // DTO 결과는 native semantic 또는 Complete/Minimal pair 증거가 아니다.
    static std::vector<CompleteTypeObject> decode_component_with_ordinary(
            const CompleteComponentMemberId& group,std::string_view received,
            const CompleteDependencies& dependencies,std::size_t max_bytes=64u*1024u*1024u,
            std::size_t steps=1000000) {
        return decode_group(group,received,max_bytes,steps,&dependencies);
    }

    // 외부 Complete SCC의 DTO 카탈로그를 사용하는 정규 그룹 인코딩 후보.
    // root는 카탈로그에서 제외한다. 이 함수 자체는 외부 hash를 증명하지 않는다.
    // ordinary hash와 혼합된 폐쇄는 별도 구현 범위다.
    static std::vector<std::uint8_t> encode_component_with_components(
            const CompleteComponentMemberId& group,const std::vector<CompleteTypeObject>& objects,
            const CompleteComponents& external,bool for_hash,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        require(external.find(group.component.bytes)==external.end());
        return encode_closed_group(group,objects,for_hash,max_bytes,steps,nullptr,nullptr,&external);
    }

    // 수신 root의 정규 본문과 도달 외부 SCC 각각의 zero-local-hash를 확인한다.
    // 외부 DTO의 원본 수신 바이트, 실제 SCC 구성/FQN 순서, Minimal pair는
    // 증명하지 않는다. 실패는 기존 invalid_argument/length_error 경계를 따른다.
    static std::vector<CompleteTypeObject> decode_component_with_components(
            const CompleteComponentMemberId& group,std::string_view received,
            const CompleteComponents& external,std::size_t max_bytes=64u*1024u*1024u,
            std::size_t steps=1000000) {
        require(external.find(group.component.bytes)==external.end());
        return decode_group(group,received,max_bytes,steps,nullptr,&external);
    }

    // Ordinary/SCC 혼합 카탈로그의 정규 본문 후보. root 그룹은 외부
    // 카탈로그에 포함하지 않는다. 인코딩 자체는 의존 hash 증거가 아니다.
    static std::vector<std::uint8_t> encode_component_with_dependencies(
            const CompleteComponentMemberId& group,const std::vector<CompleteTypeObject>& objects,
            const CompleteDependencies& ordinary,const CompleteComponents& external,bool for_hash,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        require(external.find(group.component.bytes)==external.end());
        return encode_closed_group(group,objects,for_hash,max_bytes,steps,&ordinary,nullptr,&external);
    }

    // 두 종류의 참조가 섞인 root SCC의 도달 폐쇄를 검증한다.
    // 원본 root bytes 및 재구성된 의존 hash만 증명하며 의미/등록 권한은 별도다.
    static std::vector<CompleteTypeObject> decode_component_with_dependencies(
            const CompleteComponentMemberId& group,std::string_view received,
            const CompleteDependencies& ordinary,const CompleteComponents& external,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        require(external.find(group.component.bytes)==external.end());
        return decode_group(group,received,max_bytes,steps,&ordinary,&external);
    }

    // SCC member를 참조하는 ordinary DTO의 본문 후보. 기존 ordinary API의
    // SCC 거부 계약은 유지하며 명시적 카탈로그에서만 이 경로를 사용한다.
    static std::vector<std::uint8_t> encode_object_with_components(const CompleteTypeObject& object,
            const CompleteDependencies& ordinary,const CompleteComponents& external,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        detail::CompleteAggregateValidation::validate(object,detail::MemberIdRange::StrictV13,steps);
        return encode_body(object,max_bytes,steps,nullptr,&ordinary,&external);
    }

    /** @brief SCC 참조가 포함된 ordinary root의 원본 본문 및 도달 폐쇄를 검증한다.
     * @param ordinary root를 제외한 ordinary DTO 카탈로그
     * @param external 도달 SCC의 resolved DTO 카탈로그
     * @return 검증된 root DTO; 외부 원본 bytes 및 의미 검증 권한은 포함하지 않는다.
     * @note 누락/과잉/순환/해시 오류는 invalid_argument, 한도는 length_error.
     */
    static CompleteTypeObject decode_object_with_components(const CompleteHash& id,
            std::string_view received,const CompleteDependencies& ordinary,const CompleteComponents& external,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        require(ordinary.find(id.bytes)==ordinary.end());
        Wire reader(max_bytes);borrow(reader,received,max_bytes);
        verify_hash(id.bytes,received,steps);
        auto object=read_body(reader,steps);
        require(reader.buffer_.remaining()==0);
        detail::CompleteAggregateValidation::validate(object,detail::MemberIdRange::StrictV13,steps);
        std::vector<EquivalenceHash> references;
        std::vector<CompleteComponentMemberId> component_references;
        {
            const auto canonical=encode_body(object,max_bytes,steps,&references,&ordinary,
                &external,&component_references);
            verify_canonical(canonical,received,steps);
        }
        max_bytes-=received.size();
        VisitStates ordinary_states{{id.bytes,std::nullopt}},component_states;
        for(const auto& child:references)
            verify_ordinary(child,ordinary,ordinary_states,max_bytes,steps,1,&external,&component_states);
        for(const auto& child:component_references)
            verify_external_component(child,external,component_states,max_bytes,steps,1,&ordinary,&ordinary_states);
        require(ordinary_states.size()-1==ordinary.size() && component_states.size()==external.size());
        return object;
    }

    /** @brief 이미 hash/폐쇄 검증을 마친 카탈로그의 실제 수신 본문을 대조한다.
     * @note 문자열 뷰는 호출 중에만 차용한다. group의 resolved sequence 크기는
     *       TypeInformation에 광고된 개별 TypeObject 크기라고 간주하지 않는다.
     *       이 함수 단독으로 hash/등록 증거를 발급하지 않는다.
     */
    static void match_catalog_received(const CompleteDependencies& ordinary,const CompleteComponents& components,
            const std::map<EquivalenceHash,std::string_view>& ordinary_received,
            const std::map<EquivalenceHash,std::string_view>& component_received,
            std::size_t bytes,std::size_t steps) {
        require(ordinary.size()==ordinary_received.size() && components.size()==component_received.size());
        for(const auto& entry:ordinary){
            debit(steps);
            const auto found=ordinary_received.find(entry.first);
            require(found!=ordinary_received.end());
            const auto canonical=encode_body(entry.second,bytes,steps,nullptr,&ordinary,&components);
            verify_canonical(canonical,found->second,steps);
            bytes-=canonical.size();
        }
        for(const auto& entry:components){
            debit(steps);
            const auto found=component_received.find(entry.first);
            require(found!=component_received.end() && entry.second.size()<=static_cast<std::size_t>((std::numeric_limits<std::int32_t>::max)()));
            const CompleteComponentMemberId group{{entry.first},static_cast<std::int32_t>(entry.second.size()),0};
            const auto canonical=encode_closed_group(group,entry.second,false,bytes,steps,&ordinary,nullptr,&components);
            verify_canonical(canonical,found->second,steps);
            bytes-=canonical.size();
        }
    }

private:
    static std::vector<CompleteTypeObject> decode_group(
            const CompleteComponentMemberId& group,std::string_view received,
            std::size_t max_bytes,std::size_t steps,const CompleteDependencies* dependencies,
            const CompleteComponents* external=nullptr) {
        auto objects=decode_component_candidate(group,received,max_bytes,steps);
        std::vector<EquivalenceHash> references;
        std::vector<CompleteComponentMemberId> component_references;
        {
            const auto canonical=encode_closed_group(group,objects,false,max_bytes,steps,dependencies,&references,
                external,external?&component_references:nullptr);
            verify_canonical(canonical,received,steps);
        }
        {
            const auto normalized=encode_closed_group(group,objects,true,max_bytes,steps,dependencies,nullptr,external);
            verify_hash(group.component.bytes,range(normalized),steps);
        }
        if(dependencies || external){
            // 혼합 그래프에서도 root extent는 한 번만 차감한다.
            // ordinary/group 방문 장부를 분리하되 작업량과 바이트는 공유한다.
            max_bytes-=received.size();
            VisitStates ordinary_states,component_states;
            if(dependencies)
                for(const auto& id:references)
                    verify_ordinary(id,*dependencies,ordinary_states,max_bytes,steps,1,external,&component_states);
            if(external)
                for(const auto& child:component_references)
                    verify_external_component(child,*external,component_states,max_bytes,steps,1,dependencies,&ordinary_states);
            require(!dependencies || ordinary_states.size()==dependencies->size());
            require(!external || component_states.size()==external->size());
        }
        return objects;
    }

    static void require_group(const CompleteComponentMemberId& group) {
        require(group.index==0 && group.length>=2 && group.component.bytes!=EquivalenceHash{});
    }
    static std::vector<std::uint8_t> encode_closed_group(const CompleteComponentMemberId& group,
            const std::vector<CompleteTypeObject>& objects,bool zero_hash,
            std::size_t max_bytes,std::size_t& steps,
            const CompleteDependencies* dependencies=nullptr,
            std::vector<EquivalenceHash>* references=nullptr,
            const CompleteComponents* external=nullptr,
            std::vector<CompleteComponentMemberId>* component_references=nullptr) {
        require_group(group);
        require(objects.size()==static_cast<std::size_t>(group.length));
        debit(steps,objects.size());
        Wire writer(max_bytes,zero_hash?&group.component.bytes:nullptr);
        writer.complete_closed_group_=&group;
        writer.complete_annotation_dependencies_=dependencies;
        writer.complete_references_=references;
        writer.complete_external_components_=external;
        writer.complete_component_references_=component_references;
        writer.delimited([&] {
            writer.count(objects.size());
            for(const auto& object:objects){
                detail::CompleteAggregateValidation::validate(object,detail::MemberIdRange::StrictV13,steps);
                write_type_object(writer,object,steps);
            }
        });
        return writer.output();
    }

    // Missing extent denotes a hash currently active on the recursion path.
    using VisitStates=std::map<EquivalenceHash,std::optional<std::size_t>>;

    // 서로 다른 SCC 사이의 참조는 DAG여야 한다. active/done 장부로
    // 순환을 거부하고 공유 의존성의 hash/extent를 중복 계산하지 않는다.
    static void verify_external_component(const CompleteComponentMemberId& member,
            const CompleteComponents& external,VisitStates& states,
            std::size_t& bytes,std::size_t& steps,std::size_t depth,
            const CompleteDependencies* ordinary=nullptr,VisitStates* ordinary_states=nullptr) {
        if(depth>64)throw std::length_error("Complete SCC dependency depth");
        debit(steps);
        const auto entry=external.find(member.component.bytes);
        require(entry!=external.end() && member.length>=2 && member.index>=1 &&
            member.index<=member.length && entry->second.size()==static_cast<std::size_t>(member.length));
        const auto known=states.find(member.component.bytes);
        if(known!=states.end()){
            require(known->second.has_value());
            return;
        }
        const auto visited=states.emplace(member.component.bytes,std::nullopt).first;
        const CompleteComponentMemberId group{member.component,member.length,0};
        std::vector<CompleteComponentMemberId> children;
        std::vector<EquivalenceHash> ordinary_children;
        std::size_t extent;
        {
            const auto resolved=encode_closed_group(group,entry->second,false,bytes,steps,
                ordinary,ordinary?&ordinary_children:nullptr,&external,&children);
            extent=resolved.size();
        }
        {
            const auto normalized=encode_closed_group(group,entry->second,true,bytes,steps,
                ordinary,nullptr,&external);
            verify_hash(group.component.bytes,range(normalized),steps);
        }
        bytes-=extent;
        if(ordinary){
            require(ordinary_states!=nullptr);
            for(const auto& child:ordinary_children)
                verify_ordinary(child,*ordinary,*ordinary_states,bytes,steps,depth+1,&external,&states);
        }
        for(const auto& child:children)
            verify_external_component(child,external,states,bytes,steps,depth+1,ordinary,ordinary_states);
        visited->second=extent;
    }

    static void verify_ordinary(const EquivalenceHash& hash,const CompleteDependencies& dependencies,
            VisitStates& states,std::size_t& bytes,std::size_t& steps,std::size_t depth,
            const CompleteComponents* external=nullptr,VisitStates* component_states=nullptr) {
        if (depth>64) throw std::length_error("Complete ordinary closure depth");
        debit(steps);
        const auto known=states.find(hash);
        if (known!=states.end()) {
            if (!known->second)
                throw std::invalid_argument("recursive direct Complete hash");
            return;
        }
        const auto entry=dependencies.find(hash);
        if (entry==dependencies.end()) throw std::invalid_argument("missing Complete wire dependency");
        detail::CompleteAggregateValidation::validate(entry->second,detail::MemberIdRange::StrictV13,steps);
        const auto visited=states.emplace(hash,std::nullopt).first;
        std::vector<EquivalenceHash> references;
        std::vector<CompleteComponentMemberId> component_references;
        std::size_t extent;
        {
            const auto encoded=encode_body(entry->second,bytes,steps,&references,&dependencies,
                external,external?&component_references:nullptr);
            verify_hash(hash,range(encoded),steps);
            extent=encoded.size();
            bytes-=extent;
        }
        for (const auto& child:references)
            verify_ordinary(child,dependencies,states,bytes,steps,depth+1,external,component_states);
        if(external){
            require(component_states!=nullptr);
            for(const auto& child:component_references)
                verify_external_component(child,*external,*component_states,bytes,steps,depth+1,&dependencies,&states);
        }
        visited->second=extent;
    }

    friend class CompleteXcdr2;
    static CompleteTypeObject decode_canonical(const CompleteHash& id,std::string_view received,
            std::size_t& max_bytes,std::size_t& steps,std::vector<EquivalenceHash>* references=nullptr,
            const CompleteDependencies* annotation_dependencies=nullptr,
            std::vector<std::uint8_t>* retained_bytes=nullptr) {
        if(received.size()>max_bytes)throw std::length_error("Complete TypeObject received byte limit");
        verify_hash(id.bytes,received,steps);
        // 읽기와 정규 판정에 동일 잔여 작업량을 사용한다.
        auto object=decode_object_candidate(received,max_bytes,steps);
        auto canonical=encode_body(object,max_bytes,steps,references,annotation_dependencies);
        verify_canonical(canonical,received,steps);
        max_bytes-=canonical.size();
        if(retained_bytes) *retained_bytes=std::move(canonical);
        return object;
    }
    static void require(bool valid) {
        if (!valid) throw std::invalid_argument("invalid or unsupported Complete XCDR2 wire data");
    }
    static void debit(std::size_t& steps,std::size_t count=1) {
        if (steps<count) throw std::length_error("Complete XCDR2 work limit");
        steps-=count;
    }
    static void borrow(Wire& reader,std::string_view received,std::size_t max_bytes) {
        if (received.size()>max_bytes) throw std::length_error("Complete XCDR2 received byte limit");
        require(reader.buffer_.borrow_input(reinterpret_cast<const std::uint8_t*>(received.data()),received.size()));
    }
    static std::string_view range(const std::vector<std::uint8_t>& bytes) {
        return {reinterpret_cast<const char*>(bytes.data()),bytes.size()};
    }
    // 기존 EquivalenceHash가 처리할 MD5 블록 수를 padding까지 먼저 차감한다.
    static EquivalenceHash hash_body(std::string_view bytes,std::size_t& steps) {
        constexpr std::size_t block_bytes=64;
        const auto blocks=bytes.size()/block_bytes+(bytes.size()%block_bytes<56?1u:2u);
        debit(steps,blocks);
        return equivalence_hash_bytes(bytes);
    }
    static void verify_hash(const EquivalenceHash& id,std::string_view bytes,std::size_t& steps) {
        require(hash_body(bytes,steps)==id);
    }
    // 같은 길이의 canonical 후보를 최대 64바이트당 한 단계로 예약한 뒤 대조한다.
    // 나누기를 먼저 수행해 최대 길이에서도 올림 연산이 overflow하지 않는다.
    static void verify_canonical(const std::vector<std::uint8_t>& canonical,
            std::string_view received,std::size_t& steps) {
        require(canonical.size()==received.size());
        constexpr std::size_t chunk_bytes=64;
        debit(steps,received.size()/chunk_bytes+(received.size()%chunk_bytes!=0));
        require(Wire::matches_received(canonical,received));
    }
    // 기존 native 진입이 제공한 카탈로그를 검사할 때도 root의 잔여값을 공유한다.
    static void verify_dependencies(const CompleteDependencies& dependencies,std::size_t& bytes,std::size_t& steps) {
        for (const auto& entry:dependencies) {
            const auto encoded=encode_body(entry.second,bytes,steps);
            verify_hash(entry.first,range(encoded),steps);
            bytes-=encoded.size();
        }
    }
    // 쓰기 전에 variant shape와 작업/깊이 상한을 확인한다. 반환값은
    // Fully-descriptive와 Complete hash-dependent의 구분에 사용한다.
    static bool validate_identifier(const TypeIdentifier& id,std::size_t& steps,std::size_t depth,
            bool allow_none,bool allow_scc) {
        return Wire::validate_identifier_shape(id,steps,depth,true,allow_none,allow_scc);
    }
    // 기본 경로는 같은 SCC의 실제 member만 허용한다. 명시적 카탈로그를
    // 제공한 경우에만 외부 참조를 허용하며 모든 도달 그룹의 검증은 상위에서 수행한다.
    static void validate_closed_reference(const TypeIdentifier& id,const CompleteComponentMemberId* group,
            std::size_t& steps,const CompleteDependencies* dependencies,
            const CompleteComponents* external,std::vector<CompleteComponentMemberId>* references,
            std::size_t depth=0) {
        if(depth>64)throw std::length_error("Complete SCC reference depth");
        debit(steps);
        if(const auto* ordinary=std::get_if<CompleteHash>(&id.value))
            require(dependencies && dependencies->find(ordinary->bytes)!=dependencies->end());
        if(const auto* member=std::get_if<CompleteComponentMemberId>(&id.value)){
            if(group && member->component.bytes==group->component.bytes)require(member->length==group->length);
            else {
                require(external!=nullptr);
                const auto target=external->find(member->component.bytes);
                require(target!=external->end() && target->second.size()==static_cast<std::size_t>(member->length));
                if(references)references->push_back(*member);
            }
        }
        if(const auto* collection=std::get_if<TypeIdentifier::PlainCollection>(&id.value))
            for(const auto& child:collection->children)
                validate_closed_reference(child,group,steps,dependencies,external,references,depth+1);
    }
    static void identifier(Wire& writer,const TypeIdentifier& id,std::size_t& steps,bool allow_none=false) {
        validate_identifier(id,steps,0,allow_none,writer.complete_closed_group_!=nullptr || writer.complete_external_components_!=nullptr);
        if(writer.complete_closed_group_ || writer.complete_external_components_)
            validate_closed_reference(id,writer.complete_closed_group_,steps,
            writer.complete_annotation_dependencies_,writer.complete_external_components_,writer.complete_component_references_);
        writer.identifier(id,true);
    }
    // Annex B optional fields in FINAL/APPENDABLE XCDR2 use a Boolean presence byte.
    static void presence(Wire& w,bool present) {w.scalar(static_cast<std::uint8_t>(present));}
    static bool present(Wire& r) {
        const auto value=r.read_scalar<std::uint8_t>();require(value<=1);return value!=0;
    }
    static void text(Wire& w,const std::string& value,std::size_t bound,std::size_t& steps) {
        debit(steps,value.size());
        Wire::require_room(cdr::ValueCodec::write_string(w.buffer_,value,bound));
    }
    static std::string read_text(Wire& r,std::size_t bound,std::size_t& steps) {
        std::string value;
        require(cdr::ValueCodec::read_string(r.buffer_,value,(std::min)(bound,steps)));
        debit(steps,value.size());return value;
    }
    static constexpr std::size_t unbounded_text=(std::numeric_limits<std::uint32_t>::max)()-1u;
    static void name(Wire& writer,const std::string& value) {
        require(detail::valid_complete_name(value));
        Wire::require_room(cdr::ValueCodec::write_string(writer.buffer_,value,256));
    }
    static std::string read_name(Wire& reader) {
        std::string value;
        require(cdr::ValueCodec::read_string(reader.buffer_,value,256) && detail::valid_complete_name(value));
        return value;
    }
    static BuiltinNumericValue read_value(Wire& r,std::size_t& steps) {
        const auto kind=static_cast<Kind>(r.read_scalar<std::uint8_t>());
        require(kind!=Kind::Int8 && kind!=Kind::UInt8);
        auto value=r.read_annotation_value(kind);
        detail::AnnotationScalarConstant::charge_value(value,steps);
        return {kind,std::move(value)};
    }
    static void builtin(Wire& w,const std::optional<AppliedBuiltinTypeAnnotations>& value,std::size_t& steps) {
        presence(w,bool(value));if (!value) return;
        debit(steps);
        w.delimited([&] {
            presence(w,bool(value->verbatim));
            if (value->verbatim) {
                text(w,value->verbatim->placement,32,steps);
                text(w,value->verbatim->language,32,steps);
                text(w,value->verbatim->text,unbounded_text,steps);
            }
        });
    }
    static void builtin(Wire& w,const std::optional<AppliedBuiltinMemberAnnotations>& value,std::size_t& steps) {
        presence(w,bool(value));if (!value) return;
        debit(steps);
        w.delimited([&] {
            presence(w,bool(value->unit));if (value->unit) text(w,*value->unit,unbounded_text,steps);
            for (const auto* bound:{&value->min,&value->max}) {
                presence(w,bool(*bound));if (*bound) annotation_value(w,(*bound)->value_kind,(*bound)->value,steps);
            }
            presence(w,bool(value->hash_id));if (value->hash_id) text(w,*value->hash_id,unbounded_text,steps);
        });
    }
    static std::optional<AppliedBuiltinTypeAnnotations> read_builtin_type(Wire& r,std::size_t& steps) {
        if (!present(r)) return {};
        debit(steps);AppliedBuiltinTypeAnnotations value;
        r.read_frame([&] {
            if (present(r)) value.verbatim=AppliedVerbatimAnnotation{
                read_text(r,32,steps),read_text(r,32,steps),read_text(r,unbounded_text,steps)};
        });return value;
    }
    static std::optional<AppliedBuiltinMemberAnnotations> read_builtin_member(Wire& r,std::size_t& steps) {
        if (!present(r)) return {};
        debit(steps);AppliedBuiltinMemberAnnotations value;
        r.read_frame([&] {
            if (present(r)) value.unit=read_text(r,unbounded_text,steps);
            if (present(r)) value.min=read_value(r,steps);
            if (present(r)) value.max=read_value(r,steps);
            if (present(r)) value.hash_id=read_text(r,unbounded_text,steps);
        });return value;
    }
    static void custom_annotations(Wire& w,const AppliedAnnotationSeq& values,std::size_t& steps) {
        // The DTO has no outer optional presence; present-empty is not representable.
        presence(w,!values.empty());if (values.empty()) return;
        debit(steps,values.size());std::optional<EquivalenceHash> previous;
        w.member_sequence(values,[&](const auto& app) {
            require(!previous || *previous<=app.annotation_typeid.bytes);previous=app.annotation_typeid.bytes;
            // ordinary evidence에서는 hash 일치 외에 custom annotation edge의
            // 대상 종류를 확인한다. wire-only DTO bytes 경로는 별도 범위다.
            if(const auto* deps=w.complete_annotation_dependencies_){
                debit(steps);
                const auto target=deps->find(app.annotation_typeid.bytes);
                require(target!=deps->end() && std::holds_alternative<CompleteAnnotationType>(target->second));
            }
            identifier(w,TypeIdentifier{app.annotation_typeid},steps);
            presence(w,bool(app.param_seq));if (!app.param_seq) return;
            debit(steps,app.param_seq->size());std::optional<detail::NameHash> prior;
            w.member_sequence(*app.param_seq,[&](const auto& parameter) {
                require(!prior || *prior<parameter.paramname_hash);prior=parameter.paramname_hash;
                w.octets(parameter.paramname_hash);
                annotation_value(w,parameter.value_kind,parameter.value,steps);
            });
        });
    }
    static AppliedAnnotationSeq read_custom_annotations(Wire& r,std::size_t& steps) {
        if (!present(r)) return {};
        auto values=r.read_members<AppliedAnnotation>(steps,[&](auto& app) {
            auto id=r.read_identifier(0,steps,false,true).id;
            const auto* hash=std::get_if<CompleteHash>(&id.value);require(hash!=nullptr);app.annotation_typeid=*hash;
            if (present(r)) app.param_seq=r.read_members<AppliedAnnotationParameter>(steps,[&](auto& parameter) {
                parameter.paramname_hash=r.read_octets<4>();auto v=read_value(r,steps);
                parameter.value_kind=v.value_kind;parameter.value=std::move(v.value);
            });
        });
        require(!values.empty());return values;
    }
    static void type_detail(Wire& w,const CompleteTypeDetail& value,const AppliedAnnotationSeq& custom,std::size_t& steps) {
        require(!value.has_annotations);
        builtin(w,value.ann_builtin,steps);custom_annotations(w,custom,steps);
        name(w,value.type_name);
    }
    static CompleteTypeDetail read_type_detail(Wire& r,AppliedAnnotationSeq& custom,std::size_t& steps) {
        auto annotations=read_builtin_type(r,steps);custom=read_custom_annotations(r,steps);
        return {read_name(r),false,std::move(annotations)};
    }
    template<class Member> static void member_detail(Wire& w,const Member& value,std::size_t& steps) {
        require(!value.has_annotations);name(w,value.name);
        builtin(w,value.ann_builtin,steps);custom_annotations(w,value.ann_custom,steps);
    }
    template<class Member> static void read_member_detail(Wire& r,Member& value,std::size_t& steps) {
        value.name=read_name(r);value.ann_builtin=read_builtin_member(r,steps);value.ann_custom=read_custom_annotations(r,steps);
    }
    static std::vector<std::uint8_t> encode_body(const CompleteTypeObject& object,std::size_t max_bytes,
            std::size_t& steps,std::vector<EquivalenceHash>* references=nullptr,
            const CompleteDependencies* annotation_dependencies=nullptr,
            const CompleteComponents* external=nullptr,
            std::vector<CompleteComponentMemberId>* component_references=nullptr) {
        Wire writer(max_bytes);
        writer.complete_references_=references;
        writer.complete_annotation_dependencies_=annotation_dependencies;
        writer.complete_external_components_=external;
        writer.complete_component_references_=component_references;
        write_type_object(writer,object,steps);
        return writer.output();
    }
    // ordinary와 SCC 모두 동일한 Complete TypeObject union codec을 사용한다.
    static void write_type_object(Wire& writer,const CompleteTypeObject& object,std::size_t& steps) {
        debit(steps);
        writer.delimited([&] {
            writer.scalar(std::uint8_t{0xf2});
            std::visit([&](const auto& value) {
                write(writer,value,steps);
            },object);
        });
    }
    static void write(Wire& w,const CompleteAliasType& v,std::size_t& steps) {
        require(!v.flags && !v.related_flags && !v.has_body_annotations);
        w.kind(Kind::Alias);
        w.scalar(v.flags);
        w.delimited([&] {type_detail(w,v.detail,v.ann_custom,steps);});
        w.delimited([&] {w.scalar(v.related_flags);identifier(w,v.related_type,steps);builtin(w,v.related_ann_builtin,steps);custom_annotations(w,v.related_ann_custom,steps);});
    }
    static void write(Wire& w,const CompleteStructType& v,std::size_t& steps) {
        w.kind(Kind::Structure);
        w.scalar(v.flags);
        w.delimited([&] {identifier(w,v.base,steps,true);type_detail(w,v.detail,v.ann_custom,steps);});
        debit(steps,v.members.size());
        w.member_sequence(v.members,[&](const auto& member) {
            w.scalar(member.id);w.scalar(member.flags);identifier(w,member.type,steps);member_detail(w,member,steps);
        });
    }
    static void write(Wire& w,const CompleteUnionType& v,std::size_t& steps) {
        require(!v.has_discriminator_annotations);
        w.kind(Kind::Union);
        w.scalar(v.flags);
        w.delimited([&] {type_detail(w,v.detail,v.ann_custom,steps);});
        w.delimited([&] {
            w.scalar(v.discriminator_flags);identifier(w,v.discriminator,steps);builtin(w,v.discriminator_ann_builtin,steps);custom_annotations(w,v.discriminator_ann_custom,steps);
        });
        debit(steps,v.members.size());
        w.member_sequence(v.members,[&](const auto& member) {
            w.scalar(member.id);w.scalar(member.flags);identifier(w,member.type,steps);
            debit(steps,member.labels.size());
            require(std::is_sorted(member.labels.begin(),member.labels.end()) &&
                std::adjacent_find(member.labels.begin(),member.labels.end())==member.labels.end());
            w.count(member.labels.size());
            for (const auto label:member.labels) w.scalar(label);
            member_detail(w,member,steps);
        });
    }
    // Named collection은 wire DTO에서 보존한다. TypeArena importer는
    // 이름을 잃는 의미 변환을 계속 거부한다.
    static void collection_element(Wire& w,std::uint16_t flags,const TypeIdentifier& type,
            bool has_annotations,const AppliedAnnotationSeq& custom,
            const std::optional<AppliedBuiltinMemberAnnotations>& annotations,std::size_t& steps) {
        require(Wire::valid_collection_flags(flags) && !has_annotations);
        w.delimited([&] {w.scalar(flags);identifier(w,type,steps);builtin(w,annotations,steps);custom_annotations(w,custom,steps);});
    }
    static void read_collection_element(Wire& r,std::uint16_t& flags,TypeIdentifier& type,
            std::optional<AppliedBuiltinMemberAnnotations>& annotations,AppliedAnnotationSeq& custom,std::size_t& steps) {
        r.read_frame([&] {
            flags=r.read_scalar<std::uint16_t>();
            require(Wire::valid_collection_flags(flags));
            type=r.read_identifier(0,steps,false,true).id;
            annotations=read_builtin_member(r,steps);custom=read_custom_annotations(r,steps);
        });
    }
    static void collection_header(Wire& w,std::uint32_t bound,
            const std::optional<CompleteTypeDetail>& detail,const AppliedAnnotationSeq& custom,std::size_t& steps) {
        require(detail || custom.empty());
        w.delimited([&] {
            w.scalar(bound);w.scalar(static_cast<std::uint8_t>(bool(detail)));
            if (detail) type_detail(w,*detail,custom,steps);
        });
    }
    static std::uint32_t read_collection_header(Wire& r,std::optional<CompleteTypeDetail>& detail,
            AppliedAnnotationSeq& custom,std::size_t& steps) {
        std::uint32_t bound=0;
        r.read_frame([&] {
            bound=r.read_scalar<std::uint32_t>();
            if (present(r)) detail=read_type_detail(r,custom,steps);
        });
        return bound;
    }
    static void write(Wire& w,const CompleteSequenceType& v,std::size_t& steps) {
        require(!v.flags);
        w.kind(Kind::Sequence);w.scalar(v.flags);collection_header(w,v.bound,v.detail,v.ann_custom,steps);
        collection_element(w,v.element_flags,v.element,v.has_element_annotations,v.element_ann_custom,v.element_ann_builtin,steps);
    }
    static void write(Wire& w,const CompleteMapType& v,std::size_t& steps) {
        require(!v.flags);
        w.kind(Kind::Map);w.scalar(v.flags);collection_header(w,v.bound,v.detail,v.ann_custom,steps);
        // TypeObject는 key, element 순서; plain identifier의 순서와 다르다.
        collection_element(w,v.key_flags,v.key,v.has_key_annotations,v.key_ann_custom,v.key_ann_builtin,steps);
        collection_element(w,v.element_flags,v.element,v.has_element_annotations,v.element_ann_custom,v.element_ann_builtin,steps);
    }
    static void write(Wire& w,const CompleteArrayType& v,std::size_t& steps) {
        require(!v.flags && !v.detail.has_annotations &&
                !v.dimensions.empty() && v.dimensions.size()<=32);
        debit(steps,v.dimensions.size());
        // Annex B CompleteArrayType 자체가 APPENDABLE (MinimalArrayType은 FINAL).
        w.kind(Kind::Array);
        w.delimited([&] {
            w.scalar(v.flags);
            w.delimited([&] {
                w.count(v.dimensions.size());
                for (auto dimension:v.dimensions) {require(dimension>0);w.scalar(dimension);}
                builtin(w,v.detail.ann_builtin,steps);custom_annotations(w,v.ann_custom,steps);
                if (v.detail.type_name.empty())
                    Wire::require_room(cdr::ValueCodec::write_string(w.buffer_,v.detail.type_name,256));
                else name(w,v.detail.type_name);
            });
            collection_element(w,v.element_flags,v.element,v.has_element_annotations,v.element_ann_custom,v.element_ann_builtin,steps);
        });
    }
    // Annex B: enum common literal is itself APPENDABLE. Bitmask/bitset
    // type wrappers are also APPENDABLE; AnnotationHeader is name only.
    static void unique_member_name(const std::string& value,std::set<std::string>& names) {
        require(detail::valid_complete_name(value) && value.find("::")==std::string::npos && names.insert(value).second);
    }
    static void write(Wire& w,const CompleteEnumeratedType& v,std::size_t& steps) {
        require(v.flags==0 && v.bit_bound>=1 && v.bit_bound<=32 && !v.literals.empty());
        debit(steps,v.literals.size());
        w.kind(Kind::Enum);w.scalar(v.flags);
        w.delimited([&] {w.scalar(v.bit_bound);type_detail(w,v.detail,v.ann_custom,steps);});
        std::optional<std::int32_t> previous;
        bool seen_default=false;
        std::set<std::string> names;
        w.member_sequence(v.literals,[&](const auto& literal) {
            unique_member_name(literal.name,names);
            require(detail::enum_fits_holder(v.bit_bound,literal.value) && (!previous || literal.value>*previous) &&
                !(literal.flags&~0x40u) && !(seen_default && (literal.flags&0x40u)));
            previous=literal.value;seen_default=seen_default || (literal.flags&0x40u);
            w.delimited([&] {w.scalar(literal.value);w.scalar(literal.flags);});
            member_detail(w,literal,steps);
        });
    }
    static void write(Wire& w,const CompleteBitmaskType& v,std::size_t& steps) {
        require(v.flags==0 && v.bit_bound>=1 && v.bit_bound<=64);
        debit(steps,v.bits.size());w.kind(Kind::Bitmask);
        w.delimited([&] {
            w.scalar(v.flags);
            w.delimited([&] {w.scalar(v.bit_bound);type_detail(w,v.detail,v.ann_custom,steps);});
            std::optional<std::uint16_t> previous;
            std::set<std::string> names;
            w.member_sequence(v.bits,[&](const auto& bit) {
                unique_member_name(bit.name,names);
                require(bit.flags==0 && bit.position<v.bit_bound && (!previous || bit.position>*previous));
                previous=bit.position;
                w.scalar(bit.position);w.scalar(bit.flags);member_detail(w,bit,steps);
            });
        });
    }
    static void write(Wire& w,const CompleteBitsetType& v,std::size_t& steps) {
        require(v.flags==0);debit(steps,v.fields.size());w.kind(Kind::Bitset);
        w.delimited([&] {
            w.scalar(v.flags);w.delimited([&] {type_detail(w,v.detail,v.ann_custom,steps);});
            std::uint32_t end=0;
            std::set<std::string> names;
            w.member_sequence(v.fields,[&](const auto& field) {
                unique_member_name(field.name,names);
                require(field.flags==0 && field.holder_type!=Kind::Boolean && field.bitcount &&
                    field.bitcount<=detail::bitfield_holder_width(field.holder_type) && field.position>=end);
                end=std::uint32_t(field.position)+field.bitcount;
                w.scalar(field.position);w.scalar(field.flags);w.scalar(field.bitcount);w.kind(field.holder_type);
                member_detail(w,field,steps);
            });
        });
    }
    static void annotation_value(Wire& w,Kind tag,const detail::AnnotationValue& value,std::size_t& steps) {
        // Annex B 1.3 AnnotationParameterValue has BYTE but no Int8/UInt8 arms.
        require(tag!=Kind::Int8 && tag!=Kind::UInt8);
        detail::AnnotationScalarConstant::charge_value(value,steps);
        if (detail::is_primitive(tag)) detail::AnnotationScalarConstant::validate_primitive(tag,value);
        else if (tag==Kind::String8 || tag==Kind::String16)
            detail::AnnotationScalarConstant::validate_string(tag,128,value);
        else if (tag==Kind::Enum) {
            const auto* n=std::get_if<std::int64_t>(&value);
            require(n && *n>=(std::numeric_limits<std::int32_t>::min)() && *n<=(std::numeric_limits<std::int32_t>::max)());
        } else require(false);
        w.annotation_value(tag,value);
    }
    static void write(Wire& w,const CompleteAnnotationType& v,std::size_t& steps) {
        require(v.flags==0 && !v.detail.has_annotations && !v.detail.ann_builtin);
        debit(steps,v.parameters.size());w.kind(Kind::Annotation);w.scalar(v.flags);
        w.delimited([&] {name(w,v.detail.type_name);});
        std::optional<std::string> previous;
        std::set<std::string> names;
        w.member_sequence(v.parameters,[&](const auto& parameter) {
            unique_member_name(parameter.name,names);
            require(parameter.flags==0 && (!previous || parameter.name>*previous));previous=parameter.name;
            // Directly descriptive identifiers must match their value kind. A
            // hash-dependent alias/enum needs the separate semantic import gate.
            if (const auto* primitive=std::get_if<Kind>(&parameter.type.value))
                require(*primitive==parameter.value_kind && detail::is_primitive(*primitive));
            else if (const auto* text=std::get_if<StringIdentifier>(&parameter.type.value)) {
                require(parameter.value_kind==(text->discriminator<=0x71?Kind::String8:Kind::String16));
                detail::AnnotationScalarConstant::validate_string(parameter.value_kind,text->bound,parameter.default_value);
            } else require(std::holds_alternative<CompleteHash>(parameter.type.value));
            w.scalar(parameter.flags);identifier(w,parameter.type,steps);name(w,parameter.name);
            annotation_value(w,parameter.value_kind,parameter.default_value,steps);
        });
    }
    static CompleteTypeObject read_body(Wire& r,std::size_t& steps) {
        debit(steps);
        CompleteTypeObject object;
        r.read_frame([&] {
            require(r.read_scalar<std::uint8_t>()==0xf2);
            switch (static_cast<Kind>(r.read_scalar<std::uint8_t>())) {
            case Kind::Alias: {
                CompleteAliasType v{};
                v.flags=r.read_scalar<std::uint16_t>();
                r.read_frame([&] {v.detail=read_type_detail(r,v.ann_custom,steps);});
                r.read_frame([&] {
                    v.related_flags=r.read_scalar<std::uint16_t>();
                    v.related_type=r.read_identifier(0,steps,false,true).id;
                    v.related_ann_builtin=read_builtin_member(r,steps);v.related_ann_custom=read_custom_annotations(r,steps);
                });
                object=std::move(v);
                break;
            }
            case Kind::Structure: {
                CompleteStructType v{};
                v.flags=r.read_scalar<std::uint16_t>();
                r.read_frame([&] {v.base=r.read_identifier(0,steps,true,true).id;v.detail=read_type_detail(r,v.ann_custom,steps);});
                v.members=r.read_members<CompleteStructMember>(steps,[&](auto& member) {
                    member.id=r.read_scalar<std::uint32_t>();member.flags=r.read_scalar<std::uint16_t>();
                    member.type=r.read_identifier(0,steps,false,true).id;read_member_detail(r,member,steps);
                });
                object=std::move(v);
                break;
            }
            case Kind::Union: {
                CompleteUnionType v{};
                v.flags=r.read_scalar<std::uint16_t>();
                r.read_frame([&] {v.detail=read_type_detail(r,v.ann_custom,steps);});
                r.read_frame([&] {
                    v.discriminator_flags=r.read_scalar<std::uint16_t>();
                    v.discriminator=r.read_identifier(0,steps,false,true).id;
                    v.discriminator_ann_builtin=read_builtin_type(r,steps);v.discriminator_ann_custom=read_custom_annotations(r,steps);
                });
                v.members=r.read_members<CompleteUnionMember>(steps,[&](auto& member) {
                    member.id=r.read_scalar<std::uint32_t>();member.flags=r.read_scalar<std::uint16_t>();
                    member.type=r.read_identifier(0,steps,false,true).id;
                    const auto count=r.read_sequence_count(steps);
                    member.labels.reserve(count);
                    for (std::uint32_t i=0;i<count;++i) member.labels.push_back(r.read_scalar<std::int32_t>());
                    read_member_detail(r,member,steps);
                });
                object=std::move(v);
                break;
            }
            case Kind::Sequence: {
                CompleteSequenceType v{};
                v.flags=r.read_scalar<std::uint16_t>();
                v.bound=read_collection_header(r,v.detail,v.ann_custom,steps);
                read_collection_element(r,v.element_flags,v.element,v.element_ann_builtin,v.element_ann_custom,steps);
                object=std::move(v);
                break;
            }
            case Kind::Map: {
                CompleteMapType v{};
                v.flags=r.read_scalar<std::uint16_t>();
                v.bound=read_collection_header(r,v.detail,v.ann_custom,steps);
                read_collection_element(r,v.key_flags,v.key,v.key_ann_builtin,v.key_ann_custom,steps);
                read_collection_element(r,v.element_flags,v.element,v.element_ann_builtin,v.element_ann_custom,steps);
                object=std::move(v);
                break;
            }
            case Kind::Array: {
                CompleteArrayType v{};
                r.read_frame([&] {
                    v.flags=r.read_scalar<std::uint16_t>();
                    r.read_frame([&] {
                        v.dimensions=r.read_bounds(true,true,steps);
                        v.detail.ann_builtin=read_builtin_type(r,steps);v.ann_custom=read_custom_annotations(r,steps);
                        require(cdr::ValueCodec::read_string(r.buffer_,v.detail.type_name,256) &&
                            (v.detail.type_name.empty() || detail::valid_complete_name(v.detail.type_name)));
                    });
                    read_collection_element(r,v.element_flags,v.element,v.element_ann_builtin,v.element_ann_custom,steps);
                });
                object=std::move(v);
                break;
            }
            case Kind::Enum: {
                CompleteEnumeratedType v{};
                v.flags=r.read_scalar<std::uint16_t>();
                r.read_frame([&] {v.bit_bound=r.read_scalar<std::uint16_t>();v.detail=read_type_detail(r,v.ann_custom,steps);});
                v.literals=r.read_members<CompleteEnumeratedLiteral>(steps,[&](auto& literal) {
                    r.read_frame([&] {literal.value=r.read_scalar<std::int32_t>();literal.flags=r.read_scalar<std::uint16_t>();});
                    read_member_detail(r,literal,steps);
                });
                object=std::move(v);break;
            }
            case Kind::Bitmask: {
                CompleteBitmaskType v{};
                r.read_frame([&] {
                    v.flags=r.read_scalar<std::uint16_t>();
                    r.read_frame([&] {v.bit_bound=r.read_scalar<std::uint16_t>();v.detail=read_type_detail(r,v.ann_custom,steps);});
                    v.bits=r.read_members<CompleteBitflag>(steps,[&](auto& bit) {
                        bit.position=r.read_scalar<std::uint16_t>();bit.flags=r.read_scalar<std::uint16_t>();read_member_detail(r,bit,steps);
                    });
                });
                object=std::move(v);break;
            }
            case Kind::Bitset: {
                CompleteBitsetType v{};
                r.read_frame([&] {
                    v.flags=r.read_scalar<std::uint16_t>();r.read_frame([&] {v.detail=read_type_detail(r,v.ann_custom,steps);});
                    v.fields=r.read_members<CompleteBitfield>(steps,[&](auto& field) {
                        field.position=r.read_scalar<std::uint16_t>();field.flags=r.read_scalar<std::uint16_t>();
                        field.bitcount=r.read_scalar<std::uint8_t>();field.holder_type=static_cast<Kind>(r.read_scalar<std::uint8_t>());
                        read_member_detail(r,field,steps);
                    });
                });
                object=std::move(v);break;
            }
            case Kind::Annotation: {
                CompleteAnnotationType v{};
                v.flags=r.read_scalar<std::uint16_t>();r.read_frame([&] {v.detail.type_name=read_name(r);});
                v.parameters=r.read_members<CompleteAnnotationParameter>(steps,[&](auto& parameter) {
                    parameter.flags=r.read_scalar<std::uint16_t>();parameter.type=r.read_identifier(0,steps,false,true).id;
                    parameter.name=read_name(r);parameter.value_kind=static_cast<Kind>(r.read_scalar<std::uint8_t>());
                    parameter.default_value=r.read_annotation_value(parameter.value_kind);
                });
                object=std::move(v);break;
            }
            default:require(false);
            }
        });
        return object;
    }
};

} // namespace dds::xtypes::type_object_preview
