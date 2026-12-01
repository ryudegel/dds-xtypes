#pragma once

#include "Descriptors.hpp"
#include <algorithm>
#include <mutex>
#include <set>
#include <unordered_map>
#include <unordered_set>

namespace smartdds::xtypes {

// -----------------------------------------------------------------------------
// DynamicTypeMember (Clause 7.5.2.6)
// -----------------------------------------------------------------------------
class DynamicTypeMember {
public:
    explicit DynamicTypeMember(const MemberDescriptor& desc) : descriptor_(desc) {}

    ReturnCode_t get_descriptor(MemberDescriptor& descriptor) const {
        return descriptor.copy_from(descriptor_);
    }

    const MemberDescriptor& descriptor() const { return descriptor_; }

    uint32_t get_annotation_count() const {
        return static_cast<uint32_t>(annotations_.size());
    }

    ReturnCode_t get_annotation(AnnotationDescriptor& descriptor, uint32_t idx) const {
        if (idx >= annotations_.size()) return ReturnCode_t::RETCODE_BAD_PARAMETER;
        return descriptor.copy_from(annotations_[idx]);
    }

    uint32_t get_verbatim_text_count() const {
        return static_cast<uint32_t>(verbatims_.size());
    }

    ReturnCode_t get_verbatim_text(VerbatimTextDescriptor& descriptor, uint32_t idx) const {
        if (idx >= verbatims_.size()) return ReturnCode_t::RETCODE_BAD_PARAMETER;
        return descriptor.copy_from(verbatims_[idx]);
    }

    ReturnCode_t apply_annotation(const AnnotationDescriptor& desc) {
        if (!desc.is_consistent()) return ReturnCode_t::RETCODE_BAD_PARAMETER;
        annotations_.push_back(desc);
        return ReturnCode_t::RETCODE_OK;
    }

    bool equals(const DynamicTypeMemberPtr& other) const {
        if (!other) return false;
        if (!descriptor_.equals(other->descriptor_)) return false;
        if (annotations_.size() != other->annotations_.size()) return false;
        for (size_t i = 0; i < annotations_.size(); ++i) {
            if (!annotations_[i].equals(other->annotations_[i])) return false;
        }
        return true;
    }

    MemberId get_id() const { return descriptor_.id; }
    ObjectName get_name() const { return descriptor_.name; }

private:
    friend class DynamicTypeBuilder;
    friend class DynamicType;
    MemberDescriptor descriptor_;
    std::vector<AnnotationDescriptor> annotations_;
    std::vector<VerbatimTextDescriptor> verbatims_;
};

// -----------------------------------------------------------------------------
// DynamicType (Clause 7.5.2.8)
// -----------------------------------------------------------------------------
class DynamicType : public std::enable_shared_from_this<DynamicType> {
public:
    DynamicType(const TypeDescriptor& desc,
                std::vector<DynamicTypeMemberPtr> members = {},
                std::vector<AnnotationDescriptor> annotations = {},
                std::vector<VerbatimTextDescriptor> verbatims = {})
        : descriptor_(desc),
          members_ordered_(std::move(members)),
          annotations_(std::move(annotations)),
          verbatims_(std::move(verbatims)) {
        for (const auto& m : members_ordered_) {
            members_by_id_[m->get_id()] = m;
            members_by_name_[m->get_name()] = m;
        }
    }

    ReturnCode_t get_descriptor(TypeDescriptor& descriptor) const {
        return descriptor.copy_from(descriptor_);
    }

    const TypeDescriptor& descriptor() const { return descriptor_; }
    ObjectName get_name() const { return descriptor_.name; }
    TypeKind get_kind() const { return descriptor_.kind; }

    DynamicTypePtr resolve_alias() const {
        auto current = std::const_pointer_cast<DynamicType>(shared_from_this());
        while (current && current->get_kind() == TK_ALIAS && current->descriptor_.base_type) {
            current = current->descriptor_.base_type;
        }
        return current;
    }

