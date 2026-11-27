#pragma once

#include "DynamicType.hpp"
#include <unordered_map>

namespace smartdds::xtypes {

enum class TypeConsistencyKind : uint16_t {
    DISALLOW_TYPE_COERCION = 0,
    ALLOW_TYPE_COERCION = 1
};

struct TypeConsistencyEnforcementQosPolicy {
    TypeConsistencyKind kind = TypeConsistencyKind::ALLOW_TYPE_COERCION;
    bool ignore_sequence_bounds = true;
    bool ignore_string_bounds = true;
    bool ignore_member_names = false;
    bool prevent_type_widening = false;
    bool force_type_validation = false;
};

class TypeAssignability {
public:
    static bool is_assignable_from(const DynamicTypePtr& raw_t1,
                                   const DynamicTypePtr& raw_t2,
                                   const TypeConsistencyEnforcementQosPolicy& qos = {}) {
        if (!raw_t1 || !raw_t2) return false;
        auto t1 = raw_t1->resolve_alias();
        auto t2 = raw_t2->resolve_alias();

        if (qos.kind == TypeConsistencyKind::DISALLOW_TYPE_COERCION) {
            return t1->equals(t2);
        }

        if (t1->get_kind() != t2->get_kind()) return false;
        const TypeKind k = t1->get_kind();

        if (is_primitive_kind(k)) return true;

        if (is_string_kind(k)) {
            if (qos.ignore_string_bounds) return true;
            uint32_t b1 = t1->descriptor().bound.empty() ? BOUND_UNLIMITED : t1->descriptor().bound[0];
            uint32_t b2 = t2->descriptor().bound.empty() ? BOUND_UNLIMITED : t2->descriptor().bound[0];
            return (b1 == BOUND_UNLIMITED) || (b2 != BOUND_UNLIMITED && b2 <= b1);
        }

        if (k == TK_SEQUENCE) {
            if (!is_assignable_from(t1->descriptor().element_type, t2->descriptor().element_type, qos)) {
                return false;
            }
            if (qos.ignore_sequence_bounds) return true;
            uint32_t b1 = t1->descriptor().bound.empty() ? BOUND_UNLIMITED : t1->descriptor().bound[0];
            uint32_t b2 = t2->descriptor().bound.empty() ? BOUND_UNLIMITED : t2->descriptor().bound[0];
            return (b1 == BOUND_UNLIMITED) || (b2 != BOUND_UNLIMITED && b2 <= b1);
        }

        if (k == TK_ARRAY) {
            return t1->descriptor().bound == t2->descriptor().bound &&
                   is_assignable_from(t1->descriptor().element_type, t2->descriptor().element_type, qos);
        }

        if (k == TK_MAP) {
            if (!is_assignable_from(t1->descriptor().key_element_type, t2->descriptor().key_element_type, qos) ||
                !is_assignable_from(t1->descriptor().element_type, t2->descriptor().element_type, qos)) {
                return false;
            }
            if (qos.ignore_sequence_bounds) return true;
            uint32_t b1 = t1->descriptor().bound.empty() ? BOUND_UNLIMITED : t1->descriptor().bound[0];
            uint32_t b2 = t2->descriptor().bound.empty() ? BOUND_UNLIMITED : t2->descriptor().bound[0];
            return (b1 == BOUND_UNLIMITED) || (b2 != BOUND_UNLIMITED && b2 <= b1);
        }

        if (k == TK_STRUCTURE) {
            return is_struct_assignable_from(t1, t2, qos);
        }

        return t1->equals(t2);
    }

private:
    static bool is_struct_assignable_from(const DynamicTypePtr& t1,
                                          const DynamicTypePtr& t2,
                                          const TypeConsistencyEnforcementQosPolicy& qos) {
        const ExtensibilityKind ext = t1->descriptor().extensibility_kind;
        if (ext != t2->descriptor().extensibility_kind) return false;

        auto m1_list = t1->get_all_members_flattened();
        auto m2_list = t2->get_all_members_flattened();

        if (ext == ExtensibilityKind::FINAL && m1_list.size() != m2_list.size()) {
            return false;
        }
        if (qos.prevent_type_widening && m2_list.size() > m1_list.size()) {
            return false;
        }

        std::unordered_map<MemberId, DynamicTypeMemberPtr> m1_by_id, m2_by_id;
        for (const auto& m : m1_list) m1_by_id[m->get_id()] = m;
        for (const auto& m : m2_list) m2_by_id[m->get_id()] = m;

        size_t common_count = 0;

        for (const auto& m1 : m1_list) {
            auto it2 = m2_by_id.find(m1->get_id());
            if (it2 == m2_by_id.end()) {
                if (m1->descriptor().is_key) return false;
                continue;
            }
            const auto& m2 = it2->second;
            ++common_count;

            if (m1->descriptor().is_key != m2->descriptor().is_key) return false;
            if (!qos.ignore_member_names) {
                const bool exact_name = (m1->get_name() == m2->get_name());
                const bool hash_match = (m1->descriptor().name_hash == m2->descriptor().name_hash);
                if (!exact_name && !hash_match) return false;
            }
            if (!is_assignable_from(m1->descriptor().type, m2->descriptor().type, qos)) {
                return false;
            }
        }

        for (const auto& m2 : m2_list) {
            if (m1_by_id.find(m2->get_id()) == m1_by_id.end()) {
                if (m2->descriptor().is_key || m2->descriptor().is_must_understand) {
                    return false;
                }
            }
        }

        if (!m1_list.empty() && !m2_list.empty() && common_count == 0) {
            return false;
        }
        return true;
    }
};

} // namespace smartdds::xtypes
