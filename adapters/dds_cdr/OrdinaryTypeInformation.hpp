// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once

#include "OrdinaryLeafIdentifierMapping.hpp"
#include "CompleteXcdr2Wire.hpp"
#include "MinimalXcdr2Wire.hpp"
#include <dds/xtypes/detail/TypeLookupDto.hpp>
#include <dds/xtypes/detail/TypeIdentityEvidence.hpp>
#include <dds/cdr/Xcdr2Codec.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

// Native semantic entry points are declared here for source compatibility.
// Only their implementation TU needs the complete arena contract.
namespace dds::xtypes::detail { struct ArenaLimits; class TypeRef; class TypeLookupStore; }

namespace dds::xtypes::detail {
// Native semantic overload. The wire-only overload needs no arena.
// For one closed SCC pair, the two ordered member lists and both selected
// roots are Complete then Minimal. Group records carry resolved TypeObjects.
Status verify_closure(const ParsedTypeObjectSet&,const IdentityPolicy&,ArenaLimits,
        std::size_t bytes,std::size_t steps,OperationBudget&,VerifiedTypeEvidence&) noexcept;
}
namespace dds::xtypes::type_object_preview {

// Resolved local group sequences and the selected member, with one-based
// indices. Body lengths are not automatically advertised as TypeInformation.
struct NativeClosedGroup {
    CompleteComponentMemberId complete;
    MinimalComponentMemberId minimal;
    std::vector<std::uint8_t> complete_body,minimal_body;
};
// Local SCC group sequences and their exact ordinary dependencies.
// The member IDs select the application root. Records use group index zero.
struct NativeComponentPublication {
    CompleteComponentMemberId complete;
    MinimalComponentMemberId minimal;
    CompleteToMinimalIds mapping;
    detail::MixedLookupReply snapshot;
};
// Explicit sequence convention, including ordinary roots referencing SCCs.
// The first two records identify the Complete and Minimal roots.
detail::Status project_native_sequence_snapshot(const detail::TypeRef&,std::size_t,std::size_t,
        detail::OperationBudget&,detail::MixedLookupReply&,CompleteToMinimalIds&) noexcept;

detail::Status project_native_component(const detail::TypeRef&,std::size_t,std::size_t,
        detail::OperationBudget&,NativeComponentPublication&) noexcept;

detail::Status project_native_closed_group(const detail::TypeRef& root,std::size_t suboperation_bytes,
        std::size_t suboperation_steps,detail::OperationBudget& budget,NativeClosedGroup& out) noexcept;

// 두 ordinary closure를 내부 조회에 한 번에 저장한 뒤 TypeInformation body를 공개한다.
// endpoint 등록·수명 권한과 RTPS encapsulation은 상위 composition에서 관리한다.
detail::Status prepare_native_ordinary_advertisement(const detail::TypeRef& root,
        detail::TypeLookupStore& store,cdr::Endianness endian,std::size_t suboperation_bytes,
        std::size_t suboperation_steps,detail::OperationBudget& budget,std::vector<std::uint8_t>& out) noexcept;

// §7.6.3.2.1의 ordinary leaf TypeInformation을 구성할 수 있는 paired evidence.
// 정의 가능한 root 크기와 known dependency count만 보유한다. wire/registry와 독립적이다.
class OrdinaryTypeInformation final {
public:
    // Generate and verify both ordinary domains before publishing the description.
    // No registry insertion or endpoint authority is implied by this operation.
    static detail::Status from_native(const detail::TypeRef& type,std::size_t suboperation_bytes,
            std::size_t suboperation_steps,detail::OperationBudget& budget,
            std::optional<OrdinaryTypeInformation>& out) noexcept;

    template<class Hash>
    struct Root {
        Hash id;
        std::uint32_t serialized_body_size;
        std::int32_t dependent_typeid_count;
    };

    static std::optional<OrdinaryTypeInformation> describe(const CompleteOrdinaryWireEvidence& complete,
            const MinimalOrdinaryWireEvidence& minimal,const OrdinaryLeafIdentifierMapping& mapping) noexcept {
        if(!complete.dependencies().empty() || !minimal.dependencies().empty() ||
            complete.root_id().bytes!=mapping.complete().bytes || minimal.root_id().bytes!=mapping.minimal().bytes)
            return std::nullopt;
        const auto complete_size=complete.root_serialized_body_size();
        const auto minimal_size=minimal.root_serialized_body_size();
        const auto limit=(std::numeric_limits<std::uint32_t>::max)();
        if(!complete_size || !minimal_size || complete_size>limit || minimal_size>limit)
            return std::nullopt;
        // 각 domain의 실제 canonical extent를 별도로 좁히며, leaf total=0은 증명된 값이다.
        return OrdinaryTypeInformation(
            {complete.root_id(),static_cast<std::uint32_t>(complete_size),0},
            {minimal.root_id(),static_cast<std::uint32_t>(minimal_size),0});
    }

