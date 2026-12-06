#pragma once

#include "DynamicType.hpp"
#include <algorithm>
#include <cstdint>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>

namespace smartdds::xtypes {

// -----------------------------------------------------------------------------
// DynamicData (Clause 7.5.2.11) - Struct, Union, Sequence, Array, Map unified
// -----------------------------------------------------------------------------
class DynamicData : public std::enable_shared_from_this<DynamicData> {
public:
    using ValueVariant = std::variant<
        std::monostate,
        bool,
        uint8_t,
        int8_t,
        int16_t,
        uint16_t,
        int32_t,
        uint32_t,
        int64_t,
        uint64_t,
        float,
        double,
        long double,
        char,
        char16_t,
        std::string,
        std::u16string,
        DynamicDataPtr
    >;

    struct MapEntry {
        ValueVariant key;
        ValueVariant value;
    };

    explicit DynamicData(const DynamicTypePtr& type)
        : type_(type ? type->resolve_alias() : nullptr) {
        initialize_defaults();
    }

    DynamicTypePtr type() const { return type_; }

    // -------------------------------------------------------------------------
    // Member & Collection Inspection
    // -------------------------------------------------------------------------
    MemberId get_member_id_by_name(const ObjectName& name) const {
        if (!type_) return MEMBER_ID_INVALID;
        if (type_->get_kind() == TK_UNION && name == "discriminator") {
            return DISCRIMINATOR_MEMBER_ID;
        }
        DynamicTypeMemberPtr m;
        if (type_->get_member_by_name(m, name) == ReturnCode_t::RETCODE_OK) {
            return m->get_id();
        }
        return MEMBER_ID_INVALID;
    }

    MemberId get_member_id_at_index(uint32_t index) const {
        if (!type_) return MEMBER_ID_INVALID;
        const TypeKind k = type_->get_kind();
        if (k == TK_SEQUENCE || k == TK_ARRAY) return index;
        auto all = type_->get_all_members_flattened();
        if (index >= all.size()) return MEMBER_ID_INVALID;
        return all[index]->get_id();
    }

    uint32_t get_item_count() const {
        if (!type_) return 0;
        switch (type_->get_kind()) {
            case TK_SEQUENCE:
            case TK_ARRAY: return static_cast<uint32_t>(elements_.size());
            case TK_MAP:   return static_cast<uint32_t>(map_entries_.size());
            case TK_UNION: return active_union_member_id_ == MEMBER_ID_INVALID ? 1u : 2u;
            default:       return static_cast<uint32_t>(values_.size());
        }
    }

    bool has_value(MemberId id) const {
        auto it = values_.find(id);
        return it != values_.end() && !std::holds_alternative<std::monostate>(it->second);
    }

    const ValueVariant* raw_member_value(MemberId id) const {
        auto it = values_.find(id);
        if (it == values_.end()) return nullptr;
        return &it->second;
    }

    // -------------------------------------------------------------------------
    // Union Control (Discriminator <-> Active Branch Sync)
    // -------------------------------------------------------------------------
    MemberId active_union_member_id() const { return active_union_member_id_; }

    int64_t get_union_discriminator_as_int64() const {
        auto it = values_.find(DISCRIMINATOR_MEMBER_ID);
        if (it == values_.end()) return 0;
        return variant_to_int64(it->second);
    }

    ReturnCode_t set_union_discriminator(const ValueVariant& disc_val) {
        if (!type_ || type_->get_kind() != TK_UNION) {
            return ReturnCode_t::RETCODE_PRECONDITION_NOT_MET;
        }
        values_[DISCRIMINATOR_MEMBER_ID] = disc_val;
        const int64_t label_val = variant_to_int64(disc_val);
        const MemberId matched = find_union_member_for_label(label_val);

        if (matched != active_union_member_id_) {
            if (active_union_member_id_ != MEMBER_ID_INVALID) {
                values_.erase(active_union_member_id_);
            }
            active_union_member_id_ = matched;
            if (matched != MEMBER_ID_INVALID) {
                DynamicTypeMemberPtr m;
                if (type_->get_member(m, matched) == ReturnCode_t::RETCODE_OK) {
                    values_[matched] = make_default_value(m->descriptor().type);
                }
            }
        }
        return ReturnCode_t::RETCODE_OK;
    }

