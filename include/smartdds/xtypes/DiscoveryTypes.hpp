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

    DataRepresentationId_t offered_representation() const {
        return value.empty() ? XCDR_DATA_REPRESENTATION : value.front();
    }

    // Clause 7.6.3.1.1: Writer's offered representation must be in Reader's requested list
    static bool is_compatible(const DataRepresentationQosPolicy& offered,
                              const DataRepresentationQosPolicy& requested) {
        const DataRepresentationId_t writer_rep = offered.offered_representation();
        if (requested.value.empty()) {
            return writer_rep == XCDR_DATA_REPRESENTATION;
        }
        return std::find(requested.value.begin(), requested.value.end(), writer_rep) !=
               requested.value.end();
    }
};

// -----------------------------------------------------------------------------
// Clause 7.6.3.2.2: Discovery Built-in Topic Data (XTypes Extended Fields)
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
    bool has_type_consistency = true;                         // false => remote omitted PID 0x0074 -> DISALLOW_TYPE_COERCION
    std::optional<TypeInformation> type_information;          // @id(0x0075)

    // Clause 7.6.3.4.1: If remote Subscription omits TypeConsistencyEnforcementQosPolicy,
    // treat as DISALLOW_TYPE_COERCION (with force_type_validation = false).
    TypeConsistencyEnforcementQosPolicy effective_type_consistency() const {
        if (!has_type_consistency) {
            TypeConsistencyEnforcementQosPolicy def;
            def.kind = TypeConsistencyKind::DISALLOW_TYPE_COERCION;
            def.ignore_sequence_bounds = false;
            def.ignore_string_bounds = false;
            def.ignore_member_names = false;
            def.prevent_type_widening = true;
            def.force_type_validation = false;
            return def;
        }
        return type_consistency;
    }
};

// -----------------------------------------------------------------------------
// Clause 7.6.3.1 + 7.6.3.4.2: Endpoint Matcher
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
    std::vector<TypeIdentifier> missing_type_ids;
};

class EndpointMatcher {
public:
    static EndpointMatchResult match(const PublicationBuiltinTopicData& pub,
                                     const SubscriptionBuiltinTopicData& sub,
                                     TypeRegistry& registry) {
        EndpointMatchResult res;

        // 0. Topic Name match
        if (pub.topic_name != sub.topic_name) {
            res.status = EndpointMatchStatus::TOPIC_MISMATCH;
            return res;
        }

        // 1. Clause 7.6.3.1: DataRepresentationQosPolicy Request-Offer compatibility
        if (!DataRepresentationQosPolicy::is_compatible(pub.representation, sub.representation)) {
            res.status = EndpointMatchStatus::INCOMPATIBLE_REPRESENTATION;
            return res;
        }

        const auto policy = sub.effective_type_consistency();
        const bool pub_has_ti = pub.type_information.has_value() &&
                                pub.type_information->minimal.typeid_with_size.type_id.discriminator != TK_NONE;
        const bool sub_has_ti = sub.type_information.has_value() &&
                                sub.type_information->minimal.typeid_with_size.type_id.discriminator != TK_NONE;

        // 2. Clause 7.6.3.4.2 Step 1: Both endpoints provide TypeInformation
        if (pub_has_ti && sub_has_ti) {
            const auto& pub_ti = *pub.type_information;
            const auto& sub_ti = *sub.type_information;
            const auto& pub_min_id = pub_ti.minimal.typeid_with_size.type_id;
            const auto& sub_min_id = sub_ti.minimal.typeid_with_size.type_id;

            // Minimal Equivalence fast path (covers both Direct Hash and SCC)
            if (pub_min_id == sub_min_id && pub_min_id.is_hash_based()) {
                res.status = EndpointMatchStatus::MATCHED;
                return res;
            }

            // Clause 7.6.3.4.2: DISALLOW_TYPE_COERCION requires Minimal Type Equivalence!
            if (policy.kind == TypeConsistencyKind::DISALLOW_TYPE_COERCION) {
                res.status = EndpointMatchStatus::INCOMPATIBLE_TYPE;
                return res;
            }

            // ALLOW_TYPE_COERCION: ensure remote TypeObjects are available via TypeLookup if missing
            auto missing_pub = registry.find_missing_identifiers(pub_ti);
            auto missing_sub = registry.find_missing_identifiers(sub_ti);
            missing_pub.insert(missing_pub.end(), missing_sub.begin(), missing_sub.end());
            if (!missing_pub.empty()) {
                res.status = EndpointMatchStatus::TYPE_LOOKUP_REQUIRED;
                res.missing_type_ids = std::move(missing_pub);
                return res;
            }

            auto reader_type = registry.resolve_dynamic_type(sub_min_id);
            auto writer_type = registry.resolve_dynamic_type(pub_min_id);
            if (!reader_type || !writer_type) {
                res.status = EndpointMatchStatus::TYPE_LOOKUP_REQUIRED;
                if (!writer_type) res.missing_type_ids.push_back(pub_min_id.as_whole_scc_identifier());
                if (!reader_type) res.missing_type_ids.push_back(sub_min_id.as_whole_scc_identifier());
                return res;
            }

            const bool use_xcdr2 = (pub.representation.offered_representation() == XCDR2_DATA_REPRESENTATION);
            const bool assignable = TypeAssignability::is_assignable_from(
                reader_type, writer_type, policy, use_xcdr2);
            res.status = assignable ? EndpointMatchStatus::MATCHED
                                    : EndpointMatchStatus::INCOMPATIBLE_TYPE;
            return res;
        }

        // 3. Clause 7.6.3.4.2 Step 2: Missing TypeInformation on either side
        if (policy.force_type_validation) {
            res.status = EndpointMatchStatus::INCOMPATIBLE_TYPE;
            return res;
        }
        res.status = (pub.type_name == sub.type_name) ? EndpointMatchStatus::MATCHED
                                                      : EndpointMatchStatus::INCOMPATIBLE_TYPE;
        return res;
    }
};

} // namespace smartdds::xtypes
