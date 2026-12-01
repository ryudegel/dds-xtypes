#pragma once

#include "TypeObject.hpp"
#include <iomanip>
#include <mutex>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

namespace smartdds::xtypes {

// -----------------------------------------------------------------------------
// TypeRegistry: Minimal + Complete + SCC TypeObject Repository & Reconstructor
// - Supports Plain Root Type registration (Clause 7.3.4.1)
// - Enforces MD5 EquivalenceHash integrity check on remote TypeObjects
// - Supports atomic Whole-SCC verification & lookup (Clause 7.6.3.3.4.2)
// - Reconstructs all 10 Annex B TypeObject kinds into DynamicType
// -----------------------------------------------------------------------------
class TypeRegistry {
public:
    struct Entry {
        TypeIdentifier id;
        TypeObject type_object;
        uint32_t serialized_size = 0;
        DynamicTypePtr dynamic_type;
    };

    TypeInformation register_type(const DynamicTypePtr& raw_type) {
        std::lock_guard<std::mutex> lock(mutex_);
        TypeInformation info;
        if (!raw_type) return info;

        auto all = TypeObjectCodec::compute_all_with_scc(raw_type);

        // Plain Root Type (Primitive, String, or Plain Collection with no Non-Plain root)
        auto root_it = all.find(raw_type.get());
        if (root_it == all.end()) {
            const TypeIdentifier min_id = TypeObjectCodec::build_minimal_identifier(raw_type);
            const TypeIdentifier cmp_id = TypeObjectCodec::build_complete_identifier(raw_type);
            info.minimal.typeid_with_size = {min_id, 0u};
            info.complete.typeid_with_size = {cmp_id, 0u};

            // Still register any reachable Non-Plain dependencies (e.g. sequence<MyStruct>)
            std::unordered_set<std::string> seen_min, seen_cmp;
            for (const auto& [ptr, art] : all) {
                register_artifacts_locked(ptr, art);
                const TypeIdentifier dep_min = art.minimal_id.as_whole_scc_identifier();
                if (seen_min.insert(TypeObjectCodec::to_key_string(dep_min)).second) {
                    info.minimal.dependent_typeids.push_back({dep_min, art.minimal_size});
                }
                const TypeIdentifier dep_cmp = art.complete_id.as_whole_scc_identifier();
                if (seen_cmp.insert(TypeObjectCodec::to_key_string(dep_cmp)).second) {
                    info.complete.dependent_typeids.push_back({dep_cmp, art.complete_size});
                }
            }
            info.minimal.dependent_typeid_count = static_cast<int32_t>(info.minimal.dependent_typeids.size());
            info.complete.dependent_typeid_count = static_cast<int32_t>(info.complete.dependent_typeids.size());
            return info;
        }

        std::unordered_set<std::string> seen_min_deps, seen_cmp_deps;
        const std::string root_min_key = TypeObjectCodec::to_key_string(root_it->second.minimal_id.as_whole_scc_identifier());
        const std::string root_cmp_key = TypeObjectCodec::to_key_string(root_it->second.complete_id.as_whole_scc_identifier());

        for (const auto& [ptr, art] : all) {
            register_artifacts_locked(ptr, art);

            const TypeIdentifier dep_min_id = art.minimal_id.as_whole_scc_identifier();
            const std::string dep_min_key = TypeObjectCodec::to_key_string(dep_min_id);
            if (dep_min_key != root_min_key && seen_min_deps.insert(dep_min_key).second) {
                info.minimal.dependent_typeids.push_back({dep_min_id, art.minimal_size});
            }

            const TypeIdentifier dep_cmp_id = art.complete_id.as_whole_scc_identifier();
            const std::string dep_cmp_key = TypeObjectCodec::to_key_string(dep_cmp_id);
            if (dep_cmp_key != root_cmp_key && seen_cmp_deps.insert(dep_cmp_key).second) {
                info.complete.dependent_typeids.push_back({dep_cmp_id, art.complete_size});
            }
        }

        info.minimal.typeid_with_size = {root_it->second.minimal_id, root_it->second.minimal_size};
        info.minimal.dependent_typeid_count = static_cast<int32_t>(info.minimal.dependent_typeids.size());

        info.complete.typeid_with_size = {root_it->second.complete_id, root_it->second.complete_size};
        info.complete.dependent_typeid_count = static_cast<int32_t>(info.complete.dependent_typeids.size());
        return info;
    }

    // Registers a remote TypeObject with strict MD5 EquivalenceHash verification!
    // Returns false and rejects registration if EquivalenceKind or MD5 hash mismatches.
    bool register_remote_type_object(const TypeIdentifier& id, const TypeObject& obj) {
        if (!id.is_hash_based()) return false;
        if (obj.kind != EK_MINIMAL && obj.kind != EK_COMPLETE) return false;
        if (id.hash_equivalence_kind() != obj.kind) return false;

        const TypeKind inner_kind = (obj.kind == EK_MINIMAL) ? obj.minimal.kind : obj.complete.kind;
        if (inner_kind == TK_NONE) return false;

        auto bytes = TypeObjectCodec::serialize_type_object(obj);
        if (id.is_direct_hash()) {
            const EquivalenceHash computed = Md5Hasher::compute_equivalence_hash(bytes);
            if (computed != id.equivalence_hash) {
                return false; // Reject tampered or mismatched TypeObject
            }
        } else if (id.is_scc()) {
            if (id.sc_component_id.scc_length <= 0 ||
                id.sc_component_id.scc_index < 1 ||
                id.sc_component_id.scc_index > id.sc_component_id.scc_length) {
                return false;
            }
        }

        std::lock_guard<std::mutex> lock(mutex_);
        const std::string key = TypeObjectCodec::to_key_string(id);
        entries_[key] = Entry{id, obj, static_cast<uint32_t>(bytes.size()), nullptr};
        if (id.is_scc() && id.sc_component_id.scc_index > 0) {
            const std::string scc_key = TypeObjectCodec::to_key_string(id.as_whole_scc_identifier());
            scc_members_[scc_key][id.sc_component_id.scc_index] = id;
        }
        return true;
    }