    // -------------------------------------------------------------------------
    // Sequence / Array Elements
    // -------------------------------------------------------------------------
    const std::vector<ValueVariant>& elements() const { return elements_; }

    ReturnCode_t append_element(const ValueVariant& val) {
        if (!type_ || type_->get_kind() != TK_SEQUENCE) {
            return ReturnCode_t::RETCODE_PRECONDITION_NOT_MET;
        }
        const auto& b = type_->descriptor().bound;
        if (!b.empty() && b[0] != BOUND_UNLIMITED && elements_.size() >= b[0]) {
            return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
        }
        if (!valid_raw_value(type_->descriptor().element_type, val)) return ReturnCode_t::RETCODE_BAD_PARAMETER;
        elements_.push_back(val);
        return ReturnCode_t::RETCODE_OK;
    }

    ReturnCode_t set_element(uint32_t index, const ValueVariant& val) {
        if (!type_) return ReturnCode_t::RETCODE_PRECONDITION_NOT_MET;
        const TypeKind k = type_->get_kind();
        if (k == TK_ARRAY) {
            if (index >= elements_.size()) return ReturnCode_t::RETCODE_BAD_PARAMETER;
            if (!valid_raw_value(type_->descriptor().element_type, val)) return ReturnCode_t::RETCODE_BAD_PARAMETER;
            elements_[index] = val;
            return ReturnCode_t::RETCODE_OK;
        }
        if (k == TK_SEQUENCE) {
            const auto& b = type_->descriptor().bound;
            if (!b.empty() && b[0] != BOUND_UNLIMITED && index >= b[0]) {
                return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
            }
            if (index <= elements_.size() && !valid_raw_value(type_->descriptor().element_type, val)) {
                return ReturnCode_t::RETCODE_BAD_PARAMETER;
            }
            if (index == elements_.size()) {
                elements_.push_back(val);
                return ReturnCode_t::RETCODE_OK;
            }
            if (index < elements_.size()) {
                elements_[index] = val;
                return ReturnCode_t::RETCODE_OK;
            }
        }
        return ReturnCode_t::RETCODE_BAD_PARAMETER;
    }

    ReturnCode_t get_element(uint32_t index, ValueVariant& out) const {
        if (index >= elements_.size()) return ReturnCode_t::RETCODE_BAD_PARAMETER;
        out = elements_[index];
        return ReturnCode_t::RETCODE_OK;
    }

    void resize_sequence(size_t count) {
        if (!type_ || type_->get_kind() != TK_SEQUENCE) return;
        elements_.clear();
        elements_.reserve(count);
    }

    // -------------------------------------------------------------------------
    // Map Entries
    // -------------------------------------------------------------------------
    const std::vector<MapEntry>& map_entries() const { return map_entries_; }

    ReturnCode_t put_map_entry(const ValueVariant& key, const ValueVariant& val) {
        if (!type_ || type_->get_kind() != TK_MAP) {
            return ReturnCode_t::RETCODE_PRECONDITION_NOT_MET;
        }
        if (!valid_raw_value(type_->descriptor().key_element_type, key) ||
            !valid_raw_value(type_->descriptor().element_type, val)) {
            return ReturnCode_t::RETCODE_BAD_PARAMETER;
        }
        for (auto& entry : map_entries_) {
            if (variants_equal(entry.key, key)) {
                entry.value = val;
                return ReturnCode_t::RETCODE_OK;
            }
        }
        const auto& b = type_->descriptor().bound;
        if (!b.empty() && b[0] != BOUND_UNLIMITED && map_entries_.size() >= b[0]) {
            return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
        }
        map_entries_.push_back({key, val});
        return ReturnCode_t::RETCODE_OK;
    }