    using CompleteDependency=CompleteOrdinaryWireEvidence::DependencyWithSize;
    using MinimalDependency=MinimalOrdinaryWireEvidence::DependencyWithSize;

    // 검증된 ordinary root 본문과 공급된 카탈로그를 다시 대조하여 비단말
    // TypeInformation을 준비한다. 매 하위 검증의 허용량은 호출자 예산에서
    // 선차감하며 실패해도 환불하지 않는다. 매핑 자체는 신뢰하지 않는다.
    // SCC/unknown total/annotation으로 인한 양쪽 closure 차이는 아직 지원하지 않는다.
    static detail::Status describe_closure(
            const CompleteOrdinaryWireEvidence& complete,const MinimalOrdinaryWireEvidence& minimal,
            const CompleteDependencies& complete_dependencies,const MinimalDependencies& minimal_dependencies,
            const CompleteToMinimalIds& ids,std::size_t suboperation_bytes,std::size_t suboperation_steps,
            detail::OperationBudget& budget,std::optional<OrdinaryTypeInformation>& out) noexcept;

    // Complete에만 존재하는 ordinary annotation declaration을 명시적으로 허용한다.
    // 매핑 생략은 primitive/string 및 plain alias parameter의 metadata-only 폐쇄에 한정한다.
    // 기존 native importer로 적용 사이트/이름/값/기본값을 검증하되 native arena를
    // wire identity나 endpoint 등록 권한으로 사용하지 않는다.
    static detail::Status describe_closure_with_annotations(
            const CompleteOrdinaryWireEvidence& complete,const MinimalOrdinaryWireEvidence& minimal,
            const CompleteDependencies& complete_dependencies,const MinimalDependencies& minimal_dependencies,
            const CompleteToMinimalIds& ids,detail::ArenaLimits limits,
            std::size_t suboperation_bytes,std::size_t suboperation_steps,
            detail::OperationBudget& budget,std::optional<OrdinaryTypeInformation>& out) noexcept;

private:
    friend class NativeOrdinaryProjection;
    friend class OrdinarySnapshotVerifier;

    // 증거를 발급한 변경 불가능한 동일 카탈로그와 함께 들어온 경우만 사용한다.
    static detail::Status describe_verified_closure(
            const CompleteOrdinaryWireEvidence& complete,const MinimalOrdinaryWireEvidence& minimal,
            const CompleteDependencies& complete_dependencies,const MinimalDependencies& minimal_dependencies,
            const CompleteToMinimalIds& ids,std::size_t suboperation_bytes,std::size_t suboperation_steps,
            detail::OperationBudget& budget,std::optional<OrdinaryTypeInformation>& out,
            const detail::ArenaLimits* annotation_limits) noexcept;

    enum class CatalogOrigin { Caller, Received };
    static detail::Status describe_catalog(CatalogOrigin origin,
            const CompleteOrdinaryWireEvidence& complete,const MinimalOrdinaryWireEvidence& minimal,
            const CompleteDependencies& complete_dependencies,const MinimalDependencies& minimal_dependencies,
            const CompleteToMinimalIds& ids,std::size_t suboperation_bytes,std::size_t suboperation_steps,
            detail::OperationBudget& budget,std::optional<OrdinaryTypeInformation>& out,
            const detail::ArenaLimits* annotation_limits) noexcept;

    static detail::Status describe_closure_impl(
            const CompleteOrdinaryWireEvidence& complete,const MinimalOrdinaryWireEvidence& minimal,
            const CompleteDependencies& complete_dependencies,const MinimalDependencies& minimal_dependencies,
            const CompleteToMinimalIds& ids,std::size_t suboperation_bytes,std::size_t suboperation_steps,
            detail::OperationBudget& budget,std::optional<OrdinaryTypeInformation>& out,
            const detail::ArenaLimits* annotation_limits) noexcept;

public:
    const std::vector<CompleteDependency>& complete_dependencies() const & noexcept {return complete_dependencies_;}
    const std::vector<MinimalDependency>& minimal_dependencies() const & noexcept {return minimal_dependencies_;}
    const std::vector<CompleteDependency>& complete_dependencies() const && =delete;
    const std::vector<MinimalDependency>& minimal_dependencies() const && =delete;

    // 실제 paired semantic 검증을 통과한 Complete-only annotation만 기록한다.
    const std::vector<CompleteHash>& annotation_only_dependencies() const & noexcept {return annotation_only_;}
    const std::vector<CompleteHash>& annotation_only_dependencies() const && =delete;

    // 원본 bytes를 받은 semantic import 경로에서만 annotation 확인을 기록한다.
    bool annotation_semantics_verified() const noexcept {return annotation_semantics_verified_;}