    // Atomic Whole-SCC verification & registration (Clause 7.3.4.9.2 & 7.6.3.3.4.2)
    bool register_remote_scc(const std::vector<TypeIdentifierTypeObjectPair>& scc_pairs) {
        if (scc_pairs.empty()) return false;
        const auto& first_id = scc_pairs[0].type_identifier;
        if (!first_id.is_scc()) return false;
        const int32_t scc_len = first_id.sc_component_id.scc_length;
        if (scc_len <= 0 || static_cast<size_t>(scc_len) != scc_pairs.size()) return false;

        // Sort by scc_index (1..scc_len) and validate uniform SCC hash & equivalence kind
        std::map<int32_t, const TypeIdentifierTypeObjectPair*> ordered;
        for (const auto& p : scc_pairs) {
            if (!p.type_identifier.is_scc()) return false;
            if (p.type_identifier.sc_component_id.sc_component_id !=
                first_id.sc_component_id.sc_component_id) return false;
            if (p.type_identifier.sc_component_id.scc_length != scc_len) return false;
            if (p.type_object.kind != first_id.sc_component_id.sc_component_id.discriminator) return false;
            const int32_t idx = p.type_identifier.sc_component_id.scc_index;
            if (idx < 1 || idx > scc_len || ordered.count(idx) > 0) return false;
            ordered[idx] = &p;
        }

        // Recompute MD5(XCDR2_LE(TypeObjectSeq)) and verify against sc_component_id.hash
        Xcdr2Buffer seq_buf(Endianness::LITTLE);
        const size_t seq_dh = seq_buf.reserve_u32();
        const size_t seq_start = seq_buf.position();
        seq_buf.write_scalar<uint32_t>(static_cast<uint32_t>(scc_len));
        for (const auto& [idx, pair_ptr] : ordered) {
            (void)idx;
            TypeObjectCodec::serialize_type_object(pair_ptr->type_object, seq_buf);
        }
        seq_buf.patch_u32(seq_dh, static_cast<uint32_t>(seq_buf.position() - seq_start));

        const EquivalenceHash computed = Md5Hasher::compute_equivalence_hash(seq_buf.bytes());
        if (computed != first_id.sc_component_id.sc_component_id.hash) {
            return false; // Reject tampered SCC!
        }

        std::lock_guard<std::mutex> lock(mutex_);
        const std::string scc_key = TypeObjectCodec::to_key_string(first_id.as_whole_scc_identifier());
        for (const auto& [idx, pair_ptr] : ordered) {
            auto bytes = TypeObjectCodec::serialize_type_object(pair_ptr->type_object);
            const std::string key = TypeObjectCodec::to_key_string(pair_ptr->type_identifier);
            entries_[key] = Entry{pair_ptr->type_identifier, pair_ptr->type_object,
                                  static_cast<uint32_t>(bytes.size()), nullptr};
            scc_members_[scc_key][idx] = pair_ptr->type_identifier;
        }
        return true;
    }

    bool register_remote_type_object(const TypeIdentifier& id, const MinimalTypeObject& mobj) {
        TypeObject obj;
        obj.kind = EK_MINIMAL;
        obj.minimal = mobj;
        return register_remote_type_object(id, obj);
    }

    void register_complete_to_minimal(const TypeIdentifier& complete_id, const TypeIdentifier& minimal_id) {
        std::lock_guard<std::mutex> lock(mutex_);
        complete_to_minimal_[TypeObjectCodec::to_key_string(complete_id)] = minimal_id;
    }

    bool contains(const TypeIdentifier& id) const {
        std::lock_guard<std::mutex> lock(mutex_);
        const std::string key = TypeObjectCodec::to_key_string(id);
        if (entries_.count(key) > 0) return true;
        if (id.is_scc() && id.sc_component_id.scc_index == 0) {
            return scc_members_.count(key) > 0;
        }
        return false;
    }

    bool lookup_type_object(const TypeIdentifier& id, TypeObject& out_obj) const {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = entries_.find(TypeObjectCodec::to_key_string(id));
        if (it == entries_.end()) return false;
        out_obj = it->second.type_object;
        return true;
    }

    // Static integrity validator for a single direct-hash TypeIdentifier/TypeObject pair
    static bool validate_direct_pair(const TypeIdentifier& id, const TypeObject& obj,
                                     uint32_t* out_size = nullptr) {
        if (!id.is_direct_hash()) return false;
        if (obj.kind != EK_MINIMAL && obj.kind != EK_COMPLETE) return false;
        if (id.discriminator != obj.kind) return false;
        const TypeKind inner_kind = (obj.kind == EK_MINIMAL) ? obj.minimal.kind : obj.complete.kind;
        if (inner_kind == TK_NONE) return false;
        auto bytes = TypeObjectCodec::serialize_type_object(obj);
        if (Md5Hasher::compute_equivalence_hash(bytes) != id.equivalence_hash) return false;
        if (out_size) *out_size = static_cast<uint32_t>(bytes.size());
        return true;
    }