    ReturnCode_t get_member_by_name(DynamicTypeMemberPtr& member, const ObjectName& name) const {
        if (descriptor_.kind == TK_ALIAS && descriptor_.base_type) {
            return descriptor_.base_type->get_member_by_name(member, name);
        }
        auto it = members_by_name_.find(name);
        if (it == members_by_name_.end()) {
            if (descriptor_.kind == TK_STRUCTURE && descriptor_.base_type) {
                return descriptor_.base_type->get_member_by_name(member, name);
            }
            return ReturnCode_t::RETCODE_BAD_PARAMETER;
        }
        member = it->second;
        return ReturnCode_t::RETCODE_OK;
    }

    ReturnCode_t get_member(DynamicTypeMemberPtr& member, MemberId id) const {
        if (descriptor_.kind == TK_ALIAS && descriptor_.base_type) {
            return descriptor_.base_type->get_member(member, id);
        }
        auto it = members_by_id_.find(id);
        if (it == members_by_id_.end()) {
            if (descriptor_.kind == TK_STRUCTURE && descriptor_.base_type) {
                return descriptor_.base_type->get_member(member, id);
            }
            return ReturnCode_t::RETCODE_BAD_PARAMETER;
        }
        member = it->second;
        return ReturnCode_t::RETCODE_OK;
    }

    ReturnCode_t get_member_by_index(DynamicTypeMemberPtr& member, uint32_t index) const {
        if (descriptor_.kind == TK_ALIAS && descriptor_.base_type) {
            return descriptor_.base_type->get_member_by_index(member, index);
        }
        if (index >= members_ordered_.size()) return ReturnCode_t::RETCODE_BAD_PARAMETER;
        member = members_ordered_[index];
        return ReturnCode_t::RETCODE_OK;
    }

    uint32_t get_member_count() const {
        if (descriptor_.kind == TK_ALIAS && descriptor_.base_type) {
            return descriptor_.base_type->get_member_count();
        }
        return static_cast<uint32_t>(members_ordered_.size());
    }

    std::vector<DynamicTypeMemberPtr> get_all_members_flattened() const {
        std::vector<DynamicTypeMemberPtr> all;
        if (descriptor_.kind == TK_STRUCTURE && descriptor_.base_type) {
            all = descriptor_.base_type->get_all_members_flattened();
        }
        all.insert(all.end(), members_ordered_.begin(), members_ordered_.end());
        return all;
    }

    uint32_t get_annotation_count() const {
        return static_cast<uint32_t>(annotations_.size());
    }

    ReturnCode_t get_annotation(AnnotationDescriptor& desc, uint32_t idx) const {
        if (idx >= annotations_.size()) return ReturnCode_t::RETCODE_BAD_PARAMETER;
        return desc.copy_from(annotations_[idx]);
    }

    // Binds a forward-referenced member type for recursive/mutually-dependent schemas (Clause 7.3.4.8)
    ReturnCode_t bind_recursive_member_type(MemberId id, const DynamicTypePtr& target_type) {
        auto it = members_by_id_.find(id);
        if (it == members_by_id_.end() || !target_type) return ReturnCode_t::RETCODE_BAD_PARAMETER;
        it->second->descriptor_.type = target_type;
        return ReturnCode_t::RETCODE_OK;
    }

    // Breaks shared_ptr cycles on teardown for recursive types
    void break_cycles() {
        for (auto& m : members_ordered_) {
            m->descriptor_.type.reset();
        }
        descriptor_.base_type.reset();
        descriptor_.element_type.reset();
        descriptor_.key_element_type.reset();
        descriptor_.discriminator_type.reset();
    }

    using VisitedPairSet = std::set<std::pair<const DynamicType*, const DynamicType*>>;

    bool equals(const DynamicTypePtr& other) const {
        VisitedPairSet visited;
        return equals_impl(other, visited);
    }