    Root<CompleteHash> complete() const noexcept {return complete_;}
    Root<MinimalHash> minimal() const noexcept {return minimal_;}

private:
    OrdinaryTypeInformation(Root<CompleteHash> complete,Root<MinimalHash> minimal) noexcept
        :complete_(complete),minimal_(minimal){}
    Root<CompleteHash> complete_;
    Root<MinimalHash> minimal_;
    std::vector<CompleteDependency> complete_dependencies_;
    std::vector<MinimalDependency> minimal_dependencies_;
    std::vector<CompleteHash> annotation_only_;
    bool annotation_semantics_verified_=false;
};

// SCC를 참조하는 ordinary root의 두 도메인 수신 및 의미 투영 증거.
 // 등록/광고 extent/외부 원본 bytes의 증거와 분리한다.
class OrdinarySccPairEvidence final {
public:
    /** @brief 양쪽 root 원본과 exact mixed closure, strict import, projection을 검증한다.
     * @return 성공 시에만 out 교체. 하위 작업 allowance를 호출자 budget에 선예약한다.
     */
    static detail::Status verify(CompleteHash c,std::string_view cb,MinimalHash m,std::string_view mb,
            const CompleteDependencies& cd,const CompleteComponents& cc,
            const MinimalDependencies& md,const MinimalComponents& mc,const CompleteToMinimalIds& ids,
            detail::ArenaLimits limits,std::size_t bytes,std::size_t steps,
            detail::OperationBudget& budget,std::optional<OrdinarySccPairEvidence>& out) noexcept;
    using ReceivedBodies=std::map<EquivalenceHash,std::string_view>;
    /** @brief 양쪽 root와 모든 도달 의존 원본 본문이 있는 경우에만 증거를 발행한다.
     * @note root 포함 도메인별 bytes 상한 및 호출자 누적 작업량을 적용한다.
     *       SCC 광고 extent의 해석은 별도이며 sequence 길이로 추정하지 않는다.
     */
    static detail::Status verify_received(CompleteHash c,std::string_view cb,MinimalHash m,std::string_view mb,
            const CompleteDependencies& cd,const CompleteComponents& cc,
            const MinimalDependencies& md,const MinimalComponents& mc,const CompleteToMinimalIds& ids,
            const ReceivedBodies& cdo,const ReceivedBodies& cco,const ReceivedBodies& mdo,const ReceivedBodies& mco,
            detail::ArenaLimits limits,std::size_t bytes,std::size_t steps,
            detail::OperationBudget& budget,std::optional<OrdinarySccPairEvidence>& out) noexcept;
    CompleteHash complete() const noexcept{return complete_;}
    MinimalHash minimal() const noexcept{return minimal_;}
    bool all_received() const noexcept{return all_received_;}
    std::size_t complete_received_size() const noexcept{return complete_size_;}
    std::size_t minimal_received_size() const noexcept{return minimal_size_;}
private:
    OrdinarySccPairEvidence(CompleteHash c,MinimalHash m) noexcept:complete_(c),minimal_(m){}
    CompleteHash complete_;
    MinimalHash minimal_;
    bool all_received_=false;
    std::size_t complete_size_=0,minimal_size_=0;
};

// 수신 광고는 canonical identity/폐쇄 증거와 구분한다. decode 결과를
// OrdinaryTypeInformation 또는 등록 권한으로 직접 변환할 수 없다.
// A single projection supplies the full dependency index even when only a
// prefix is advertised. The mapping excludes the two root identifiers.
struct TypeInformationAdvertisement;
struct NativePublication {
    std::optional<OrdinaryTypeInformation> information;
    CompleteToMinimalIds mapping;
    std::vector<std::uint8_t> body;
    std::shared_ptr<const TypeInformationAdvertisement> component_index{};
};
struct AdvertisementLimits {
    std::size_t minimal=(std::numeric_limits<std::size_t>::max)();
    std::size_t complete=(std::numeric_limits<std::size_t>::max)();
    bool hide_minimal_total=false,hide_complete_total=false;
};
detail::Status project_objects(const detail::TypeRef&,detail::TypeLookupStore&,cdr::Endianness,
        AdvertisementLimits,std::size_t,std::size_t,detail::OperationBudget&,NativePublication&) noexcept;
// Restricted generator schemas only (IDL or its generated XML equivalent).
// The caller must know that unannotated inline collections use plain IDs.
detail::Status project_generated_objects(const detail::TypeRef&,detail::TypeLookupStore&,cdr::Endianness,
        AdvertisementLimits,std::size_t,std::size_t,detail::OperationBudget&,NativePublication&) noexcept;

detail::Status publish_native_closed_group(const detail::TypeRef&,detail::TypeLookupStore&,
        detail::ArenaLimits,std::size_t,std::size_t,detail::OperationBudget&,NativeClosedGroup&) noexcept;

struct TypeInformationAdvertisement {
    struct Domain {
        detail::TypeIdentifierWithSize root{};
        std::int32_t dependent_typeid_count=0;
        std::vector<detail::TypeIdentifierWithSize> dependent_typeids;
        // -1은 total 미공개다. 목록 크기를 total로 추정하지 않는다.
        std::optional<std::size_t> known_total() const noexcept {
            if(dependent_typeid_count<0)return std::nullopt;
            return static_cast<std::size_t>(dependent_typeid_count);
        }
        // 수신 광고상의 count 일치만 뜻하며 hash/closure의 검증이 아니다.
        bool advertises_all() const noexcept {
            return dependent_typeid_count>=0 &&
                static_cast<std::size_t>(dependent_typeid_count)==dependent_typeids.size();
        }
    };
    Domain minimal,complete;
};

// DDS-XTypes 1.3 §7.6.3.2.1 / Annex B. XCDR2 body, 명시 LE/BE.
// TypeInformation MUTABLE, ID 0x1001/0x1002; 각 domain과 entry는 APPENDABLE.
// 고정 Core의 DHEADER/EMHEADER를 공유하고 transport encapsulation은 별도다.
class TypeInformationWire final {
    using Wire=MinimalXcdr2Wire;
    using Domain=TypeInformationAdvertisement::Domain;
    using Entry=detail::TypeIdentifierWithSize;
    friend class TypeLookupService;
    static std::vector<std::uint8_t> encode_component(const TypeInformationAdvertisement& index,
            AdvertisementLimits policy,std::size_t bytes,std::size_t steps,cdr::Endianness endian) {
        require_endian(endian);
        Wire writer((std::min)(bytes,steps),nullptr,endian);
        struct Root { TypeIdentifier id; std::uint32_t serialized_body_size; std::int32_t dependent_typeid_count; };
        const auto root=[](const Domain& d){return Root{d.root.id,d.root.serialized_body_size,d.dependent_typeid_count};};
        writer.delimited([&] {
            write_domain(writer,0x1001,root(index.minimal),index.minimal.dependent_typeids,false,
                         policy.minimal,policy.hide_minimal_total,steps);
            write_domain(writer,0x1002,root(index.complete),index.complete.dependent_typeids,true,
                         policy.complete,policy.hide_complete_total,steps);
        });
        auto result=writer.output();
        Wire::debit_read(steps,result.size());
        return result;
    }
public:
    static std::vector<std::uint8_t> encode(const OrdinaryTypeInformation& info,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000,
            cdr::Endianness endian=cdr::Endianness::LITTLE) {
        return encode_partial(info,info.minimal_dependencies().size(),info.complete_dependencies().size(),
            false,false,max_bytes,steps,endian);
    }