    // Static atomic integrity validator for a complete SCC group (Clause 7.3.4.9.2)
    static bool validate_scc_group(const std::vector<TypeIdentifierTypeObjectPair>& scc_pairs) {
        if (scc_pairs.empty()) return false;
        const auto& first_id = scc_pairs[0].type_identifier;
        if (!first_id.is_scc()) return false;
        const int32_t scc_len = first_id.sc_component_id.scc_length;
        if (scc_len <= 0 || static_cast<size_t>(scc_len) != scc_pairs.size()) return false;

        std::map<int32_t, const TypeIdentifierTypeObjectPair*> ordered;
        for (const auto& p : scc_pairs) {
            if (!p.type_identifier.is_scc()) return false;
            if (p.type_identifier.sc_component_id.sc_component_id !=
                first_id.sc_component_id.sc_component_id) return false;
            if (p.type_identifier.sc_component_id.scc_length != scc_len) return false;
            if (p.type_object.kind != first_id.sc_component_id.sc_component_id.discriminator) return false;
            const TypeKind inner_kind = (p.type_object.kind == EK_MINIMAL)
                ? p.type_object.minimal.kind : p.type_object.complete.kind;
            if (inner_kind == TK_NONE) return false;
            const int32_t idx = p.type_identifier.sc_component_id.scc_index;
            if (idx < 1 || idx > scc_len || ordered.count(idx) > 0) return false;
            ordered[idx] = &p;
        }

        Xcdr2Buffer seq_buf(Endianness::LITTLE);
        const size_t seq_dh = seq_buf.reserve_u32();
        const size_t seq_start = seq_buf.position();
        seq_buf.write_scalar<uint32_t>(static_cast<uint32_t>(scc_len));
        for (const auto& [idx, pair_ptr] : ordered) {
            (void)idx;
            TypeObjectCodec::serialize_type_object(pair_ptr->type_object, seq_buf);
        }
        seq_buf.patch_u32(seq_dh, static_cast<uint32_t>(seq_buf.position() - seq_start));

        return Md5Hasher::compute_equivalence_hash(seq_buf.bytes()) ==
               first_id.sc_component_id.sc_component_id.hash;
    }

    // Atomic batch registration: validates EVERY direct pair & SCC group before mutating state!
    bool commit_remote_batch_atomic(
        const std::vector<TypeIdentifierTypeObjectPair>& direct_pairs,
        const std::vector<std::vector<TypeIdentifierTypeObjectPair>>& scc_groups,
        const std::vector<TypeIdentifierPair>& complete_to_minimal_pairs) {
        // Phase 1: Validate all items without touching registry state
        std::vector<uint32_t> direct_sizes;
        direct_sizes.reserve(direct_pairs.size());
        for (const auto& p : direct_pairs) {
            uint32_t sz = 0;
            if (!validate_direct_pair(p.type_identifier, p.type_object, &sz)) return false;
            direct_sizes.push_back(sz);
        }
        for (const auto& grp : scc_groups) {
            if (!validate_scc_group(grp)) return false;
        }
        for (const auto& c2m : complete_to_minimal_pairs) {
            if (c2m.type_identifier1.hash_equivalence_kind() != EK_COMPLETE ||
                c2m.type_identifier2.hash_equivalence_kind() != EK_MINIMAL) {
                return false;
            }
        }

        // Phase 2: Commit atomically under lock
        std::lock_guard<std::mutex> lock(mutex_);
        for (size_t i = 0; i < direct_pairs.size(); ++i) {
            const auto& p = direct_pairs[i];
            const std::string key = TypeObjectCodec::to_key_string(p.type_identifier);
            entries_[key] = Entry{p.type_identifier, p.type_object, direct_sizes[i], nullptr};
        }
        for (const auto& grp : scc_groups) {
            const std::string scc_key = TypeObjectCodec::to_key_string(
                grp[0].type_identifier.as_whole_scc_identifier());
            for (const auto& p : grp) {
                auto bytes = TypeObjectCodec::serialize_type_object(p.type_object);
                const std::string key = TypeObjectCodec::to_key_string(p.type_identifier);
                entries_[key] = Entry{p.type_identifier, p.type_object,
                                      static_cast<uint32_t>(bytes.size()), nullptr};
                scc_members_[scc_key][p.type_identifier.sc_component_id.scc_index] = p.type_identifier;
            }
        }
        for (const auto& c2m : complete_to_minimal_pairs) {
            complete_to_minimal_[TypeObjectCodec::to_key_string(c2m.type_identifier1)] = c2m.type_identifier2;
        }
        return true;
    }

    // Clause 7.6.3.3.4.2: Atomic lookup for whole-SCC (scc_index == 0) or single TypeIdentifier.
    // For SCC, returns ALL scc_length TypeObjects or NONE (empty).
    std::vector<TypeIdentifierTypeObjectPair> lookup_type_objects_atomic(const TypeIdentifier& id) const {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<TypeIdentifierTypeObjectPair> out;
        if (id.is_scc() && id.sc_component_id.scc_index == 0) {
            const int32_t expected_len = id.sc_component_id.scc_length;
            if (expected_len <= 0) return {};
            const std::string scc_key = TypeObjectCodec::to_key_string(id);
            auto sit = scc_members_.find(scc_key);
            if (sit == scc_members_.end() ||
                static_cast<int32_t>(sit->second.size()) != expected_len) {
                return {}; // Atomic all-or-nothing
            }
            for (int32_t idx = 1; idx <= expected_len; ++idx) {
                auto mit = sit->second.find(idx);
                if (mit == sit->second.end()) return {};
                auto eit = entries_.find(TypeObjectCodec::to_key_string(mit->second));
                if (eit == entries_.end()) return {};
                out.push_back({mit->second, eit->second.type_object});
            }
            return out;
        }
        auto it = entries_.find(TypeObjectCodec::to_key_string(id));
        if (it != entries_.end()) {
            out.push_back({id, it->second.type_object});
        }
        return out;
    }