    ReturnCode_t find_map_entry(const ValueVariant& key, ValueVariant& out_val) const {
        if (!type_ || type_->get_kind() != TK_MAP) {
            return ReturnCode_t::RETCODE_PRECONDITION_NOT_MET;
        }
        for (const auto& entry : map_entries_) {
            if (variants_equal(entry.key, key)) {
                out_val = entry.value;
                return ReturnCode_t::RETCODE_OK;
            }
        }
        return ReturnCode_t::RETCODE_NO_DATA;
    }

    void clear_map() { map_entries_.clear(); }

    // -------------------------------------------------------------------------
    // Generic Member Variant Access
    // -------------------------------------------------------------------------
    ReturnCode_t set_member_variant(MemberId id, const ValueVariant& val) {
        if (!type_) return ReturnCode_t::RETCODE_PRECONDITION_NOT_MET;

        if (type_->get_kind() == TK_UNION) {
            if (id == DISCRIMINATOR_MEMBER_ID) {
                return set_union_discriminator(val);
            }
            DynamicTypeMemberPtr m;
            if (type_->get_member(m, id) != ReturnCode_t::RETCODE_OK) {
                return ReturnCode_t::RETCODE_BAD_PARAMETER;
            }
            if (active_union_member_id_ != MEMBER_ID_INVALID && active_union_member_id_ != id) {
                values_.erase(active_union_member_id_);
            }
            active_union_member_id_ = id;
            values_[id] = val;
            if (!m->descriptor().label.empty()) {
                values_[DISCRIMINATOR_MEMBER_ID] =
                    make_discriminator_variant(type_->descriptor().discriminator_type,
                                               m->descriptor().label.front());
            }
            return ReturnCode_t::RETCODE_OK;
        }

        if (type_->get_kind() == TK_STRUCTURE) {
            DynamicTypeMemberPtr m;
            if (type_->get_member(m, id) != ReturnCode_t::RETCODE_OK) {
                return ReturnCode_t::RETCODE_BAD_PARAMETER;
            }
            auto mt = m->descriptor().type;
            if (!valid_raw_value(mt, val)) {
                return ReturnCode_t::RETCODE_BAD_PARAMETER;
            }
            values_[id] = val;
            return ReturnCode_t::RETCODE_OK;
        }
        return ReturnCode_t::RETCODE_PRECONDITION_NOT_MET;
    }

