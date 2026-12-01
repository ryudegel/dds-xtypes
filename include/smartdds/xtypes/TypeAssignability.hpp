#pragma once

#include "DynamicType.hpp"
#include <algorithm>
#include <set>
#include <unordered_map>
#include <unordered_set>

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

// -----------------------------------------------------------------------------
// Clause 7.2.4.2~7.2.4.4 (Table 15~19) & Clause 7.6.3.4: Type Assignability
// Cycle-safe for recursive/mutually-dependent types via VisitedPairSet.
// -----------------------------------------------------------------------------
class TypeAssignability {
public:
    using VisitedPairSet = std::set<std::pair<const DynamicType*, const DynamicType*>>;

    // Clause 7.2.4.2: Concept of Delimited Types (XCDR2 by default; APPENDABLE is non-delimited in XCDR1)
    static bool is_delimited(const DynamicTypePtr& raw_t, bool xcdr2 = true) {
        std::unordered_set<const DynamicType*> visited;
        return is_delimited_impl(raw_t, xcdr2, visited);
    }

    // Clause 7.2.4.3: T1 is-strongly-assignable-from T2
    static bool is_strongly_assignable_from(const DynamicTypePtr& raw_t1,
                                            const DynamicTypePtr& raw_t2,
                                            const TypeConsistencyEnforcementQosPolicy& qos = {},
                                            bool xcdr2 = true) {
        VisitedPairSet visited;
        return is_strongly_assignable_impl(raw_t1, raw_t2, qos, xcdr2, visited);
    }

    static bool is_assignable_from(const DynamicTypePtr& raw_t1,
                                   const DynamicTypePtr& raw_t2,
                                   const TypeConsistencyEnforcementQosPolicy& qos = {},
                                   bool xcdr2 = true) {
        VisitedPairSet visited;
        return is_assignable_impl(raw_t1, raw_t2, qos, xcdr2, visited);
    }

private:
    static bool is_delimited_impl(const DynamicTypePtr& raw_t,
                                  bool xcdr2,
                                  std::unordered_set<const DynamicType*>& visited) {
        if (!raw_t) return false;
        auto t = raw_t->resolve_alias();
        if (!visited.insert(t.get()).second) return true; // Cycle through delimited container/mutable

        const TypeKind k = t->get_kind();
        if (is_primitive_kind(k) || is_string_kind(k) || k == TK_ENUM || k == TK_BITMASK) {
            return true;
        }
        if (k == TK_SEQUENCE || k == TK_ARRAY) {
            return is_delimited_impl(t->descriptor().element_type, xcdr2, visited);
        }
        if (k == TK_MAP) {
            return is_delimited_impl(t->descriptor().key_element_type, xcdr2, visited) &&
                   is_delimited_impl(t->descriptor().element_type, xcdr2, visited);
        }
        if (k == TK_STRUCTURE || k == TK_UNION) {
            const auto ext = t->descriptor().extensibility_kind;
            if (ext == ExtensibilityKind::MUTABLE) return true;
            if (ext == ExtensibilityKind::APPENDABLE) return xcdr2;
            return false; // FINAL is never delimited
        }
        return false;
    }