    // §7.6.3.2.1: 송신 정책으로 검증된 목록의 일부를 생략할 수 있다.
    // 공개 total은 원래 검증된 전체 수이고, 숨기면 -1을 보낸다.
    static std::vector<std::uint8_t> encode_partial(const OrdinaryTypeInformation& info,
            std::size_t minimal_limit,std::size_t complete_limit,bool hide_minimal_total,bool hide_complete_total,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000,
            cdr::Endianness endian=cdr::Endianness::LITTLE) {
        require_endian(endian);
        Wire writer((std::min)(max_bytes,steps),nullptr,endian);
        writer.delimited([&] {
            write_domain(writer,0x1001,info.minimal(),info.minimal_dependencies(),false,
                minimal_limit,hide_minimal_total,steps);
            write_domain(writer,0x1002,info.complete(),info.complete_dependencies(),true,
                complete_limit,hide_complete_total,steps);
        });
        auto bytes=writer.output();
        Wire::debit_read(steps,bytes.size());
        return bytes;
    }

    // 입력 wire만 해석하며 TypeObject hash 일치나 의존성 완결을 인증하지 않는다.
    // known/unknown total과 부분 목록을 보존한다. SCC group은 광고일 뿐이다.
    static TypeInformationAdvertisement decode_information_prefix(std::string_view input,
            std::size_t extent,std::size_t& consumed,std::size_t max_bytes,std::size_t steps,
            cdr::Endianness endian=cdr::Endianness::LITTLE) {
        if(extent>input.size())throw std::invalid_argument("information transport extent");
        auto result=decode(input.substr(0,extent),max_bytes,steps,endian);
        consumed=extent;
        return result;
    }
    static TypeInformationAdvertisement decode(std::string_view received,
            std::size_t max_bytes=64u*1024u*1024u,std::size_t steps=1000000,
            cdr::Endianness endian=cdr::Endianness::LITTLE) {
        require_endian(endian);
        if(received.size()>max_bytes)throw std::length_error("TypeInformation byte limit");
        Wire::debit_read(steps,received.size());
        Wire reader(max_bytes,nullptr,endian);
        Wire::require_valid_wire(reader.buffer_.borrow_input(
            reinterpret_cast<const std::uint8_t*>(received.data()),received.size()));
        TypeInformationAdvertisement out;
        bool minimal=false,complete=false;
        reader.read_frame([&] {
            while(reader.buffer_.remaining()){
                Wire::debit_read(steps,1);
                cdr::MemberHeader header;
                Wire::require_valid_wire(cdr::Xcdr2Codec::read_member_header(reader.buffer_,header));
                const cdr::CdrBuffer::ScopedReadLimit limit(reader.buffer_,header.end);
                Wire::require_valid_wire(limit.valid());
                if(header.id==0x1001){
                    Wire::require_valid_wire(!minimal && (header.length_code==4 || header.length_code==5));
                    out.minimal=read_domain(reader,false,steps);minimal=true;
                }else if(header.id==0x1002){
                    Wire::require_valid_wire(!complete && (header.length_code==4 || header.length_code==5));
                    out.complete=read_domain(reader,true,steps);complete=true;
                }else{
                    // MUTABLE의 알 수 없는 non-MU member만 Core에서 확인한
                    // 경계까지 건너뛴다. 알 수 없는 MU는 전체 광고를 거부한다.
                    Wire::require_valid_wire(!header.must_understand && reader.buffer_.seek(header.end));
                }
                Wire::require_valid_wire(reader.buffer_.remaining()==0);
            }
        });
        Wire::require_valid_wire(minimal && complete && reader.buffer_.remaining()==0);
        return out;
    }

