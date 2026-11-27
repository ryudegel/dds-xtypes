#pragma once

#include "TypeAssignability.hpp"
#include "TypeRegistry.hpp"
#include <algorithm>
#include <optional>
#include <vector>

namespace smartdds::xtypes {

// -----------------------------------------------------------------------------
// Clause 7.6.3.1: DataRepresentationQosPolicy (Request-Offer Semantics)
// -----------------------------------------------------------------------------
constexpr uint32_t DATA_REPRESENTATION_QOS_POLICY_ID = 23;
constexpr uint32_t TYPE_CONSISTENCY_ENFORCEMENT_QOS_POLICY_ID = 24;

// Built-in Topic Parameter IDs (Clause 7.6.3.1.3, 7.6.3.2.2, 7.6.3.4.3)
namespace DiscoveryPid {
    constexpr uint16_t TYPE_NAME        = 0x0007;
    constexpr uint16_t TYPE_OBJECT_V1   = 0x0072;
    constexpr uint16_t DATA_REP         = 0x0073;
    constexpr uint16_t TYPE_CONSISTENCY = 0x0074;
    constexpr uint16_t TYPE_INFORMATION = 0x0075;
}

struct DataRepresentationQosPolicy {
    std::vector<DataRepresentationId_t> value;

    // Writer는 첫 번째 요소만 Offer (미지정 시 XTypes 1.2+는 XCDR2 또는 XCDR 기본)
    DataRepresentationId_t offered_representation() const {
        return value.empty() ? XCDR_DATA_REPRESENTATION : value.front();
    }

    // Clause 7.6.3.1.1: Writer가 Offer한 표현식이 Reader의 Request 목록에 포함되면 호환
    static bool is_compatible(const DataRepresentationQosPolicy& offered,
                              const DataRepresentationQosPolicy& requested) {
        const DataRepresentationId_t writer_rep = offered.offered_representation();
        if (requested.value.empty()) {
            // Reader가 명시하지 않으면 기본 XCDR만 수용
            return writer_rep == XCDR_DATA_REPRESENTATION;
        }
        return std::find(requested.value.begin(), requested.value.end(), writer_rep) !=
               requested.value.end();
    }
};

// -----------------------------------------------------------------------------
// Clause 7.6.3.2.2: Discovery Built-in Topic Data (XTypes 확장 필드)
// -----------------------------------------------------------------------------
struct PublicationBuiltinTopicData {
    ObjectName topic_name;
    ObjectName type_name;                              // @id(0x0007)
    DataRepresentationQosPolicy representation;        // @id(0x0073)
    std::optional<TypeInformation> type_information;   // @id(0x0075)
};

struct SubscriptionBuiltinTopicData {
    ObjectName topic_name;
    ObjectName type_name;                                     // @id(0x0007)
    DataRepresentationQosPolicy representation;               // @id(0x0073)
    TypeConsistencyEnforcementQosPolicy type_consistency;     // @id(0x0074)
    std::optional<TypeInformation> type_information;          // @id(0x0075)
};

// -----------------------------------------------------------------------------
// Clause 7.6.3.1 + 7.6.3.4: Endpoint Matcher (Discovery 매칭 판정기)
// -----------------------------------------------------------------------------
enum class EndpointMatchStatus : uint8_t {
    MATCHED = 0,
    TOPIC_MISMATCH = 1,
    INCOMPATIBLE_REPRESENTATION = 2,
    TYPE_LOOKUP_REQUIRED = 3,
    INCOMPATIBLE_TYPE = 4
};

struct EndpointMatchResult {
    EndpointMatchStatus status = EndpointMatchStatus::INCOMPATIBLE_TYPE;
    std::vector<TypeIdentifier> missing_type_ids; // TYPE_LOOKUP_REQUIRED 시 요청할 목록
};

class EndpointMatcher {
public:
    static EndpointMatchResult match(const PublicationBuiltinTopicData& pub,
                                     const SubscriptionBuiltinTopicData& sub,
                                     TypeRegistry& registry) {
        EndpointMatchResult res;

        // 0. Topic 이름 확인
        if (pub.topic_name != sub.topic_name) {
            res.status = EndpointMatchStatus::TOPIC_MISMATCH;
            return res;
        }

        // 1. Clause 7.6.3.1: DataRepresentationQosPolicy Request-Offer 검증
        if (!DataRepresentationQosPolicy::is_compatible(pub.representation, sub.representation)) {
            res.status = EndpointMatchStatus::INCOMPATIBLE_REPRESENTATION;
            return res;
        }

        // 2. Clause 7.6.3.4.2 Step 1: 양측 모두 TypeInformation 제공 시 TypeObject 기반 검증
        if (pub.type_information.has_value() && sub.type_information.has_value()) {
            const auto& pub_ti = *pub.type_information;
            const auto& sub_ti = *sub.type_information;

            // 빠른 경로: Minimal TypeIdentifier가 완전히 동일하면 즉시 매칭
            if (pub_ti.minimal.typeid_with_size.type_id == sub_ti.minimal.typeid_with_size.type_id &&
                pub_ti.minimal.typeid_with_size.type_id.is_direct_hash()) {
                res.status = EndpointMatchStatus::MATCHED;
                return res;
            }

            // 로컬 레지스트리에 누락된 원격 TypeIdentifier가 있으면 TypeLookup 요청 지시
            auto missing_pub = registry.find_missing_identifiers(pub_ti);
            auto missing_sub = registry.find_missing_identifiers(sub_ti);
            missing_pub.insert(missing_pub.end(), missing_sub.begin(), missing_sub.end());
            if (!missing_pub.empty()) {
                res.status = EndpointMatchStatus::TYPE_LOOKUP_REQUIRED;
                res.missing_type_ids = std::move(missing_pub);
                return res;
            }

            auto reader_type = registry.resolve_dynamic_type(sub_ti.minimal.typeid_with_size.type_id);
            auto writer_type = registry.resolve_dynamic_type(pub_ti.minimal.typeid_with_size.type_id);
            if (!reader_type || !writer_type) {
                res.status = EndpointMatchStatus::TYPE_LOOKUP_REQUIRED;
                if (!writer_type) res.missing_type_ids.push_back(pub_ti.minimal.typeid_with_size.type_id);
                if (!reader_type) res.missing_type_ids.push_back(sub_ti.minimal.typeid_with_size.type_id);
                return res;
            }

            const bool assignable = TypeAssignability::is_assignable_from(
                reader_type, writer_type, sub.type_consistency);
            res.status = assignable ? EndpointMatchStatus::MATCHED
                                    : EndpointMatchStatus::INCOMPATIBLE_TYPE;
            return res;
        }

        // 3. Clause 7.6.3.4.2 Step 2: 한쪽이라도 TypeInformation 미제공 시 type_name 비교
        if (sub.type_consistency.force_type_validation) {
            res.status = EndpointMatchStatus::INCOMPATIBLE_TYPE;
            return res;
        }
        res.status = (pub.type_name == sub.type_name) ? EndpointMatchStatus::MATCHED
                                                      : EndpointMatchStatus::INCOMPATIBLE_TYPE;
        return res;
    }
};

} // namespace smartdds::xtypes