    static bool is_strongly_assignable_impl(const DynamicTypePtr& raw_t1,
                                            const DynamicTypePtr& raw_t2,
                                            const TypeConsistencyEnforcementQosPolicy& qos,
                                            bool xcdr2,
                                            VisitedPairSet& visited) {
        if (!is_assignable_impl(raw_t1, raw_t2, qos, xcdr2, visited)) return false;
        auto t1 = raw_t1->resolve_alias();
        auto t2 = raw_t2->resolve_alias();

        // Clause 7.2.4.3: T1 assignable from T2 AND T2 is a delimited type => strongly assignable
        if (is_delimited(t2, xcdr2)) return true;

        const auto pair_key = std::make_pair(t1.get(), t2.get());
        if (visited.count(pair_key) > 0) return true;
        visited.insert(pair_key);

        struct Guard {
            VisitedPairSet& s;
            std::pair<const DynamicType*, const DynamicType*> k;
            ~Guard() { s.erase(k); }
        } guard{visited, pair_key};

        // Non-delimited types (FINAL struct/union or collections of FINAL):
        // must be structurally equivalent in layout and all members strongly assignable
        if (t1->get_kind() == TK_STRUCTURE && t2->get_kind() == TK_STRUCTURE) {
            auto m1 = t1->get_all_members_flattened();
            auto m2 = t2->get_all_members_flattened();
            if (m1.size() != m2.size()) return false;
            for (size_t i = 0; i < m1.size(); ++i) {
                if (m1[i]->get_id() != m2[i]->get_id() ||
                    m1[i]->descriptor().is_optional != m2[i]->descriptor().is_optional ||
                    !is_strongly_assignable_impl(m1[i]->descriptor().type, m2[i]->descriptor().type, qos, xcdr2, visited)) {
                    return false;
                }
            }
            return true;
        }
        if (t1->get_kind() == TK_UNION && t2->get_kind() == TK_UNION) {
            return is_union_assignable_from(t1, t2, qos, xcdr2, /*require_strong=*/true, visited);
        }
        if (t1->get_kind() == TK_ARRAY && t2->get_kind() == TK_ARRAY) {
            return t1->descriptor().bound == t2->descriptor().bound &&
                   is_strongly_assignable_impl(t1->descriptor().element_type, t2->descriptor().element_type, qos, xcdr2, visited);
        }
        if (t1->get_kind() == TK_SEQUENCE && t2->get_kind() == TK_SEQUENCE) {
            return is_strongly_assignable_impl(t1->descriptor().element_type, t2->descriptor().element_type, qos, xcdr2, visited);
        }
        if (t1->get_kind() == TK_MAP && t2->get_kind() == TK_MAP) {
            return is_strongly_assignable_impl(t1->descriptor().key_element_type, t2->descriptor().key_element_type, qos, xcdr2, visited) &&
                   is_strongly_assignable_impl(t1->descriptor().element_type, t2->descriptor().element_type, qos, xcdr2, visited);
        }
        return t1->equals(t2);
    }

    static bool is_assignable_impl(const DynamicTypePtr& raw_t1,
                                   const DynamicTypePtr& raw_t2,
                                   const TypeConsistencyEnforcementQosPolicy& qos,
                                   bool xcdr2,
                                   VisitedPairSet& visited) {
        if (!raw_t1 || !raw_t2) return false;
        auto t1 = raw_t1->resolve_alias();
        auto t2 = raw_t2->resolve_alias();

        if (qos.kind == TypeConsistencyKind::DISALLOW_TYPE_COERCION) {
            return t1->equals(t2);
        }

        // Cycle guard for recursive / mutually-dependent types
        const auto pair_key = std::make_pair(t1.get(), t2.get());
        if (visited.count(pair_key) > 0) return true;
        visited.insert(pair_key);

        struct Guard {
            VisitedPairSet& s;
            std::pair<const DynamicType*, const DynamicType*> k;
            ~Guard() { s.erase(k); }
        } guard{visited, pair_key};

        const TypeKind k1 = t1->get_kind();
        const TypeKind k2 = t2->get_kind();

        // Table 15 & Table 18: Primitive <-> Bitmask assignability
        if (is_uint_bitmask_compatible(k1, t2) || is_uint_bitmask_compatible(k2, t1)) {
            return true;
        }

        if (k1 != k2) return false;

        if (is_primitive_kind(k1)) return true;

        // Table 16: String / WString
        if (is_string_kind(k1)) {
            if (qos.ignore_string_bounds) return true;
            return bound_ge(t1, t2);
        }

        // Table 17: Sequence (element must be strongly assignable)
        if (k1 == TK_SEQUENCE) {
            if (!is_strongly_assignable_impl(t1->descriptor().element_type, t2->descriptor().element_type, qos, xcdr2, visited)) {
                return false;
            }
            if (qos.ignore_sequence_bounds) return true;
            return bound_ge(t1, t2);
        }

        // Table 17: Array (identical bounds + element strongly assignable)
        if (k1 == TK_ARRAY) {
            return t1->descriptor().bound == t2->descriptor().bound &&
                   is_strongly_assignable_impl(t1->descriptor().element_type, t2->descriptor().element_type, qos, xcdr2, visited);
        }

        // Table 17: Map (key & element strongly assignable + optional bound check)
        if (k1 == TK_MAP) {
            if (!is_strongly_assignable_impl(t1->descriptor().key_element_type, t2->descriptor().key_element_type, qos, xcdr2, visited) ||
                !is_strongly_assignable_impl(t1->descriptor().element_type, t2->descriptor().element_type, qos, xcdr2, visited)) {
                return false;
            }
            if (qos.ignore_sequence_bounds) return true;
            return bound_ge(t1, t2);
        }

        // Table 18: Bitmask <-> Bitmask
        if (k1 == TK_BITMASK) {
            const uint32_t b1 = t1->descriptor().bound.empty() ? 32u : t1->descriptor().bound[0];
            const uint32_t b2 = t2->descriptor().bound.empty() ? 32u : t2->descriptor().bound[0];
            return b1 == b2;
        }

        // Table 18: Enum
        if (k1 == TK_ENUM) {
            return is_enum_assignable_from(t1, t2, qos);
        }

        // Table 19: Structure
        if (k1 == TK_STRUCTURE) {
            return is_struct_assignable_from(t1, t2, qos, xcdr2, visited);
        }

        // Table 19: Union
        if (k1 == TK_UNION) {
            return is_union_assignable_from(t1, t2, qos, xcdr2, /*require_strong=*/false, visited);
        }

        return t1->equals(t2);
    }