    bool equals_impl(const DynamicTypePtr& other, VisitedPairSet& visited) const {
        if (!other) return false;
        if (this == other.get()) return true;
        const auto key = std::make_pair(this, other.get());
        if (visited.count(key) > 0) return true; // Coinductive cycle guard
        visited.insert(key);

        auto ptr_eq = [&](const DynamicTypePtr& a, const DynamicTypePtr& b) {
            return (!a && !b) || (a && b && a->equals_impl(b, visited));
        };
        const auto& d1 = descriptor_;
        const auto& d2 = other->descriptor_;
        if (d1.kind != d2.kind ||
            d1.name != d2.name ||
            d1.extensibility_kind != d2.extensibility_kind ||
            d1.is_nested != d2.is_nested ||
            d1.is_discriminator_key != d2.is_discriminator_key ||
            d1.bound != d2.bound ||
            !ptr_eq(d1.base_type, d2.base_type) ||
            !ptr_eq(d1.discriminator_type, d2.discriminator_type) ||
            !ptr_eq(d1.element_type, d2.element_type) ||
            !ptr_eq(d1.key_element_type, d2.key_element_type)) {
            return false;
        }
        if (members_ordered_.size() != other->members_ordered_.size()) return false;
        for (size_t i = 0; i < members_ordered_.size(); ++i) {
            const auto& m1 = members_ordered_[i]->descriptor();
            const auto& m2 = other->members_ordered_[i]->descriptor();
            if (m1.name != m2.name || m1.id != m2.id ||
                m1.default_value != m2.default_value || m1.index != m2.index ||
                m1.label != m2.label || m1.try_construct_kind != m2.try_construct_kind ||
                m1.is_key != m2.is_key || m1.is_optional != m2.is_optional ||
                m1.is_must_understand != m2.is_must_understand ||
                m1.is_shared != m2.is_shared ||
                m1.is_default_label != m2.is_default_label ||
                !ptr_eq(m1.type, m2.type)) {
                return false;
            }
        }
        return true;
    }

private:
    TypeDescriptor descriptor_;
    std::vector<DynamicTypeMemberPtr> members_ordered_;
    std::unordered_map<MemberId, DynamicTypeMemberPtr> members_by_id_;
    std::unordered_map<ObjectName, DynamicTypeMemberPtr> members_by_name_;
    std::vector<AnnotationDescriptor> annotations_;
    std::vector<VerbatimTextDescriptor> verbatims_;
};

// -----------------------------------------------------------------------------
// Descriptor Inline Implementations
// -----------------------------------------------------------------------------
inline bool AnnotationDescriptor::equals(const AnnotationDescriptor& other) const {
    bool type_eq = (!type && !other.type) || (type && other.type && type->equals(other.type));
    return type_eq && parameters == other.parameters;
}

inline bool AnnotationDescriptor::is_consistent() const {
    return type && type->get_kind() == TK_ANNOTATION;
}

inline bool TypeDescriptor::equals(const TypeDescriptor& other) const {
    auto ptr_eq = [](const DynamicTypePtr& a, const DynamicTypePtr& b) {
        return (!a && !b) || (a && b && a->equals(b));
    };
    return kind == other.kind &&
           name == other.name &&
           extensibility_kind == other.extensibility_kind &&
           is_nested == other.is_nested &&
           is_discriminator_key == other.is_discriminator_key &&
           bound == other.bound &&
           ptr_eq(base_type, other.base_type) &&
           ptr_eq(discriminator_type, other.discriminator_type) &&
           ptr_eq(element_type, other.element_type) &&
           ptr_eq(key_element_type, other.key_element_type);
}

inline bool TypeDescriptor::is_consistent() const {
    if (kind == TK_NONE) return false;
    if (name.size() > OBJECT_NAME_MAX_LENGTH) return false;

    if (is_primitive_kind(kind)) {
        return !base_type && !element_type && !key_element_type && !discriminator_type;
    }
    switch (kind) {
        case TK_STRING8:
        case TK_STRING16:
            return bound.size() <= 1;
        case TK_ALIAS:
            return !name.empty() && base_type != nullptr;
        case TK_ENUM:
            return !name.empty() &&
                   extensibility_kind != ExtensibilityKind::MUTABLE &&
                   (bound.empty() || (bound.size() == 1 && bound[0] >= 1 && bound[0] <= 32));
        case TK_BITMASK:
            return !name.empty() &&
                   extensibility_kind != ExtensibilityKind::MUTABLE &&
                   (bound.empty() || (bound.size() == 1 && bound[0] >= 1 && bound[0] <= 64));
        case TK_STRUCTURE:
            if (name.empty()) return false;
            if (base_type) {
                if (base_type->get_kind() != TK_STRUCTURE) return false;
                if (base_type->descriptor().extensibility_kind != extensibility_kind) return false;
            }
            return true;
        case TK_UNION:
            if (name.empty() || !discriminator_type) return false;
            {
                TypeKind dk = discriminator_type->resolve_alias()->get_kind();
                return (dk == TK_BOOLEAN || dk == TK_BYTE ||
                        dk == TK_CHAR8 || dk == TK_CHAR16 ||
                        dk == TK_INT8 || dk == TK_UINT8 ||
                        dk == TK_INT16 || dk == TK_UINT16 ||
                        dk == TK_INT32 || dk == TK_UINT32 ||
                        dk == TK_INT64 || dk == TK_UINT64 ||
                        dk == TK_ENUM);
            }
        case TK_SEQUENCE:
            return element_type != nullptr && bound.size() <= 1;
        case TK_ARRAY:
            if (!element_type || bound.empty()) return false;
            return std::all_of(bound.begin(), bound.end(), [](uint32_t b) { return b > 0; });
        case TK_MAP:
            return key_element_type != nullptr && element_type != nullptr && bound.size() <= 1;
        case TK_ANNOTATION:
            return !name.empty();
        case TK_BITSET:
            return !name.empty();
        default:
            return false;
    }
}

inline bool MemberDescriptor::equals(const MemberDescriptor& other) const {
    bool type_eq = (!type && !other.type) || (type && other.type && type->equals(other.type));
    return name == other.name &&
           id == other.id &&
           type_eq &&
           default_value == other.default_value &&
           index == other.index &&
           label == other.label &&
           try_construct_kind == other.try_construct_kind &&
           is_key == other.is_key &&
           is_optional == other.is_optional &&
           is_must_understand == other.is_must_understand &&
           is_shared == other.is_shared &&
           is_default_label == other.is_default_label;
}

inline bool MemberDescriptor::is_consistent() const {
    if (name.empty() || name.size() > OBJECT_NAME_MAX_LENGTH) return false;
    if (!type) return false;
    if (is_optional && (is_key || !default_value.empty())) return false;
    if (is_key && type->resolve_alias()->get_kind() == TK_MAP) return false; // Clause 7.2.2.4.4.4.8
    return true;
}

// -----------------------------------------------------------------------------
// DynamicTypeBuilder (Clause 7.5.2.9)
// -----------------------------------------------------------------------------
class DynamicTypeBuilder {
public:
    explicit DynamicTypeBuilder(const TypeDescriptor& desc) : descriptor_(desc) {
        if (descriptor_.kind == TK_STRUCTURE && descriptor_.base_type) {
            auto ancestor_members = descriptor_.base_type->get_all_members_flattened();
            for (const auto& m : ancestor_members) {
                inherited_ids_.insert(m->get_id());
                inherited_names_.insert(m->get_name());
                next_auto_id_ = std::max(next_auto_id_, m->get_id() + 1);
            }
        }
    }