    // 광고와 독립적으로 확보한 ordinary pair의 일관성만 판정한다.
    // Ok는 광고의 모든 알려진 필드가 proof와 일치한다는 뜻이며,
    // 이 호출에서 새 proof나 원격 저장소/endpoint 권한을 발급하지 않는다.
    static detail::Status check_ordinary_advertisement(const TypeInformationAdvertisement& advertisement,
            const OrdinaryTypeInformation& proof,detail::OperationBudget& budget) noexcept {
        auto st=check_domain(advertisement.minimal,proof.minimal(),proof.minimal_dependencies(),budget);
        if(st!=detail::Status::Ok)return st;
        return check_domain(advertisement.complete,proof.complete(),proof.complete_dependencies(),budget);
    }

private:
    static void require_endian(cdr::Endianness endian) {
        Wire::require_valid_wire(endian==cdr::Endianness::LITTLE || endian==cdr::Endianness::BIG);
    }
    // TypeInformation의 APPENDABLE entry/domain에만 trailing extension을
    // 허용한다. TypeObject canonical codec과 sequence framing은 그대로 둔다.
    template<class Body>
    static void read_appendable(Wire& reader,Body body) {
        std::size_t end=0;
        Wire::require_valid_wire(cdr::Xcdr2Codec::read_delimited(reader.buffer_,end));
        const cdr::CdrBuffer::ScopedReadLimit limit(reader.buffer_,end);
        Wire::require_valid_wire(limit.valid());
        body();
        Wire::require_valid_wire(reader.buffer_.seek(end));
    }
    template<class Root,class Dependencies>
    static detail::Status check_domain(const Domain& advertised,const Root& root,
            const Dependencies& dependencies,detail::OperationBudget& budget) noexcept {
        using detail::Status;
        using Hash=decltype(root.id);
        // 이동된 원본 등 목록을 보유하지 않는 proof는 일관성 비교에 사용하지 않는다.
        if(root.dependent_typeid_count<0 || !root.serialized_body_size ||
           static_cast<std::size_t>(root.dependent_typeid_count)!=dependencies.size())return Status::Precondition;
        auto st=budget.charge(1,1,0);if(st!=Status::Ok)return st;
        if(advertised.dependent_typeid_count< -1 ||
           (advertised.dependent_typeid_count>=0 &&
            advertised.dependent_typeids.size()>static_cast<std::size_t>(advertised.dependent_typeid_count)))
            return Status::Malformed;
        const auto* root_id=std::get_if<Hash>(&advertised.root.id.value);
        if(!root_id || root_id->bytes!=root.id.bytes ||
           advertised.root.serialized_body_size!=root.serialized_body_size ||
           (advertised.dependent_typeid_count>=0 && advertised.dependent_typeid_count!=root.dependent_typeid_count))
            return Status::InsufficientInformation;
        for(std::size_t i=0;i<advertised.dependent_typeids.size();++i){
            st=budget.charge(1,1,0);if(st!=Status::Ok)return st;
            const auto& entry=advertised.dependent_typeids[i];
            const auto* hash=std::get_if<Hash>(&entry.id.value);
            if(!hash || !entry.serialized_body_size)return Status::InsufficientInformation;
            if(hash->bytes==root.id.bytes)return Status::Malformed;
            // 공개 DTO가 수신 codec 밖에서 작성되었어도 중복을 거부한다.
            st=budget.charge(i,0,0);if(st!=Status::Ok)return st;
            for(std::size_t j=0;j<i;++j){
                const auto* previous=std::get_if<Hash>(&advertised.dependent_typeids[j].id.value);
                if(previous && previous->bytes==hash->bytes)return Status::Malformed;
            }
            st=budget.charge(dependencies.size(),0,0);if(st!=Status::Ok)return st;
            const auto it=std::find_if(dependencies.begin(),dependencies.end(),
                [&](const auto& dep){return dep.id.bytes==hash->bytes;});
            if(it==dependencies.end() || it->serialized_body_size!=entry.serialized_body_size)
                return Status::InsufficientInformation;
        }
        return Status::Ok;
    }