    static bool bound_ge(const DynamicTypePtr& t1, const DynamicTypePtr& t2) {
        const uint32_t b1 = t1->descriptor().bound.empty() ? BOUND_UNLIMITED : t1->descriptor().bound[0];
        const uint32_t b2 = t2->descriptor().bound.empty() ? BOUND_UNLIMITED : t2->descriptor().bound[0];
        return (b1 == BOUND_UNLIMITED) || (b2 != BOUND_UNLIMITED && b2 <= b1);
    }

    static bool names_match(const DynamicTypeMemberPtr& m1, const DynamicTypeMemberPtr& m2) {
        return (m1->get_name() == m2->get_name()) ||
               (m1->descriptor().name_hash == m2->descriptor().name_hash);
    }

    static size_t enum_holder_bytes(const DynamicTypePtr& e) {
        const uint32_t bits = e->descriptor().bound.empty() ? 32u : e->descriptor().bound[0];
        return (bits <= 8) ? 1 : (bits <= 16) ? 2 : 4;
    }

    static bool is_uint_bitmask_compatible(TypeKind uint_k, const DynamicTypePtr& bm) {
        if (bm->get_kind() != TK_BITMASK) return false;
        const uint32_t b = bm->descriptor().bound.empty() ? 32u : bm->descriptor().bound[0];
        switch (uint_k) {
            case TK_UINT8:  return b >= 1  && b <= 8;
            case TK_UINT16: return b >= 9  && b <= 16;
            case TK_UINT32: return b >= 17 && b <= 32;
            case TK_UINT64: return b >= 33 && b <= 64;
            default:        return false;
        }
    }

    // Table 18: Enumeration assignability
    static bool is_enum_assignable_from(const DynamicTypePtr& t1,
                                        const DynamicTypePtr& t2,
                                        const TypeConsistencyEnforcementQosPolicy& qos) {
        const ExtensibilityKind ext = t1->descriptor().extensibility_kind;
        if (ext != t2->descriptor().extensibility_kind) return false;
        if (enum_holder_bytes(t1) != enum_holder_bytes(t2)) return false;

        std::unordered_map<MemberId, DynamicTypeMemberPtr> l1_by_val, l2_by_val;
        std::unordered_map<std::string, MemberId> l1_by_name, l2_by_name;

        for (uint32_t i = 0; i < t1->get_member_count(); ++i) {
            DynamicTypeMemberPtr m; t1->get_member_by_index(m, i);
            l1_by_val[m->get_id()] = m;
            l1_by_name[m->get_name()] = m->get_id();
        }
        for (uint32_t i = 0; i < t2->get_member_count(); ++i) {
            DynamicTypeMemberPtr m; t2->get_member_by_index(m, i);
            l2_by_val[m->get_id()] = m;
            l2_by_name[m->get_name()] = m->get_id();
        }

        if (ext == ExtensibilityKind::FINAL && l1_by_val.size() != l2_by_val.size()) {
            return false;
        }

        for (const auto& [val, m1] : l1_by_val) {
            auto it2 = l2_by_val.find(val);
            if (it2 == l2_by_val.end()) {
                if (ext == ExtensibilityKind::FINAL) return false;
                continue;
            }
            if (!qos.ignore_member_names && !names_match(m1, it2->second)) {
                return false;
            }
        }

        if (!qos.ignore_member_names) {
            for (const auto& [name, val1] : l1_by_name) {
                auto it2 = l2_by_name.find(name);
                if (it2 != l2_by_name.end() && it2->second != val1) {
                    return false;
                }
            }
        }
        return true;
    }

