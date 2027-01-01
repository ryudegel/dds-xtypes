// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include "MinimalXcdr2Wire.hpp"
#include <type_traits>
#include "CompleteXcdr2Wire.hpp"
#include <algorithm>
#include <limits>
#include <map>
#include <memory>
#include <new>

namespace dds::xtypes::type_object_preview {

// Canonical wire and identity operations. Only the existing DTO/leaf and
// pinned CDR contracts are needed here; native semantic import stays separate.

std::vector<std::uint8_t> MinimalXcdr2Wire::encode_object(const MinimalTypeObject& object,
            const MinimalDependencies& dependencies,std::size_t max_bytes,
            std::size_t steps) {
        const MinimalComponents components;
        Validator validator(dependencies,components,steps,MinimalProjectionPolicy{},true);
        validator.object(object,0,nullptr);
        return encode_validated(object,max_bytes);
    }

MinimalHash MinimalXcdr2Wire::canonical_hash(const MinimalTypeObject& object,
            const MinimalDependencies& dependencies,std::size_t max_bytes,
            std::size_t steps) {
        const MinimalComponents components;
        Validator validator(dependencies,components,steps,MinimalProjectionPolicy{},true);
        validator.object(object,0,nullptr);
        const auto bytes=encode_ordinary_checked(object,max_bytes,validator.steps_);
        debit_read(validator.steps_,bytes.size());
        const std::string_view body(reinterpret_cast<const char*>(bytes.data()),bytes.size());
        return {equivalence_hash_bytes(body)};
    }

std::vector<std::uint8_t> MinimalXcdr2Wire::encode_identifier(const TypeIdentifier& id,
            TypeIdentifierEdition edition,std::size_t max_bytes,std::size_t steps) {
        require_valid_wire(valid_identifier_edition(edition));
        validate_identifier_shape(id,steps,0,false,false,true,edition);
        MinimalXcdr2Wire writer(max_bytes);
        writer.identifier(id);
        return writer.output();
    }

TypeIdentifier MinimalXcdr2Wire::decode_identifier(std::string_view received,std::size_t max_bytes,
            std::size_t steps) {
        return decode_identifier(received,TypeIdentifierEdition::PdfAnnexB13,max_bytes,steps);
    }

TypeIdentifier MinimalXcdr2Wire::decode_identifier(std::string_view received,TypeIdentifierEdition edition,
            std::size_t max_bytes,std::size_t steps) {
        require_valid_wire(valid_identifier_edition(edition));
        if (received.size()>max_bytes) throw std::length_error("Minimal TypeIdentifier received byte limit");
        MinimalXcdr2Wire reader(max_bytes);
        require_valid_wire(reader.buffer_.borrow_input(
            reinterpret_cast<const std::uint8_t*>(received.data()),received.size()));
        auto decoded=reader.read_identifier(0,steps,false,false,edition);
        require_valid_wire(reader.buffer_.remaining()==0);
        MinimalXcdr2Wire writer(max_bytes);
        writer.identifier(decoded.id);
        require_valid_wire(matches_received(writer.output(),received));
        return std::move(decoded.id);
    }

DecodedTypeIdentifierPrefix MinimalXcdr2Wire::decode_identifier_prefix(std::string_view received,std::size_t extent,
            std::size_t max_bytes,std::size_t steps) {
        const auto prefix=type_identifier_prefix(received,extent);
        return {decode_identifier(prefix,max_bytes,steps),extent};
    }

MinimalTypeObject MinimalXcdr2Wire::decode_object(const MinimalHash& id,std::string_view received,
            const MinimalDependencies& dependencies,std::size_t max_bytes,
            std::size_t steps) {
        return decode_and_verify_ordinary(id,received,dependencies,max_bytes,steps,nullptr);
    }

MinimalTypeObject MinimalXcdr2Wire::decode_object_candidate(std::string_view received,
            std::size_t max_bytes,std::size_t& steps) {
        if(received.size()>max_bytes)throw std::length_error("Minimal object wire size limit");
        MinimalXcdr2Wire reader(max_bytes);
        require_valid_wire(reader.buffer_.borrow_input(
            reinterpret_cast<const std::uint8_t*>(received.data()),received.size()));
        auto object=reader.read_type_object(steps);
        require_valid_wire(reader.buffer_.remaining()==0);
        return object;
    }

MinimalTypeObject MinimalXcdr2Wire::decode_wire_object(const MinimalHash& id,std::string_view received,
            std::size_t max_bytes,std::size_t steps) {
        auto object=decode_object_candidate(received,max_bytes,steps);
        const auto canonical=encode_ordinary_checked(object,max_bytes,steps);
        debit_read(steps,received.size());
        require_valid_wire(matches_received(canonical,received));
        debit_read(steps,canonical.size());
        verify_hash(id.bytes,canonical);
        return object;
    }

MinimalOrdinaryWireEvidence MinimalXcdr2Wire::decode_ordinary_evidence(const MinimalHash& id,
            std::string_view received,const MinimalDependencies& dependencies,
            std::size_t max_bytes,std::size_t steps) {
        return decode_ordinary_evidence_impl(id,received,dependencies,max_bytes,steps,nullptr);
    }

MinimalOrdinaryWireEvidence MinimalXcdr2Wire::decode_ordinary_evidence_impl(const MinimalHash& id,
            std::string_view received,const MinimalDependencies& dependencies,std::size_t max_bytes,
            std::size_t steps,std::vector<detail::VerifiedLookupObject>* lookup) {
        std::vector<MinimalOrdinaryWireEvidence::Dependency> extents;
        std::vector<std::uint8_t> canonical;
        auto object=decode_and_verify_ordinary(id,received,dependencies,max_bytes,steps,&extents,&canonical,lookup);
        for (const auto& dep:extents)
            if (dep.id.bytes==id.bytes) throw std::invalid_argument("recursive direct Minimal hash");
        return MinimalOrdinaryWireEvidence(id,std::move(canonical),std::move(object),std::move(extents));
    }

std::vector<std::uint8_t> MinimalXcdr2Wire::encode_object_with_components(const MinimalTypeObject& object,
            const MinimalDependencies& dependencies,const MinimalComponents& components,
            std::size_t max_bytes,std::size_t steps) {
        Validator validator(dependencies,components,steps,MinimalProjectionPolicy{},true,true);
        validator.object(object,0,nullptr);
        return encode_ordinary_checked(object,max_bytes,validator.steps_);
    }

MinimalTypeObject MinimalXcdr2Wire::decode_object_with_components(const MinimalHash& id,
            std::string_view received,const MinimalDependencies& dependencies,const MinimalComponents& components,
            std::size_t max_bytes,std::size_t steps) {
        if(received.size()>max_bytes)throw std::length_error("Minimal mixed root byte limit");
        require_valid_wire(dependencies.find(id.bytes)==dependencies.end());
        MinimalXcdr2Wire reader(max_bytes);
        require_valid_wire(reader.buffer_.borrow_input(
            reinterpret_cast<const std::uint8_t*>(received.data()),received.size()));
        auto root=reader.read_type_object(steps);
        require_valid_wire(reader.buffer_.remaining()==0);
        Validator validator(dependencies,components,steps,MinimalProjectionPolicy{},true,true);
        validator.object(root,0,nullptr);
        require_valid_wire(validator.object_states_.size()==dependencies.size() &&
                           validator.component_states_.size()==components.size());
        auto& work=validator.steps_;
        const auto canonical=encode_ordinary_checked(root,max_bytes,work);
        debit_read(work,received.size());
        require_valid_wire(matches_received(canonical,received));
        debit_read(work,canonical.size()/64+(canonical.size()%64<56?1u:2u));
        verify_hash(id.bytes,canonical);
        max_bytes-=canonical.size();
        verify_mixed_dependencies(validator,max_bytes,work);
        return root;
    }

void MinimalXcdr2Wire::match_catalog_received(const MinimalDependencies& ordinary,const MinimalComponents& components,
            const std::map<EquivalenceHash,std::string_view>& ordinary_received,
            const std::map<EquivalenceHash,std::string_view>& component_received,
            std::size_t bytes,std::size_t steps) {
        require_valid_wire(ordinary.size()==ordinary_received.size() && components.size()==component_received.size());
        for(const auto& entry:ordinary){
            debit_read(steps,1);
            const auto found=ordinary_received.find(entry.first);
            require_valid_wire(found!=ordinary_received.end());
            const auto canonical=encode_ordinary_checked(entry.second,bytes,steps);
            debit_read(steps,chunks(canonical.size()));
            require_valid_wire(matches_received(canonical,found->second));
            bytes-=canonical.size();
        }
        for(const auto& entry:components){
            debit_read(steps,1);
            const auto found=component_received.find(entry.first);
            require_valid_wire(found!=component_received.end());
            const auto canonical=encode_component_metered(entry.second,nullptr,bytes,steps);
            debit_read(steps,chunks(canonical.size()));
            require_valid_wire(matches_received(canonical,found->second));
            bytes-=canonical.size();
        }
    }

void MinimalXcdr2Wire::verify_object_bytes(const MinimalHash& id,const MinimalTypeObject& decoded,std::string_view received,
            const MinimalDependencies& dependencies,std::size_t max_bytes,
            std::size_t steps) {
        verify_ordinary_bytes(id,decoded,received,dependencies,max_bytes,steps,nullptr);
    }

std::vector<std::uint8_t> MinimalXcdr2Wire::encode_ordered_component_for_hash(const MinimalComponentMemberId& member,
            const MinimalDependencies& dependencies,const MinimalComponents& components,
            std::size_t max_bytes,std::size_t steps) {
        Validator validator(dependencies,components,steps,MinimalProjectionPolicy{},true);
        validator.identifier({member},0,nullptr);
        return encode_component_metered(components.at(member.component.bytes),&member.component.bytes,
            max_bytes,validator.steps_);
    }

std::vector<std::uint8_t> MinimalXcdr2Wire::encode_ordered_component_resolved(
            const MinimalComponentMemberId& member,const MinimalDependencies& dependencies,
            const MinimalComponents& components,std::size_t max_bytes,
            std::size_t steps) {
        verify_ordered_component_checked(member,dependencies,components,steps,max_bytes,true,true,true);
        return encode_component_metered(components.at(member.component.bytes),nullptr,max_bytes,steps);
    }

void MinimalXcdr2Wire::verify_ordered_component(const MinimalComponentMemberId& member,
            const MinimalDependencies& dependencies,const MinimalComponents& components,
            std::size_t steps,std::size_t max_bytes,
            bool require_aggregate_recursion) {
        verify_ordered_component_checked(member,dependencies,components,steps,max_bytes,require_aggregate_recursion);
    }

std::vector<MinimalTypeObject> MinimalXcdr2Wire::decode_component_candidate(
            const MinimalComponentMemberId& member,std::string_view received,
            std::size_t max_bytes,std::size_t& steps) {
        if (received.size()>max_bytes) throw std::length_error("Minimal SCC received byte limit");
        require_valid_wire(member.length>=2 && member.index==0 && member.component.bytes!=EquivalenceHash{});
        MinimalXcdr2Wire reader(max_bytes);
        require_valid_wire(reader.buffer_.borrow_input(
            reinterpret_cast<const std::uint8_t*>(received.data()),received.size()));
        std::vector<MinimalTypeObject> decoded;
        reader.read_frame([&] {
            const auto count=reader.read_sequence_count(steps);
            require_valid_wire(count==static_cast<std::uint32_t>(member.length));
            decoded.reserve(count);
            for (std::uint32_t i=0;i<count;++i) decoded.push_back(reader.read_type_object(steps));
        });
        require_valid_wire(reader.buffer_.remaining()==0);
        return decoded;
    }

void MinimalXcdr2Wire::receive_ordered_component(const MinimalComponentMemberId& member,
            std::string_view received,const MinimalDependencies& dependencies,MinimalComponents& components,
            std::size_t max_bytes,std::size_t steps) {
        require_valid_wire(member.index>=1 && member.index<=member.length &&
            components.find(member.component.bytes)==components.end());
        auto decoded=decode_component_candidate({member.component,member.length,0},received,max_bytes,steps);
        const auto inserted=components.emplace(member.component.bytes,std::move(decoded));
        require_valid_wire(inserted.second);
        try {
            verify_ordered_component_checked(member,dependencies,components,steps,max_bytes,true);
            const auto canonical=encode_component_metered(inserted.first->second,nullptr,max_bytes,steps);
            debit_read(steps,chunks(received.size()));
            require_valid_wire(matches_received(canonical,received));
        } catch (...) {
            components.erase(inserted.first);
            throw;
        }
    }

MinimalXcdr2Wire::Result MinimalXcdr2Wire::check_equivalence(const TypeIdentifier& left,const MinimalDependencies& left_objects,
            const TypeIdentifier& right,const MinimalDependencies& right_objects,
            const MinimalComponents& left_components,const MinimalComponents& right_components,
            std::size_t steps,std::size_t max_bytes) {
        Validator l(left_objects,left_components,steps,MinimalProjectionPolicy{},true);
        Validator r(right_objects,right_components,steps,MinimalProjectionPolicy{},true);
        l.identifier(left,0,nullptr);
        r.identifier(right,0,nullptr);
        const bool left_verified=verify_closure(l,max_bytes);
        const bool right_verified=verify_closure(r,max_bytes);
        if (!left_verified || !right_verified) return Result::Indeterminate;
        return MinimalEquivalence::compare_identifiers(left,right,steps);
    }

MinimalCompatibility MinimalXcdr2Wire::check_nested_assignability(const TypeIdentifier& reader,
            const MinimalDependencies& reader_objects,const TypeIdentifier& writer,
            const MinimalDependencies& writer_objects,MinimalEncodingVersion encoding,
            const MinimalComponents& reader_components,const MinimalComponents& writer_components,
            std::size_t steps,std::size_t max_bytes,
            const MinimalEnumEvidenceCatalog& reader_enums,const MinimalEnumEvidenceCatalog& writer_enums) {
        MinimalAssignability::validate_encoding(encoding);
        const MinimalProjectionPolicy policy;
        Validator r(reader_objects,reader_components,steps,policy,true);
        Validator w(writer_objects,writer_components,steps,policy,true);
        r.identifier(reader,0,nullptr);
        w.identifier(writer,0,nullptr);
        const bool reader_verified=verify_closure(r,max_bytes);
        const bool writer_verified=verify_closure(w,max_bytes);
        MinimalAssignability session(reader_objects,reader_components,writer_objects,writer_components,steps);
        session.verified_equivalence_=reader_verified && writer_verified;
        return session.compare_nested(reader,writer,encoding,policy,reader_enums,writer_enums);
    }

std::vector<std::uint8_t> CompleteXcdr2Wire::encode_identifier(const TypeIdentifier& id,
            std::size_t max_bytes,std::size_t steps) {
        return encode_identifier(id,TypeIdentifierEdition::PdfAnnexB13,max_bytes,steps);
    }

std::vector<std::uint8_t> CompleteXcdr2Wire::encode_identifier(const TypeIdentifier& id,TypeIdentifierEdition edition,
            std::size_t max_bytes,std::size_t steps) {
        require(Wire::valid_identifier_edition(edition));
        Wire::validate_identifier_shape(id,steps,0,true,false,true,edition);
        Wire writer(max_bytes);
        writer.identifier(id,true);
        return writer.output();
    }

TypeIdentifier CompleteXcdr2Wire::decode_identifier(std::string_view received,
            std::size_t max_bytes,std::size_t steps) {
        return decode_identifier(received,TypeIdentifierEdition::PdfAnnexB13,max_bytes,steps);
    }

TypeIdentifier CompleteXcdr2Wire::decode_identifier(std::string_view received,TypeIdentifierEdition edition,
            std::size_t max_bytes,std::size_t steps) {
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

DecodedTypeIdentifierPrefix CompleteXcdr2Wire::decode_identifier_prefix(std::string_view received,std::size_t extent,
            std::size_t max_bytes,std::size_t steps) {
        const auto prefix=type_identifier_prefix(received,extent);
        return {decode_identifier(prefix,max_bytes,steps),extent};
    }

std::vector<std::uint8_t> CompleteXcdr2Wire::encode_wire_object(const CompleteTypeObject& object,
            std::size_t max_bytes,std::size_t steps) {
        return encode_body(object,max_bytes,steps);
    }

CompleteHash CompleteXcdr2Wire::canonical_hash(const CompleteTypeObject& object,
            std::size_t max_bytes,std::size_t steps) {
        detail::CompleteAggregateValidation::validate(object,detail::MemberIdRange::StrictV13,steps);
        const auto bytes=encode_body(object,max_bytes,steps);
        return {hash_body(range(bytes),steps)};
    }

CompleteTypeObject CompleteXcdr2Wire::decode_object_candidate(std::string_view received,
            std::size_t max_bytes,std::size_t& steps) {
        Wire reader(max_bytes);
        borrow(reader,received,max_bytes);
        auto object=read_body(reader,steps);
        require(reader.buffer_.remaining()==0);
        return object;
    }

CompleteTypeObject CompleteXcdr2Wire::decode_wire_object(const CompleteHash& id,std::string_view received,
            std::size_t max_bytes,std::size_t steps) {
        return decode_canonical(id,received,max_bytes,steps);
    }

CompleteOrdinaryWireEvidence CompleteXcdr2Wire::decode_ordinary_evidence(const CompleteHash& id,
            std::string_view received,const CompleteDependencies& dependencies,
            std::size_t max_bytes,std::size_t steps) {
        return decode_ordinary_evidence_impl(id,received,dependencies,max_bytes,steps,nullptr);
    }

CompleteOrdinaryWireEvidence CompleteXcdr2Wire::decode_ordinary_evidence_impl(const CompleteHash& id,
            std::string_view received,const CompleteDependencies& dependencies,std::size_t max_bytes,
            std::size_t steps,std::vector<detail::VerifiedLookupObject>* lookup) {
        std::vector<EquivalenceHash> references;
        std::vector<std::uint8_t> canonical;
        auto object=decode_canonical(id,received,max_bytes,steps,&references,&dependencies,&canonical);
        detail::CompleteAggregateValidation::validate(object,detail::MemberIdRange::StrictV13,steps);
        VisitStates states{{id.bytes,std::nullopt}};
        for (const auto& child:references)
            verify_ordinary(child,dependencies,states,max_bytes,steps,1,nullptr,nullptr,nullptr,lookup);
        std::vector<CompleteOrdinaryWireEvidence::Dependency> reachable;
        reachable.reserve(states.size()-1);
        for (const auto& entry:states)
            if (entry.first!=id.bytes) reachable.push_back({CompleteHash{entry.first},entry.second.value()});
        return CompleteOrdinaryWireEvidence(id,std::move(canonical),std::move(object),std::move(reachable));
    }

std::vector<std::uint8_t> CompleteXcdr2Wire::encode_closed_component_for_hash(
            const CompleteComponentMemberId& group,const std::vector<CompleteTypeObject>& objects,
            std::size_t max_bytes,std::size_t steps) {
        return encode_closed_group(group,objects,true,max_bytes,steps);
    }

std::vector<std::uint8_t> CompleteXcdr2Wire::encode_closed_component(
            const CompleteComponentMemberId& group,const std::vector<CompleteTypeObject>& objects,
            std::size_t max_bytes,std::size_t steps) {
        return encode_closed_group(group,objects,false,max_bytes,steps);
    }

std::vector<CompleteTypeObject> CompleteXcdr2Wire::decode_component_candidate(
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

std::vector<CompleteTypeObject> CompleteXcdr2Wire::decode_closed_component(
            const CompleteComponentMemberId& group,std::string_view received,
            std::size_t max_bytes,std::size_t steps) {
        return decode_group(group,received,max_bytes,steps,nullptr);
    }

std::vector<std::uint8_t> CompleteXcdr2Wire::encode_component_with_ordinary(
            const CompleteComponentMemberId& group,const std::vector<CompleteTypeObject>& objects,
            const CompleteDependencies& dependencies,bool for_hash,
            std::size_t max_bytes,std::size_t steps) {
        return encode_closed_group(group,objects,for_hash,max_bytes,steps,&dependencies);
    }

std::vector<CompleteTypeObject> CompleteXcdr2Wire::decode_component_with_ordinary(
            const CompleteComponentMemberId& group,std::string_view received,
            const CompleteDependencies& dependencies,std::size_t max_bytes,
            std::size_t steps) {
        return decode_group(group,received,max_bytes,steps,&dependencies);
    }

std::vector<std::uint8_t> CompleteXcdr2Wire::encode_component_with_components(
            const CompleteComponentMemberId& group,const std::vector<CompleteTypeObject>& objects,
            const CompleteComponents& external,bool for_hash,
            std::size_t max_bytes,std::size_t steps) {
        require(external.find(group.component.bytes)==external.end());
        return encode_closed_group(group,objects,for_hash,max_bytes,steps,nullptr,nullptr,&external);
    }

std::vector<CompleteTypeObject> CompleteXcdr2Wire::decode_component_with_components(
            const CompleteComponentMemberId& group,std::string_view received,
            const CompleteComponents& external,std::size_t max_bytes,
            std::size_t steps) {
        require(external.find(group.component.bytes)==external.end());
        return decode_group(group,received,max_bytes,steps,nullptr,&external);
    }

std::vector<std::uint8_t> CompleteXcdr2Wire::encode_component_with_dependencies(
            const CompleteComponentMemberId& group,const std::vector<CompleteTypeObject>& objects,
            const CompleteDependencies& ordinary,const CompleteComponents& external,bool for_hash,
            std::size_t max_bytes,std::size_t steps) {
        require(external.find(group.component.bytes)==external.end());
        return encode_closed_group(group,objects,for_hash,max_bytes,steps,&ordinary,nullptr,&external);
    }

std::vector<CompleteTypeObject> CompleteXcdr2Wire::decode_component_with_dependencies(
            const CompleteComponentMemberId& group,std::string_view received,
            const CompleteDependencies& ordinary,const CompleteComponents& external,
            std::size_t max_bytes,std::size_t steps) {
        require(external.find(group.component.bytes)==external.end());
        return decode_group(group,received,max_bytes,steps,&ordinary,&external);
    }

std::vector<std::uint8_t> CompleteXcdr2Wire::encode_object_with_components(const CompleteTypeObject& object,
            const CompleteDependencies& ordinary,const CompleteComponents& external,
            std::size_t max_bytes,std::size_t steps) {
        detail::CompleteAggregateValidation::validate(object,detail::MemberIdRange::StrictV13,steps);
        return encode_body(object,max_bytes,steps,nullptr,&ordinary,&external);
    }

CompleteTypeObject CompleteXcdr2Wire::decode_object_with_components(const CompleteHash& id,
            std::string_view received,const CompleteDependencies& ordinary,const CompleteComponents& external,
            std::size_t max_bytes,std::size_t steps) {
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

void CompleteXcdr2Wire::match_catalog_received(const CompleteDependencies& ordinary,const CompleteComponents& components,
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

void CompleteXcdr2Wire::OrdinaryProofTraversal::verify_record(const EquivalenceHash& hash,
        const std::vector<std::uint8_t>& encoded,const std::vector<EquivalenceHash>& references,
        const CompleteDependencies& dependencies,std::size_t& bytes,std::size_t& steps) {
    debit(steps,detail::binary_lookup_steps(indices.size()));
    const auto from=indices.at(hash);
    const auto& record=input.graph.records[from];
    verify_canonical(encoded,range(record.canonical),steps);
    // Supplied decoded DTOs are untrusted. Compare only their wire fields;
    // retained graph will use the freshly decoded DTO, not source witnesses.
    const auto supplied=encode_body(std::get<CompleteTypeObject>(record.object),bytes,steps,nullptr,&dependencies);
    verify_canonical(supplied,range(record.canonical),steps);
    bytes-=supplied.size();
    for(const auto& reference:references){
        debit(steps,detail::binary_lookup_steps(indices.size()));
        const auto to=indices.find(reference);
        require(to!=indices.end());
        const detail::OrdinaryReferenceEdge edge{from,to->second};
        debit(steps,detail::binary_lookup_steps(expected.size()));
        const auto found=std::lower_bound(expected.begin(),expected.end(),edge,edge_less);
        require(found!=expected.end() && !edge_less(edge,*found));
        seen[static_cast<std::size_t>(found-expected.begin())]=true;
    }
}

} // namespace dds::xtypes::type_object_preview

namespace dds::xtypes::detail {
namespace {
namespace wire=type_object_preview;
Status identity_failure(Status status,OperationBudget& budget) noexcept {
    if(status!=Status::Ok){ErrorContext error{};error.code=status;error.stage=ErrorStage::Validation;budget.record_failure(error);}
    return status;
}
bool supported_identity_profile(const IdentityPolicy& policy) noexcept {
    const auto& p=policy.profile;
    return p.member_order==MinimalMemberOrder::RequireAgreement &&
        p.member_flags==MinimalMemberFlags::RequireAgreement &&
        p.idl_edition==TypeObjectIdlEdition::PdfAnnexB13 &&
        p.singleton==SccSingletonPolicy::RejectAmbiguousSelfCycle;
}
bool same_evidence_id(const TypeIdentifier& a,const TypeIdentifier& b) noexcept {
    const auto member=[](const auto& l,const auto& r){
        return r && l.component.bytes==r->component.bytes && l.length==r->length && l.index==r->index;
    };
    if(const auto* c=std::get_if<wire::CompleteComponentMemberId>(&a.value))
        return member(*c,std::get_if<wire::CompleteComponentMemberId>(&b.value));
    if(const auto* m=std::get_if<wire::MinimalComponentMemberId>(&a.value))
        return member(*m,std::get_if<wire::MinimalComponentMemberId>(&b.value));
    if(const auto* m=std::get_if<wire::MinimalHash>(&a.value)){
        const auto* peer=std::get_if<wire::MinimalHash>(&b.value);
        return peer && m->bytes==peer->bytes;
    }
    const auto* x=std::get_if<wire::CompleteHash>(&a.value);
    const auto* y=std::get_if<wire::CompleteHash>(&b.value);
    return x && y && x->bytes==y->bytes;
}
} // namespace

EvidenceScope VerifiedTypeEvidence::scope() const noexcept {return state_?state_->scope:EvidenceScope{};}
Status VerifiedTypeEvidence::contains_root(const TypeIdentifier& id,bool& out) const noexcept {
    if(!state_)return Status::Precondition;
    out=std::any_of(state_->graph.roots.begin(),state_->graph.roots.end(),
        [&](const TypeIdentifier& root){return same_evidence_id(root,id);});
    return Status::Ok;
}
Status VerifiedTypeEvidence::ordinary_closure(const TypeIdentifier& id,OperationBudget& budget,
        std::vector<OrdinaryRecordExtent>& extents,std::vector<OrdinaryReferenceEdge>& edges) const noexcept {
    if(!state_)return identity_failure(Status::Precondition,budget);
    auto status=budget.charge(state_->graph.roots.size(),0,0);
    if(status!=Status::Ok)return identity_failure(status,budget);
    bool found=false;
    status=contains_root(id,found);
    if(status!=Status::Ok)return identity_failure(status,budget);
    if(!found)return identity_failure(Status::NotFound,budget);
    if(!state_->components.empty())return identity_failure(Status::Unsupported,budget);
    const auto n=state_->extents.size(),m=state_->edges.size();
    const auto max=(std::numeric_limits<std::size_t>::max)();
    if(n>max/sizeof(OrdinaryRecordExtent)||m>max/sizeof(OrdinaryReferenceEdge))
        return identity_failure(Status::LimitExceeded,budget);
    const auto fail=[&](Status st){return identity_failure(st,budget);};
    try{
        if(state_->graph.roots.size()==1){
            status=budget.charge(n,n,n*sizeof(OrdinaryRecordExtent));
            if(status==Status::Ok)status=budget.charge(m,m,m*sizeof(OrdinaryReferenceEdge));
            if(status!=Status::Ok)return fail(status);
            auto e=state_->extents;auto r=state_->edges;
            extents.swap(e);edges.swap(r);return Status::Ok;
        }
        // The graph is immutable and all edges were verified on minting.
        // Traverse record indices, not another DTO catalog or wire decoder.
        if(n>max/sizeof(std::uint32_t))return fail(Status::LimitExceeded);
        status=budget.charge(n,n,n);
        if(status==Status::Ok)status=budget.charge(n,n,n*sizeof(std::uint32_t));
        if(status!=Status::Ok)return fail(status);
        const auto& records=state_->graph.records;
        std::size_t root_index=0;
        for(;root_index<n;++root_index)
            if(same_evidence_id(records[root_index].id,id))break;
        if(root_index==n)return fail(Status::Error); // sealed graph invariant
        std::vector<bool> reached(n,false);
        std::vector<std::uint32_t> pending;
        pending.reserve(n);
        pending.push_back(static_cast<std::uint32_t>(root_index));reached[root_index]=true;
        const auto& all=state_->edges;
        std::size_t edge_count=0;
        for(std::size_t i=0;i<pending.size();++i){
            status=budget.charge(binary_lookup_steps(m),1,0);
            if(status!=Status::Ok)return fail(status);
            const auto from=pending[i];
            auto it=std::lower_bound(all.begin(),all.end(),from,
                [](const OrdinaryReferenceEdge& e,std::uint32_t record){return e.from_record<record;});
            for(;it!=all.end() && it->from_record==from;++it){
                status=budget.charge(1,1,0);
                if(status!=Status::Ok)return fail(status);
                ++edge_count;
                if(!reached[it->to_record]){
                    reached[it->to_record]=true;pending.push_back(it->to_record);
                }
            }
        }
        status=budget.charge(n,0,0);
        if(status==Status::Ok)status=budget.charge(m,0,0);
        if(status==Status::Ok)status=budget.charge(pending.size(),pending.size(),pending.size()*sizeof(OrdinaryRecordExtent));
        if(status==Status::Ok)status=budget.charge(edge_count,edge_count,edge_count*sizeof(OrdinaryReferenceEdge));
        if(status!=Status::Ok)return fail(status);
        std::vector<OrdinaryRecordExtent> e;e.reserve(pending.size());
        std::vector<OrdinaryReferenceEdge> r;r.reserve(edge_count);
        for(const auto& item:state_->extents)if(reached[item.record])e.push_back(item);
        for(const auto& edge:all)if(reached[edge.from_record])r.push_back(edge);
        extents.swap(e);edges.swap(r);return Status::Ok;
    }catch(const std::bad_alloc&){return identity_failure(Status::NoMemory,budget);}
     catch(const std::length_error&){return identity_failure(Status::LimitExceeded,budget);}
     catch(...){return identity_failure(Status::Error,budget);}
}
Status VerifiedTypeEvidence::scc_extents(const TypeIdentifier& id,OperationBudget& budget,SccExtentEvidence& out) const noexcept {
    if(!state_ || state_->components.empty())return identity_failure(state_?Status::Unsupported:Status::Precondition,budget);
    try{
        for(const auto& item:state_->components){
            auto st=budget.charge(1,0,0);if(st!=Status::Ok)return identity_failure(st,budget);
            if(!same_evidence_id(item.group,id))continue;
            const auto n=item.resolved_members.size();
            st=budget.charge(n,n,n*sizeof(OrdinaryRecordExtent));
            if(st!=Status::Ok)return identity_failure(st,budget);
            auto copy=item;out=std::move(copy);return Status::Ok;
        }
        return identity_failure(Status::NotFound,budget);
    }catch(const std::bad_alloc&){return identity_failure(Status::NoMemory,budget);}
     catch(...){return identity_failure(Status::Error,budget);}
}

Status VerifiedTypeEvidence::verify_minimal(const ParsedTypeObjectSet& input,const IdentityPolicy& policy,
        OperationBudget& budget,VerifiedTypeEvidence& out) noexcept {
    using M=wire::MinimalXcdr2Wire;
    using V=wire::MinimalDependencyValidator;
    using Hash=wire::EquivalenceHash;
    using Indices=std::map<Hash,std::uint32_t>;
    const auto fail=[&](Status s){return identity_failure(s,budget);};
    const auto n=input.graph.records.size(),m=input.ordinary_edges.size();
    for(const auto& record:input.graph.records){
        const auto* id=std::get_if<wire::MinimalHash>(&record.id.value);
        if(!id || !std::holds_alternative<wire::MinimalTypeObject>(record.object))return fail(Status::Unsupported);
        if(id->bytes==Hash{} || record.canonical.empty())return fail(Status::Malformed);
        auto st=budget.charge(1,3,sizeof(Indices::value_type)+sizeof(wire::MinimalDependencies::value_type)+sizeof(Hash)+1);
        if(st==Status::Ok)st=budget.charge(record.canonical.size(),0,record.canonical.size());
        if(st!=Status::Ok)return fail(st);
    }
    auto steps=budget.remaining().steps,bytes=budget.remaining().bytes;
    struct Settle {
        OperationBudget& budget;std::size_t start,capacity;
        std::size_t& steps;std::size_t& bytes;
        ~Settle(){(void)budget.charge(start-steps,0,capacity-bytes);}
    } settle{budget,steps,bytes,steps,bytes};
    try {
        auto candidate=std::make_shared<State>();
        candidate->scope={EquivalenceSelection::Minimal,OrderingEvidence::NotRequired,policy.profile};
        candidate->graph.roots=input.graph.roots;
        auto& edges=candidate->edges;edges=input.ordinary_edges;
        const auto less=[](const OrdinaryReferenceEdge& a,const OrdinaryReferenceEdge& b){
            return a.from_record<b.from_record || (a.from_record==b.from_record && a.to_record<b.to_record);
        };
        for(std::size_t i=0;i<m;++i)debit_validation_steps(steps,binary_lookup_steps(m));
        std::sort(edges.begin(),edges.end(),less);
        for(std::size_t i=0;i<m;++i)
            if(edges[i].from_record>=n || edges[i].to_record>=n || (i && !less(edges[i-1],edges[i])))
                return fail(Status::Malformed);
        Indices indices;
        wire::MinimalDependencies decoded;
        for(std::size_t i=0;i<n;++i){
            const auto& record=input.graph.records[i];
            const auto& key=std::get<wire::MinimalHash>(record.id.value).bytes;
            debit_validation_steps(steps,2*binary_lookup_steps(n));
            if(!indices.emplace(key,static_cast<std::uint32_t>(i)).second)return fail(Status::Malformed);
            const std::string_view body(reinterpret_cast<const char*>(record.canonical.data()),record.canonical.size());
            decoded.emplace(key,M::decode_object_candidate(body,bytes,steps));
        }
        struct Observer final : V::ReferenceObserver {
            const Indices& ids;
            const std::vector<OrdinaryReferenceEdge>& expected;
            std::vector<bool> seen;
            Observer(const Indices& i,const std::vector<OrdinaryReferenceEdge>& e):ids(i),expected(e),seen(e.size()){}
            void reference(const Hash* parent,const Hash& key,std::size_t& left) override {
                if(!parent)return;
                debit_validation_steps(left,2*binary_lookup_steps(ids.size())+binary_lookup_steps(expected.size()));
                const OrdinaryReferenceEdge edge{ids.at(*parent),ids.at(key)};
                auto found=std::lower_bound(expected.begin(),expected.end(),edge,
                    [](const OrdinaryReferenceEdge& a,const OrdinaryReferenceEdge& b){
                        return a.from_record<b.from_record || (a.from_record==b.from_record && a.to_record<b.to_record);
                    });
                if(found==expected.end() || found->from_record!=edge.from_record || found->to_record!=edge.to_record)
                    throw std::invalid_argument("undeclared Minimal edge");
                seen[static_cast<std::size_t>(found-expected.begin())]=true;
            }
        } observer(indices,edges);
        const wire::MinimalComponents groups;
        V validator(decoded,groups,steps,wire::MinimalProjectionPolicy{},true,true);
        validator.observer_=&observer;validator.depth_limit_=budget.remaining().depth;
        std::vector<bool> roots(n);
        for(const auto& root:input.graph.roots){
            const auto* id=std::get_if<wire::MinimalHash>(&root.value);
            if(!id)return fail(Status::Unsupported);
            debit_validation_steps(steps,binary_lookup_steps(n));
            const auto found=indices.find(id->bytes);
            if(found==indices.end())return fail(Status::InsufficientInformation);
            if(roots[found->second])return fail(Status::Malformed);
            roots[found->second]=true;
            validator.steps_=steps;
            try {validator.identifier(root,0,nullptr);}catch(...){steps=validator.steps_;throw;}
            steps=validator.steps_;
        }
        if(validator.object_states_.size()!=n || std::find(observer.seen.begin(),observer.seen.end(),false)!=observer.seen.end())
            return fail(Status::Malformed);
        validator.observer_=nullptr;
        for(const auto& record:input.graph.records){
            const auto& id=std::get<wire::MinimalHash>(record.id.value);
            const auto& supplied=std::get<wire::MinimalTypeObject>(record.object);
            validator.steps_=steps;
            try {validator.object(supplied,0,nullptr);}catch(...){steps=validator.steps_;throw;}
            steps=validator.steps_;
            auto canonical=M::encode_ordinary_checked(decoded.at(id.bytes),bytes,steps);
            bytes-=canonical.size();
            if(canonical!=record.canonical)return fail(Status::Malformed);
            debit_validation_steps(steps,canonical.size());
            M::verify_hash(id.bytes,canonical);
            auto encoded=M::encode_ordinary_checked(supplied,bytes,steps);
            bytes-=encoded.size();
            if(encoded!=canonical)return fail(Status::Malformed);
        }
        candidate->graph.records.reserve(n);candidate->extents.reserve(n);
        for(const auto& record:input.graph.records){
            debit_validation_steps(steps,binary_lookup_steps(n));
            auto obj=decoded.extract(std::get<wire::MinimalHash>(record.id.value).bytes);
            candidate->extents.push_back({static_cast<std::uint32_t>(candidate->graph.records.size()),record.canonical.size()});
            candidate->graph.records.push_back({record.id,std::move(obj.mapped()),record.canonical});
        }
        out.state_=std::move(candidate);return Status::Ok;
    }catch(const ValidationStepsExceeded&){return fail(Status::BudgetExceeded);}
     catch(const std::bad_alloc&){return fail(Status::NoMemory);}
     catch(const std::length_error&){return fail(Status::LimitExceeded);}
     catch(const std::invalid_argument&){return fail(Status::Malformed);}
     catch(const std::out_of_range&){return fail(Status::Malformed);}
     catch(...){return fail(Status::Error);}
}

Status verify_closure(const ParsedTypeObjectSet& input,const IdentityPolicy& policy,
                      OperationBudget& budget,VerifiedTypeEvidence& out) noexcept {
    using X=wire::CompleteXcdr2Wire;
    const auto fail=[&](Status s){return identity_failure(s,budget);};
    if(!supported_identity_profile(policy)||!input.scc_groups.empty()||input.graph.roots.empty())
        return fail(Status::Unsupported);
    const auto n=input.graph.records.size(),m=input.ordinary_edges.size(),root_count=input.graph.roots.size();
    const auto max=(std::numeric_limits<std::size_t>::max)();
    if(!n)return fail(Status::InsufficientInformation);
    if(root_count>n)return fail(Status::Malformed);
    if(root_count>max/sizeof(TypeIdentifier) || n>(std::numeric_limits<std::uint32_t>::max)() || n>max/sizeof(TypeObjectRecord) ||
       n>max/sizeof(OrdinaryRecordExtent) || m>max/sizeof(OrdinaryReferenceEdge))
        return fail(Status::LimitExceeded);
    auto st=budget.charge(1,1,sizeof(VerifiedTypeEvidence::State));
    if(st==Status::Ok)st=budget.charge(n,n,n*sizeof(TypeObjectRecord));
    if(st==Status::Ok)st=budget.charge(n,n,n*sizeof(OrdinaryRecordExtent));
    if(st==Status::Ok)st=budget.charge(m,m,m*sizeof(OrdinaryReferenceEdge));
    if(st==Status::Ok)st=budget.charge(m,m,m); // conservative seen-bit logical extent
    if(st==Status::Ok)st=budget.charge(root_count,root_count,root_count*sizeof(TypeIdentifier));
    if(st==Status::Ok && root_count>1)st=budget.charge(n,n,n); // duplicate root witness
    if(st!=Status::Ok)return fail(st);
    if(std::holds_alternative<wire::MinimalHash>(input.graph.roots.front().value))
        return VerifiedTypeEvidence::verify_minimal(input,policy,budget,out);
    for(const auto& root:input.graph.roots){
        const auto* id=std::get_if<wire::CompleteHash>(&root.value);
        if(!id)return fail(Status::Unsupported);
        if(id->bytes==wire::EquivalenceHash{})return fail(Status::Malformed);
    }
    for(const auto& record:input.graph.records){
        const auto* id=std::get_if<wire::CompleteHash>(&record.id.value);
        if(!id || !std::holds_alternative<wire::CompleteTypeObject>(record.object))return fail(Status::Unsupported);
        if(id->bytes==wire::EquivalenceHash{} || record.canonical.empty())return fail(Status::Malformed);
        st=budget.charge(1,1,sizeof(wire::CompleteDependencies::value_type));
        if(st==Status::Ok)st=budget.charge(1,1,sizeof(std::pair<const wire::EquivalenceHash,std::uint32_t>));
        if(st==Status::Ok)st=budget.charge(1,1,sizeof(X::VisitStates::value_type));
        if(st==Status::Ok)st=budget.charge(record.canonical.size(),0,record.canonical.size());
        if(st!=Status::Ok)return fail(st);
    }
    // The legacy wire routines share a single remaining counter. Settle only
    // the actual debit on all exits, including failed validation. No other
    // step/byte charge is made while this local allowance is active.
    auto steps=budget.remaining().steps,bytes=budget.remaining().bytes;
    struct Settlement {
        OperationBudget& budget;std::size_t initial_steps,initial_bytes;
        std::size_t& steps;std::size_t& bytes;
        ~Settlement() noexcept {(void)budget.charge(initial_steps-steps,0,initial_bytes-bytes);}
    } settle{budget,steps,bytes,steps,bytes};
    try{
        auto expected=input.ordinary_edges;
        // Conservatively reserve comparison work before sorting.
        for(std::size_t i=0;i<m;++i)debit_validation_steps(steps,binary_lookup_steps(m));
        std::sort(expected.begin(),expected.end(),X::OrdinaryProofTraversal::edge_less);
        for(std::size_t i=0;i<m;++i){
            debit_validation_steps(steps,1);
            if(expected[i].from_record>=n||expected[i].to_record>=n||
               (i && !X::OrdinaryProofTraversal::edge_less(expected[i-1],expected[i])))
                return fail(Status::Malformed);
        }
        std::vector<bool> seen(m,false);
        wire::CompleteDependencies decoded;
        std::map<wire::EquivalenceHash,std::uint32_t> indices;
        for(std::size_t i=0;i<n;++i){
            const auto& record=input.graph.records[i];
            const auto& id=std::get<wire::CompleteHash>(record.id.value);
            debit_validation_steps(steps,binary_lookup_steps(indices.size()));
            if(!indices.emplace(id.bytes,static_cast<std::uint32_t>(i)).second)return fail(Status::Malformed);
            auto object=X::decode_object_candidate(X::range(record.canonical),bytes,steps);
            debit_validation_steps(steps,binary_lookup_steps(decoded.size()));
            decoded.emplace(id.bytes,std::move(object));
        }
        X::VisitStates states;
        X::OrdinaryProofTraversal proof{input,indices,expected,seen,budget};
        std::vector<bool> root_seen(root_count>1?n:0,false);
        for(const auto& root:input.graph.roots){
            const auto& id=std::get<wire::CompleteHash>(root.value);
            debit_validation_steps(steps,binary_lookup_steps(indices.size()));
            const auto found=indices.find(id.bytes);
            if(found==indices.end())return fail(Status::InsufficientInformation);
            if(root_count>1){
                if(root_seen[found->second])return fail(Status::Malformed);
                root_seen[found->second]=true;
            }
            X::verify_ordinary(id.bytes,decoded,states,bytes,steps,0,nullptr,nullptr,&proof);
        }
        if(states.size()!=n)return fail(Status::Malformed);
        for(const auto hit:seen){debit_validation_steps(steps,1);if(!hit)return fail(Status::Malformed);}
        auto candidate=std::make_shared<VerifiedTypeEvidence::State>();
        candidate->scope={EquivalenceSelection::Complete,OrderingEvidence::NotRequired,policy.profile};
        candidate->graph.roots=input.graph.roots;
        candidate->graph.records.reserve(n);candidate->extents.reserve(n);
        for(std::size_t i=0;i<n;++i){
            debit_validation_steps(steps,1);
            const auto& record=input.graph.records[i];
            const auto& id=std::get<wire::CompleteHash>(record.id.value);
            debit_validation_steps(steps,binary_lookup_steps(decoded.size()));
            auto node=decoded.extract(id.bytes);
            candidate->graph.records.push_back({record.id,std::move(node.mapped()),record.canonical});
            candidate->extents.push_back({static_cast<std::uint32_t>(i),record.canonical.size()});
        }
        candidate->edges=std::move(expected);
        out.state_=std::move(candidate);return Status::Ok;
    }catch(const X::ProofBudgetFailure&){return fail(Status::BudgetExceeded);}
     catch(const ValidationStepsExceeded&){return fail(Status::BudgetExceeded);}
     catch(const std::bad_alloc&){return fail(Status::NoMemory);}
     catch(const std::length_error&){return fail(Status::LimitExceeded);}
     catch(const std::invalid_argument&){return fail(Status::Malformed);}
     catch(const std::out_of_range&){return fail(Status::Malformed);}
     catch(...){return fail(Status::Error);}
}
Status finalize_identity(ParsedTypeObjectSet& plan,const IdentityPolicy& policy,
                         std::size_t record_bytes,std::size_t record_steps,
                         OperationBudget& budget,VerifiedTypeEvidence& out) noexcept {
    if(!record_bytes || !record_steps)return Status::InvalidArgument;
    if(!plan.scc_groups.empty())return Status::Unsupported;
    try{
        using Bytes=std::vector<std::uint8_t>;
        std::vector<Bytes> encoded;
        const auto n=plan.graph.records.size();
        if(n>encoded.max_size())return Status::LimitExceeded;
        auto st=budget.charge(n,n,n*sizeof(Bytes));if(st!=Status::Ok)return st;
        encoded.reserve(n);
        if(!plan.graph.roots.empty() &&
           std::holds_alternative<wire::MinimalHash>(plan.graph.roots.front().value)){
            // Validate each DTO with its complete dependency catalog before
            // encoding. Reserve all nodes before moving any owned DTO.
            using Catalog=wire::MinimalDependencies;
            using Object=wire::MinimalTypeObject;
            static_assert(std::is_nothrow_move_assignable_v<Object>);
            Catalog catalog;
            std::vector<Object*> order;
            if(n>catalog.max_size() || n>order.max_size())return Status::LimitExceeded;
            st=budget.charge(n,n,n*sizeof(Object*));if(st!=Status::Ok)return st;
            order.reserve(n);
            for(const auto& record:plan.graph.records){
                const auto* id=std::get_if<wire::MinimalHash>(&record.id.value);
                if(!id || !std::holds_alternative<Object>(record.object))return Status::Unsupported;
                st=budget.charge(binary_lookup_steps(n),1,sizeof(Catalog::value_type));
                if(st!=Status::Ok)return st;
                auto inserted=catalog.try_emplace(id->bytes);
                if(!inserted.second)return Status::Malformed;
                order.push_back(&inserted.first->second);
            }
            struct Restore {
                ObjectGraph& graph;
                const std::vector<Object*>& objects;
                ~Restore() noexcept {
                    for(std::size_t i=0;i<objects.size();++i)
                        std::get<Object>(graph.records[i].object)=std::move(*objects[i]);
                }
            };
            for(std::size_t i=0;i<n;++i)
                *order[i]=std::move(std::get<Object>(plan.graph.records[i].object));
            const Restore restore{plan.graph,order};
            for(std::size_t i=0;i<n;++i){
                st=budget.charge(record_steps,1,record_bytes);if(st!=Status::Ok)return st;
                auto body=wire::MinimalXcdr2Wire::encode_object(*order[i],catalog,record_bytes,record_steps);
                const auto& prior=plan.graph.records[i].canonical;
                if(!prior.empty() && prior!=body)return Status::Malformed;
                encoded.push_back(std::move(body));
            }
        }else{
            for(const auto& record:plan.graph.records){
                const auto* object=std::get_if<wire::CompleteTypeObject>(&record.object);
                if(!object || !std::holds_alternative<wire::CompleteHash>(record.id.value))
                    return Status::Unsupported;
                st=budget.charge(record_steps,1,record_bytes);if(st!=Status::Ok)return st;
                auto body=wire::CompleteXcdr2Wire::encode_wire_object(*object,record_bytes,record_steps);
                if(!record.canonical.empty() && record.canonical!=body)return Status::Malformed;
                encoded.push_back(std::move(body));
            }
        }
        for(std::size_t i=0;i<n;++i)plan.graph.records[i].canonical.swap(encoded[i]);
        st=verify_closure(plan,policy,budget,out);
        if(st!=Status::Ok){
            for(std::size_t i=0;i<n;++i)plan.graph.records[i].canonical.swap(encoded[i]);
        }
        return st;
    }catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(const std::length_error&){return Status::LimitExceeded;}
     catch(...){return Status::Malformed;}
}
} // namespace dds::xtypes::detail