    template<class Root,class Dependencies>
    static void write_domain(Wire& writer,std::uint32_t member,const Root& root,
                             const Dependencies& dependencies,bool complete,std::size_t limit,
                             bool hide_total,std::size_t& steps) {
        Wire::require_valid_wire(root.dependent_typeid_count>=0 &&
            static_cast<std::size_t>(root.dependent_typeid_count)==dependencies.size());
        // LC5의 NEXTINT는 APPENDABLE domain의 DHEADER 자체다.
        Wire::require_room(cdr::Xcdr2Codec::write_member_header(writer.buffer_,member,false,5));
        writer.delimited([&] {
            write_entry(writer,TypeIdentifier{root.id},root.serialized_body_size,complete,steps);
            writer.scalar(hide_total?std::int32_t{-1}:root.dependent_typeid_count);
            writer.delimited([&] {
                const auto count=(std::min)(limit,dependencies.size());
                writer.count(count);
                for(std::size_t i=0;i<count;++i){
                    const auto& dep=dependencies[i];
                    write_entry(writer,TypeIdentifier{dep.id},dep.serialized_body_size,complete,steps);
                }
            });
        });
    }
    static void write_entry(Wire& writer,const TypeIdentifier& id,std::uint32_t extent,
                            bool complete,std::size_t& steps) {
        Wire::debit_read(steps,1);
        Wire::require_valid_wire(extent!=0);
        writer.delimited([&] {writer.identifier(id,complete);writer.scalar(extent);});
    }
    static Entry read_entry(Wire& reader,bool complete,std::size_t& steps) {
        Wire::debit_read(steps,1);
        Entry entry{};
        read_appendable(reader,[&] {
            // 이 위치는 direct HASH 식별자만 허용한다. 복합 plain id를 읽지 않는다.
            const auto tag=reader.read_scalar<std::uint8_t>();
            if(tag==0xb0){
                // §7.3.4.9.3 / §7.6.3.2.1: SCC 전체 ID만 광고 가능.
                if(complete)entry.id={reader.read_component_identifier<CompleteComponentMemberId>(0xf2,true)};
                else entry.id={reader.read_component_identifier<MinimalComponentMemberId>(0xf1,true)};
            }else{
                Wire::require_valid_wire(tag==(complete?0xf2:0xf1));
                const auto hash=reader.read_octets<14>();
                entry.id=complete?TypeIdentifier{CompleteHash{hash}}:TypeIdentifier{MinimalHash{hash}};
            }
            entry.serialized_body_size=reader.read_scalar<std::uint32_t>();
            Wire::require_valid_wire(entry.serialized_body_size!=0);
        });
        return entry;
    }
    // ordinary와 SCC는 같은 digest라도 서로 다른 identifier 종류다.
    // 같은 domain/group hash의 다른 length도 별개 dependency로 수용하지 않는다.
    using Key=std::pair<bool,EquivalenceHash>;
    static Key key_of(const Entry& entry,bool complete) {
        if(complete){
            if(const auto* group=std::get_if<CompleteComponentMemberId>(&entry.id.value))
                return {true,group->component.bytes};
            return {false,std::get<CompleteHash>(entry.id.value).bytes};
        }
        if(const auto* group=std::get_if<MinimalComponentMemberId>(&entry.id.value))
            return {true,group->component.bytes};
        return {false,std::get<MinimalHash>(entry.id.value).bytes};
    }
    static Domain read_domain(Wire& reader,bool complete,std::size_t& steps) {
        Domain result;
        read_appendable(reader,[&] {
            result.root=read_entry(reader,complete,steps);
            result.dependent_typeid_count=reader.read_scalar<std::int32_t>();
            reader.read_frame([&] {
                const auto count=reader.read_scalar<std::uint32_t>();
                Wire::require_valid_wire(result.dependent_typeid_count>=-1 &&
                    (result.dependent_typeid_count==-1 ||
                     count<=static_cast<std::uint32_t>(result.dependent_typeid_count)) &&
                    count<=reader.buffer_.remaining()/24);
                Wire::debit_read(steps,count);
                std::set<Key> seen{key_of(result.root,complete)};
                result.dependent_typeids.reserve(count);
                for(std::uint32_t i=0;i<count;++i){
                    auto entry=read_entry(reader,complete,steps);
                    Wire::require_valid_wire(seen.insert(key_of(entry,complete)).second);
                    result.dependent_typeids.push_back(std::move(entry));
                }
            });
        });
        return result;
    }
};

// SCC 광고의 size는 1.3에서 명시되지 않은 해석(DDSXTY14-87)이므로
// hash/length 검증과 분리한다. Minimal SCC의 제공 순서에서만 검증하며
// Complete pairing, FQN canonical order, 광고 extent는 증명하지 않는다.
class MinimalSccIdentityEvidence final {
public:
    static std::optional<MinimalSccIdentityEvidence> verify(
            const detail::TypeIdentifierWithSize& advertised,const MinimalDependencies& dependencies,
            const MinimalComponents& components,std::size_t max_bytes=64u*1024u*1024u,
            std::size_t steps=1000000) {
        const auto* group=std::get_if<MinimalComponentMemberId>(&advertised.id.value);
        if(!group || group->index!=0 || group->length<2 || group->component.bytes==EquivalenceHash{} ||
           !advertised.serialized_body_size)return std::nullopt;
        // 기존 strict SCC verifier는 member index를 요구한다. 검증용 첫
        // member를 사용하되 결과 identity는 group index 0으로 유지한다.
        try {
            MinimalXcdr2Wire::verify_ordered_component(
                {group->component,group->length,1},dependencies,components,steps,max_bytes,true);
            return MinimalSccIdentityEvidence(*group,advertised.serialized_body_size);
        }catch(const std::invalid_argument&){return std::nullopt;}
    }
    MinimalComponentMemberId group_id() const noexcept {return group_;}
    // 수신 주장 그대로이며 TypeObjectSeq 크기의 확정값으로 쓰면 안 된다.
    std::uint32_t advertised_size() const noexcept {return advertised_size_;}
private:
    MinimalSccIdentityEvidence(MinimalComponentMemberId group,std::uint32_t size) noexcept
        :group_(group),advertised_size_(size){}
    MinimalComponentMemberId group_;
    std::uint32_t advertised_size_;
};

// 실제 Complete SCC 본문과 기존 strict Minimal projection을 결합한
// 닫힌 group identity 증거. 1.3 광고 extent는 검증되지 않은 주장이다.
class ClosedSccPairEvidence final {
public:
    // 양쪽 실제 resolved sequence를 검증한 closed pair만 발행한다.
    static detail::Status verify_received(const detail::TypeIdentifierWithSize& complete,
            std::string_view complete_received,const detail::TypeIdentifierWithSize& minimal,
            std::string_view minimal_received,detail::ArenaLimits limits,
            std::size_t suboperation_bytes,std::size_t suboperation_steps,detail::OperationBudget& budget,
            std::optional<ClosedSccPairEvidence>& out) noexcept;