    // Table 19: Key member extra constraints (prevent key aliasing/truncation)
    static bool check_key_member_constraints(const DynamicTypePtr& raw_m1,
                                             const DynamicTypePtr& raw_m2) {
        auto t1 = raw_m1->resolve_alias();
        auto t2 = raw_m2->resolve_alias();
        const TypeKind k = t1->get_kind();
        if (is_string_kind(k) || k == TK_SEQUENCE) {
            if (!bound_ge(t1, t2)) return false;
        }
        if (k == TK_ENUM) {
            // All literals in m2.type must appear in m1.type
            for (uint32_t i = 0; i < t2->get_member_count(); ++i) {
                DynamicTypeMemberPtr lit2, lit1;
                t2->get_member_by_index(lit2, i);
                if (t1->get_member(lit1, lit2->get_id()) != ReturnCode_t::RETCODE_OK) {
                    return false;
                }
            }
        }
        return true;
    }

    // Table 19: Union assignability
    static bool is_union_assignable_from(const DynamicTypePtr& t1,
                                         const DynamicTypePtr& t2,
                                         const TypeConsistencyEnforcementQosPolicy& qos,
                                         bool xcdr2,
                                         bool require_strong,
                                         VisitedPairSet& visited) {
        const ExtensibilityKind ext = t1->descriptor().extensibility_kind;
        if (ext != t2->descriptor().extensibility_kind) return false;

        // Table 19: Either discriminators of both T1 and T2 are keys or neither are keys
        if (t1->descriptor().is_discriminator_key != t2->descriptor().is_discriminator_key) {
            return false;
        }

        // Table 19: T1.discriminator.type is-strongly-assignable-from T2.discriminator.type
        if (!is_strongly_assignable_impl(t1->descriptor().discriminator_type,
                                         t2->descriptor().discriminator_type, qos, xcdr2, visited)) {
            return false;
        }

        std::unordered_map<MemberId, DynamicTypeMemberPtr> m1_by_id, m2_by_id;
        std::unordered_map<int32_t, DynamicTypeMemberPtr> m1_by_lbl, m2_by_lbl;
        DynamicTypeMemberPtr m1_def, m2_def;

        for (uint32_t i = 0; i < t1->get_member_count(); ++i) {
            DynamicTypeMemberPtr m; t1->get_member_by_index(m, i);
            m1_by_id[m->get_id()] = m;
            if (m->descriptor().is_default_label) m1_def = m;
            for (int32_t lbl : m->descriptor().label) m1_by_lbl[lbl] = m;
        }
        for (uint32_t i = 0; i < t2->get_member_count(); ++i) {
            DynamicTypeMemberPtr m; t2->get_member_by_index(m, i);
            m2_by_id[m->get_id()] = m;
            if (m->descriptor().is_default_label) m2_def = m;
            for (int32_t lbl : m->descriptor().label) m2_by_lbl[lbl] = m;
        }

        if (!qos.ignore_member_names) {
            for (const auto& [id1, m1] : m1_by_id) {
                auto it2 = m2_by_id.find(id1);
                if (it2 != m2_by_id.end() && !names_match(m1, it2->second)) return false;
                for (const auto& [id2, m2] : m2_by_id) {
                    if (names_match(m1, m2) && id1 != id2) return false;
                }
            }
        }

        auto check_type = [&](const DynamicTypePtr& a, const DynamicTypePtr& b) {
            return require_strong ? is_strongly_assignable_impl(a, b, qos, xcdr2, visited)
                                  : is_assignable_impl(a, b, qos, xcdr2, visited);
        };

        if (ext == ExtensibilityKind::FINAL) {
            if (m1_by_lbl.size() != m2_by_lbl.size()) return false;
            if (static_cast<bool>(m1_def) != static_cast<bool>(m2_def)) return false;
            for (const auto& [lbl, m1] : m1_by_lbl) {
                if (m2_by_lbl.find(lbl) == m2_by_lbl.end()) return false;
            }
        }

        size_t common_non_default_labels = 0;

        for (const auto& [lbl, m2] : m2_by_lbl) {
            auto it1 = m1_by_lbl.find(lbl);
            if (it1 != m1_by_lbl.end()) {
                ++common_non_default_labels;
                if (!check_type(it1->second->descriptor().type, m2->descriptor().type)) return false;
            } else if (m1_def) {
                if (!check_type(m1_def->descriptor().type, m2->descriptor().type)) return false;
            }
        }

        if (m2_def) {
            for (const auto& [lbl, m1] : m1_by_lbl) {
                if (m2_by_lbl.find(lbl) == m2_by_lbl.end()) {
                    if (!check_type(m1->descriptor().type, m2_def->descriptor().type)) return false;
                }
            }
        }

        if (m1_def && m2_def) {
            if (!check_type(m1_def->descriptor().type, m2_def->descriptor().type)) return false;
        }

        if (ext != ExtensibilityKind::FINAL && !m1_by_lbl.empty() && !m2_by_lbl.empty() &&
            common_non_default_labels == 0) {
            return false;
        }
        return true;
    }