    bool lookup_minimal_object(const TypeIdentifier& id, MinimalTypeObject& out_obj) const {
        TypeObject obj;
        if (!lookup_type_object(id, obj) || obj.kind != EK_MINIMAL) return false;
        out_obj = std::move(obj.minimal);
        return true;
    }

    bool lookup_complete_to_minimal(const TypeIdentifier& complete_id, TypeIdentifier& out_minimal_id) const {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = complete_to_minimal_.find(TypeObjectCodec::to_key_string(complete_id));
        if (it == complete_to_minimal_.end()) return false;
        out_minimal_id = it->second;
        return true;
    }

    std::vector<TypeIdentifierWithSize> get_dependencies(const std::vector<TypeIdentifier>& roots) const {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<TypeIdentifierWithSize> result;
        std::unordered_set<std::string> visited;
        for (const auto& r : roots) {
            collect_deps_from_id_locked(r, result, visited, true);
        }
        return result;
    }

    DynamicTypePtr resolve_dynamic_type(const TypeIdentifier& id) {
        std::lock_guard<std::mutex> lock(mutex_);
        return resolve_dynamic_type_locked(id);
    }

    std::vector<TypeIdentifier> find_missing_identifiers(const TypeInformation& info) const {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<TypeIdentifier> missing;
        std::unordered_set<std::string> seen;

        auto check_add = [&](const TypeIdentifier& raw_id) {
            if (!raw_id.is_hash_based()) return;
            const TypeIdentifier req_id = raw_id.as_whole_scc_identifier();
            const std::string k = TypeObjectCodec::to_key_string(req_id);
            const bool exists = (entries_.count(TypeObjectCodec::to_key_string(raw_id)) > 0) ||
                                (scc_members_.count(k) > 0);
            if (!exists && seen.insert(k).second) {
                missing.push_back(req_id);
            }
        };

        check_add(info.minimal.typeid_with_size.type_id);
        for (const auto& dep : info.minimal.dependent_typeids) {
            check_add(dep.type_id);
        }
        return missing;
    }

private:
    void register_artifacts_locked(const DynamicType* ptr,
                                   const TypeObjectCodec::ComputedTypeArtifacts& art) {
        DynamicTypePtr dt = std::const_pointer_cast<DynamicType>(ptr->shared_from_this());

        const std::string min_key = TypeObjectCodec::to_key_string(art.minimal_id);
        entries_[min_key] = Entry{art.minimal_id, art.minimal_obj, art.minimal_size, dt};

        const std::string cmp_key = TypeObjectCodec::to_key_string(art.complete_id);
        entries_[cmp_key] = Entry{art.complete_id, art.complete_obj, art.complete_size, dt};

        complete_to_minimal_[cmp_key] = art.minimal_id;

        if (art.minimal_id.is_scc()) {
            const std::string scc_key = TypeObjectCodec::to_key_string(art.minimal_id.as_whole_scc_identifier());
            scc_members_[scc_key][art.minimal_id.sc_component_id.scc_index] = art.minimal_id;
        }
        if (art.complete_id.is_scc()) {
            const std::string scc_key = TypeObjectCodec::to_key_string(art.complete_id.as_whole_scc_identifier());
            scc_members_[scc_key][art.complete_id.sc_component_id.scc_index] = art.complete_id;
        }
    }