    // -------------------------------------------------------------------------
    // Annex C Typed Getters / Setters (with numeric type promotion)
    // -------------------------------------------------------------------------
    ReturnCode_t get_boolean_value(bool& v, MemberId id) const      { return get_scalar(v, id); }
    ReturnCode_t set_boolean_value(MemberId id, bool v)             { return set_scalar(id, v); }
    ReturnCode_t get_byte_value(uint8_t& v, MemberId id) const      { return get_scalar(v, id); }
    ReturnCode_t set_byte_value(MemberId id, uint8_t v)             { return set_scalar(id, v); }
    ReturnCode_t get_int8_value(int8_t& v, MemberId id) const       { return get_scalar(v, id); }
    ReturnCode_t set_int8_value(MemberId id, int8_t v)              { return set_scalar(id, v); }
    ReturnCode_t get_uint8_value(uint8_t& v, MemberId id) const     { return get_scalar(v, id); }
    ReturnCode_t set_uint8_value(MemberId id, uint8_t v)            { return set_scalar(id, v); }
    ReturnCode_t get_int16_value(int16_t& v, MemberId id) const     { return get_scalar(v, id); }
    ReturnCode_t set_int16_value(MemberId id, int16_t v)            { return set_scalar(id, v); }
    ReturnCode_t get_uint16_value(uint16_t& v, MemberId id) const   { return get_scalar(v, id); }
    ReturnCode_t set_uint16_value(MemberId id, uint16_t v)          { return set_scalar(id, v); }
    ReturnCode_t get_int32_value(int32_t& v, MemberId id) const     { return get_scalar(v, id); }
    ReturnCode_t set_int32_value(MemberId id, int32_t v)            { return set_scalar(id, v); }
    ReturnCode_t get_uint32_value(uint32_t& v, MemberId id) const   { return get_scalar(v, id); }
    ReturnCode_t set_uint32_value(MemberId id, uint32_t v)          { return set_scalar(id, v); }
    ReturnCode_t get_int64_value(int64_t& v, MemberId id) const     { return get_scalar(v, id); }
    ReturnCode_t set_int64_value(MemberId id, int64_t v)            { return set_scalar(id, v); }
    ReturnCode_t get_uint64_value(uint64_t& v, MemberId id) const   { return get_scalar(v, id); }
    ReturnCode_t set_uint64_value(MemberId id, uint64_t v)          { return set_scalar(id, v); }
    ReturnCode_t get_float32_value(float& v, MemberId id) const     { return get_scalar(v, id); }
    ReturnCode_t set_float32_value(MemberId id, float v)            { return set_scalar(id, v); }
    ReturnCode_t get_float64_value(double& v, MemberId id) const    { return get_scalar(v, id); }
    ReturnCode_t set_float64_value(MemberId id, double v)           { return set_scalar(id, v); }
    ReturnCode_t get_char8_value(char& v, MemberId id) const        { return get_scalar(v, id); }
    ReturnCode_t set_char8_value(MemberId id, char v)               { return set_scalar(id, v); }

    ReturnCode_t get_string_value(std::string& value, MemberId id) const {
        auto it = values_.find(id);
        if (it == values_.end()) return ReturnCode_t::RETCODE_BAD_PARAMETER;
        if (auto* p = std::get_if<std::string>(&it->second)) {
            value = *p;
            return ReturnCode_t::RETCODE_OK;
        }
        return ReturnCode_t::RETCODE_BAD_PARAMETER;
    }

    ReturnCode_t set_string_value(MemberId id, const std::string& value) {
        DynamicTypePtr mt = resolve_member_type(id);
        if (!mt || mt->get_kind() != TK_STRING8) return ReturnCode_t::RETCODE_BAD_PARAMETER;
        const auto& b = mt->descriptor().bound;
        if (!b.empty() && b[0] != BOUND_UNLIMITED && value.size() > b[0]) {
            return ReturnCode_t::RETCODE_BAD_PARAMETER;
        }
        return store_validated_member(id, value);
    }

    ReturnCode_t get_complex_value(DynamicDataPtr& value, MemberId id) const {
        auto it = values_.find(id);
        if (it == values_.end()) return ReturnCode_t::RETCODE_BAD_PARAMETER;
        if (auto* p = std::get_if<DynamicDataPtr>(&it->second)) {
            value = (*p) ? (*p)->clone() : nullptr;
            return ReturnCode_t::RETCODE_OK;
        }
        return ReturnCode_t::RETCODE_BAD_PARAMETER;
    }

    ReturnCode_t set_complex_value(MemberId id, const DynamicDataPtr& value) {
        DynamicTypePtr mt = resolve_member_type(id);
        if (!mt || !value || !mt->equals(value->type())) {
            return ReturnCode_t::RETCODE_BAD_PARAMETER;
        }
        return set_member_variant(id, value->clone());
    }

    // -------------------------------------------------------------------------
    // Loan / Clear / Clone / Equals (Clause 7.5.2.11)
    // -------------------------------------------------------------------------
    DynamicDataPtr loan_value(MemberId id) {
        auto it = values_.find(id);
        if (it == values_.end()) {
            DynamicTypePtr mt = resolve_member_type(id);
            if (!mt) return nullptr;
            auto nested = std::make_shared<DynamicData>(mt);
            values_[id] = nested;
            loaned_.insert(nested.get());
            return nested;
        }
        if (auto* p = std::get_if<DynamicDataPtr>(&it->second)) {
            if (*p) loaned_.insert(p->get());
            return *p;
        }
        return nullptr;
    }