    ReturnCode_t get_descriptor(TypeDescriptor& desc) const {
        return desc.copy_from(descriptor_);
    }

    ObjectName get_name() const { return descriptor_.name; }
    TypeKind get_kind() const { return descriptor_.kind; }

    ReturnCode_t add_member(const MemberDescriptor& input_desc) {
        if (descriptor_.kind != TK_STRUCTURE &&
            descriptor_.kind != TK_UNION &&
            descriptor_.kind != TK_ENUM &&
            descriptor_.kind != TK_BITMASK &&
            descriptor_.kind != TK_ANNOTATION &&
            descriptor_.kind != TK_BITSET) {
            return ReturnCode_t::RETCODE_PRECONDITION_NOT_MET;
        }

        MemberDescriptor desc;
        desc.copy_from(input_desc);
        if (!desc.is_consistent()) {
            return ReturnCode_t::RETCODE_BAD_PARAMETER;
        }

        if (descriptor_.kind == TK_STRUCTURE && descriptor_.base_type && desc.is_key) {
            return ReturnCode_t::RETCODE_BAD_PARAMETER;
        }

        if (descriptor_.kind != TK_UNION && (!desc.label.empty() || desc.is_default_label)) {
            return ReturnCode_t::RETCODE_BAD_PARAMETER;
        }

        if (descriptor_.kind == TK_BITMASK) {
            uint32_t max_bits = descriptor_.bound.empty() ? 32 : descriptor_.bound[0];
            if (desc.type->get_kind() != TK_BOOLEAN) {
                return ReturnCode_t::RETCODE_BAD_PARAMETER;
            }
            if (desc.id != MEMBER_ID_INVALID && desc.id >= max_bits) {
                return ReturnCode_t::RETCODE_BAD_PARAMETER;
            }
        }

        if (desc.id == MEMBER_ID_INVALID) {
            if (descriptor_.kind == TK_UNION && next_auto_id_ == DISCRIMINATOR_MEMBER_ID) {
                next_auto_id_ = 1;
            }
            desc.id = next_auto_id_++;
        } else {
            next_auto_id_ = std::max(next_auto_id_, desc.id + 1);
        }

        if (members_by_id_.count(desc.id) || inherited_ids_.count(desc.id) ||
            members_by_name_.count(desc.name) || inherited_names_.count(desc.name)) {
            return ReturnCode_t::RETCODE_BAD_PARAMETER;
        }

        if (!desc.has_explicit_name_hash) {
            desc.name_hash = Md5Hasher::compute_name_hash(desc.name);
        }
        desc.index = static_cast<uint32_t>(members_ordered_.size());
        auto member = std::make_shared<DynamicTypeMember>(desc);
        members_ordered_.push_back(member);
        members_by_id_[desc.id] = member;
        members_by_name_[desc.name] = member;
        return ReturnCode_t::RETCODE_OK;
    }

