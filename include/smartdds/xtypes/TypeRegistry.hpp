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
// -----------------------------------------------------------------------------
class TypeRegistry {
public:
    struct Entry {
        TypeIdentifier id;
        TypeObject type_object;
        uint32_t serialized_size = 0;
        DynamicTypePtr dynamic_type;
    };

    // Registers root type and all reachable dependencies (including cyclic SCCs)
    // Populates both info.minimal and info.complete!
    TypeInformation register_type(const DynamicTypePtr& raw_type) {
        std::lock_guard<std::mutex> lock(mutex_);
        TypeInformation info;
        if (!raw_type) return info;

        auto resolved = raw_type->resolve_alias();
        auto all = TypeObjectCodec::compute_all_with_scc(resolved);
        auto root_it = all.find(resolved.get());
        if (root_it == all.end()) return info;

        std::unordered_set<std::string> seen_min_deps, seen_cmp_deps;
        const std::string root_min_key = TypeObjectCodec::to_key_string(root_it->second.minimal_id.as_whole_scc_identifier());
        const std::string root_cmp_key = TypeObjectCodec::to_key_string(root_it->second.complete_id.as_whole_scc_identifier());

        for (const auto& [ptr, art] : all) {
            DynamicTypePtr dt = std::const_pointer_cast<DynamicType>(ptr->shared_from_this());

            const std::string min_key = TypeObjectCodec::to_key_string(art.minimal_id);
            entries_[min_key] = Entry{art.minimal_id, art.minimal_obj, art.minimal_size, dt};

            const std::string cmp_key = TypeObjectCodec::to_key_string(art.complete_id);
            entries_[cmp_key] = Entry{art.complete_id, art.complete_obj, art.complete_size, dt};

            complete_to_minimal_[cmp_key] = art.minimal_id;

            // Index SCC members under their whole-SCC identifier (scc_index = 0) for atomic TypeLookup
            if (art.minimal_id.is_scc()) {
                const std::string scc_key = TypeObjectCodec::to_key_string(art.minimal_id.as_whole_scc_identifier());
                scc_members_[scc_key][art.minimal_id.sc_component_id.scc_index] = art.minimal_id;
            }
            if (art.complete_id.is_scc()) {
                const std::string scc_key = TypeObjectCodec::to_key_string(art.complete_id.as_whole_scc_identifier());
                scc_members_[scc_key][art.complete_id.sc_component_id.scc_index] = art.complete_id;
            }

            // Collect dependent_typeids (excluding root; SCC uses whole-SCC identifier per Clause 7.6.3.2.1)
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

    // Register remote TypeObject (Minimal or Complete) received via TypeLookup
    void register_remote_type_object(const TypeIdentifier& id, const TypeObject& obj) {
        std::lock_guard<std::mutex> lock(mutex_);
        const std::string key = TypeObjectCodec::to_key_string(id);
        auto bytes = TypeObjectCodec::serialize_type_object(obj);
        entries_[key] = Entry{id, obj, static_cast<uint32_t>(bytes.size()), nullptr};
        if (id.is_scc() && id.sc_component_id.scc_index > 0) {
            const std::string scc_key = TypeObjectCodec::to_key_string(id.as_whole_scc_identifier());
            scc_members_[scc_key][id.sc_component_id.scc_index] = id;
        }
    }

    // Backward-compatible overload for MinimalTypeObject
    void register_remote_type_object(const TypeIdentifier& id, const MinimalTypeObject& mobj) {
        TypeObject obj;
        obj.kind = EK_MINIMAL;
        obj.minimal = mobj;
        register_remote_type_object(id, obj);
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

    // Clause 7.6.3.3.4.2: Atomic lookup for whole-SCC (scc_index == 0) or single TypeIdentifier
    std::vector<TypeIdentifierTypeObjectPair> lookup_type_objects_atomic(const TypeIdentifier& id) const {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<TypeIdentifierTypeObjectPair> out;
        if (id.is_scc() && id.sc_component_id.scc_index == 0) {
            const std::string scc_key = TypeObjectCodec::to_key_string(id);
            auto sit = scc_members_.find(scc_key);
            if (sit != scc_members_.end()) {
                for (const auto& [idx, member_tid] : sit->second) {
                    (void)idx;
                    auto eit = entries_.find(TypeObjectCodec::to_key_string(member_tid));
                    if (eit != entries_.end()) {
                        out.push_back({member_tid, eit->second.type_object});
                    }
                }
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
            if (obj.minimal.kind == TK_STRUCTURE) {
                if (obj.minimal.struct_type.base_type.discriminator != TK_NONE) {
                    collect_deps_from_id_locked(obj.minimal.struct_type.base_type, out, visited, false);
                }
                for (const auto& m : obj.minimal.struct_type.members) {
                    collect_deps_from_id_locked(m.member_type_id, out, visited, false);
                }
            } else if (obj.minimal.kind == TK_UNION) {
                collect_deps_from_id_locked(obj.minimal.union_type.discriminator_type_id, out, visited, false);
                for (const auto& m : obj.minimal.union_type.members) {
                    collect_deps_from_id_locked(m.type_id, out, visited, false);
                }
            }
        } else if (obj.kind == EK_COMPLETE) {
            if (obj.complete.kind == TK_STRUCTURE) {
                if (obj.complete.struct_type.base_type.discriminator != TK_NONE) {
                    collect_deps_from_id_locked(obj.complete.struct_type.base_type, out, visited, false);
                }
                for (const auto& m : obj.complete.struct_type.members) {
                    collect_deps_from_id_locked(m.member_type_id, out, visited, false);
                }
            } else if (obj.complete.kind == TK_UNION) {
                collect_deps_from_id_locked(obj.complete.union_type.discriminator_type_id, out, visited, false);
                for (const auto& m : obj.complete.union_type.members) {
                    collect_deps_from_id_locked(m.type_id, out, visited, false);
                }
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
            return elem ? factory.create_sequence_type(elem, id.bound)->build() : nullptr;
        }
        if (id.discriminator == TI_PLAIN_ARRAY_SMALL || id.discriminator == TI_PLAIN_ARRAY_LARGE) {
            auto elem = id.element_id ? resolve_dynamic_type_locked(*id.element_id) : nullptr;
            return elem ? factory.create_array_type(elem, id.array_bounds)->build() : nullptr;
        }
        if (id.discriminator == TI_PLAIN_MAP_SMALL || id.discriminator == TI_PLAIN_MAP_LARGE) {
            auto k = id.key_id ? resolve_dynamic_type_locked(*id.key_id) : nullptr;
            auto v = id.element_id ? resolve_dynamic_type_locked(*id.element_id) : nullptr;
            return (k && v) ? factory.create_map_type(k, v, id.bound)->build() : nullptr;
        }

        const std::string key = TypeObjectCodec::to_key_string(id);
        auto it = entries_.find(key);
        if (it == entries_.end()) return nullptr;
        if (it->second.dynamic_type) return it->second.dynamic_type;

        const auto& obj = it->second.type_object;
        if (obj.kind == EK_COMPLETE) {
            const auto& cobj = obj.complete;
            if (cobj.kind == TK_STRUCTURE) {
                TypeDescriptor td;
                td.kind = TK_STRUCTURE;
                td.name = cobj.struct_type.type_name;
                td.extensibility_kind = TypeObjectCodec::decode_type_flags(cobj.struct_type.struct_flags);
                td.is_nested = (cobj.struct_type.struct_flags & (1u << 3)) != 0;
                if (cobj.struct_type.base_type.discriminator != TK_NONE) {
                    td.base_type = resolve_dynamic_type_locked(cobj.struct_type.base_type);
                    if (!td.base_type) return nullptr;
                }
                auto builder = factory.create_type(td);
                if (!builder) return nullptr;
                for (const auto& cm : cobj.struct_type.members) {
                    auto mt = resolve_dynamic_type_locked(cm.member_type_id);
                    if (!mt) return nullptr;
                    MemberDescriptor md;
                    md.id = cm.member_id;
                    md.name = cm.name;
                    md.type = mt;
                    md.is_optional = (cm.member_flags & MemberFlagBits::IS_OPTIONAL) != 0;
                    md.is_must_understand = (cm.member_flags & MemberFlagBits::IS_MUST_UNDERSTAND) != 0;
                    md.is_key = (cm.member_flags & MemberFlagBits::IS_KEY) != 0;
                    md.is_shared = (cm.member_flags & MemberFlagBits::IS_EXTERNAL) != 0;
                    if (builder->add_member(md) != ReturnCode_t::RETCODE_OK) return nullptr;
                }
                it->second.dynamic_type = builder->build();
                return it->second.dynamic_type;
            }
            if (cobj.kind == TK_UNION) {
                TypeDescriptor td;
                td.kind = TK_UNION;
                td.name = cobj.union_type.type_name;
                td.extensibility_kind = TypeObjectCodec::decode_type_flags(cobj.union_type.union_flags);
                td.is_nested = (cobj.union_type.union_flags & (1u << 3)) != 0;
                td.discriminator_type = resolve_dynamic_type_locked(cobj.union_type.discriminator_type_id);
                td.is_discriminator_key = (cobj.union_type.discriminator_flags & MemberFlagBits::IS_KEY) != 0;
                if (!td.discriminator_type) return nullptr;
                auto builder = factory.create_type(td);
                if (!builder) return nullptr;
                for (const auto& cu : cobj.union_type.members) {
                    auto mt = resolve_dynamic_type_locked(cu.type_id);
                    if (!mt) return nullptr;
                    MemberDescriptor md;
                    md.id = cu.member_id;
                    md.name = cu.name;
                    md.type = mt;
                    md.label = cu.labels;
                    md.is_default_label = (cu.member_flags & MemberFlagBits::IS_DEFAULT) != 0;
                    md.is_shared = (cu.member_flags & MemberFlagBits::IS_EXTERNAL) != 0;
                    if (builder->add_member(md) != ReturnCode_t::RETCODE_OK) return nullptr;
                }
                it->second.dynamic_type = builder->build();
                return it->second.dynamic_type;
            }
            return nullptr;
        }

        // EK_MINIMAL reconstruction
        const auto& mobj = obj.minimal;
        if (mobj.kind == TK_STRUCTURE) {
            TypeDescriptor td;
            td.kind = TK_STRUCTURE;
            td.name = "RemoteStruct_" + key.substr(0, 12);
            td.extensibility_kind = TypeObjectCodec::decode_type_flags(mobj.struct_type.struct_flags);
            if (mobj.struct_type.base_type.discriminator != TK_NONE) {
                td.base_type = resolve_dynamic_type_locked(mobj.struct_type.base_type);
                if (!td.base_type) return nullptr;
            }
            auto builder = factory.create_type(td);
            if (!builder) return nullptr;
            for (const auto& mm : mobj.struct_type.members) {
                auto mt = resolve_dynamic_type_locked(mm.member_type_id);
                if (!mt) return nullptr;
                MemberDescriptor md;
                md.id = mm.member_id;
                md.name = name_hash_to_synthetic_name(mm.name_hash);
                md.has_explicit_name_hash = true;
                md.name_hash = mm.name_hash;
                md.type = mt;
                md.is_optional = (mm.member_flags & MemberFlagBits::IS_OPTIONAL) != 0;
                md.is_must_understand = (mm.member_flags & MemberFlagBits::IS_MUST_UNDERSTAND) != 0;
                md.is_key = (mm.member_flags & MemberFlagBits::IS_KEY) != 0;
                md.is_shared = (mm.member_flags & MemberFlagBits::IS_EXTERNAL) != 0;
                if (builder->add_member(md) != ReturnCode_t::RETCODE_OK) return nullptr;
            }
            it->second.dynamic_type = builder->build();
            return it->second.dynamic_type;
        }
        if (mobj.kind == TK_UNION) {
            TypeDescriptor td;
            td.kind = TK_UNION;
            td.name = "RemoteUnion_" + key.substr(0, 12);
            td.extensibility_kind = TypeObjectCodec::decode_type_flags(mobj.union_type.union_flags);
            td.discriminator_type = resolve_dynamic_type_locked(mobj.union_type.discriminator_type_id);
            td.is_discriminator_key = (mobj.union_type.discriminator_flags & MemberFlagBits::IS_KEY) != 0;
            if (!td.discriminator_type) return nullptr;
            auto builder = factory.create_type(td);
            if (!builder) return nullptr;
            for (const auto& um : mobj.union_type.members) {
                auto mt = resolve_dynamic_type_locked(um.type_id);
                if (!mt) return nullptr;
                MemberDescriptor md;
                md.id = um.member_id;
                md.name = name_hash_to_synthetic_name(um.name_hash);
                md.has_explicit_name_hash = true;
                md.name_hash = um.name_hash;
                md.type = mt;
                md.label = um.labels;
                md.is_default_label = (um.member_flags & MemberFlagBits::IS_DEFAULT) != 0;
                md.is_shared = (um.member_flags & MemberFlagBits::IS_EXTERNAL) != 0;
                if (builder->add_member(md) != ReturnCode_t::RETCODE_OK) return nullptr;
            }
            it->second.dynamic_type = builder->build();
            return it->second.dynamic_type;
        }
        return nullptr;
    }

    mutable std::mutex mutex_;
    std::unordered_map<std::string, Entry> entries_;
    std::unordered_map<std::string, TypeIdentifier> complete_to_minimal_;
    std::unordered_map<std::string, std::map<int32_t, TypeIdentifier>> scc_members_;
};

} // namespace smartdds::xtypes