    ReturnCode_t return_loaned_value(const DynamicDataPtr& value) {
        if (!value || loaned_.erase(value.get()) == 0) {
            return ReturnCode_t::RETCODE_PRECONDITION_NOT_MET;
        }
        return ReturnCode_t::RETCODE_OK;
    }

    ReturnCode_t clear_value(MemberId id) {
        if (!type_) return ReturnCode_t::RETCODE_PRECONDITION_NOT_MET;
        DynamicTypeMemberPtr m;
        if (type_->get_member(m, id) == ReturnCode_t::RETCODE_OK) {
            if (m->descriptor().is_optional) {
                values_.erase(id);
            } else {
                values_[id] = make_default_value(m->descriptor().type);
            }
            return ReturnCode_t::RETCODE_OK;
        }
        return ReturnCode_t::RETCODE_BAD_PARAMETER;
    }

    ReturnCode_t clear_all_values() {
        values_.clear();
        elements_.clear();
        map_entries_.clear();
        active_union_member_id_ = MEMBER_ID_INVALID;
        initialize_defaults();
        return ReturnCode_t::RETCODE_OK;
    }

    ReturnCode_t clear_nonkey_values() {
        if (!type_ || type_->get_kind() != TK_STRUCTURE) {
            return ReturnCode_t::RETCODE_PRECONDITION_NOT_MET;
        }
        for (const auto& m : type_->get_all_members_flattened()) {
            if (!m->descriptor().is_key) {
                clear_value(m->get_id());
            }
        }
        return ReturnCode_t::RETCODE_OK;
    }

    DynamicDataPtr clone() const {
        auto copy = std::make_shared<DynamicData>(type_);
        copy->values_.clear();
        copy->elements_.clear();
        copy->map_entries_.clear();
        copy->active_union_member_id_ = active_union_member_id_;

        for (const auto& [id, val] : values_) {
            copy->values_[id] = clone_variant(val);
        }
        for (const auto& elem : elements_) {
            copy->elements_.push_back(clone_variant(elem));
        }
        for (const auto& entry : map_entries_) {
            copy->map_entries_.push_back({clone_variant(entry.key), clone_variant(entry.value)});
        }
        return copy;
    }

    bool equals(const DynamicDataPtr& other) const {
        if (!other || !type_ || !other->type_) return false;
        if (!type_->equals(other->type_)) return false;
        if (values_.size() != other->values_.size()) return false;
        if (elements_.size() != other->elements_.size()) return false;
        if (map_entries_.size() != other->map_entries_.size()) return false;

        for (const auto& [id, val] : values_) {
            auto it = other->values_.find(id);
            if (it == other->values_.end() || !variants_equal(val, it->second)) return false;
        }
        for (size_t i = 0; i < elements_.size(); ++i) {
            if (!variants_equal(elements_[i], other->elements_[i])) return false;
        }
        for (size_t i = 0; i < map_entries_.size(); ++i) {
            if (!variants_equal(map_entries_[i].key, other->map_entries_[i].key) ||
                !variants_equal(map_entries_[i].value, other->map_entries_[i].value)) {
                return false;
            }
        }
        return true;
    }