    void collect_deps_from_id_locked(const TypeIdentifier& id,
                                     std::vector<TypeIdentifierWithSize>& out,
                                     std::unordered_set<std::string>& visited,
                                     bool is_root) const {
        if (id.discriminator == TI_PLAIN_SEQUENCE_SMALL || id.discriminator == TI_PLAIN_SEQUENCE_LARGE ||
            id.discriminator == TI_PLAIN_ARRAY_SMALL || id.discriminator == TI_PLAIN_ARRAY_LARGE) {
            if (id.element_id) collect_deps_from_id_locked(*id.element_id, out, visited, false);
            return;
        }
        if (id.discriminator == TI_PLAIN_MAP_SMALL || id.discriminator == TI_PLAIN_MAP_LARGE) {
            if (id.key_id) collect_deps_from_id_locked(*id.key_id, out, visited, false);
            if (id.element_id) collect_deps_from_id_locked(*id.element_id, out, visited, false);
            return;
        }
        if (!id.is_hash_based()) return;

        // If whole-SCC identifier (scc_index == 0), traverse all members in the SCC
        if (id.is_scc() && id.sc_component_id.scc_index == 0) {
            const std::string scc_key = TypeObjectCodec::to_key_string(id);
            auto sit = scc_members_.find(scc_key);
            if (sit != scc_members_.end()) {
                for (const auto& [idx, mtid] : sit->second) {
                    (void)idx;
                    collect_deps_from_id_locked(mtid, out, visited, is_root);
                }
            }
            return;
        }

        const std::string key = TypeObjectCodec::to_key_string(id);
        auto it = entries_.find(key);
        if (it == entries_.end()) return;

        const TypeIdentifier dep_id = id.as_whole_scc_identifier();
        const std::string dep_key = TypeObjectCodec::to_key_string(dep_id);
        if (!is_root) {
            if (!visited.insert(dep_key).second) return;
            out.push_back({dep_id, it->second.serialized_size});
        } else {
            visited.insert(dep_key);
        }

        const auto& obj = it->second.type_object;
        if (obj.kind == EK_MINIMAL) {
            const auto& m = obj.minimal;
            switch (m.kind) {
                case TK_ALIAS:
                    collect_deps_from_id_locked(m.alias_type.related_type, out, visited, false);
                    break;
                case TK_ANNOTATION:
                    for (const auto& p : m.annotation_type.members) collect_deps_from_id_locked(p.member_type_id, out, visited, false);
                    break;
                case TK_STRUCTURE:
                    if (m.struct_type.base_type.discriminator != TK_NONE) collect_deps_from_id_locked(m.struct_type.base_type, out, visited, false);
                    for (const auto& sm : m.struct_type.members) collect_deps_from_id_locked(sm.member_type_id, out, visited, false);
                    break;
                case TK_UNION:
                    collect_deps_from_id_locked(m.union_type.discriminator_type_id, out, visited, false);
                    for (const auto& um : m.union_type.members) collect_deps_from_id_locked(um.type_id, out, visited, false);
                    break;
                case TK_SEQUENCE:
                    collect_deps_from_id_locked(m.sequence_type.element_type, out, visited, false);
                    break;
                case TK_ARRAY:
                    collect_deps_from_id_locked(m.array_type.element_type, out, visited, false);
                    break;
                case TK_MAP:
                    collect_deps_from_id_locked(m.map_type.key_type, out, visited, false);
                    collect_deps_from_id_locked(m.map_type.element_type, out, visited, false);
                    break;
                default: break;
            }
        } else if (obj.kind == EK_COMPLETE) {
            const auto& c = obj.complete;
            switch (c.kind) {
                case TK_ALIAS:
                    collect_deps_from_id_locked(c.alias_type.related_type, out, visited, false);
                    break;
                case TK_ANNOTATION:
                    for (const auto& p : c.annotation_type.members) collect_deps_from_id_locked(p.member_type_id, out, visited, false);
                    break;
                case TK_STRUCTURE:
                    if (c.struct_type.base_type.discriminator != TK_NONE) collect_deps_from_id_locked(c.struct_type.base_type, out, visited, false);
                    for (const auto& sm : c.struct_type.members) collect_deps_from_id_locked(sm.member_type_id, out, visited, false);
                    break;
                case TK_UNION:
                    collect_deps_from_id_locked(c.union_type.discriminator_type_id, out, visited, false);
                    for (const auto& um : c.union_type.members) collect_deps_from_id_locked(um.type_id, out, visited, false);
                    break;
                case TK_SEQUENCE:
                    collect_deps_from_id_locked(c.sequence_type.element_type, out, visited, false);
                    break;
                case TK_ARRAY:
                    collect_deps_from_id_locked(c.array_type.element_type, out, visited, false);
                    break;
                case TK_MAP:
                    collect_deps_from_id_locked(c.map_type.key_type, out, visited, false);
                    collect_deps_from_id_locked(c.map_type.element_type, out, visited, false);
                    break;
                default: break;
            }
        }
    }

    static std::string name_hash_to_synthetic_name(const NameHash& nh) {
        std::ostringstream oss;
        oss << "m_";
        for (uint8_t b : nh) oss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(b);
        return oss.str();
    }

    DynamicTypePtr resolve_dynamic_type_locked(const TypeIdentifier& id) {
        auto& factory = DynamicTypeBuilderFactory::get_instance();
        if (is_primitive_kind(id.discriminator)) return factory.get_primitive_type(id.discriminator);
        if (id.discriminator == TI_STRING8_SMALL || id.discriminator == TI_STRING8_LARGE)
            return factory.create_string_type(id.bound)->build();
        if (id.discriminator == TI_STRING16_SMALL || id.discriminator == TI_STRING16_LARGE)
            return factory.create_wstring_type(id.bound)->build();
        if (id.discriminator == TI_PLAIN_SEQUENCE_SMALL || id.discriminator == TI_PLAIN_SEQUENCE_LARGE) {
            auto elem = id.element_id ? resolve_dynamic_type_locked(*id.element_id) : nullptr;
            if (!elem) return nullptr;
            TypeDescriptor td; td.kind = TK_SEQUENCE; td.name = "sequence<" + elem->get_name() + ">";
            td.element_type = elem; td.bound = {id.bound}; td.element_flags = id.collection_header.element_flags;
            return factory.create_type(td)->build();
        }
        if (id.discriminator == TI_PLAIN_ARRAY_SMALL || id.discriminator == TI_PLAIN_ARRAY_LARGE) {
            auto elem = id.element_id ? resolve_dynamic_type_locked(*id.element_id) : nullptr;
            if (!elem) return nullptr;
            TypeDescriptor td; td.kind = TK_ARRAY; td.name = "array<" + elem->get_name() + ">";
            td.element_type = elem; td.bound = id.array_bounds; td.element_flags = id.collection_header.element_flags;
            return factory.create_type(td)->build();
        }
        if (id.discriminator == TI_PLAIN_MAP_SMALL || id.discriminator == TI_PLAIN_MAP_LARGE) {
            auto k = id.key_id ? resolve_dynamic_type_locked(*id.key_id) : nullptr;
            auto v = id.element_id ? resolve_dynamic_type_locked(*id.element_id) : nullptr;
            if (!k || !v) return nullptr;
            TypeDescriptor td; td.kind = TK_MAP; td.name = "map<" + k->get_name() + "," + v->get_name() + ">";
            td.key_element_type = k; td.element_type = v; td.bound = {id.bound};
            td.element_flags = id.collection_header.element_flags; td.key_flags = id.map_key_flags;
            return factory.create_type(td)->build();
        }

        const std::string key = TypeObjectCodec::to_key_string(id);
        auto it = entries_.find(key);
        if (it == entries_.end()) return nullptr;
        if (it->second.dynamic_type) return it->second.dynamic_type;

        const auto& obj = it->second.type_object;
        DynamicTypePtr built = (obj.kind == EK_COMPLETE)
            ? reconstruct_from_complete_locked(obj.complete, key)
            : reconstruct_from_minimal_locked(obj.minimal, key);
        it->second.dynamic_type = built;
        return built;
    }