    detail::Status closed_identity(std::int32_t member,std::size_t bytes,std::size_t steps,
        detail::OperationBudget&,detail::VerifiedTypeEvidence&) const noexcept;

    using LookupPair=std::pair<detail::VerifiedLookupObject,detail::VerifiedLookupObject>;
    // 검증 직후 같은 원본을 소유하는 두 sealed group body를 생성한다.
    // 별도 호출에서 proof에 임의의 bytes를 다시 붙일 수 없다.
    static detail::Status verify_lookup_objects(const detail::TypeIdentifierWithSize& complete,
            std::string_view complete_received,const detail::TypeIdentifierWithSize& minimal,
            std::string_view minimal_received,detail::ArenaLimits limits,
            std::size_t suboperation_bytes,std::size_t suboperation_steps,detail::OperationBudget& budget,
            std::optional<LookupPair>& out) noexcept;

    static detail::Status verify(const detail::TypeIdentifierWithSize& complete,
            std::string_view complete_received,const detail::TypeIdentifierWithSize& minimal,
            const MinimalComponents& minimal_components,detail::ArenaLimits limits,
            std::size_t suboperation_bytes,std::size_t suboperation_steps,detail::OperationBudget& budget,
            std::optional<ClosedSccPairEvidence>& out) noexcept;
    // 외부 ordinary DAG가 있는 단일 SCC pair. 그룹 extent는 여전히
    // 1.3 광고의 주장으로만 유지하고, 외부 SCC 그룹은 수용하지 않는다.
    static detail::Status verify_with_ordinary(const detail::TypeIdentifierWithSize& complete,
            std::string_view complete_received,const detail::TypeIdentifierWithSize& minimal,
            const CompleteDependencies& cd,const MinimalDependencies& md,
            const MinimalComponents& minimal_components,const CompleteToMinimalIds& ids,
            detail::ArenaLimits limits,std::size_t suboperation_bytes,std::size_t suboperation_steps,
            detail::OperationBudget& budget,std::optional<ClosedSccPairEvidence>& out) noexcept;
    // 다중 SCC/ordinary 폐쇄의 scoped pair. 기존 strict importer와 두 codec을
    // 사용한다. 광고 extent는 여전히 미검증 주장이고 transport/등록 권한은 없다.
    // 외부 Complete DTO 및 Minimal DTO는 재구성 hash/투영 증거만 확인한다.
    static detail::Status verify_with_dependencies(const detail::TypeIdentifierWithSize& complete,
            std::string_view complete_received,const detail::TypeIdentifierWithSize& minimal,
            const CompleteDependencies& cd,const CompleteComponents& external,
            const MinimalDependencies& md,const MinimalComponents& mc,const CompleteToMinimalIds& ids,
            detail::ArenaLimits limits,std::size_t suboperation_bytes,std::size_t suboperation_steps,
            detail::OperationBudget& budget,std::optional<ClosedSccPairEvidence>& out) noexcept;
    /** @brief SCC root와 양쪽의 모든 도달 의존 본문을 대조한다.
     * @param cco Complete root 제외 외부 group 원본; mco Minimal root 포함 group 원본
     * @note hash/의미/투영 검증과 resolved bytes 일치를 모두 요구한다.
     *       성공 시에만 out 교체. 광고 extent 해석 및 등록 권한은 포함하지 않는다.
     */
    static detail::Status verify_received_with_dependencies(
            const detail::TypeIdentifierWithSize& complete,std::string_view complete_received,
            const detail::TypeIdentifierWithSize& minimal,const CompleteDependencies& cd,
            const CompleteComponents& external,const MinimalDependencies& md,const MinimalComponents& mc,
            const CompleteToMinimalIds& ids,const OrdinarySccPairEvidence::ReceivedBodies& cdo,
            const OrdinarySccPairEvidence::ReceivedBodies& cco,const OrdinarySccPairEvidence::ReceivedBodies& mdo,
            const OrdinarySccPairEvidence::ReceivedBodies& mco,detail::ArenaLimits limits,
            std::size_t bytes,std::size_t steps,detail::OperationBudget& budget,
            std::optional<ClosedSccPairEvidence>& out) noexcept;
    bool all_received() const noexcept{return all_received_;}

