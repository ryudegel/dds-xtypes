#pragma once

#include "OrdinaryWireEvidence.hpp"
#include "TypeIdentifierWireExtent.hpp"
#include <dds/cdr/ValueCodec.h>
#include <dds/cdr/Xcdr2Codec.h>
#include <dds/xtypes/detail/MinimalTypeObject.hpp>

#include <algorithm>
#include <cstring>
#include <limits>

namespace dds::xtypes::type_object_preview {

// Annex B decoded TypeObject를 dds-cdr Core의 XCDR2 LE로 직렬화한다.
// §7.3.4.5 해시 대상은 encapsulation이 없는 TypeObject 본문이다.
class MinimalXcdr2Wire {
    using Kind=detail::Kind;
    using Result=MinimalEquivalenceResult;
    using Validator=MinimalDependencyValidator;
public:
    static std::vector<std::uint8_t> encode_object(const MinimalTypeObject& object,
            const MinimalDependencies& dependencies={},std::size_t max_bytes=64u*1024u*1024u,
            std::size_t steps=1000000) {
        const MinimalComponents components;
        Validator validator(dependencies,components,steps,MinimalProjectionPolicy{},true);
        validator.object(object,0,nullptr);
        return encode_validated(object,max_bytes);
    }

    // 이미 지원되는 ordinary DTO의 canonical 본문에서만 Minimal hash를 계산한다.
    // 의존성 bytes/SCC를 검증하는 receive evidence 진입점과는 별도다.
    static MinimalHash canonical_hash(const MinimalTypeObject& object,
            const MinimalDependencies& dependencies={},std::size_t max_bytes=64u*1024u*1024u,
            std::size_t steps=1000000) {
        const MinimalComponents components;
        Validator validator(dependencies,components,steps,MinimalProjectionPolicy{},true);
        validator.object(object,0,nullptr);
        const auto bytes=encode_ordinary_checked(object,max_bytes,validator.steps_);
        debit_read(validator.steps_,bytes.size());
        const std::string_view body(reinterpret_cast<const char*>(bytes.data()),bytes.size());
        return {equivalence_hash_bytes(body)};
    }

    // Standalone identifier는 variant shape만 검증한다. 객체 closure evidence를 발행하지 않는다.
    static std::vector<std::uint8_t> encode_identifier(const TypeIdentifier& id,
            TypeIdentifierEdition edition,std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        require_valid_wire(valid_identifier_edition(edition));
        validate_identifier_shape(id,steps,0,false,false,true,edition);
        MinimalXcdr2Wire writer(max_bytes);
        writer.identifier(id);
        return writer.output();
    }

    // Minimal 도메인의 TypeIdentifier 한 개를 바이트 범위 전체에서 읽는다.
    // 참조 대상의 도달성 및 hash 검증은 객체 수신 후 수행한다.
    static TypeIdentifier decode_identifier(std::string_view received,std::size_t max_bytes=64u*1024u*1024u,
            std::size_t steps=1000000) {
        return decode_identifier(received,TypeIdentifierEdition::PdfAnnexB13,max_bytes,steps);
    }

