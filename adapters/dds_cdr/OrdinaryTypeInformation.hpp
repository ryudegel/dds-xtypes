#pragma once

#include "OrdinaryLeafIdentifierMapping.hpp"
#include "CompleteXcdr2Wire.hpp"
#include "MinimalXcdr2.hpp"
#include <set>

#include <cstdint>
#include <limits>
#include <optional>

namespace dds::xtypes::type_object_preview {

// §7.6.3.2.1의 ordinary leaf TypeInformation을 구성할 수 있는 paired evidence.
// 정의 가능한 root 크기와 known dependency count만 보유한다. wire/registry와 독립적이다.
class OrdinaryTypeInformation final {
public:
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
            detail::OperationBudget& budget,std::optional<OrdinaryTypeInformation>& out) noexcept {
        return describe_closure_impl(complete,minimal,complete_dependencies,minimal_dependencies,ids,
            suboperation_bytes,suboperation_steps,budget,out,nullptr);
    }

    // Complete에만 존재하는 ordinary annotation declaration을 명시적으로 허용한다.
    // 매핑 생략은 primitive/string 및 plain alias parameter의 metadata-only 폐쇄에 한정한다.
    // 기존 native importer로 적용 사이트/이름/값/기본값을 검증하되 native arena를
    // wire identity나 endpoint 등록 권한으로 사용하지 않는다.
    static detail::Status describe_closure_with_annotations(
            const CompleteOrdinaryWireEvidence& complete,const MinimalOrdinaryWireEvidence& minimal,
            const CompleteDependencies& complete_dependencies,const MinimalDependencies& minimal_dependencies,
            const CompleteToMinimalIds& ids,detail::ArenaLimits limits,
            std::size_t suboperation_bytes,std::size_t suboperation_steps,
            detail::OperationBudget& budget,std::optional<OrdinaryTypeInformation>& out) noexcept {
        return describe_closure_impl(complete,minimal,complete_dependencies,minimal_dependencies,ids,
            suboperation_bytes,suboperation_steps,budget,out,&limits);
    }

private:
    static detail::Status describe_closure_impl(
            const CompleteOrdinaryWireEvidence& complete,const MinimalOrdinaryWireEvidence& minimal,
            const CompleteDependencies& complete_dependencies,const MinimalDependencies& minimal_dependencies,
            const CompleteToMinimalIds& ids,std::size_t suboperation_bytes,std::size_t suboperation_steps,
            detail::OperationBudget& budget,std::optional<OrdinaryTypeInformation>& out,
            const detail::ArenaLimits* annotation_limits) noexcept {
        using detail::Status;
        if(!suboperation_bytes || !suboperation_steps || !ids.components.empty())
            return Status::InvalidArgument;
        const auto reserve=[&] {return budget.charge(suboperation_steps,0,suboperation_bytes);};
        const auto body=[](const auto& bytes) {
            return std::string_view(reinterpret_cast<const char*>(bytes.data()),bytes.size());
        };
        try {
            if(complete.root_bytes().empty() || minimal.root_bytes().empty())return Status::InvalidArgument;
            auto st=reserve();if(st!=Status::Ok)return st;
            const auto c=CompleteXcdr2Wire::decode_ordinary_evidence(complete.root_id(),body(complete.root_bytes()),
                complete_dependencies,suboperation_bytes,suboperation_steps);
            st=reserve();if(st!=Status::Ok)return st;
            const auto m=MinimalXcdr2Wire::decode_ordinary_evidence(minimal.root_id(),body(minimal.root_bytes()),
                minimal_dependencies,suboperation_bytes,suboperation_steps);
            const auto& cd=c.dependencies();const auto& md=m.dependencies();
            // 모든 Complete 의존성이 정확히 하나의 검증 가능한 Minimal
            // 의존성으로 대응해야 한다. 서로 다른 Complete가 같은 Minimal로
            // 축약되는 것은 허용하되 Minimal 폐쇄의 누락/외부 ID는 거부한다.
            if((!annotation_limits && ids.objects.size()!=cd.size()) || ids.objects.size()>cd.size())
                return Status::InsufficientInformation;
            std::set<EquivalenceHash> annotation_closure;
            if(annotation_limits){
                // caller DTO에만 존재하는 declaration order 등의 witness를 신뢰하지 않는다.
                // 실제 도달 객체의 정규 bytes를 다시 decode한 카탈로그에서 의미 검사를 수행한다.
                CompleteDependencies decoded;
                for(const auto& dep:cd){
                    const auto source=complete_dependencies.find(dep.id.bytes);
                    if(source==complete_dependencies.end())return Status::InsufficientInformation;
                    st=reserve();if(st!=Status::Ok)return st;
                    const auto bytes=CompleteXcdr2Wire::encode_wire_object(source->second,
                        suboperation_bytes,suboperation_steps);
                    st=reserve();if(st!=Status::Ok)return st;
                    auto object=CompleteXcdr2Wire::decode_wire_object(dep.id,body(bytes),
                        suboperation_bytes,suboperation_steps);
                    st=budget.charge(1,1,sizeof(CompleteTypeObject));if(st!=Status::Ok)return st;
                    // wire에는 원본 annotation 선언 순서와 명시 default 여부가 없다.
                    // importer의 기존 값 검사를 위한 임시 순서/유효 default 표현만 구성한다.
                    // 아래 native 결과는 폐기하며 원본 IDL witness나 등록 정보로 발행하지 않는다.
                    if(auto* annotation=std::get_if<CompleteAnnotationType>(&object)){
                        st=budget.charge(annotation->parameters.size(),annotation->parameters.size(),
                            annotation->parameters.size()*sizeof(std::size_t));if(st!=Status::Ok)return st;
                        annotation->declaration_order.emplace();
                        for(std::size_t i=0;i<annotation->parameters.size();++i){
                            annotation->declaration_order->push_back(i);
                            annotation->parameters[i].explicit_default=true;
                        }
                    }
                    decoded.emplace(dep.id.bytes,std::move(object));
                }
                // 선언의 parameter type에서 alias chain을 따라 실제 metadata-only
                // 의존성을 수집한다. data 경로가 같은 ID를 요구하면 아래 Minimal
                // projection에서 mapping 누락이 검출된다. enum 원본 witness는 추정하지 않는다.
                for(const auto& entry:decoded){
                    if(ids.objects.count(entry.first))continue;
                    const auto* annotation=std::get_if<CompleteAnnotationType>(&entry.second);
                    if(!annotation)continue;
                    st=budget.charge(1,1,sizeof(EquivalenceHash));if(st!=Status::Ok)return st;
                    annotation_closure.insert(entry.first);
                    for(const auto& parameter:annotation->parameters){
                        const auto* type=&parameter.type;
                        for(std::size_t depth=0;;++depth){
                            if(depth>=64)return Status::LimitExceeded;
                            st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
                            if(std::holds_alternative<detail::Kind>(type->value) ||
                               std::holds_alternative<StringIdentifier>(type->value))break;
                            const auto* hash=std::get_if<CompleteHash>(&type->value);
                            if(!hash)return Status::InsufficientInformation;
                            const auto found=decoded.find(hash->bytes);
                            if(found==decoded.end())return Status::InsufficientInformation;
                            const auto* alias=std::get_if<CompleteAliasType>(&found->second);
                            if(!alias || alias->detail.ann_builtin || alias->related_ann_builtin ||
                               !alias->ann_custom.empty() || !alias->related_ann_custom.empty())
                                return Status::InsufficientInformation;
                            if(!ids.objects.count(hash->bytes)){
                                st=budget.charge(1,1,sizeof(EquivalenceHash));if(st!=Status::Ok)return st;
                                annotation_closure.insert(hash->bytes);
                            }
                            type=&alias->related_type;
                        }
                    }
                }
                auto limits=*annotation_limits;
                limits.validation_steps=(std::min)(limits.validation_steps,suboperation_steps);
                st=reserve();if(st!=Status::Ok)return st;
                (void)detail::CompleteObjectImport::import(c.root(),decoded,limits,{},
                    {SccReferenceForm::Resolved,true,true});
            }
            const auto verify_pair=[&](const CompleteTypeObject& input,const std::vector<std::uint8_t>& actual) {
                auto status=reserve();if(status!=Status::Ok)return status;
                const auto projected=MinimalProjection::project(input,ids,suboperation_steps);
                status=reserve();if(status!=Status::Ok)return status;
                const auto expected=MinimalXcdr2Wire::encode_object(projected,minimal_dependencies,
                    suboperation_bytes,suboperation_steps);
                status=budget.charge(expected.size(),0,0);if(status!=Status::Ok)return status;
                return expected==actual?Status::Ok:Status::InsufficientInformation;
            };
            st=verify_pair(c.root(),m.root_bytes());if(st!=Status::Ok)return st;
            std::set<EquivalenceHash> covered;
            std::vector<CompleteHash> annotation_only;
            std::size_t mapped_count=0;
            for(const auto& dep:cd) {
                st=budget.charge(1,1,sizeof(EquivalenceHash));if(st!=Status::Ok)return st;
                const auto mapped=ids.objects.find(dep.id.bytes);
                const auto source=complete_dependencies.find(dep.id.bytes);
                if(source==complete_dependencies.end())return Status::InsufficientInformation;
                if(mapped==ids.objects.end()){
                    if(!annotation_limits)return Status::InsufficientInformation;
                    if(!annotation_closure.count(dep.id.bytes))return Status::InsufficientInformation;
                    st=budget.charge(1,1,sizeof(CompleteHash));if(st!=Status::Ok)return st;
                    annotation_only.push_back(dep.id);
                    continue;
                }
                ++mapped_count;
                const auto target=std::lower_bound(md.begin(),md.end(),mapped->second.bytes,
                    [](const auto& item,const auto& hash){return item.id.bytes<hash;});
                if(target==md.end() || target->id.bytes!=mapped->second.bytes)
                    return Status::InsufficientInformation;
                const auto object=minimal_dependencies.find(mapped->second.bytes);
                if(object==minimal_dependencies.end())return Status::InsufficientInformation;
                st=reserve();if(st!=Status::Ok)return st;
                const auto actual=MinimalXcdr2Wire::encode_object(object->second,minimal_dependencies,
                    suboperation_bytes,suboperation_steps);
                if(actual.size()!=target->serialized_body_size)return Status::Malformed;
                st=verify_pair(source->second,actual);if(st!=Status::Ok)return st;
                covered.insert(mapped->second.bytes);
            }
            if(mapped_count!=ids.objects.size() || covered.size()!=md.size())return Status::InsufficientInformation;

            const auto limit=(std::numeric_limits<std::uint32_t>::max)();
            const auto count_limit=(std::numeric_limits<std::int32_t>::max)();
            if(!c.root_serialized_body_size() || c.root_serialized_body_size()>limit ||
               !m.root_serialized_body_size() || m.root_serialized_body_size()>limit ||
               cd.size()>static_cast<std::size_t>(count_limit) || md.size()>static_cast<std::size_t>(count_limit))
                return Status::LimitExceeded;
            OrdinaryTypeInformation candidate(
                {c.root_id(),static_cast<std::uint32_t>(c.root_serialized_body_size()),static_cast<std::int32_t>(cd.size())},
                {m.root_id(),static_cast<std::uint32_t>(m.root_serialized_body_size()),static_cast<std::int32_t>(md.size())});
            if(!cd.empty()) {
                CompleteOrdinaryWireEvidence::DependencyPage page;
                st=c.dependency_page(0,cd.size(),budget,page);if(st!=Status::Ok)return st;
                candidate.complete_dependencies_=std::move(page.ids);
            }
            if(!md.empty()) {
                MinimalOrdinaryWireEvidence::DependencyPage page;
                st=m.dependency_page(0,md.size(),budget,page);if(st!=Status::Ok)return st;
                candidate.minimal_dependencies_=std::move(page.ids);
            }
            candidate.annotation_only_=std::move(annotation_only);
            candidate.annotation_semantics_verified_=annotation_limits!=nullptr;
            // 양쪽 root/폐쇄/extent의 모든 검증 후에만 결과를 교체한다.
            out=std::move(candidate);return Status::Ok;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::invalid_argument&) {return Status::InsufficientInformation;}
          catch(...) {return Status::Error;}
    }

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
            detail::OperationBudget& budget,std::optional<OrdinarySccPairEvidence>& out) noexcept {
        using detail::Status;
        if(!bytes || !steps || cc.empty() || mc.empty())return Status::InvalidArgument;
        try{
            // root codec 2회, strict native import, projection 및 재인코딩.
            // 객체/그룹별 추가 투영 비용도 별도로 예약한다.
            const auto reserve=[&](){return budget.charge(steps,0,bytes);};
            for(unsigned i=0;i<7;++i){const auto st=reserve();if(st!=Status::Ok)return st;}
            for(const auto& dep:cd){(void)dep;for(unsigned i=0;i<4;++i){
                const auto st=reserve();if(st!=Status::Ok)return st;}}
            for(const auto& group:cc){(void)group;for(unsigned i=0;i<4;++i){
                const auto st=reserve();if(st!=Status::Ok)return st;}}
            const auto complete=CompleteXcdr2Wire::decode_object_with_components(c,cb,cd,cc,bytes,steps);
            const auto minimal=MinimalXcdr2Wire::decode_object_with_components(m,mb,md,mc,bytes,steps);
            MinimalXcdr2::verify_ordinary_projection(complete,minimal,cd,cc,md,mc,ids,limits,bytes,steps);
            out=OrdinarySccPairEvidence(c,m);return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(const std::invalid_argument&){return Status::Malformed;}
         catch(...){return Status::Error;}
    }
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
            detail::OperationBudget& budget,std::optional<OrdinarySccPairEvidence>& out) noexcept {
        using detail::Status;
        if(cb.size()>bytes || mb.size()>bytes)return Status::LimitExceeded;
        std::optional<OrdinarySccPairEvidence> candidate;
        const auto verified=verify(c,cb,m,mb,cd,cc,md,mc,ids,limits,bytes,steps,budget,candidate);
        if(verified!=Status::Ok)return verified;
        try{
            auto st=budget.charge(steps,0,bytes);if(st!=Status::Ok)return st;
            CompleteXcdr2Wire::match_catalog_received(cd,cc,cdo,cco,bytes-cb.size(),steps);
            st=budget.charge(steps,0,bytes);if(st!=Status::Ok)return st;
            MinimalXcdr2Wire::match_catalog_received(md,mc,mdo,mco,bytes-mb.size(),steps);
            candidate->all_received_=true;
            candidate->complete_size_=cb.size();candidate->minimal_size_=mb.size();
            out=std::move(candidate);return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(const std::invalid_argument&){return Status::Malformed;}
         catch(...){return Status::Error;}
    }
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
            std::optional<ClosedSccPairEvidence>& out) noexcept {
        using detail::Status;
        const auto* m=std::get_if<MinimalComponentMemberId>(&minimal.id.value);
        if(!m || m->index!=0 || m->length<2 || !suboperation_bytes || !suboperation_steps)
            return Status::InvalidArgument;
        try {
            const auto work=budget.charge(suboperation_steps,0,suboperation_bytes);
            if(work!=Status::Ok)return work;
            MinimalComponents catalog;
            MinimalXcdr2::receive_ordered_component({m->component,m->length,1},minimal_received,{},catalog,
                suboperation_bytes,suboperation_steps);
            std::optional<ClosedSccPairEvidence> candidate;
            const auto st=verify(complete,complete_received,minimal,catalog,limits,suboperation_bytes,
                suboperation_steps,budget,candidate);
            if(st!=Status::Ok)return st;
            candidate->all_received_=true;
            out=std::move(candidate);return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(const std::invalid_argument&){return Status::Malformed;}
         catch(...){return Status::Error;}
    }

    using LookupPair=std::pair<detail::VerifiedLookupObject,detail::VerifiedLookupObject>;
    // 검증 직후 같은 원본을 소유하는 두 sealed group body를 생성한다.
    // 별도 호출에서 proof에 임의의 bytes를 다시 붙일 수 없다.
    static detail::Status verify_lookup_objects(const detail::TypeIdentifierWithSize& complete,
            std::string_view complete_received,const detail::TypeIdentifierWithSize& minimal,
            std::string_view minimal_received,detail::ArenaLimits limits,
            std::size_t suboperation_bytes,std::size_t suboperation_steps,detail::OperationBudget& budget,
            std::optional<LookupPair>& out) noexcept {
        using detail::Status;
        if(complete_received.empty() || minimal_received.empty())return Status::Malformed;
        if(complete_received.size()>suboperation_bytes || minimal_received.size()>suboperation_bytes)
            return Status::LimitExceeded;
        auto st=budget.charge(complete_received.size(),1,complete_received.size());if(st!=Status::Ok)return st;
        st=budget.charge(minimal_received.size(),1,minimal_received.size());if(st!=Status::Ok)return st;
        try {
            // 발행할 소유 버퍼 자체를 검사한다. caller는 최초 복사까지 입력을
            // 변경하지 않아야 하며, 이후 검증은 외부 borrow에 의존하지 않는다.
            detail::VerifiedLookupObject c(complete.id,{complete_received.begin(),complete_received.end()});
            detail::VerifiedLookupObject m(minimal.id,{minimal_received.begin(),minimal_received.end()});
            const auto range=[](const auto& body){return std::string_view(
                reinterpret_cast<const char*>(body.data()),body.size());};
            std::optional<ClosedSccPairEvidence> proof;
            st=verify_received(complete,range(c.body_),minimal,range(m.body_),limits,
                suboperation_bytes,suboperation_steps,budget,proof);
            if(st!=Status::Ok)return st;
            out=LookupPair(std::move(c),std::move(m));return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }

    static detail::Status verify(const detail::TypeIdentifierWithSize& complete,
            std::string_view complete_received,const detail::TypeIdentifierWithSize& minimal,
            const MinimalComponents& minimal_components,detail::ArenaLimits limits,
            std::size_t suboperation_bytes,std::size_t suboperation_steps,detail::OperationBudget& budget,
            std::optional<ClosedSccPairEvidence>& out) noexcept {
        using detail::Status;
        const auto* c=std::get_if<CompleteComponentMemberId>(&complete.id.value);
        const auto* m=std::get_if<MinimalComponentMemberId>(&minimal.id.value);
        if(!c || !m || c->index || m->index || c->length!=m->length || c->length<2 ||
           !complete.serialized_body_size || !minimal.serialized_body_size ||
           !suboperation_bytes || !suboperation_steps)return Status::InvalidArgument;
        try {
            // 기존 하위 verifier는 각 단계에서 독립 allowance를 쓴다.
            // decode/encode, semantic import, projection/hash 및 비교의
            // 상한을 누적 장부에서 선차감한다(실제 peak allocation과 별개).
            for(unsigned i=0;i<6;++i){
                const auto st=budget.charge(suboperation_steps,0,suboperation_bytes);
                if(st!=Status::Ok)return st;
            }
            auto objects=CompleteXcdr2Wire::decode_closed_component(*c,complete_received,
                suboperation_bytes,suboperation_steps);
            CompleteComponents catalog;catalog.emplace(c->component.bytes,std::move(objects));
            MinimalXcdr2::verify_closed_component_projection({c->component,c->length,1},catalog,
                {m->component,m->length,1},minimal_components,limits,suboperation_bytes,suboperation_steps);
            out=ClosedSccPairEvidence(*c,*m,complete.serialized_body_size,minimal.serialized_body_size);
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(const std::invalid_argument&){return Status::Malformed;}
         catch(...){return Status::Error;}
    }
    // 외부 ordinary DAG가 있는 단일 SCC pair. 그룹 extent는 여전히
    // 1.3 광고의 주장으로만 유지하고, 외부 SCC 그룹은 수용하지 않는다.
    static detail::Status verify_with_ordinary(const detail::TypeIdentifierWithSize& complete,
            std::string_view complete_received,const detail::TypeIdentifierWithSize& minimal,
            const CompleteDependencies& cd,const MinimalDependencies& md,
            const MinimalComponents& minimal_components,const CompleteToMinimalIds& ids,
            detail::ArenaLimits limits,std::size_t suboperation_bytes,std::size_t suboperation_steps,
            detail::OperationBudget& budget,std::optional<ClosedSccPairEvidence>& out) noexcept {
        using detail::Status;
        const auto* c=std::get_if<CompleteComponentMemberId>(&complete.id.value);
        const auto* m=std::get_if<MinimalComponentMemberId>(&minimal.id.value);
        if(!c || !m || c->index || m->index || c->length!=m->length || c->length<2 ||
           !complete.serialized_body_size || !minimal.serialized_body_size ||
           !suboperation_bytes || !suboperation_steps)return Status::InvalidArgument;
        try {
            // 각 독립 하위 검증의 전체 allowance를 선차감한다. ordinary
            // pair별 재인코딩/투영도 누적 예산에 포함하며 환불하지 않는다.
            for(unsigned i=0;i<8;++i){
                const auto st=budget.charge(suboperation_steps,0,suboperation_bytes);if(st!=Status::Ok)return st;
            }
            for(const auto& dependency:cd){
                (void)dependency;
                for(unsigned i=0;i<4;++i){
                    const auto st=budget.charge(suboperation_steps,1,suboperation_bytes);if(st!=Status::Ok)return st;
                }
            }
            auto objects=CompleteXcdr2Wire::decode_component_with_ordinary(*c,complete_received,cd,
                suboperation_bytes,suboperation_steps);
            CompleteComponents catalog;catalog.emplace(c->component.bytes,std::move(objects));
            MinimalXcdr2::verify_component_with_ordinary_projection({c->component,c->length,1},catalog,cd,
                {m->component,m->length,1},minimal_components,md,ids,limits,suboperation_bytes,suboperation_steps);
            out=ClosedSccPairEvidence(*c,*m,complete.serialized_body_size,minimal.serialized_body_size);
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(const std::invalid_argument&){return Status::Malformed;}
         catch(...){return Status::Error;}
    }
    // 다중 SCC/ordinary 폐쇄의 scoped pair. 기존 strict importer와 두 codec을
    // 사용한다. 광고 extent는 여전히 미검증 주장이고 transport/등록 권한은 없다.
    // 외부 Complete DTO 및 Minimal DTO는 재구성 hash/투영 증거만 확인한다.
    static detail::Status verify_with_dependencies(const detail::TypeIdentifierWithSize& complete,
            std::string_view complete_received,const detail::TypeIdentifierWithSize& minimal,
            const CompleteDependencies& cd,const CompleteComponents& external,
            const MinimalDependencies& md,const MinimalComponents& mc,const CompleteToMinimalIds& ids,
            detail::ArenaLimits limits,std::size_t suboperation_bytes,std::size_t suboperation_steps,
            detail::OperationBudget& budget,std::optional<ClosedSccPairEvidence>& out) noexcept {
        using detail::Status;
        const auto* c=std::get_if<CompleteComponentMemberId>(&complete.id.value);
        const auto* m=std::get_if<MinimalComponentMemberId>(&minimal.id.value);
        if(!c || !m || c->index || m->index || c->length!=m->length || c->length<2 ||
           !complete.serialized_body_size || !minimal.serialized_body_size ||
           !suboperation_bytes || !suboperation_steps)return Status::InvalidArgument;
        try {
            // 별도 allowance를 갖는 decode/import/projection 작업의 상한을
            // 누적 장부에 먼저 예약한다. 실제 heap peak 검증과는 별개다.
            for(unsigned i=0;i<8;++i){
                const auto st=budget.charge(suboperation_steps,0,suboperation_bytes);if(st!=Status::Ok)return st;
            }
            for(const auto& dependency:cd){
                (void)dependency;
                for(unsigned i=0;i<4;++i){
                    const auto st=budget.charge(suboperation_steps,1,suboperation_bytes);if(st!=Status::Ok)return st;
                }
            }
            for(const auto& group:external){
                (void)group;
                for(unsigned i=0;i<4;++i){
                    const auto st=budget.charge(suboperation_steps,1,suboperation_bytes);if(st!=Status::Ok)return st;
                }
            }
            auto objects=CompleteXcdr2Wire::decode_component_with_dependencies(*c,complete_received,cd,external,
                suboperation_bytes,suboperation_steps);
            CompleteComponents catalog=external;
            if(!catalog.emplace(c->component.bytes,std::move(objects)).second)return Status::Malformed;
            MinimalXcdr2::verify_dependency_projection({c->component,c->length,1},catalog,cd,
                {m->component,m->length,1},mc,md,ids,limits,suboperation_bytes,suboperation_steps);
            out=ClosedSccPairEvidence(*c,*m,complete.serialized_body_size,minimal.serialized_body_size);
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(const std::invalid_argument&){return Status::Malformed;}
         catch(...){return Status::Error;}
    }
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
            std::optional<ClosedSccPairEvidence>& out) noexcept {
        using detail::Status;
        if(complete_received.size()>bytes)return Status::LimitExceeded;
        std::optional<ClosedSccPairEvidence> candidate;
        auto st=verify_with_dependencies(complete,complete_received,minimal,cd,external,md,mc,ids,
            limits,bytes,steps,budget,candidate);
        if(st!=Status::Ok)return st;
        try{
            st=budget.charge(steps,0,bytes);if(st!=Status::Ok)return st;
            CompleteXcdr2Wire::match_catalog_received(cd,external,cdo,cco,bytes-complete_received.size(),steps);
            st=budget.charge(steps,0,bytes);if(st!=Status::Ok)return st;
            MinimalXcdr2Wire::match_catalog_received(md,mc,mdo,mco,bytes,steps);
            candidate->all_received_=true;
            out=std::move(candidate);return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(const std::invalid_argument&){return Status::Malformed;}
         catch(...){return Status::Error;}
    }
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
    ClosedSccPairEvidence(CompleteComponentMemberId c,MinimalComponentMemberId m,
            std::uint32_t cs,std::uint32_t ms) noexcept
        :complete_(c),minimal_(m),complete_size_(cs),minimal_size_(ms){}
    CompleteComponentMemberId complete_;
    MinimalComponentMemberId minimal_;
    std::uint32_t complete_size_,minimal_size_;
    bool all_received_=false;
};

} // namespace dds::xtypes::type_object_preview