    // §7.2.4.3/4.4.1: 검증된 MINIMAL identity에 한해서 재귀 SCC member의
    // strong assignability를 확인한다. 광고 index 0은 실제 member가 아니다.
    // 서로 다른 identity는 비호환 증거가 아니므로 Indeterminate를 유지한다.
    detail::Status strongly_assignable_member(const CompleteComponentMemberId& reader,
            const ClosedSccPairEvidence& writer_evidence,const CompleteComponentMemberId& writer,
            detail::OperationBudget& budget,MinimalEquivalenceResult& out) const noexcept {
        using detail::Status;
        const auto st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
        const auto within=[](const CompleteComponentMemberId& member,const CompleteComponentMemberId& group){
            return member.component.bytes==group.component.bytes && member.length==group.length &&
                   member.index>0 && member.index<=group.length;
        };
        if(!within(reader,complete_) || !within(writer,writer_evidence.complete_))
            return Status::InvalidArgument;
        const auto& wm=writer_evidence.minimal_;
        out=minimal_.component.bytes==wm.component.bytes && minimal_.length==wm.length &&
            reader.index==writer.index?MinimalEquivalenceResult::Equivalent:MinimalEquivalenceResult::Indeterminate;
        return Status::Ok;
    }
    CompleteComponentMemberId complete_group() const noexcept{return complete_;}
    MinimalComponentMemberId minimal_group() const noexcept{return minimal_;}
    // 광고값 그대로. SCC sequence의 표준 serialized size라고 단정하지 않는다.
    std::uint32_t complete_advertised_size() const noexcept{return complete_size_;}
    std::uint32_t minimal_advertised_size() const noexcept{return minimal_size_;}
private:
    friend class OrdinaryRemoteSchema;
    std::shared_ptr<const CompleteComponents> groups_;
    std::shared_ptr<const MinimalComponents> closed_minimal_;
    std::size_t complete_sequence_=0,minimal_sequence_=0;
    std::shared_ptr<const CompleteDependencies> ordinary_;
    ClosedSccPairEvidence(CompleteComponentMemberId c,MinimalComponentMemberId m,
            std::uint32_t cs,std::uint32_t ms,CompleteComponents&& groups,
            const CompleteDependencies& ordinary)
        :groups_(std::make_shared<const CompleteComponents>(std::move(groups))),
         ordinary_(std::make_shared<const CompleteDependencies>(ordinary)),complete_(c),minimal_(m),complete_size_(cs),minimal_size_(ms){}
    CompleteComponentMemberId complete_;
    MinimalComponentMemberId minimal_;
    std::uint32_t complete_size_,minimal_size_;
    bool all_received_=false;
};

} // namespace dds::xtypes::type_object_preview