    ReturnCode_t apply_annotation(const AnnotationDescriptor& desc) {
        if (!desc.is_consistent()) return ReturnCode_t::RETCODE_BAD_PARAMETER;
        annotations_.push_back(desc);
        return ReturnCode_t::RETCODE_OK;
    }

    ReturnCode_t apply_annotation_to_member(MemberId id, const AnnotationDescriptor& desc) {
        auto it = members_by_id_.find(id);
        if (it == members_by_id_.end()) return ReturnCode_t::RETCODE_BAD_PARAMETER;
        return it->second->apply_annotation(desc);
    }

    DynamicTypePtr build() const {
        if (!descriptor_.is_consistent()) return nullptr;
        return std::make_shared<DynamicType>(
            descriptor_, members_ordered_, annotations_, verbatims_);
    }

    uint32_t get_member_count() const {
        return static_cast<uint32_t>(members_ordered_.size());
    }

    ReturnCode_t get_member(DynamicTypeMemberPtr& member, MemberId id) const {
        auto it = members_by_id_.find(id);
        if (it == members_by_id_.end()) return ReturnCode_t::RETCODE_BAD_PARAMETER;
        member = it->second;
        return ReturnCode_t::RETCODE_OK;
    }

private:
    TypeDescriptor descriptor_;
    std::vector<DynamicTypeMemberPtr> members_ordered_;
    std::unordered_map<MemberId, DynamicTypeMemberPtr> members_by_id_;
    std::unordered_map<ObjectName, DynamicTypeMemberPtr> members_by_name_;
    std::unordered_set<MemberId> inherited_ids_;
    std::unordered_set<ObjectName> inherited_names_;
    std::vector<AnnotationDescriptor> annotations_;
    std::vector<VerbatimTextDescriptor> verbatims_;
    MemberId next_auto_id_ = 0;
};

// -----------------------------------------------------------------------------
// DynamicTypeBuilderFactory (Clause 7.5.2.2) - Singleton
// -----------------------------------------------------------------------------
class DynamicTypeBuilderFactory {
public:
    static DynamicTypeBuilderFactory& get_instance() {
        static DynamicTypeBuilderFactory instance;
        return instance;
    }

    DynamicTypePtr get_primitive_type(TypeKind kind) {
        if (!is_primitive_kind(kind)) return nullptr;
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = primitive_cache_.find(kind);
        if (it != primitive_cache_.end()) return it->second;

        TypeDescriptor desc;
        desc.kind = kind;
        desc.name = primitive_name(kind);
        desc.extensibility_kind = ExtensibilityKind::FINAL;
        auto type = std::make_shared<DynamicType>(desc);
        primitive_cache_[kind] = type;
        return type;
    }