    static ValueVariant make_default_value(const DynamicTypePtr& raw_type) {
        if (!raw_type) return std::monostate{};
        auto t = raw_type->resolve_alias();
        switch (t->get_kind()) {
            case TK_BOOLEAN:   return false;
            case TK_BYTE:
            case TK_UINT8:     return uint8_t{0};
            case TK_INT8:      return int8_t{0};
            case TK_INT16:     return int16_t{0};
            case TK_UINT16:    return uint16_t{0};
            case TK_INT32:
            case TK_ENUM:      return int32_t{0};
            case TK_UINT32:    return uint32_t{0};
            case TK_INT64:     return int64_t{0};
            case TK_UINT64:
            case TK_BITMASK:   return uint64_t{0};
            case TK_FLOAT32:   return 0.0f;
            case TK_FLOAT64:   return 0.0;
            case TK_FLOAT128:  return 0.0L;
            case TK_CHAR8:     return '\0';
            case TK_CHAR16:    return u'\0';
            case TK_STRING8:   return std::string{};
            case TK_STRING16:  return std::u16string{};
            case TK_STRUCTURE:
            case TK_UNION:
            case TK_SEQUENCE:
            case TK_ARRAY:
            case TK_MAP:       return std::make_shared<DynamicData>(t);
            default:           return std::monostate{};
        }
    }

private:
    friend class PrimitiveCollectionAccess;
    // Validate scalar storage alternatives and string bounds at raw write
    // boundaries. Resolve aliases only when needed; primitive collections do
    // not require per-element shared_ptr reference-count changes. Complex
    // identity, loans, enum/bitmask ranges and union semantics remain separate.
    static bool valid_raw_value(const DynamicTypePtr& t, const ValueVariant& v) {
        if (!t) return false;
        if (t->get_kind() == TK_ALIAS) {
            auto resolved = t->resolve_alias();
            return resolved && resolved->get_kind() != TK_ALIAS && valid_raw_value(resolved, v);
        }
        switch (t->get_kind()) {
            case TK_BOOLEAN: return std::holds_alternative<bool>(v);
            case TK_BYTE: case TK_UINT8: return std::holds_alternative<uint8_t>(v);
            case TK_INT8: return std::holds_alternative<int8_t>(v);
            case TK_INT16: return std::holds_alternative<int16_t>(v);
            case TK_UINT16: return std::holds_alternative<uint16_t>(v);
            case TK_INT32: case TK_ENUM: return std::holds_alternative<int32_t>(v);
            case TK_UINT32: return std::holds_alternative<uint32_t>(v);
            case TK_INT64: return std::holds_alternative<int64_t>(v);
            case TK_UINT64: case TK_BITMASK: return std::holds_alternative<uint64_t>(v);
            case TK_FLOAT32: return std::holds_alternative<float>(v);
            case TK_FLOAT64: return std::holds_alternative<double>(v);
            case TK_FLOAT128: return std::holds_alternative<long double>(v);
            case TK_CHAR8: return std::holds_alternative<char>(v);
            case TK_CHAR16: return std::holds_alternative<char16_t>(v);
            case TK_STRING8: {
                const auto* p = std::get_if<std::string>(&v);
                const auto& b = t->descriptor().bound;
                return p && (b.empty() || b[0] == BOUND_UNLIMITED || p->size() <= b[0]);
            }
            case TK_STRING16: {
                const auto* p = std::get_if<std::u16string>(&v);
                const auto& b = t->descriptor().bound;
                return p && (b.empty() || b[0] == BOUND_UNLIMITED || p->size() <= b[0]);
            }
            default: return true; // Preserve existing non-scalar behavior until audited.
        }
    }

    // Only callers that have resolved the member and validated/normalized its
    // value may enter here. No second type lookup on the struct hot path.
    ReturnCode_t store_validated_member(MemberId id, const ValueVariant& val) {
        if (type_->get_kind() != TK_STRUCTURE) return set_member_variant(id, val);
        values_[id] = val;
        return ReturnCode_t::RETCODE_OK;
    }

    DynamicTypePtr resolve_member_type(MemberId id) const {
        if (!type_) return nullptr;
        if (type_->get_kind() == TK_UNION && id == DISCRIMINATOR_MEMBER_ID) {
            return type_->descriptor().discriminator_type->resolve_alias();
        }
        DynamicTypeMemberPtr m;
        if (type_->get_member(m, id) == ReturnCode_t::RETCODE_OK) {
            return m->descriptor().type->resolve_alias();
        }
        return nullptr;
    }

