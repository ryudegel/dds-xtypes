#include "OrdinaryTypeInformation.hpp"
#include "MinimalXcdr2.hpp"
#include <dds/xtypes/detail/TypeArena.hpp>
#include <dds/xtypes/detail/TypeObjectImport.hpp>

#include <algorithm>
#include <limits>
#include <new>
#include <set>
#include <stdexcept>
#include <utility>
#include <variant>
#include <vector>

namespace dds::xtypes::type_object_preview {

// Existing semantic proof entry points: preserve strict importer, budgets,
// received-body evidence and transactional output publication in one owner.

detail::Status OrdinaryTypeInformation::describe_closure(
            const CompleteOrdinaryWireEvidence& complete,const MinimalOrdinaryWireEvidence& minimal,
            const CompleteDependencies& complete_dependencies,const MinimalDependencies& minimal_dependencies,
            const CompleteToMinimalIds& ids,std::size_t suboperation_bytes,std::size_t suboperation_steps,
            detail::OperationBudget& budget,std::optional<OrdinaryTypeInformation>& out) noexcept {
        return describe_closure_impl(complete,minimal,complete_dependencies,minimal_dependencies,ids,
            suboperation_bytes,suboperation_steps,budget,out,nullptr);
    }

detail::Status OrdinaryTypeInformation::describe_closure_with_annotations(
            const CompleteOrdinaryWireEvidence& complete,const MinimalOrdinaryWireEvidence& minimal,
            const CompleteDependencies& complete_dependencies,const MinimalDependencies& minimal_dependencies,
            const CompleteToMinimalIds& ids,detail::ArenaLimits limits,
            std::size_t suboperation_bytes,std::size_t suboperation_steps,
            detail::OperationBudget& budget,std::optional<OrdinaryTypeInformation>& out) noexcept {
        return describe_closure_impl(complete,minimal,complete_dependencies,minimal_dependencies,ids,
            suboperation_bytes,suboperation_steps,budget,out,&limits);
    }

detail::Status OrdinaryTypeInformation::describe_closure_impl(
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

detail::Status OrdinarySccPairEvidence::verify(CompleteHash c,std::string_view cb,MinimalHash m,std::string_view mb,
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

detail::Status OrdinarySccPairEvidence::verify_received(CompleteHash c,std::string_view cb,MinimalHash m,std::string_view mb,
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

detail::Status ClosedSccPairEvidence::verify_received(const detail::TypeIdentifierWithSize& complete,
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

detail::Status ClosedSccPairEvidence::verify_lookup_objects(const detail::TypeIdentifierWithSize& complete,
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

detail::Status ClosedSccPairEvidence::verify(const detail::TypeIdentifierWithSize& complete,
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

detail::Status ClosedSccPairEvidence::verify_with_ordinary(const detail::TypeIdentifierWithSize& complete,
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

detail::Status ClosedSccPairEvidence::verify_with_dependencies(const detail::TypeIdentifierWithSize& complete,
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

detail::Status ClosedSccPairEvidence::verify_received_with_dependencies(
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

} // namespace dds::xtypes::type_object_preview