    DynamicTypeBuilderPtr create_type(const TypeDescriptor& descriptor) {
        if (!descriptor.is_consistent()) return nullptr;
        return std::make_shared<DynamicTypeBuilder>(descriptor);
    }

    DynamicTypeBuilderPtr create_type_copy(const DynamicTypePtr& type) {
        if (!type) return nullptr;
        TypeDescriptor desc;
        type->get_descriptor(desc);
        auto builder = std::make_shared<DynamicTypeBuilder>(desc);
        for (uint32_t i = 0; i < type->get_member_count(); ++i) {
            DynamicTypeMemberPtr member;
            type->get_member_by_index(member, i);
            MemberDescriptor mdesc;
            member->get_descriptor(mdesc);
            builder->add_member(mdesc);
        }
        return builder;
    }

    DynamicTypeBuilderPtr create_string_type(uint32_t bound = BOUND_UNLIMITED) {
        TypeDescriptor desc;
        desc.kind = TK_STRING8;
        desc.name = "string";
        desc.bound = {bound};
        return create_type(desc);
    }

    DynamicTypeBuilderPtr create_wstring_type(uint32_t bound = BOUND_UNLIMITED) {
        TypeDescriptor desc;
        desc.kind = TK_STRING16;
        desc.name = "wstring";
        desc.bound = {bound};
        return create_type(desc);
    }

    DynamicTypeBuilderPtr create_sequence_type(const DynamicTypePtr& element_type,
                                               uint32_t bound = BOUND_UNLIMITED) {
        if (!element_type) return nullptr;
        TypeDescriptor desc;
        desc.kind = TK_SEQUENCE;
        desc.name = "sequence<" + element_type->get_name() + ">";
        desc.element_type = element_type;
        desc.bound = {bound};
        return create_type(desc);
    }

    DynamicTypeBuilderPtr create_array_type(const DynamicTypePtr& element_type,
                                            const BoundSeq& bounds) {
        if (!element_type || bounds.empty()) return nullptr;
        TypeDescriptor desc;
        desc.kind = TK_ARRAY;
        desc.name = "array<" + element_type->get_name() + ">";
        desc.element_type = element_type;
        desc.bound = bounds;
        return create_type(desc);
    }

    DynamicTypeBuilderPtr create_map_type(const DynamicTypePtr& key_type,
                                          const DynamicTypePtr& element_type,
                                          uint32_t bound = BOUND_UNLIMITED) {
        if (!key_type || !element_type) return nullptr;
        TypeDescriptor desc;
        desc.kind = TK_MAP;
        desc.name = "map<" + key_type->get_name() + "," + element_type->get_name() + ">";
        desc.key_element_type = key_type;
        desc.element_type = element_type;
        desc.bound = {bound};
        return create_type(desc);
    }

    DynamicTypeBuilderPtr create_bitmask_type(uint32_t bound) {
        if (bound < 1 || bound > 64) return nullptr;
        TypeDescriptor desc;
        desc.kind = TK_BITMASK;
        desc.name = "bitmask";
        desc.bound = {bound};
        return create_type(desc);
    }

    ReturnCode_t delete_type(DynamicTypePtr& type) {
        type.reset();
        return ReturnCode_t::RETCODE_OK;
    }

private:
    DynamicTypeBuilderFactory() = default;

    static ObjectName primitive_name(TypeKind kind) {
        switch (kind) {
            case TK_BOOLEAN:  return "Boolean";
            case TK_BYTE:     return "Byte";
            case TK_INT8:     return "Int8";
            case TK_UINT8:    return "UInt8";
            case TK_INT16:    return "Int16";
            case TK_UINT16:   return "UInt16";
            case TK_INT32:    return "Int32";
            case TK_UINT32:   return "UInt32";
            case TK_INT64:    return "Int64";
            case TK_UINT64:   return "UInt64";
            case TK_FLOAT32:  return "Float32";
            case TK_FLOAT64:  return "Float64";
            case TK_FLOAT128: return "Float128";
            case TK_CHAR8:    return "Char8";
            case TK_CHAR16:   return "Char16";
            default:          return "";
        }
    }

    std::mutex mutex_;
    std::unordered_map<TypeKind, DynamicTypePtr> primitive_cache_;
};

} // namespace smartdds::xtypes
