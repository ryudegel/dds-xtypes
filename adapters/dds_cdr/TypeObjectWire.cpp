#include "MinimalXcdr2Wire.hpp"
#include "CompleteXcdr2Wire.hpp"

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
        std::vector<MinimalOrdinaryWireEvidence::Dependency> extents;
        std::vector<std::uint8_t> canonical;
        auto object=decode_and_verify_ordinary(id,received,dependencies,max_bytes,steps,&extents,&canonical);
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

} // namespace dds::xtypes::type_object_preview