    template <typename T>
    ReturnCode_t get_scalar(T& out, MemberId id) const {
        auto it = values_.find(id);
        if (it == values_.end()) return ReturnCode_t::RETCODE_BAD_PARAMETER;

        bool ok = false;
        std::visit([&](const auto& v) {
            using V = std::decay_t<decltype(v)>;
            if constexpr (std::is_same_v<V, T>) {
                out = v;
                ok = true;
            } else if constexpr (std::is_arithmetic_v<V> && std::is_arithmetic_v<T>) {
                if constexpr (sizeof(V) <= sizeof(T) &&
                              (std::is_floating_point_v<T> ||
                               (std::is_signed_v<V> == std::is_signed_v<T>))) {
                    out = static_cast<T>(v);
                    ok = true;
                }
            }
        }, it->second);

        return ok ? ReturnCode_t::RETCODE_OK : ReturnCode_t::RETCODE_BAD_PARAMETER;
    }

    template <typename T>
    ReturnCode_t set_scalar(MemberId id, T value) {
        DynamicTypePtr mt = resolve_member_type(id);
        if (!mt) return ReturnCode_t::RETCODE_BAD_PARAMETER;

        switch (mt->get_kind()) {
            case TK_BOOLEAN:  if constexpr (std::is_same_v<T, bool>)     return store_validated_member(id, value); break;
            case TK_BYTE:
            case TK_UINT8:    if constexpr (std::is_same_v<T, uint8_t>)  return store_validated_member(id, value); break;
            case TK_INT8:     if constexpr (std::is_same_v<T, int8_t>)   return store_validated_member(id, value); break;
            case TK_INT16:    if constexpr (std::is_integral_v<T> && sizeof(T) <= 2) return store_validated_member(id, static_cast<int16_t>(value)); break;
            case TK_UINT16:   if constexpr (std::is_unsigned_v<T> && sizeof(T) <= 2) return store_validated_member(id, static_cast<uint16_t>(value)); break;
            case TK_INT32:
            case TK_ENUM:     if constexpr (std::is_integral_v<T> && sizeof(T) <= 4) return store_validated_member(id, static_cast<int32_t>(value)); break;
            case TK_UINT32:   if constexpr (std::is_unsigned_v<T> && sizeof(T) <= 4) return store_validated_member(id, static_cast<uint32_t>(value)); break;
            case TK_INT64:    if constexpr (std::is_integral_v<T> && sizeof(T) <= 8) return store_validated_member(id, static_cast<int64_t>(value)); break;
            case TK_UINT64:
            case TK_BITMASK:  if constexpr (std::is_unsigned_v<T> && sizeof(T) <= 8) return store_validated_member(id, static_cast<uint64_t>(value)); break;
            case TK_FLOAT32:  if constexpr (std::is_arithmetic_v<T> && sizeof(T) <= 4) return store_validated_member(id, static_cast<float>(value)); break;
            case TK_FLOAT64:  if constexpr (std::is_arithmetic_v<T>)     return store_validated_member(id, static_cast<double>(value)); break;
            case TK_CHAR8:    if constexpr (std::is_same_v<T, char>)     return store_validated_member(id, value); break;
            default: break;
        }
        return ReturnCode_t::RETCODE_BAD_PARAMETER;
    }

    static ValueVariant clone_variant(const ValueVariant& val) {
        if (auto* nested = std::get_if<DynamicDataPtr>(&val)) {
            return (*nested) ? (*nested)->clone() : DynamicDataPtr{};
        }
        return val;
    }

    static int64_t variant_to_int64(const ValueVariant& v) {
        return std::visit([](const auto& x) -> int64_t {
            using X = std::decay_t<decltype(x)>;
            if constexpr (std::is_integral_v<X>) return static_cast<int64_t>(x);
            return 0;
        }, v);
    }

