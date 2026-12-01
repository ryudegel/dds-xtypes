#pragma once

#include "XTypesCommon.hpp"
#include "Md5Hash.hpp"
#include <algorithm>

namespace smartdds::xtypes {

// -----------------------------------------------------------------------------
// AnnotationDescriptor (Clause 7.5.2.3)
// -----------------------------------------------------------------------------
class AnnotationDescriptor {
public:
    DynamicTypePtr type;
    Parameters parameters;

    ReturnCode_t get_value(ObjectName& value, const ObjectName& key) const {
        auto it = parameters.find(key);
        if (it == parameters.end()) return ReturnCode_t::RETCODE_BAD_PARAMETER;
        value = it->second;
        return ReturnCode_t::RETCODE_OK;
    }

    ReturnCode_t get_all_value(Parameters& value) const {
        value = parameters;
        return ReturnCode_t::RETCODE_OK;
    }

    ReturnCode_t set_value(const ObjectName& key, const ObjectName& value) {
        if (key.empty() || key.size() > OBJECT_NAME_MAX_LENGTH) {
            return ReturnCode_t::RETCODE_BAD_PARAMETER;
        }
        parameters[key] = value;
        return ReturnCode_t::RETCODE_OK;
    }

    ReturnCode_t copy_from(const AnnotationDescriptor& other) {
        type = other.type;
        parameters = other.parameters;
        return ReturnCode_t::RETCODE_OK;
    }

    bool equals(const AnnotationDescriptor& other) const;
    bool is_consistent() const;
};

// -----------------------------------------------------------------------------
// VerbatimTextDescriptor (Annex C)
// -----------------------------------------------------------------------------
class VerbatimTextDescriptor {
public:
    std::string language;
    std::string placement;
    std::string text;

    ReturnCode_t copy_from(const VerbatimTextDescriptor& other) {
        language = other.language;
        placement = other.placement;
        text = other.text;
        return ReturnCode_t::RETCODE_OK;
    }

    bool equals(const VerbatimTextDescriptor& other) const {
        return language == other.language &&
               placement == other.placement &&
               text == other.text;
    }

    bool is_consistent() const {
        return !placement.empty();
    }
};

// -----------------------------------------------------------------------------
// TypeDescriptor (Clause 7.5.2.4)
// -----------------------------------------------------------------------------
class TypeDescriptor {
public:
    TypeKind kind = TK_NONE;
    ObjectName name;
    DynamicTypePtr base_type;
    DynamicTypePtr discriminator_type;
    BoundSeq bound;
    DynamicTypePtr element_type;
    DynamicTypePtr key_element_type;
    ExtensibilityKind extensibility_kind = ExtensibilityKind::APPENDABLE;
    bool is_nested = false;
    bool is_discriminator_key = false;
    uint16_t element_flags = 0; // CollectionElementFlag (TRY_CONSTRUCT1/2, IS_EXTERNAL)
    uint16_t key_flags = 0;     // Map key CollectionElementFlag

    ReturnCode_t copy_from(const TypeDescriptor& other) {
        kind = other.kind;
        name = other.name;
        base_type = other.base_type;
        discriminator_type = other.discriminator_type;
        bound = other.bound;
        element_type = other.element_type;
        key_element_type = other.key_element_type;
        extensibility_kind = other.extensibility_kind;
        is_nested = other.is_nested;
        is_discriminator_key = other.is_discriminator_key;
        element_flags = other.element_flags;
        key_flags = other.key_flags;
        return ReturnCode_t::RETCODE_OK;
    }

    bool equals(const TypeDescriptor& other) const;
    bool is_consistent() const;
};

// -----------------------------------------------------------------------------
// MemberDescriptor (Clause 7.5.2.7)
// -----------------------------------------------------------------------------
class MemberDescriptor {
public:
    ObjectName name;
    MemberId id = MEMBER_ID_INVALID;
    DynamicTypePtr type;
    std::string default_value;
    uint32_t index = 0;
    UnionCaseLabelSeq label;
    TryConstructKind try_construct_kind = TryConstructKind::DISCARD;
    bool is_key = false;
    bool is_optional = false;
    bool is_must_understand = false;
    bool is_shared = false;       // @external
    bool is_default_label = false;
    bool has_explicit_name_hash = false;
    NameHash name_hash{};
    uint8_t bitfield_bits = 0;  // For TK_BITSET bitfield width (1..64)

    ReturnCode_t copy_from(const MemberDescriptor& other) {
        name = other.name;
        id = other.id;
        type = other.type;
        default_value = other.default_value;
        index = other.index;
        label = other.label;
        try_construct_kind = other.try_construct_kind;
        is_key = other.is_key;
        is_optional = other.is_optional;
        is_must_understand = other.is_must_understand;
        is_shared = other.is_shared;
        is_default_label = other.is_default_label;
        has_explicit_name_hash = other.has_explicit_name_hash;
        name_hash = other.name_hash;
        bitfield_bits = other.bitfield_bits;
        return ReturnCode_t::RETCODE_OK;
    }

    bool equals(const MemberDescriptor& other) const;
    bool is_consistent() const;
};

} // namespace smartdds::xtypes
