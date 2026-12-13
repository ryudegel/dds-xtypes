#pragma once

#include "OrdinaryLeafIdentifierMapping.hpp"
#include "CompleteXcdr2Wire.hpp"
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
            if(ids.objects.size()!=cd.size())return Status::InsufficientInformation;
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
            for(const auto& dep:cd) {
                st=budget.charge(1,1,sizeof(EquivalenceHash));if(st!=Status::Ok)return st;
                const auto mapped=ids.objects.find(dep.id.bytes);
                const auto source=complete_dependencies.find(dep.id.bytes);
                if(mapped==ids.objects.end() || source==complete_dependencies.end())
                    return Status::InsufficientInformation;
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
            if(covered.size()!=md.size())return Status::InsufficientInformation;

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
            // 양쪽 root/폐쇄/extent의 모든 검증 후에만 결과를 교체한다.
            out=std::move(candidate);return Status::Ok;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::invalid_argument&) {return Status::InsufficientInformation;}
          catch(...) {return Status::Error;}
    }

    const std::vector<CompleteDependency>& complete_dependencies() const & noexcept {return complete_dependencies_;}
    const std::vector<MinimalDependency>& minimal_dependencies() const & noexcept {return minimal_dependencies_;}
    const std::vector<CompleteDependency>& complete_dependencies() const && =delete;
    const std::vector<MinimalDependency>& minimal_dependencies() const && =delete;

    Root<CompleteHash> complete() const noexcept {return complete_;}
    Root<MinimalHash> minimal() const noexcept {return minimal_;}

private:
    OrdinaryTypeInformation(Root<CompleteHash> complete,Root<MinimalHash> minimal) noexcept
        :complete_(complete),minimal_(minimal){}
    Root<CompleteHash> complete_;
    Root<MinimalHash> minimal_;
    std::vector<CompleteDependency> complete_dependencies_;
    std::vector<MinimalDependency> minimal_dependencies_;
};

} // namespace dds::xtypes::type_object_preview