    static TypeIdentifier decode_identifier(std::string_view received,TypeIdentifierEdition edition,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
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

    static DecodedTypeIdentifierPrefix decode_identifier_prefix(std::string_view received,std::size_t extent,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        const auto prefix=type_identifier_prefix(received,extent);
        return {decode_identifier(prefix,max_bytes,steps),extent};
    }

    // 지원하는 ordinary TypeObject는 검증된 본문과 identity만 게시한다.
    static MinimalTypeObject decode_object(const MinimalHash& id,std::string_view received,
            const MinimalDependencies& dependencies={},std::size_t max_bytes=64u*1024u*1024u,
            std::size_t steps=1000000) {
        return decode_and_verify_ordinary(id,received,dependencies,max_bytes,steps,nullptr);
    }

    // 혼합 조회의 ordinary 후보만 읽는다. 검증에는 원본과 전체 카탈로그가 필요하다.
    static MinimalTypeObject decode_object_candidate(std::string_view received,
            std::size_t max_bytes,std::size_t& steps) {
        if(received.size()>max_bytes)throw std::length_error("Minimal object wire size limit");
        MinimalXcdr2Wire reader(max_bytes);
        require_valid_wire(reader.buffer_.borrow_input(
            reinterpret_cast<const std::uint8_t*>(received.data()),received.size()));
        auto object=reader.read_type_object(steps);
        require_valid_wire(reader.buffer_.remaining()==0);
        return object;
    }

    // 의존 객체의 본문을 읽기 위한 wire-only 경계. 정규 바이트와 해시만
    // 확인하며 이 결과 자체로 ordinary closure 또는 등록 증거를 발행하지 않는다.
    static MinimalTypeObject decode_wire_object(const MinimalHash& id,std::string_view received,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        auto object=decode_object_candidate(received,max_bytes,steps);
        const auto canonical=encode_ordinary_checked(object,max_bytes,steps);
        debit_read(steps,received.size());
        require_valid_wire(matches_received(canonical,received));
        debit_read(steps,canonical.size());
        verify_hash(id.bytes,canonical);
        return object;
    }

    static MinimalOrdinaryWireEvidence decode_ordinary_evidence(const MinimalHash& id,
            std::string_view received,const MinimalDependencies& dependencies={},
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        std::vector<MinimalOrdinaryWireEvidence::Dependency> extents;
        std::vector<std::uint8_t> canonical;
        auto object=decode_and_verify_ordinary(id,received,dependencies,max_bytes,steps,&extents,&canonical);
        for (const auto& dep:extents)
            if (dep.id.bytes==id.bytes) throw std::invalid_argument("recursive direct Minimal hash");
        return MinimalOrdinaryWireEvidence(id,std::move(canonical),std::move(object),std::move(extents));
    }

    /** @brief SCC 의존성을 가진 ordinary Minimal 본문 후보를 생성한다.
     * @note DTO 구조/도달 참조 검사만 수행하며 hash 증거는 발행하지 않는다.
     */
    static std::vector<std::uint8_t> encode_object_with_components(const MinimalTypeObject& object,
            const MinimalDependencies& dependencies,const MinimalComponents& components,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        Validator validator(dependencies,components,steps,MinimalProjectionPolicy{},true,true);
        validator.object(object,0,nullptr);
        return encode_ordinary_checked(object,max_bytes,validator.steps_);
    }

    /** @brief ordinary Minimal root의 실제 본문/해시 및 전체 혼합 카탈로그를 검증한다.
     * @return 검증된 root DTO. SCC의 FQN 순서 및 원본 의존 bytes는 별도 증거다.
     * @note root 중복/누락/과잉/순환은 invalid_argument, 한도는 length_error.
     */
    static MinimalTypeObject decode_object_with_components(const MinimalHash& id,
            std::string_view received,const MinimalDependencies& dependencies,const MinimalComponents& components,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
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

    /** @brief 검증된 Minimal 카탈로그와 실제 수신된 resolved 본문을 비교한다.
     * @note 수신 뷰 수명은 호출자가 보장한다. sequence extent와 광고 크기를 혼동하지 않는다.
     */
    static void match_catalog_received(const MinimalDependencies& ordinary,const MinimalComponents& components,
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

    // 별도 수신기에서 해석한 ordinary TypeObject와 수신 본문을 대조한다.
    // hash는 본문 전체에 적용하며, 도달 가능한 ordinary 의존성도 검증한다.
    static void verify_object_bytes(const MinimalHash& id,const MinimalTypeObject& decoded,std::string_view received,
            const MinimalDependencies& dependencies={},std::size_t max_bytes=64u*1024u*1024u,
            std::size_t steps=1000000) {
        verify_ordinary_bytes(id,decoded,received,dependencies,max_bytes,steps,nullptr);
    }

    // §7.3.4.9.2의 전달 순서와 index를 사용한다. Minimal 레코드에는
    // 정규 이름 순서를 독립 검증하는 데 필요한 FQN이 없다.
    static std::vector<std::uint8_t> encode_ordered_component_for_hash(const MinimalComponentMemberId& member,
            const MinimalDependencies& dependencies,const MinimalComponents& components,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
        Validator validator(dependencies,components,steps,MinimalProjectionPolicy{},true);
        validator.identifier({member},0,nullptr);
        return encode_component_metered(components.at(member.component.bytes),&member.component.bytes,
            max_bytes,validator.steps_);
    }

    /** @brief 검증할 카탈로그에서 실제 resolved group sequence를 생성한다.
     * @note 정규 hash 및 정확한 도달 폐쇄를 먼저 검증한다. 광고 extent와 별개다.
     */
    static std::vector<std::uint8_t> encode_ordered_component_resolved(
            const MinimalComponentMemberId& member,const MinimalDependencies& dependencies,
            const MinimalComponents& components,std::size_t max_bytes=64u*1024u*1024u,
            std::size_t steps=1000000) {
        verify_ordered_component_checked(member,dependencies,components,steps,max_bytes,true,true,true);
        return encode_component_metered(components.at(member.component.bytes),nullptr,max_bytes,steps);
    }

    static void verify_ordered_component(const MinimalComponentMemberId& member,
            const MinimalDependencies& dependencies,const MinimalComponents& components,
            std::size_t steps=1000000,std::size_t max_bytes=64u*1024u*1024u,
            bool require_aggregate_recursion=false) {
        verify_ordered_component_checked(member,dependencies,components,steps,max_bytes,require_aggregate_recursion);
    }

    // 조회 group(index 0)의 길이·XCDR2 프레임만 검사한다. 검증된 증거는 발급하지 않는다.
    static std::vector<MinimalTypeObject> decode_component_candidate(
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

    // 순서가 주어진 resolved SCC 본문을 기존 카탈로그에 수신한다.
    // zero-hash는 해시 계산용 표현이며 이 수신 계약에서는 허용하지 않는다.
    // 호출자는 카탈로그의 배타적 접근을 보장한다. 실패 시 기존 상태를 복원한다.
    // FQN이 없는 Minimal 본문만으로는 이름 기반 정규 순서를 증명하지 않는다.
    static void receive_ordered_component(const MinimalComponentMemberId& member,
            std::string_view received,const MinimalDependencies& dependencies,MinimalComponents& components,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000) {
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

    // 양쪽의 도달 가능한 일반 TypeObject 해시를 각각 재계산한다.
    // SCC가 도달하거나 식별자 비교가 불확정이면 동등성 증거를 반환하지 않는다.
    static Result check_equivalence(const TypeIdentifier& left,const MinimalDependencies& left_objects,
            const TypeIdentifier& right,const MinimalDependencies& right_objects,
            const MinimalComponents& left_components={},const MinimalComponents& right_components={},
            std::size_t steps=1000000,std::size_t max_bytes=64u*1024u*1024u) {
        Validator l(left_objects,left_components,steps,MinimalProjectionPolicy{},true);
        Validator r(right_objects,right_components,steps,MinimalProjectionPolicy{},true);
        l.identifier(left,0,nullptr);
        r.identifier(right,0,nullptr);
        const bool left_verified=verify_closure(l,max_bytes);
        const bool right_verified=verify_closure(r,max_bytes);
        if (!left_verified || !right_verified) return Result::Indeterminate;
        return MinimalEquivalence::compare_identifiers(left,right,steps);
    }
    // §7.2.4.3–4. 두 도달 그래프의 hash를 검증한 경우에만 동일
    // TypeIdentifier가 일반/strong assignability의 긍정 근거가 된다.
    static MinimalCompatibility check_nested_assignability(const TypeIdentifier& reader,
            const MinimalDependencies& reader_objects,const TypeIdentifier& writer,
            const MinimalDependencies& writer_objects,MinimalEncodingVersion encoding,
            const MinimalComponents& reader_components={},const MinimalComponents& writer_components={},
            std::size_t steps=1000000,std::size_t max_bytes=64u*1024u*1024u,
            const MinimalEnumEvidenceCatalog& reader_enums={},const MinimalEnumEvidenceCatalog& writer_enums={}) {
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
private:
    // 동일한 Core framing/identifier 경로를 Complete adapter에서도 재사용한다.
    friend class CompleteXcdr2Wire;
    friend class TypeInformationWire;
    friend class CompleteXcdr2;
    friend class MinimalXcdr2;
    explicit MinimalXcdr2Wire(std::size_t max_bytes,const EquivalenceHash* local_component=nullptr,
                              cdr::Endianness endian=cdr::Endianness::LITTLE)
        :buffer_(cdr::CdrVersion::XCDR2,endian,max_bytes),local_component_(local_component) {
        // Minimal/Complete 및 SCC 정규 본문은 동일 XCDR2 LE/strict text에서
        // 시작한다. caller가 개별 경로의 Core 검증 모드를 선택하지 않는다.
        require_valid_wire(buffer_.set_string_validation(cdr::StringValidation::Strict));
    }

    static void verify_hash(const EquivalenceHash& expected,const std::vector<std::uint8_t>& bytes) {
        const std::string_view range(reinterpret_cast<const char*>(bytes.data()),bytes.size());
        if (equivalence_hash_bytes(range)!=expected)
            throw std::invalid_argument("Minimal TypeObject EquivalenceHash mismatch");
    }
    static MinimalTypeObject decode_and_verify_ordinary(const MinimalHash& id,std::string_view received,
            const MinimalDependencies& dependencies,std::size_t max_bytes,std::size_t steps,
            std::vector<MinimalOrdinaryWireEvidence::Dependency>* extents,
            std::vector<std::uint8_t>* retained_bytes=nullptr) {
        if (received.size()>max_bytes) throw std::length_error("Minimal TypeObject received byte limit");
        MinimalXcdr2Wire reader(max_bytes);
        require_valid_wire(reader.buffer_.borrow_input(
            reinterpret_cast<const std::uint8_t*>(received.data()),received.size()));
        // Root decode 이후 ordinary validation/re-encode가 같은 잔여 작업량을 받는다.
        auto object=reader.read_type_object(steps);
        require_valid_wire(reader.buffer_.remaining()==0);
        verify_ordinary_bytes(id,object,received,dependencies,max_bytes,steps,extents,retained_bytes);
        return object;
    }
    static void verify_ordinary_bytes(const MinimalHash& id,const MinimalTypeObject& decoded,
            std::string_view received,const MinimalDependencies& dependencies,std::size_t max_bytes,std::size_t steps,
            std::vector<MinimalOrdinaryWireEvidence::Dependency>* extents,
            std::vector<std::uint8_t>* retained_bytes=nullptr) {
        if (received.size()>max_bytes) throw std::length_error("Minimal TypeObject received byte limit");
        const MinimalComponents components;
        Validator validator(dependencies,components,steps,MinimalProjectionPolicy{},true);
        validator.object(decoded,0,nullptr);
        auto& remaining=validator.steps_;
        auto canonical=encode_ordinary_checked(decoded,max_bytes,remaining);
        debit_read(remaining,received.size());
        if (!matches_received(canonical,received))
            throw std::invalid_argument("received Minimal TypeObject differs from its canonical XCDR2 value");
        debit_read(remaining,canonical.size());
        verify_hash(id.bytes,canonical);
        max_bytes-=canonical.size();
        verify_objects(validator,max_bytes,extents,&remaining);
        if(retained_bytes) *retained_bytes=std::move(canonical);
    }
    static std::vector<std::uint8_t> encode_ordinary_checked(const MinimalTypeObject& object,
            std::size_t max_bytes,std::size_t& steps) {
        // 검증된 DTO도 canonical bytes 수만큼 일을 하므로, 쓰기 전에
        // 남은 작업량으로 Core writer 출력을 제한하고 실제 생성량을 차감한다.
        auto encoded=encode_validated(object,(std::min)(max_bytes,steps));
        debit_read(steps,encoded.size());
        return encoded;
    }
    static void verify_objects(const Validator& validator,std::size_t& remaining_bytes,
            std::vector<MinimalOrdinaryWireEvidence::Dependency>* extents=nullptr,
            std::size_t* remaining_steps=nullptr) {
        for (const auto& state:validator.object_states_) {
            const auto& object=validator.objects_.at(state.first);
            const auto bytes=remaining_steps?encode_ordinary_checked(object,remaining_bytes,*remaining_steps):
                encode_validated(object,remaining_bytes);
            if(remaining_steps)debit_read(*remaining_steps,bytes.size());
            verify_hash(state.first,bytes);
            remaining_bytes-=bytes.size();
            if (extents) extents->push_back({MinimalHash{state.first},bytes.size()});
        }
    }
    static bool verify_closure(const Validator& validator,std::size_t remaining_bytes) {
        if (!validator.component_states_.empty()) return false;
        verify_objects(validator,remaining_bytes);
        return true;
    }

    static std::vector<std::uint8_t> encode_validated(const MinimalTypeObject& object,std::size_t max_bytes) {
        MinimalXcdr2Wire writer(max_bytes);
        writer.type_object(object);
        return writer.output();
    }
    static std::size_t chunks(std::size_t bytes) noexcept {return bytes/64+(bytes%64!=0);}

    static std::vector<std::uint8_t> encode_component_metered(const std::vector<MinimalTypeObject>& objects,
            const EquivalenceHash* local_component,std::size_t max_bytes,std::size_t& steps) {
        // Core writer 크기 상한과 남은 64-byte work block을 동시에 적용한다.
        const auto max=(std::numeric_limits<std::size_t>::max)();
        const auto work_bytes=steps>max/64?max:steps*64;
        auto bytes=encode_component(objects,local_component,(std::min)(work_bytes,max_bytes));
        debit_read(steps,chunks(bytes.size()));
        return bytes;
    }

    static void verify_ordered_component_checked(const MinimalComponentMemberId& member,
            const MinimalDependencies& dependencies,const MinimalComponents& components,
            std::size_t& steps,std::size_t max_bytes,bool require_aggregate_recursion,
            bool exact_ordinary_catalog=false,bool exact_multi_component_catalog=false) {
        Validator validator(dependencies,components,steps,MinimalProjectionPolicy{},true,require_aggregate_recursion);
        validator.identifier({member},0,nullptr);
        // 기존 단일 SCC 계약은 유지한다. 다중 SCC 경로는 명시적으로
        // 양쪽 카탈로그의 모든 항목이 실제 도달했는지 확인한다.
        if(exact_ordinary_catalog)
            require_valid_wire(validator.object_states_.size()==dependencies.size() &&
                (exact_multi_component_catalog?validator.component_states_.size()==components.size():
                    validator.component_states_.size()==1 && components.size()==1));
        auto& work=validator.steps_;
        verify_mixed_dependencies(validator,max_bytes,work);
        steps=work;
    }

    // ordinary/SCC root가 공통 사용. 정규 의존 extent를 한 번씩 차감한다.
    static void verify_mixed_dependencies(const Validator& validator,std::size_t max_bytes,std::size_t& work) {
        verify_objects(validator,max_bytes,nullptr,&work);
        for(const auto& state:validator.component_states_){
            const auto bytes=encode_component_metered(validator.components_.at(state.first),&state.first,max_bytes,work);
            // MD5 길이 패딩까지 포함해 별도 작업량을 차감한다.
            debit_read(work,bytes.size()/64+(bytes.size()%64<56?1u:2u));
            verify_hash(state.first,bytes);
            max_bytes-=bytes.size();
        }
    }
    static std::vector<std::uint8_t> encode_component(const std::vector<MinimalTypeObject>& objects,
            const EquivalenceHash* local_component,std::size_t max_bytes) {
        MinimalXcdr2Wire writer(max_bytes,local_component);
        writer.delimited([&] {
            writer.count(objects.size());
            for (const auto& object:objects) writer.type_object(object);
        });
        return writer.output();
    }
    void type_object(const MinimalTypeObject& object) {
        delimited([&] {
            scalar(std::uint8_t{0xf1});
            std::visit([&](const auto& value) {write(value);},object);
        });
    }
    std::vector<std::uint8_t> output() {
        std::vector<std::uint8_t> bytes;
        if (!buffer_.exchange_output(bytes)) throw std::logic_error("Minimal TypeObject output state");
        return bytes;
    }

    static bool matches_received(const std::vector<std::uint8_t>& canonical,std::string_view received) {
        return canonical.size()==received.size() && (canonical.empty() ||
            std::memcmp(canonical.data(),received.data(),canonical.size())==0);
    }
    static void require_valid_wire(bool valid) {
        if (!valid) throw std::invalid_argument("invalid or unsupported TypeObject XCDR2 wire data");
    }
    static void debit_read(std::size_t& steps,std::size_t count) {
        if (steps<count) throw std::length_error("TypeIdentifier decode work limit");
        steps-=count;
    }
    template<class Scalar> Scalar read_scalar() {
        Scalar value{};
        require_valid_wire(buffer_.read_scalar(&value,sizeof(value)));
        return value;
    }
    template<std::size_t Size> std::array<std::uint8_t,Size> read_octets() {
        std::array<std::uint8_t,Size> bytes{};
        require_valid_wire(buffer_.read_bytes(bytes.data(),bytes.size()));
        return bytes;
    }
    template<class Body> void read_frame(Body read_body) {
        std::size_t end=0;
        require_valid_wire(cdr::Xcdr2Codec::read_delimited(buffer_,end));
        const cdr::CdrBuffer::ScopedReadLimit limit(buffer_,end);
        require_valid_wire(limit.valid());
        read_body();
        require_valid_wire(buffer_.remaining()==0);
    }
    // group 식별자는 TypeInformation의 명시 전용 경계에서만 index 0을 허용한다.
    template<class Member> Member read_component_identifier(std::uint8_t domain,bool group=false) {
        Member result{};
        read_frame([&] {
            require_valid_wire(read_scalar<std::uint8_t>()==domain);
            result.component.bytes=read_octets<14>();
            result.length=read_scalar<std::int32_t>();
            result.index=read_scalar<std::int32_t>();
            require_valid_wire(result.length>=2 && (group?result.index==0:
                result.index>=1 && result.index<=result.length) && result.component.bytes!=EquivalenceHash{});
        });
        return result;
    }
    std::vector<std::uint32_t> read_bounds(bool wide,bool array,std::size_t& steps) {
        const auto count=array?read_scalar<std::uint32_t>():1u;
        require_valid_wire(count>=1 && count<=32);
        debit_read(steps,count);
        std::vector<std::uint32_t> bounds;
        bounds.reserve(count);
        for (std::uint32_t i=0;i<count;++i) {
            const auto bound=wide?read_scalar<std::uint32_t>():read_scalar<std::uint8_t>();
            require_valid_wire(!array || bound>0);
            bounds.push_back(bound);
        }
        return bounds;
    }
    static bool valid_identifier_edition(TypeIdentifierEdition edition) noexcept {
        return edition==TypeIdentifierEdition::PdfAnnexB13 || edition==TypeIdentifierEdition::MachineIdl20190301 ||
            edition==TypeIdentifierEdition::RequireAgreement;
    }
    static bool primitive_identifier(Kind kind,TypeIdentifierEdition edition) noexcept {
        return detail::is_primitive(kind) && (edition==TypeIdentifierEdition::PdfAnnexB13 ||
            (kind!=Kind::Int8 && kind!=Kind::UInt8));
    }

    // Wire syntax와 domain만 검증한다. SCC membership/closure와 hash 검증은 상위 경계다.
    static bool validate_identifier_shape(const TypeIdentifier& id,std::size_t& steps,std::size_t depth,
            bool complete,bool allow_none,bool allow_scc,TypeIdentifierEdition edition=TypeIdentifierEdition::PdfAnnexB13) {
        if(depth>64)throw std::length_error("TypeIdentifier depth limit");
        debit_read(steps,1);
        if(const auto* kind=std::get_if<Kind>(&id.value)){
            require_valid_wire(primitive_identifier(*kind,edition) || (allow_none && *kind==Kind::None));
            return false;
        }
        if(const auto* str=std::get_if<StringIdentifier>(&id.value)){
            require_valid_wire(str->discriminator>=0x70 && str->discriminator<=0x73 &&
                ((str->discriminator&1u)?str->bound>255:str->bound<=255));
            return false;
        }
        if(std::holds_alternative<CompleteHash>(id.value) || std::holds_alternative<MinimalHash>(id.value)){
            require_valid_wire(complete==std::holds_alternative<CompleteHash>(id.value));
            return true;
        }
        const auto validate_scc=[&](const auto& scc,bool domain){
            require_valid_wire(allow_scc && complete==domain && scc.length>=2 &&
                scc.index>=1 && scc.index<=scc.length && scc.component.bytes!=EquivalenceHash{});
        };
        if(const auto* scc=std::get_if<CompleteComponentMemberId>(&id.value)){
            validate_scc(*scc,true);return true;
        }
        if(const auto* scc=std::get_if<MinimalComponentMemberId>(&id.value)){
            validate_scc(*scc,false);return true;
        }
        const auto* collection=std::get_if<TypeIdentifier::PlainCollection>(&id.value);
        require_valid_wire(collection!=nullptr);
        const auto family=collection->discriminator&0xfeu;
        const bool map=family==0xa0u,array=family==0x90u,large=(collection->discriminator&1u)!=0;
        require_valid_wire((map || array || family==0x80u) && collection->children.size()==(map?2u:1u) &&
            (array?(!collection->bounds.empty() && collection->bounds.size()<=32):collection->bounds.size()==1) &&
            valid_collection_flags(collection->element_flags) &&
            (map?valid_collection_flags(collection->key_flags):collection->key_flags==0));
        debit_read(steps,collection->bounds.size());
        for(auto bound:collection->bounds)require_valid_wire((large || bound<=255) && (!array || bound>0));
        bool hashes=false;
        for(const auto& child:collection->children)
            hashes=validate_identifier_shape(child,steps,depth+1,complete,false,allow_scc,edition) || hashes;
        require_valid_wire(collection->equivalence_kind==(hashes?(complete?0xf2:0xf1):0xf3));
        return hashes;
    }

    struct DecodedIdentifier {
        TypeIdentifier id;
        bool hash_dependent;
    };
    DecodedIdentifier read_identifier(std::size_t depth,std::size_t& steps,bool allow_none=false,
            bool complete=false,TypeIdentifierEdition edition=TypeIdentifierEdition::PdfAnnexB13) {
        if (depth>64) throw std::length_error("TypeIdentifier decode depth limit");
        debit_read(steps,1);
        const auto tag=read_scalar<std::uint8_t>();
        const auto kind_tag=static_cast<Kind>(tag);
        if (primitive_identifier(kind_tag,edition) || (allow_none && kind_tag==Kind::None)) return {{kind_tag},false};
        if (!complete && tag==0xf1) return {{MinimalHash{read_octets<14>()}},true};
        if (complete && tag==0xf2) return {{CompleteHash{read_octets<14>()}},true};
        if (tag==0xb0) {
            if (complete) return {{read_component_identifier<CompleteComponentMemberId>(0xf2)},true};
            return {{read_component_identifier<MinimalComponentMemberId>(0xf1)},true};
        }
        const bool large=(tag&1u)!=0;
        if (tag>=0x70 && tag<=0x73) {
            const auto bound=large?read_scalar<std::uint32_t>():read_scalar<std::uint8_t>();
            require_valid_wire(!large || bound>255);
            return {{StringIdentifier{tag,bound}},false};
        }

        const auto family=tag&0xfeu;
        const bool map=family==0xa0u,array=family==0x90u;
        require_valid_wire(map || array || family==0x80u);
        TypeIdentifier::PlainCollection collection{
            tag,read_scalar<std::uint8_t>(),read_scalar<std::uint16_t>(),0,{},{}};
        require_valid_wire(valid_collection_flags(collection.element_flags));
        collection.bounds=read_bounds(large,array,steps);

        auto element=read_identifier(depth+1,steps,false,complete,edition);
        collection.children.push_back(std::move(element.id));
        bool hash_dependent=element.hash_dependent;
        if (map) {
            collection.key_flags=read_scalar<std::uint16_t>();
            require_valid_wire(valid_collection_flags(collection.key_flags));
            auto key=read_identifier(depth+1,steps,false,complete,edition);
            collection.children.push_back(std::move(key.id));
            hash_dependent=hash_dependent || key.hash_dependent;
        }
        require_valid_wire(collection.equivalence_kind==(hash_dependent?(complete?0xf2:0xf1):0xf3));
        return {{std::move(collection)},hash_dependent};
    }
    static bool valid_collection_flags(std::uint16_t flags) {
        return !(flags&~7u) && (flags&3u)!=0;
    }

    void read_element(std::uint16_t& flags,TypeIdentifier& type,std::size_t& steps) {
        read_frame([&] {
            flags=read_scalar<std::uint16_t>();
            type=read_identifier(0,steps).id;
        });
    }
    std::uint32_t read_sequence_count(std::size_t& steps) {
        const auto count=read_scalar<std::uint32_t>();
        // 이 수신 경로의 모든 sequence 원소에는 DHEADER 또는 32비트 값이 있다.
        require_valid_wire(count<=buffer_.remaining()/4);
        debit_read(steps,count);
        return count;
    }
    template<class Member,class ReadMember>
    std::vector<Member> read_members(std::size_t& steps,ReadMember read_member) {
        std::vector<Member> members;
        read_frame([&] {
            const auto count=read_sequence_count(steps);
            members.reserve(count);
            for (std::uint32_t i=0;i<count;++i) {
                Member member{};
                read_frame([&] {read_member(member);});
                members.push_back(std::move(member));
            }
        });
        return members;
    }
    MinimalStructType read_structure(std::size_t& steps) {
        MinimalStructType structure{};
        structure.flags=read_scalar<std::uint16_t>();
        read_frame([&] {structure.base=read_identifier(0,steps,true).id;});
        structure.members=read_members<MinimalStructMember>(steps,[&](auto& member) {
            member.id=read_scalar<std::uint32_t>();
            member.flags=read_scalar<std::uint16_t>();
            member.type=read_identifier(0,steps).id;
            member.name_hash=read_octets<4>();
        });
        return structure;
    }
    MinimalUnionType read_union(std::size_t& steps) {
        MinimalUnionType union_type{};
        union_type.flags=read_scalar<std::uint16_t>();
        read_frame([] {});
        read_element(union_type.discriminator_flags,union_type.discriminator,steps);
        union_type.members=read_members<MinimalUnionMember>(steps,[&](auto& member) {
            member.id=read_scalar<std::uint32_t>();
            member.flags=read_scalar<std::uint16_t>();
            member.type=read_identifier(0,steps).id;
            const auto count=read_sequence_count(steps);
            member.labels.reserve(count);
            for (std::uint32_t i=0;i<count;++i) member.labels.push_back(read_scalar<std::int32_t>());
            member.name_hash=read_octets<4>();
        });
        return union_type;
    }
    std::uint16_t read_bit_bound() {
        std::uint16_t bit_bound=0;
        read_frame([&] {bit_bound=read_scalar<std::uint16_t>();});
        return bit_bound;
    }
    MinimalEnumeratedType read_enumeration(std::size_t& steps) {
        MinimalEnumeratedType enumeration{};
        enumeration.flags=read_scalar<std::uint16_t>();
        enumeration.bit_bound=read_bit_bound();
        enumeration.literals=read_members<MinimalEnumeratedLiteral>(steps,[&](auto& literal) {
            read_frame([&] {
                literal.value=read_scalar<std::int32_t>();
                literal.flags=read_scalar<std::uint16_t>();
            });
            literal.name_hash=read_octets<4>();
        });
        return enumeration;
    }
    MinimalBitmaskType read_bitmask(std::size_t& steps) {
        MinimalBitmaskType bitmask{};
        read_frame([&] {
            bitmask.flags=read_scalar<std::uint16_t>();
            bitmask.bit_bound=read_bit_bound();
            bitmask.bits=read_members<MinimalBitflag>(steps,[&](auto& bit) {
                bit.position=read_scalar<std::uint16_t>();
                bit.flags=read_scalar<std::uint16_t>();
                bit.name_hash=read_octets<4>();
            });
        });
        return bitmask;
    }
    MinimalBitsetType read_bitset(std::size_t& steps) {
        MinimalBitsetType bitset{};
        read_frame([&] {
            bitset.flags=read_scalar<std::uint16_t>();
            read_frame([] {});
            bitset.fields=read_members<MinimalBitfield>(steps,[&](auto& field) {
                field.position=read_scalar<std::uint16_t>();
                field.flags=read_scalar<std::uint16_t>();
                field.bitcount=read_scalar<std::uint8_t>();
                field.holder_type=static_cast<Kind>(read_scalar<std::uint8_t>());
                field.name_hash=read_octets<4>();
            });
        });
        return bitset;
    }
    detail::AnnotationValue read_annotation_value(Kind tag) {
        using cdr::ValueCodec;
        switch (tag) {
        case Kind::Boolean: {
            bool value=false;
            require_valid_wire(ValueCodec::read_bool(buffer_,value));
            return value;
        }
        case Kind::Int8: return std::int64_t{read_scalar<std::int8_t>()};
        case Kind::Int16: return std::int64_t{read_scalar<std::int16_t>()};
        case Kind::Int32:
        case Kind::Enum: return std::int64_t{read_scalar<std::int32_t>()};
        case Kind::Int64: return read_scalar<std::int64_t>();
        case Kind::Byte:
        case Kind::Char8:
        case Kind::UInt8: return std::uint64_t{read_scalar<std::uint8_t>()};
        case Kind::Char16:
        case Kind::UInt16: return std::uint64_t{read_scalar<std::uint16_t>()};
        case Kind::UInt32: return std::uint64_t{read_scalar<std::uint32_t>()};
        case Kind::UInt64: return read_scalar<std::uint64_t>();
        case Kind::Float32: return read_scalar<float>();
        case Kind::Float64: return read_scalar<double>();
        case Kind::Float128: {
            ValueCodec::Float128 value{};
            require_valid_wire(ValueCodec::read_float128(buffer_,value));
            return value;
        }
        case Kind::String8: {
            std::string value;
            require_valid_wire(ValueCodec::read_string(buffer_,value,128));
            return value;
        }
        case Kind::String16: {
            std::u16string value;
            require_valid_wire(ValueCodec::read_wstring(buffer_,value,128));
            return value;
        }
        default: throw std::invalid_argument("unsupported Minimal AnnotationParameterValue discriminator");
        }
    }
    MinimalAnnotationType read_annotation(std::size_t& steps) {
        MinimalAnnotationType annotation{};
        annotation.flags=read_scalar<std::uint16_t>();
        read_frame([] {});
        annotation.parameters=read_members<MinimalAnnotationParameter>(steps,[&](auto& parameter) {
            parameter.flags=read_scalar<std::uint16_t>();
            parameter.type=read_identifier(0,steps).id;
            parameter.name_hash=read_octets<4>();
            parameter.value_kind=static_cast<Kind>(read_scalar<std::uint8_t>());
            parameter.default_value=read_annotation_value(parameter.value_kind);
        });
        return annotation;
    }
    MinimalTypeObject read_type_object(std::size_t& steps) {
        MinimalTypeObject decoded;
        debit_read(steps,1);
        read_frame([&] {
            require_valid_wire(read_scalar<std::uint8_t>()==0xf1);
            const auto tag=static_cast<Kind>(read_scalar<std::uint8_t>());
            switch (tag) {
            case Kind::Structure: decoded=read_structure(steps); break;
            case Kind::Union: decoded=read_union(steps); break;
            case Kind::Enum: decoded=read_enumeration(steps); break;
            case Kind::Bitmask: decoded=read_bitmask(steps); break;
            case Kind::Bitset: decoded=read_bitset(steps); break;
            case Kind::Annotation: decoded=read_annotation(steps); break;
            case Kind::Alias: {
                MinimalAliasType alias{};
                alias.flags=read_scalar<std::uint16_t>();
                read_frame([] {});
                read_element(alias.related_flags,alias.related_type,steps);
                decoded=std::move(alias);
                break;
            }
            case Kind::Sequence: {
                MinimalSequenceType sequence{};
                sequence.flags=read_scalar<std::uint16_t>();
                read_frame([&] {sequence.bound=read_scalar<std::uint32_t>();});
                read_element(sequence.element_flags,sequence.element,steps);
                decoded=std::move(sequence);
                break;
            }
            case Kind::Array: {
                MinimalArrayType array{};
                array.flags=read_scalar<std::uint16_t>();
                read_frame([&] {array.dimensions=read_bounds(true,true,steps);});
                read_element(array.element_flags,array.element,steps);
                decoded=std::move(array);
                break;
            }
            case Kind::Map: {
                MinimalMapType map{};
                map.flags=read_scalar<std::uint16_t>();
                read_frame([&] {map.bound=read_scalar<std::uint32_t>();});
                read_element(map.key_flags,map.key,steps);
                read_element(map.element_flags,map.element,steps);
                decoded=std::move(map);
                break;
            }
            default: throw std::invalid_argument("unsupported Minimal TypeObject discriminator");
            }
        });
        return decoded;
    }

    static void require_room(bool written) {
        if (!written) throw std::length_error("TypeObject XCDR2 byte limit");
    }
    template<class Scalar> void scalar(Scalar value) {
        require_room(buffer_.write_scalar(&value,sizeof(value)));
    }
    void kind(Kind value) {scalar(static_cast<std::uint8_t>(value));}
    template<std::size_t Size> void octets(const std::array<std::uint8_t,Size>& value) {
        require_room(buffer_.write_bytes(value.data(),value.size()));
    }

    template<class Body> void delimited(Body write_body) {
        cdr::CdrBuffer::WriteTransaction transaction(buffer_);
        std::size_t marker=0;
        require_room(transaction.valid() && cdr::Xcdr2Codec::begin_delimited(buffer_,marker));
        write_body();
        require_room(transaction.commit(cdr::Xcdr2Codec::end_delimited(buffer_,marker)));
    }
    void count(std::size_t size) {
        if (size>(std::numeric_limits<std::uint32_t>::max)())
            throw std::length_error("TypeObject XCDR2 sequence length");
        scalar(static_cast<std::uint32_t>(size));
    }
    template<class Members,class WriteMember>
    void member_sequence(const Members& values,WriteMember write_member) {
        delimited([&] {
            count(values.size());
            for (const auto& value:values) delimited([&] {write_member(value);});
        });
    }
    void bound(std::uint32_t value,bool large) {
        if (large) scalar(value);
        else scalar(static_cast<std::uint8_t>(value));
    }
    template<class Member> void component_identifier(const Member& member,std::uint8_t domain) {
        scalar(std::uint8_t{0xb0});
        delimited([&] {
            scalar(domain);
            const auto& bytes=member.component.bytes;
            if (local_component_ && *local_component_==bytes) octets(EquivalenceHash{});
            else octets(bytes);
            scalar(member.length);
            scalar(member.index);
        });
    }
    void identifier(const TypeIdentifier& id,bool complete=false) {
        if (const auto* primitive=std::get_if<Kind>(&id.value)) {
            kind(*primitive);
        } else if (const auto* str=std::get_if<StringIdentifier>(&id.value)) {
            const bool large=(str->discriminator&1u)!=0;
            scalar(str->discriminator);
            bound(str->bound,large);
        } else if (const auto* hash=std::get_if<MinimalHash>(&id.value)) {
            require_valid_wire(!complete);
            scalar(std::uint8_t{0xf1});
            octets(hash->bytes);
        } else if (const auto* member=std::get_if<MinimalComponentMemberId>(&id.value)) {
            require_valid_wire(!complete);
            component_identifier(*member,0xf1);
        } else if (const auto* complete_hash=std::get_if<CompleteHash>(&id.value)) {
            require_valid_wire(complete);
            scalar(std::uint8_t{0xf2});
            octets(complete_hash->bytes);
            if (complete_references_) complete_references_->push_back(complete_hash->bytes);
        } else if (const auto* complete_member=std::get_if<CompleteComponentMemberId>(&id.value)) {
            require_valid_wire(complete);
            component_identifier(*complete_member,0xf2);
        } else if (const auto* collection=std::get_if<TypeIdentifier::PlainCollection>(&id.value)) {
            const auto discriminator=collection->discriminator;
            const bool large=(discriminator&1u)!=0;
            scalar(discriminator);
            scalar(collection->equivalence_kind);
            scalar(collection->element_flags);
            if ((discriminator&0xfeu)==0x90u) count(collection->bounds.size());
            for (const auto value:collection->bounds) bound(value,large);
            identifier(collection->children.front(),complete);
            if (collection->children.size()==2) {
                scalar(collection->key_flags);
                identifier(collection->children.back(),complete);
            }
        } else throw std::invalid_argument("unsupported TypeIdentifier for XCDR2 encoding");
    }

    void element(std::uint16_t flags,const TypeIdentifier& type) {
        delimited([&] {scalar(flags);identifier(type);});
    }
    void write(const MinimalAliasType& v) {
        kind(Kind::Alias);
        scalar(v.flags);
        delimited([] {});
        element(v.related_flags,v.related_type);
    }
    void write(const MinimalStructType& v) {
        kind(Kind::Structure);
        scalar(v.flags);
        delimited([&] {identifier(v.base);});
        member_sequence(v.members,[&](const auto& member) {
            scalar(member.id);
            scalar(member.flags);
            identifier(member.type);
            octets(member.name_hash);
        });
    }
    void write(const MinimalUnionType& v) {
        kind(Kind::Union);
        scalar(v.flags);
        delimited([] {});
        element(v.discriminator_flags,v.discriminator);
        member_sequence(v.members,[&](const auto& member) {
            scalar(member.id);
            scalar(member.flags);
            identifier(member.type);
            count(member.labels.size());
            for (const auto label:member.labels) scalar(label);
            octets(member.name_hash);
        });
    }
    void write(const MinimalSequenceType& v) {
        kind(Kind::Sequence);
        scalar(v.flags);
        delimited([&] {scalar(v.bound);});
        element(v.element_flags,v.element);
    }
    void write(const MinimalArrayType& v) {
        kind(Kind::Array);
        scalar(v.flags);
        delimited([&] {
            count(v.dimensions.size());
            for (const auto dimension:v.dimensions) scalar(dimension);
        });
        element(v.element_flags,v.element);
    }
    void write(const MinimalMapType& v) {
        kind(Kind::Map);
        scalar(v.flags);
        delimited([&] {scalar(v.bound);});
        element(v.key_flags,v.key);
        element(v.element_flags,v.element);
    }
    void write(const MinimalEnumeratedType& v) {
        kind(Kind::Enum);
        scalar(v.flags);
        delimited([&] {scalar(v.bit_bound);});
        member_sequence(v.literals,[&](const auto& literal) {
            delimited([&] {scalar(literal.value);scalar(literal.flags);});
            octets(literal.name_hash);
        });
    }
    void write(const MinimalBitmaskType& v) {
        kind(Kind::Bitmask);
        delimited([&] {
            scalar(v.flags);
            delimited([&] {scalar(v.bit_bound);});
            member_sequence(v.bits,[&](const auto& bit) {
                scalar(bit.position);
                scalar(bit.flags);
                octets(bit.name_hash);
            });
        });
    }
    void write(const MinimalBitsetType& v) {
        kind(Kind::Bitset);
        delimited([&] {
            scalar(v.flags);
            delimited([] {});
            member_sequence(v.fields,[&](const auto& field) {
                scalar(field.position);
                scalar(field.flags);
                scalar(field.bitcount);
                kind(field.holder_type);
                octets(field.name_hash);
            });
        });
    }
    template<class Target,class Source> void numeric_annotation(const detail::AnnotationValue& value) {
        scalar(static_cast<Target>(std::get<Source>(value)));
    }
    void annotation_value(Kind tag,const detail::AnnotationValue& value) {
        using cdr::ValueCodec;
        kind(tag);
        switch (tag) {
        case Kind::Boolean: require_room(ValueCodec::write_bool(buffer_,std::get<bool>(value))); break;
        case Kind::Int8: numeric_annotation<std::int8_t,std::int64_t>(value); break;
        case Kind::Int16: numeric_annotation<std::int16_t,std::int64_t>(value); break;
        case Kind::Int32:
        case Kind::Enum: numeric_annotation<std::int32_t,std::int64_t>(value); break;
        case Kind::Int64: scalar(std::get<std::int64_t>(value)); break;
        case Kind::Byte:
        case Kind::Char8:
        case Kind::UInt8: numeric_annotation<std::uint8_t,std::uint64_t>(value); break;
        case Kind::Char16:
        case Kind::UInt16: numeric_annotation<std::uint16_t,std::uint64_t>(value); break;
        case Kind::UInt32: numeric_annotation<std::uint32_t,std::uint64_t>(value); break;
        case Kind::UInt64: scalar(std::get<std::uint64_t>(value)); break;
        case Kind::Float32: scalar(std::get<float>(value)); break;
        case Kind::Float64: scalar(std::get<double>(value)); break;
        case Kind::Float128: require_room(ValueCodec::write_float128(buffer_,std::get<ValueCodec::Float128>(value))); break;
        case Kind::String8: require_room(ValueCodec::write_string(buffer_,std::get<std::string>(value),128)); break;
        case Kind::String16: {
            const auto& text=std::get<std::u16string>(value);
            if (!text.empty() && (text.front()==0xfeff || text.front()==0xfffe))
                throw std::invalid_argument("Minimal annotation wstring starts with a byte order marker");
            require_room(ValueCodec::write_wstring(buffer_,text,128));
            break;
        }
        default: throw std::invalid_argument("unsupported Minimal AnnotationParameterValue discriminator");
        }
    }
    void write(const MinimalAnnotationType& v) {
        kind(Kind::Annotation);
        scalar(v.flags);
        delimited([] {});
        member_sequence(v.parameters,[&](const auto& parameter) {
            scalar(parameter.flags);
            identifier(parameter.type);
            octets(parameter.name_hash);
            annotation_value(parameter.value_kind,parameter.default_value);
        });
    }

    cdr::CdrBuffer buffer_;
    const EquivalenceHash* local_component_;
    // Complete SCC group 경계에서만 열리는 closed-reference 검증 문맥.
    const CompleteComponentMemberId* complete_closed_group_=nullptr;
    std::vector<EquivalenceHash>* complete_references_=nullptr;
    const CompleteDependencies* complete_annotation_dependencies_=nullptr;
    // 외부 SCC를 허용하는 명시적 Complete group 검증에서만 사용한다.
    const CompleteComponents* complete_external_components_=nullptr;
    std::vector<CompleteComponentMemberId>* complete_component_references_=nullptr;
};

} // namespace dds::xtypes::type_object_preview
