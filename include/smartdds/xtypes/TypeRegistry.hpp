#pragma once

#include "TypeObject.hpp"
#include <iomanip>
#include <mutex>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

namespace smartdds::xtypes {

// -----------------------------------------------------------------------------
// TypeRegistry: 로컬/원격 TypeIdentifier <-> MinimalTypeObject <-> DynamicType 저장소
// - 재귀 의존성 수집 (TypeInformation / getTypeDependencies 지원)
// - 수신한 MinimalTypeObject로부터 DynamicType 재구성
// -----------------------------------------------------------------------------
class TypeRegistry {
public:
    struct Entry {
        TypeIdentifier id;
        MinimalTypeObject minimal_object;
        uint32_t serialized_size = 0;
        DynamicTypePtr dynamic_type;
    };

    // 로컬 DynamicType 및 모든 하위 의존 Non-plain 타입을 재귀 등록하고 TypeInformation 반환
    TypeInformation register_type(const DynamicTypePtr& raw_type) {
        std::lock_guard<std::mutex> lock(mutex_);
        TypeInformation info;
        if (!raw_type) return info;

        std::vector<TypeIdentifierWithSize> deps;
        std::unordered_set<std::string> visited;
        TypeIdentifierWithSize root_tws = register_recursive_locked(raw_type, deps, visited, true);

        info.minimal.typeid_with_size = root_tws;
        info.minimal.dependent_typeid_count = static_cast<int32_t>(deps.size());
        info.minimal.dependent_typeids = std::move(deps);
        return info;
    }

    // TypeLookup Reply 등으로 수신한 원격 MinimalTypeObject 등록
    void register_remote_type_object(const TypeIdentifier& id, const MinimalTypeObject& obj) {
        std::lock_guard<std::mutex> lock(mutex_);
        const std::string key = TypeObjectCodec::to_key_string(id);
        auto bytes = TypeObjectCodec::serialize_minimal_type_object(obj);
        Entry entry;
        entry.id = id;
        entry.minimal_object = obj;
        entry.serialized_size = static_cast<uint32_t>(bytes.size());
        entries_[key] = std::move(entry);
    }

    bool contains(const TypeIdentifier& id) const {
        std::lock_guard<std::mutex> lock(mutex_);
        return entries_.count(TypeObjectCodec::to_key_string(id)) > 0;
    }

    bool lookup_minimal_object(const TypeIdentifier& id, MinimalTypeObject& out_obj) const {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = entries_.find(TypeObjectCodec::to_key_string(id));
        if (it == entries_.end()) return false;
        out_obj = it->second.minimal_object;
        return true;
    }

    // 주어진 TypeIdentifier들이 의존하는 모든 Direct HASH TypeIdentifier 목록 조회
    std::vector<TypeIdentifierWithSize> get_dependencies(const std::vector<TypeIdentifier>& roots) const {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<TypeIdentifierWithSize> result;
        std::unordered_set<std::string> visited;
        for (const auto& r : roots) {
            collect_deps_from_id_locked(r, result, visited, true);
        }
        return result;
    }

    // TypeIdentifier -> DynamicType 조회 (없으면 저장된 MinimalTypeObject에서 재구성)
    DynamicTypePtr resolve_dynamic_type(const TypeIdentifier& id) {
        std::lock_guard<std::mutex> lock(mutex_);
        return resolve_dynamic_type_locked(id);
    }