    static ValueVariant make_discriminator_variant(const DynamicTypePtr& disc_type, int32_t label) {
        auto dt = disc_type->resolve_alias();
        switch (dt->get_kind()) {
            case TK_BOOLEAN: return label != 0;
            case TK_INT8:    return static_cast<int8_t>(label);
            case TK_UINT8:
            case TK_BYTE:    return static_cast<uint8_t>(label);
            case TK_INT16:   return static_cast<int16_t>(label);
            case TK_UINT16:  return static_cast<uint16_t>(label);
            case TK_INT32:
            case TK_ENUM:    return static_cast<int32_t>(label);
            case TK_UINT32:  return static_cast<uint32_t>(label);
            case TK_INT64:   return static_cast<int64_t>(label);
            case TK_UINT64:  return static_cast<uint64_t>(label);
            case TK_CHAR8:   return static_cast<char>(label);
            case TK_CHAR16:  return static_cast<char16_t>(label);
            default:         return label;
        }
    }

    MemberId find_union_member_for_label(int64_t disc_val) const {
        MemberId default_id = MEMBER_ID_INVALID;
        for (uint32_t i = 0; i < type_->get_member_count(); ++i) {
            DynamicTypeMemberPtr m;
            type_->get_member_by_index(m, i);
            const auto& desc = m->descriptor();
            for (int32_t lbl : desc.label) {
                if (static_cast<int64_t>(lbl) == disc_val) {
                    return desc.id;
                }
            }
            if (desc.is_default_label) {
                default_id = desc.id;
            }
        }
        return default_id;
    }

    static bool variants_equal(const ValueVariant& a, const ValueVariant& b) {
        if (a.index() != b.index()) return false;
        if (auto* pa = std::get_if<DynamicDataPtr>(&a)) {
            auto* pb = std::get_if<DynamicDataPtr>(&b);
            if (!(*pa) && !(*pb)) return true;
            if (!(*pa) || !(*pb)) return false;
            return (*pa)->equals(*pb);
        }
        return a == b;
    }

    void initialize_defaults() {
        if (!type_) return;
        const TypeKind k = type_->get_kind();
        if (k == TK_STRUCTURE) {
            for (const auto& m : type_->get_all_members_flattened()) {
                if (!m->descriptor().is_optional) {
                    values_[m->get_id()] = make_default_value(m->descriptor().type);
                }
            }
        } else if (k == TK_UNION) {
            auto disc_def = make_default_value(type_->descriptor().discriminator_type);
            set_union_discriminator(disc_def);
        } else if (k == TK_ARRAY) {
            size_t total = 1;
            for (uint32_t d : type_->descriptor().bound) total *= d;
            elements_.reserve(total);
            for (size_t i = 0; i < total; ++i) {
                elements_.push_back(make_default_value(type_->descriptor().element_type));
            }
        }
    }

    DynamicTypePtr type_;
    std::unordered_map<MemberId, ValueVariant> values_;
    std::vector<ValueVariant> elements_;
    std::vector<MapEntry> map_entries_;
    std::unordered_set<const DynamicData*> loaned_;
    MemberId active_union_member_id_ = MEMBER_ID_INVALID;
};

// -----------------------------------------------------------------------------
// DynamicDataFactory (Clause 7.5.2.10) - Singleton
// -----------------------------------------------------------------------------
class DynamicDataFactory {
public:
    static DynamicDataFactory& get_instance() {
        static DynamicDataFactory instance;
        return instance;
    }

    DynamicDataPtr create_data(const DynamicTypePtr& type) {
        if (!type) return nullptr;
        return std::make_shared<DynamicData>(type);
    }

    ReturnCode_t delete_data(DynamicDataPtr& data) {
        data.reset();
        return ReturnCode_t::RETCODE_OK;
    }

private:
    DynamicDataFactory() = default;
};

} // namespace smartdds::xtypes