    DynamicTypePtr reconstruct_from_complete_locked(const CompleteTypeObject& cobj, const std::string& key) {
        auto& factory = DynamicTypeBuilderFactory::get_instance();
        switch (cobj.kind) {
            case TK_ALIAS: {
                auto base = resolve_dynamic_type_locked(cobj.alias_type.related_type);
                if (!base) return nullptr;
                TypeDescriptor td; td.kind = TK_ALIAS; td.name = cobj.alias_type.type_name; td.base_type = base;
                auto b = factory.create_type(td);
                return b ? b->build() : nullptr;
            }
            case TK_ANNOTATION: {
                TypeDescriptor td; td.kind = TK_ANNOTATION; td.name = cobj.annotation_type.annotation_name;
                auto b = factory.create_type(td);
                if (!b) return nullptr;
                for (const auto& ap : cobj.annotation_type.members) {
                    auto mt = resolve_dynamic_type_locked(ap.member_type_id);
                    if (!mt) return nullptr;
                    MemberDescriptor md; md.name = ap.name; md.type = mt;
                    if (b->add_member(md) != ReturnCode_t::RETCODE_OK) return nullptr;
                }
                return b->build();
            }
            case TK_STRUCTURE: {
                TypeDescriptor td; td.kind = TK_STRUCTURE;
                td.name = cobj.struct_type.type_name;
                td.extensibility_kind = TypeObjectCodec::decode_type_flags(cobj.struct_type.struct_flags);
                td.is_nested = (cobj.struct_type.struct_flags & (1u << 3)) != 0;
                if (cobj.struct_type.base_type.discriminator != TK_NONE) {
                    td.base_type = resolve_dynamic_type_locked(cobj.struct_type.base_type);
                    if (!td.base_type) return nullptr;
                }
                auto b = factory.create_type(td);
                if (!b) return nullptr;
                for (const auto& cm : cobj.struct_type.members) {
                    auto mt = resolve_dynamic_type_locked(cm.member_type_id);
                    if (!mt) return nullptr;
                    MemberDescriptor md;
                    md.id = cm.member_id; md.name = cm.name; md.type = mt;
                    md.is_optional = (cm.member_flags & MemberFlagBits::IS_OPTIONAL) != 0;
                    md.is_must_understand = (cm.member_flags & MemberFlagBits::IS_MUST_UNDERSTAND) != 0;
                    md.is_key = (cm.member_flags & MemberFlagBits::IS_KEY) != 0;
                    md.is_shared = (cm.member_flags & MemberFlagBits::IS_EXTERNAL) != 0;
                    if (b->add_member(md) != ReturnCode_t::RETCODE_OK) return nullptr;
                }
                return b->build();
            }
            case TK_UNION: {
                TypeDescriptor td; td.kind = TK_UNION;
                td.name = cobj.union_type.type_name;
                td.extensibility_kind = TypeObjectCodec::decode_type_flags(cobj.union_type.union_flags);
                td.is_nested = (cobj.union_type.union_flags & (1u << 3)) != 0;
                td.discriminator_type = resolve_dynamic_type_locked(cobj.union_type.discriminator_type_id);
                td.is_discriminator_key = (cobj.union_type.discriminator_flags & MemberFlagBits::IS_KEY) != 0;
                if (!td.discriminator_type) return nullptr;
                auto b = factory.create_type(td);
                if (!b) return nullptr;
                for (const auto& cu : cobj.union_type.members) {
                    auto mt = resolve_dynamic_type_locked(cu.type_id);
                    if (!mt) return nullptr;
                    MemberDescriptor md;
                    md.id = cu.member_id; md.name = cu.name; md.type = mt;
                    md.label = cu.labels;
                    md.is_default_label = (cu.member_flags & MemberFlagBits::IS_DEFAULT) != 0;
                    md.is_shared = (cu.member_flags & MemberFlagBits::IS_EXTERNAL) != 0;
                    if (b->add_member(md) != ReturnCode_t::RETCODE_OK) return nullptr;
                }
                return b->build();
            }
            case TK_BITSET: {
                TypeDescriptor td; td.kind = TK_BITSET; td.name = cobj.bitset_type.type_name;
                auto b = factory.create_type(td);
                if (!b) return nullptr;
                for (const auto& f : cobj.bitset_type.fields) {
                    MemberDescriptor md; md.id = f.position; md.name = f.name;
                    md.type = factory.get_primitive_type(f.holder_type);
                    md.bitfield_bits = f.bitcount;
                    if (b->add_member(md) != ReturnCode_t::RETCODE_OK) return nullptr;
                }
                return b->build();
            }
            case TK_SEQUENCE: {
                auto elem = resolve_dynamic_type_locked(cobj.sequence_type.element_type);
                if (!elem) return nullptr;
                TypeDescriptor td; td.kind = TK_SEQUENCE;
                td.name = cobj.sequence_type.type_name.empty() ? ("sequence<" + elem->get_name() + ">") : cobj.sequence_type.type_name;
                td.element_type = elem; td.bound = {cobj.sequence_type.bound};
                td.element_flags = cobj.sequence_type.element_flags;
                auto b = factory.create_type(td);
                return b ? b->build() : nullptr;
            }
            case TK_ARRAY: {
                auto elem = resolve_dynamic_type_locked(cobj.array_type.element_type);
                if (!elem) return nullptr;
                TypeDescriptor td; td.kind = TK_ARRAY;
                td.name = cobj.array_type.type_name.empty() ? ("array<" + elem->get_name() + ">") : cobj.array_type.type_name;
                td.element_type = elem; td.bound = cobj.array_type.bound_seq;
                td.element_flags = cobj.array_type.element_flags;
                auto b = factory.create_type(td);
                return b ? b->build() : nullptr;
            }
            case TK_MAP: {
                auto kt = resolve_dynamic_type_locked(cobj.map_type.key_type);
                auto vt = resolve_dynamic_type_locked(cobj.map_type.element_type);
                if (!kt || !vt) return nullptr;
                TypeDescriptor td; td.kind = TK_MAP;
                td.name = cobj.map_type.type_name.empty() ? ("map<" + kt->get_name() + "," + vt->get_name() + ">") : cobj.map_type.type_name;
                td.key_element_type = kt; td.element_type = vt; td.bound = {cobj.map_type.bound};
                td.key_flags = cobj.map_type.key_flags; td.element_flags = cobj.map_type.element_flags;
                auto b = factory.create_type(td);
                return b ? b->build() : nullptr;
            }
            case TK_ENUM: {
                TypeDescriptor td; td.kind = TK_ENUM; td.name = cobj.enumerated_type.type_name;
                td.bound = {cobj.enumerated_type.bit_bound};
                auto b = factory.create_type(td);
                if (!b) return nullptr;
                auto i32_t = factory.get_primitive_type(TK_INT32);
                for (const auto& lit : cobj.enumerated_type.literals) {
                    MemberDescriptor md; md.id = static_cast<MemberId>(lit.value); md.name = lit.name; md.type = i32_t;
                    md.is_default_label = (lit.flags & MemberFlagBits::IS_DEFAULT) != 0;
                    if (b->add_member(md) != ReturnCode_t::RETCODE_OK) return nullptr;
                }
                return b->build();
            }
            case TK_BITMASK: {
                TypeDescriptor td; td.kind = TK_BITMASK; td.name = cobj.bitmask_type.type_name;
                td.bound = {cobj.bitmask_type.bit_bound};
                auto b = factory.create_type(td);
                if (!b) return nullptr;
                auto bool_t = factory.get_primitive_type(TK_BOOLEAN);
                for (const auto& fl : cobj.bitmask_type.flags) {
                    MemberDescriptor md; md.id = fl.position; md.name = fl.name; md.type = bool_t;
                    if (b->add_member(md) != ReturnCode_t::RETCODE_OK) return nullptr;
                }
                return b->build();
            }
            default:
                (void)key;
                return nullptr;
        }
    }