    // 주어진 TypeIdentifier 및 하위 의존 중 로컬 레지스트리에 누락된 Direct HASH 목록 수집
    std::vector<TypeIdentifier> find_missing_identifiers(const TypeInformation& info) const {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<TypeIdentifier> missing;
        std::unordered_set<std::string> seen;

        auto check_add = [&](const TypeIdentifier& id) {
            if (!id.is_direct_hash()) return;
            const std::string k = TypeObjectCodec::to_key_string(id);
            if (seen.insert(k).second && entries_.count(k) == 0) {
                missing.push_back(id);
            }
        };

        check_add(info.minimal.typeid_with_size.type_id);
        for (const auto& dep : info.minimal.dependent_typeids) {
            check_add(dep.type_id);
        }
        return missing;
    }

private:
    TypeIdentifierWithSize register_recursive_locked(const DynamicTypePtr& raw_type,
                                                     std::vector<TypeIdentifierWithSize>& deps,
                                                     std::unordered_set<std::string>& visited,
                                                     bool is_root) {
        auto t = raw_type->resolve_alias();
        const TypeKind k = t->get_kind();

        if (k == TK_SEQUENCE || k == TK_ARRAY) {
            register_recursive_locked(t->descriptor().element_type, deps, visited, false);
            return {};
        }
        if (k == TK_MAP) {
            register_recursive_locked(t->descriptor().key_element_type, deps, visited, false);
            register_recursive_locked(t->descriptor().element_type, deps, visited, false);
            return {};
        }
        if (k != TK_STRUCTURE && k != TK_UNION) {
            return {};
        }

        if (k == TK_STRUCTURE) {
            if (t->descriptor().base_type) {
                register_recursive_locked(t->descriptor().base_type, deps, visited, false);
            }
            for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                DynamicTypeMemberPtr m;
                t->get_member_by_index(m, i);
                register_recursive_locked(m->descriptor().type, deps, visited, false);
            }
        } else if (k == TK_UNION) {
            register_recursive_locked(t->descriptor().discriminator_type, deps, visited, false);
            for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                DynamicTypeMemberPtr m;
                t->get_member_by_index(m, i);
                register_recursive_locked(m->descriptor().type, deps, visited, false);
            }
        }

        std::vector<uint8_t> bytes;
        TypeIdentifier tid = TypeObjectCodec::build_minimal_identifier(t, &bytes);
        MinimalTypeObject mobj = TypeObjectCodec::build_minimal_object(t);
        const std::string key = TypeObjectCodec::to_key_string(tid);

        Entry entry;
        entry.id = tid;
        entry.minimal_object = std::move(mobj);
        entry.serialized_size = static_cast<uint32_t>(bytes.size());
        entry.dynamic_type = t;
        entries_[key] = std::move(entry);

        TypeIdentifierWithSize tws{tid, static_cast<uint32_t>(bytes.size())};
        if (!is_root && visited.insert(key).second) {
            deps.push_back(tws);
        }
        return tws;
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
        if (!id.is_direct_hash()) return;

        const std::string key = TypeObjectCodec::to_key_string(id);
        auto it = entries_.find(key);
        if (it == entries_.end()) return;

        if (!is_root) {
            if (!visited.insert(key).second) return;
            out.push_back({it->second.id, it->second.serialized_size});
        }

        const auto& obj = it->second.minimal_object;
        if (obj.kind == TK_STRUCTURE) {
            if (obj.struct_type.base_type.discriminator != TK_NONE) {
                collect_deps_from_id_locked(obj.struct_type.base_type, out, visited, false);
            }
            for (const auto& m : obj.struct_type.members) {
                collect_deps_from_id_locked(m.member_type_id, out, visited, false);
            }
        } else if (obj.kind == TK_UNION) {
            collect_deps_from_id_locked(obj.union_type.discriminator_type_id, out, visited, false);
            for (const auto& m : obj.union_type.members) {
                collect_deps_from_id_locked(m.type_id, out, visited, false);
            }
        }
    }

    static std::string name_hash_to_synthetic_name(const NameHash& nh) {
        std::ostringstream oss;
        oss << "m_";
        for (uint8_t b : nh) {
            oss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(b);
        }
        return oss.str();
    }

    DynamicTypePtr resolve_dynamic_type_locked(const TypeIdentifier& id) {
        auto& factory = DynamicTypeBuilderFactory::get_instance();

        if (is_primitive_kind(id.discriminator)) {
            return factory.get_primitive_type(id.discriminator);
        }
        if (id.discriminator == TI_STRING8_SMALL || id.discriminator == TI_STRING8_LARGE) {
            return factory.create_string_type(id.bound)->build();
        }
        if (id.discriminator == TI_STRING16_SMALL || id.discriminator == TI_STRING16_LARGE) {
            return factory.create_wstring_type(id.bound)->build();
        }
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

        const auto& mobj = it->second.minimal_object;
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
};

} // namespace smartdds::xtypes