    // Table 19 + Clause 7.6.3.4.1: Structure assignability (separated by FINAL / APPENDABLE / MUTABLE)
    static bool is_struct_assignable_from(const DynamicTypePtr& t1,
                                          const DynamicTypePtr& t2,
                                          const TypeConsistencyEnforcementQosPolicy& qos,
                                          bool xcdr2,
                                          VisitedPairSet& visited) {
        const ExtensibilityKind ext = t1->descriptor().extensibility_kind;
        if (ext != t2->descriptor().extensibility_kind) return false;

        auto m1_list = t1->get_all_members_flattened();
        auto m2_list = t2->get_all_members_flattened();

        // 1. Extensibility-specific structural rules
        if (ext == ExtensibilityKind::FINAL) {
            if (m1_list.size() != m2_list.size()) return false;
            if (!check_positional_members(m1_list, m2_list, qos, xcdr2, visited)) return false;
        } else if (ext == ExtensibilityKind::APPENDABLE) {
            if (!check_positional_members(m1_list, m2_list, qos, xcdr2, visited)) return false;
        }
        // MUTABLE allows arbitrary reordering / additions / removals matched by memberId

        // 2. Bidirectional name <-> ID consistency (unless ignore_member_names)
        if (!qos.ignore_member_names) {
            for (const auto& m1 : m1_list) {
                for (const auto& m2 : m2_list) {
                    if (m1->get_id() == m2->get_id() && !names_match(m1, m2)) return false;
                    if (names_match(m1, m2) && m1->get_id() != m2->get_id()) return false;
                }
            }
        }

        // 3. Member-by-member ID matching, key, must_understand, and prevent_type_widening
        std::unordered_map<MemberId, DynamicTypeMemberPtr> m1_by_id, m2_by_id;
        for (const auto& m : m1_list) m1_by_id[m->get_id()] = m;
        for (const auto& m : m2_list) m2_by_id[m->get_id()] = m;

        size_t common_count = 0;

        for (const auto& m1 : m1_list) {
            auto it2 = m2_by_id.find(m1->get_id());
            if (it2 == m2_by_id.end()) {
                if (m1->descriptor().is_key) return false;
                if (m1->descriptor().is_must_understand && !m1->descriptor().is_optional) return false;
                if (qos.prevent_type_widening && !m1->descriptor().is_optional) return false;
                continue;
            }
            const auto& m2 = it2->second;
            ++common_count;

            if (m1->descriptor().is_key != m2->descriptor().is_key) return false;
            if (!is_assignable_impl(m1->descriptor().type, m2->descriptor().type, qos, xcdr2, visited)) {
                return false;
            }
            if (m1->descriptor().is_key && !check_key_member_constraints(m1->descriptor().type, m2->descriptor().type)) {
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

    static bool check_positional_members(const std::vector<DynamicTypeMemberPtr>& m1_list,
                                         const std::vector<DynamicTypeMemberPtr>& m2_list,
                                         const TypeConsistencyEnforcementQosPolicy& qos,
                                         bool xcdr2,
                                         VisitedPairSet& visited) {
        const size_t min_len = std::min(m1_list.size(), m2_list.size());
        for (size_t i = 0; i < min_len; ++i) {
            const auto& m1 = m1_list[i];
            const auto& m2 = m2_list[i];
            if (m1->get_id() != m2->get_id()) return false;
            if (m1->descriptor().is_optional != m2->descriptor().is_optional) return false;
            if (!is_strongly_assignable_impl(m1->descriptor().type, m2->descriptor().type, qos, xcdr2, visited)) {
                return false;
            }
        }
        return true;
    }
};

} // namespace smartdds::xtypes