    DynamicTypePtr reconstruct_from_minimal_locked(const MinimalTypeObject& mobj, const std::string& key) {
        auto& factory = DynamicTypeBuilderFactory::get_instance();
        const std::string suffix = key.substr(0, std::min<size_t>(12, key.size()));
        switch (mobj.kind) {
            case TK_ALIAS: {
                auto base = resolve_dynamic_type_locked(mobj.alias_type.related_type);
                if (!base) return nullptr;
                TypeDescriptor td; td.kind = TK_ALIAS; td.name = "RemoteAlias_" + suffix; td.base_type = base;
                auto b = factory.create_type(td);
                return b ? b->build() : nullptr;
            }
            case TK_ANNOTATION: {
                TypeDescriptor td; td.kind = TK_ANNOTATION; td.name = "RemoteAnn_" + suffix;
                auto b = factory.create_type(td);
                if (!b) return nullptr;
                for (const auto& ap : mobj.annotation_type.members) {
                    auto mt = resolve_dynamic_type_locked(ap.member_type_id);
                    if (!mt) return nullptr;
                    MemberDescriptor md; md.name = name_hash_to_synthetic_name(ap.name_hash);
                    md.has_explicit_name_hash = true; md.name_hash = ap.name_hash; md.type = mt;
                    if (b->add_member(md) != ReturnCode_t::RETCODE_OK) return nullptr;
                }
                return b->build();
            }
            case TK_STRUCTURE: {
                TypeDescriptor td; td.kind = TK_STRUCTURE; td.name = "RemoteStruct_" + suffix;
                td.extensibility_kind = TypeObjectCodec::decode_type_flags(mobj.struct_type.struct_flags);
                if (mobj.struct_type.base_type.discriminator != TK_NONE) {
                    td.base_type = resolve_dynamic_type_locked(mobj.struct_type.base_type);
                    if (!td.base_type) return nullptr;
                }
                auto b = factory.create_type(td);
                if (!b) return nullptr;
                for (const auto& mm : mobj.struct_type.members) {
                    auto mt = resolve_dynamic_type_locked(mm.member_type_id);
                    if (!mt) return nullptr;
                    MemberDescriptor md;
                    md.id = mm.member_id; md.name = name_hash_to_synthetic_name(mm.name_hash);
                    md.has_explicit_name_hash = true; md.name_hash = mm.name_hash; md.type = mt;
                    md.is_optional = (mm.member_flags & MemberFlagBits::IS_OPTIONAL) != 0;
                    md.is_must_understand = (mm.member_flags & MemberFlagBits::IS_MUST_UNDERSTAND) != 0;
                    md.is_key = (mm.member_flags & MemberFlagBits::IS_KEY) != 0;
                    md.is_shared = (mm.member_flags & MemberFlagBits::IS_EXTERNAL) != 0;
                    if (b->add_member(md) != ReturnCode_t::RETCODE_OK) return nullptr;
                }
                return b->build();
            }
            case TK_UNION: {
                TypeDescriptor td; td.kind = TK_UNION; td.name = "RemoteUnion_" + suffix;
                td.extensibility_kind = TypeObjectCodec::decode_type_flags(mobj.union_type.union_flags);
                td.discriminator_type = resolve_dynamic_type_locked(mobj.union_type.discriminator_type_id);
                td.is_discriminator_key = (mobj.union_type.discriminator_flags & MemberFlagBits::IS_KEY) != 0;
                if (!td.discriminator_type) return nullptr;
                auto b = factory.create_type(td);
                if (!b) return nullptr;
                for (const auto& um : mobj.union_type.members) {
                    auto mt = resolve_dynamic_type_locked(um.type_id);
                    if (!mt) return nullptr;
                    MemberDescriptor md;
                    md.id = um.member_id; md.name = name_hash_to_synthetic_name(um.name_hash);
                    md.has_explicit_name_hash = true; md.name_hash = um.name_hash; md.type = mt;
                    md.label = um.labels;
                    md.is_default_label = (um.member_flags & MemberFlagBits::IS_DEFAULT) != 0;
                    md.is_shared = (um.member_flags & MemberFlagBits::IS_EXTERNAL) != 0;
                    if (b->add_member(md) != ReturnCode_t::RETCODE_OK) return nullptr;
                }
                return b->build();
            }
            case TK_BITSET: {
                TypeDescriptor td; td.kind = TK_BITSET; td.name = "RemoteBitset_" + suffix;
                auto b = factory.create_type(td);
                if (!b) return nullptr;
                for (const auto& f : mobj.bitset_type.fields) {
                    MemberDescriptor md; md.id = f.position; md.name = name_hash_to_synthetic_name(f.name_hash);
                    md.has_explicit_name_hash = true; md.name_hash = f.name_hash;
                    md.type = factory.get_primitive_type(f.holder_type);
                    md.bitfield_bits = f.bitcount;
                    if (b->add_member(md) != ReturnCode_t::RETCODE_OK) return nullptr;
                }
                return b->build();
            }
            case TK_SEQUENCE: {
                auto elem = resolve_dynamic_type_locked(mobj.sequence_type.element_type);
                if (!elem) return nullptr;
                TypeDescriptor td; td.kind = TK_SEQUENCE; td.name = "sequence<" + elem->get_name() + ">";
                td.element_type = elem; td.bound = {mobj.sequence_type.bound};
                td.element_flags = mobj.sequence_type.element_flags;
                auto b = factory.create_type(td);
                return b ? b->build() : nullptr;
            }
            case TK_ARRAY: {
                auto elem = resolve_dynamic_type_locked(mobj.array_type.element_type);
                if (!elem) return nullptr;
                TypeDescriptor td; td.kind = TK_ARRAY; td.name = "array<" + elem->get_name() + ">";
                td.element_type = elem; td.bound = mobj.array_type.bound_seq;
                td.element_flags = mobj.array_type.element_flags;
                auto b = factory.create_type(td);
                return b ? b->build() : nullptr;
            }
            case TK_MAP: {
                auto kt = resolve_dynamic_type_locked(mobj.map_type.key_type);
                auto vt = resolve_dynamic_type_locked(mobj.map_type.element_type);
                if (!kt || !vt) return nullptr;
                TypeDescriptor td; td.kind = TK_MAP; td.name = "map<" + kt->get_name() + "," + vt->get_name() + ">";
                td.key_element_type = kt; td.element_type = vt; td.bound = {mobj.map_type.bound};
                td.key_flags = mobj.map_type.key_flags; td.element_flags = mobj.map_type.element_flags;
                auto b = factory.create_type(td);
                return b ? b->build() : nullptr;
            }
            case TK_ENUM: {
                TypeDescriptor td; td.kind = TK_ENUM; td.name = "RemoteEnum_" + suffix;
                td.bound = {mobj.enumerated_type.bit_bound};
                auto b = factory.create_type(td);
                if (!b) return nullptr;
                auto i32_t = factory.get_primitive_type(TK_INT32);
                for (const auto& lit : mobj.enumerated_type.literals) {
                    MemberDescriptor md; md.id = static_cast<MemberId>(lit.value);
                    md.name = name_hash_to_synthetic_name(lit.name_hash);
                    md.has_explicit_name_hash = true; md.name_hash = lit.name_hash;
                    md.type = i32_t; md.is_default_label = (lit.flags & MemberFlagBits::IS_DEFAULT) != 0;
                    if (b->add_member(md) != ReturnCode_t::RETCODE_OK) return nullptr;
                }
                return b->build();
            }
            case TK_BITMASK: {
                TypeDescriptor td; td.kind = TK_BITMASK; td.name = "RemoteBitmask_" + suffix;
                td.bound = {mobj.bitmask_type.bit_bound};
                auto b = factory.create_type(td);
                if (!b) return nullptr;
                auto bool_t = factory.get_primitive_type(TK_BOOLEAN);
                for (const auto& fl : mobj.bitmask_type.flags) {
                    MemberDescriptor md; md.id = fl.position;
                    md.name = name_hash_to_synthetic_name(fl.name_hash);
                    md.has_explicit_name_hash = true; md.name_hash = fl.name_hash;
                    md.type = bool_t;
                    if (b->add_member(md) != ReturnCode_t::RETCODE_OK) return nullptr;
                }
                return b->build();
            }
            default:
                return nullptr;
        }
    }

    mutable std::mutex mutex_;
    std::unordered_map<std::string, Entry> entries_;
    std::unordered_map<std::string, TypeIdentifier> complete_to_minimal_;
    std::unordered_map<std::string, std::map<int32_t, TypeIdentifier>> scc_members_;
};

} // namespace smartdds::xtypes
