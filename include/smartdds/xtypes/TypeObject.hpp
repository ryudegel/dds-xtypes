#pragma once

#include "Md5Hash.hpp"
#include "Xcdr2Serializer.hpp"
#include <algorithm>
#include <iomanip>
#include <memory>
#include <set>
#include <sstream>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace smartdds::xtypes {

// -----------------------------------------------------------------------------
// Annex B: Plain Collection, StronglyConnectedComponentId & TypeIdentifier
// -----------------------------------------------------------------------------
struct PlainCollectionHeader {
    EquivalenceKind equiv_kind = EK_BOTH;
    uint16_t element_flags = 0;

    bool operator==(const PlainCollectionHeader& rhs) const {
        return equiv_kind == rhs.equiv_kind && element_flags == rhs.element_flags;
    }
};

struct TypeObjectHashId {
    EquivalenceKind discriminator = EK_MINIMAL;
    EquivalenceHash hash{};

    bool operator==(const TypeObjectHashId& rhs) const {
        return discriminator == rhs.discriminator && hash == rhs.hash;
    }
    bool operator!=(const TypeObjectHashId& rhs) const { return !(*this == rhs); }
};

// Annex B: @extensibility(APPENDABLE) @nested
struct StronglyConnectedComponentId {
    TypeObjectHashId sc_component_id{};
    int32_t scc_length = 0;
    int32_t scc_index = 0; // 1..scc_length for individual type, 0 for whole SCC (SCCIdentifier)

    bool operator==(const StronglyConnectedComponentId& rhs) const {
        return sc_component_id == rhs.sc_component_id &&
               scc_length == rhs.scc_length &&
               scc_index == rhs.scc_index;
    }
};

struct TypeIdentifier {
    uint8_t discriminator = TK_NONE;
    uint32_t bound = 0;
    std::vector<uint32_t> array_bounds;
    PlainCollectionHeader collection_header{};
    uint16_t map_key_flags = 0;
    std::shared_ptr<TypeIdentifier> element_id;
    std::shared_ptr<TypeIdentifier> key_id;
    EquivalenceHash equivalence_hash{};
    StronglyConnectedComponentId sc_component_id{};
    bool is_extended = false; // default: ExtendedTypeDefn (@mutable)

    bool is_direct_hash() const {
        return discriminator == EK_MINIMAL || discriminator == EK_COMPLETE;
    }

    bool is_scc() const {
        return discriminator == TI_STRONGLY_CONNECTED_COMPONENT;
    }

    bool is_hash_based() const {
        return is_direct_hash() || is_scc();
    }

    bool is_fully_descriptive() const {
        if (is_primitive_kind(discriminator) || discriminator == TK_NONE) return true;
        if (discriminator >= TI_STRING8_SMALL && discriminator <= TI_STRING16_LARGE) return true;
        if (discriminator >= TI_PLAIN_SEQUENCE_SMALL && discriminator <= TI_PLAIN_MAP_LARGE) {
            return collection_header.equiv_kind == EK_BOTH;
        }
        return false;
    }

    EquivalenceKind hash_equivalence_kind() const {
        if (is_direct_hash()) return discriminator;
        if (is_scc()) return sc_component_id.sc_component_id.discriminator;
        return EK_BOTH;
    }

    // Clause 7.3.4.9.3: Whole-SCC identifier has scc_index = 0
    TypeIdentifier as_whole_scc_identifier() const {
        TypeIdentifier copy = *this;
        if (copy.is_scc()) {
            copy.sc_component_id.scc_index = 0;
        }
        return copy;
    }

    bool operator==(const TypeIdentifier& rhs) const {
        auto ptr_eq = [](const std::shared_ptr<TypeIdentifier>& a,
                         const std::shared_ptr<TypeIdentifier>& b) {
            if (!a && !b) return true;
            if (!a || !b) return false;
            return *a == *b;
        };
        return discriminator == rhs.discriminator &&
               bound == rhs.bound &&
               array_bounds == rhs.array_bounds &&
               collection_header == rhs.collection_header &&
               map_key_flags == rhs.map_key_flags &&
               equivalence_hash == rhs.equivalence_hash &&
               sc_component_id == rhs.sc_component_id &&
               is_extended == rhs.is_extended &&
               ptr_eq(element_id, rhs.element_id) &&
               ptr_eq(key_id, rhs.key_id);
    }

    bool operator!=(const TypeIdentifier& rhs) const { return !(*this == rhs); }
};

// -----------------------------------------------------------------------------
// Annex B: AnnotationParameterValue (used in AnnotationType)
// -----------------------------------------------------------------------------
struct AnnotationParameterValue {
    TypeKind kind = TK_NONE;
    bool bool_val = false;
    uint8_t u8_val = 0;
    int8_t i8_val = 0;
    int16_t i16_val = 0;
    uint16_t u16_val = 0;
    int32_t i32_val = 0;
    uint32_t u32_val = 0;
    int64_t i64_val = 0;
    uint64_t u64_val = 0;
    float f32_val = 0.0f;
    double f64_val = 0.0;
    char char8_val = '\0';
    char16_t char16_val = u'\0';
    std::string str8_val;
    std::u16string str16_val;
};

// Annex B: @extensibility(APPENDABLE) @nested
struct AppliedAnnotationParameter {
    NameHash paramname_hash{};
    AnnotationParameterValue value;
};

// Annex B: @extensibility(APPENDABLE) @nested
struct AppliedAnnotation {
    TypeIdentifier annotation_typeid;
    std::vector<AppliedAnnotationParameter> param_seq; // @optional when empty
};

using AppliedAnnotationSeq = std::vector<AppliedAnnotation>;

// -----------------------------------------------------------------------------
// Annex B: Minimal TypeObject Structures (All 10 Types)
// -----------------------------------------------------------------------------
struct MinimalAliasType {
    uint16_t alias_flags = 0;
    uint16_t related_flags = 0;
    TypeIdentifier related_type;
};

struct MinimalAnnotationParameter {
    TypeIdentifier member_type_id;
    uint16_t member_flags = 0;
    NameHash name_hash{};
    AnnotationParameterValue default_value;
};

struct MinimalAnnotationType {
    uint16_t annotation_flag = 0;
    std::vector<MinimalAnnotationParameter> members;
};

struct MinimalStructMember {
    MemberId member_id = 0;
    uint16_t member_flags = 0;
    TypeIdentifier member_type_id;
    NameHash name_hash{};
};

struct MinimalStructType {
    uint16_t struct_flags = 0;
    TypeIdentifier base_type;
    std::vector<MinimalStructMember> members;
};

struct MinimalUnionMember {
    MemberId member_id = 0;
    uint16_t member_flags = 0;
    TypeIdentifier type_id;
    std::vector<int32_t> labels;
    NameHash name_hash{};
};

struct MinimalUnionType {
    uint16_t union_flags = 0;
    uint16_t discriminator_flags = 0;
    TypeIdentifier discriminator_type_id;
    std::vector<MinimalUnionMember> members;
};

struct MinimalBitfield {
    uint16_t position = 0;
    uint16_t flags = 0;
    uint8_t bitcount = 1;
    TypeKind holder_type = TK_UINT32;
    NameHash name_hash{};
};

struct MinimalBitsetType {
    uint16_t bitset_flags = 0;
    std::vector<MinimalBitfield> fields;
};

struct MinimalSequenceType {
    uint16_t collection_flag = 0;
    uint32_t bound = 0;
    uint16_t element_flags = 0;
    TypeIdentifier element_type;
};

struct MinimalArrayType {
    uint16_t collection_flag = 0;
    std::vector<uint32_t> bound_seq;
    uint16_t element_flags = 0;
    TypeIdentifier element_type;
};

struct MinimalMapType {
    uint16_t collection_flag = 0;
    uint32_t bound = 0;
    uint16_t key_flags = 0;
    TypeIdentifier key_type;
    uint16_t element_flags = 0;
    TypeIdentifier element_type;
};

struct MinimalEnumeratedLiteral {
    int32_t value = 0;
    uint16_t flags = 0;
    NameHash name_hash{};
};

struct MinimalEnumeratedType {
    uint16_t enum_flags = 0;
    uint16_t bit_bound = 32;
    std::vector<MinimalEnumeratedLiteral> literals;
};

struct MinimalBitflag {
    uint16_t position = 0;
    uint16_t flags = 0;
    NameHash name_hash{};
};

struct MinimalBitmaskType {
    uint16_t bitmask_flags = 0;
    uint16_t bit_bound = 32;
    std::vector<MinimalBitflag> flags;
};

struct MinimalTypeObject {
    TypeKind kind = TK_NONE;
    MinimalAliasType alias_type;
    MinimalAnnotationType annotation_type;
    MinimalStructType struct_type;
    MinimalUnionType union_type;
    MinimalBitsetType bitset_type;
    MinimalSequenceType sequence_type;
    MinimalArrayType array_type;
    MinimalMapType map_type;
    MinimalEnumeratedType enumerated_type;
    MinimalBitmaskType bitmask_type;
    bool is_extended = false;
};

// -----------------------------------------------------------------------------
// Annex B: Complete TypeObject Structures (All 10 Types, Clause 7.3.4.3)
// -----------------------------------------------------------------------------
struct CompleteAliasType {
    uint16_t alias_flags = 0;
    ObjectName type_name;
    AppliedAnnotationSeq type_ann_custom;
    uint16_t related_flags = 0;
    TypeIdentifier related_type;
    AppliedAnnotationSeq body_ann_custom;
};

struct CompleteAnnotationParameter {
    TypeIdentifier member_type_id;
    uint16_t member_flags = 0;
    ObjectName name;
    AnnotationParameterValue default_value;
};

struct CompleteAnnotationType {
    uint16_t annotation_flag = 0;
    ObjectName annotation_name;
    std::vector<CompleteAnnotationParameter> members;
};

struct CompleteStructMember {
    MemberId member_id = 0;
    uint16_t member_flags = 0;
    TypeIdentifier member_type_id;
    ObjectName name;
    AppliedAnnotationSeq ann_custom;
};

struct CompleteStructType {
    uint16_t struct_flags = 0;
    TypeIdentifier base_type;
    ObjectName type_name;
    AppliedAnnotationSeq ann_custom;
    std::vector<CompleteStructMember> members;
};

struct CompleteUnionMember {
    MemberId member_id = 0;
    uint16_t member_flags = 0;
    TypeIdentifier type_id;
    std::vector<int32_t> labels;
    ObjectName name;
    AppliedAnnotationSeq ann_custom;
};

struct CompleteUnionType {
    uint16_t union_flags = 0;
    ObjectName type_name;
    AppliedAnnotationSeq ann_custom;
    uint16_t discriminator_flags = 0;
    TypeIdentifier discriminator_type_id;
    AppliedAnnotationSeq disc_ann_custom;
    std::vector<CompleteUnionMember> members;
};

struct CompleteBitfield {
    uint16_t position = 0;
    uint16_t flags = 0;
    uint8_t bitcount = 1;
    TypeKind holder_type = TK_UINT32;
    ObjectName name;
    AppliedAnnotationSeq ann_custom;
};

struct CompleteBitsetType {
    uint16_t bitset_flags = 0;
    ObjectName type_name;
    AppliedAnnotationSeq ann_custom;
    std::vector<CompleteBitfield> fields;
};

struct CompleteSequenceType {
    uint16_t collection_flag = 0;
    uint32_t bound = 0;
    ObjectName type_name; // optional CompleteTypeDetail
    AppliedAnnotationSeq type_ann_custom;
    uint16_t element_flags = 0;
    TypeIdentifier element_type;
    AppliedAnnotationSeq elem_ann_custom;
};

struct CompleteArrayType {
    uint16_t collection_flag = 0;
    std::vector<uint32_t> bound_seq;
    ObjectName type_name;
    AppliedAnnotationSeq type_ann_custom;
    uint16_t element_flags = 0;
    TypeIdentifier element_type;
    AppliedAnnotationSeq elem_ann_custom;
};

struct CompleteMapType {
    uint16_t collection_flag = 0;
    uint32_t bound = 0;
    ObjectName type_name;
    AppliedAnnotationSeq type_ann_custom;
    uint16_t key_flags = 0;
    TypeIdentifier key_type;
    AppliedAnnotationSeq key_ann_custom;
    uint16_t element_flags = 0;
    TypeIdentifier element_type;
    AppliedAnnotationSeq elem_ann_custom;
};

struct CompleteEnumeratedLiteral {
    int32_t value = 0;
    uint16_t flags = 0;
    ObjectName name;
    AppliedAnnotationSeq ann_custom;
};

struct CompleteEnumeratedType {
    uint16_t enum_flags = 0;
    uint16_t bit_bound = 32;
    ObjectName type_name;
    AppliedAnnotationSeq ann_custom;
    std::vector<CompleteEnumeratedLiteral> literals;
};

struct CompleteBitflag {
    uint16_t position = 0;
    uint16_t flags = 0;
    ObjectName name;
    AppliedAnnotationSeq ann_custom;
};

struct CompleteBitmaskType {
    uint16_t bitmask_flags = 0;
    uint16_t bit_bound = 32;
    ObjectName type_name;
    AppliedAnnotationSeq ann_custom;
    std::vector<CompleteBitflag> flags;
};

struct CompleteTypeObject {
    TypeKind kind = TK_NONE;
    CompleteAliasType alias_type;
    CompleteAnnotationType annotation_type;
    CompleteStructType struct_type;
    CompleteUnionType union_type;
    CompleteBitsetType bitset_type;
    CompleteSequenceType sequence_type;
    CompleteArrayType array_type;
    CompleteMapType map_type;
    CompleteEnumeratedType enumerated_type;
    CompleteBitmaskType bitmask_type;
    bool is_extended = false;
    bool has_unsupported_builtin_annotations = false;
};

// Annex B: @extensibility(APPENDABLE) @nested union TypeObject switch (octet)
struct TypeObject {
    EquivalenceKind kind = EK_MINIMAL;
    MinimalTypeObject minimal;
    CompleteTypeObject complete;
};

struct TypeIdentifierTypeObjectPair {
    TypeIdentifier type_identifier;
    TypeObject type_object;
};

struct TypeIdentifierPair {
    TypeIdentifier type_identifier1;
    TypeIdentifier type_identifier2;
};

struct TypeIdentifierWithSize {
    TypeIdentifier type_id;
    uint32_t typeobject_serialized_size = 0;
};

struct TypeIdentifierWithDependencies {
    TypeIdentifierWithSize typeid_with_size;
    int32_t dependent_typeid_count = 0;
    std::vector<TypeIdentifierWithSize> dependent_typeids;
};

struct TypeInformation {
    TypeIdentifierWithDependencies minimal;
    TypeIdentifierWithDependencies complete;
};

// -----------------------------------------------------------------------------
// Annex B XCDR2 Little Endian Codec + Clause 7.3.4.9 SCC Resolver
// -----------------------------------------------------------------------------
class TypeObjectCodec {
public:
    using IdentifierMap = std::unordered_map<const DynamicType*, TypeIdentifier>;

    struct ComputedTypeArtifacts {
        TypeIdentifier minimal_id;
        TypeObject minimal_obj;
        uint32_t minimal_size = 0;

        TypeIdentifier complete_id;
        TypeObject complete_obj;
        uint32_t complete_size = 0;
    };

    static std::string to_key_string(const TypeIdentifier& id) {
        Xcdr2Buffer buf(Endianness::LITTLE);
        serialize_type_identifier(id, buf);
        std::ostringstream oss;
        for (uint8_t b : buf.bytes()) {
            oss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(b);
        }
        return oss.str();
    }

    static std::string extract_annotation_local_name(const std::string& qname) {
        std::string s = qname;
        if (!s.empty() && s[0] == '@') s.erase(s.begin());
        const size_t sep = s.rfind("::");
        return (sep == std::string::npos) ? s : s.substr(sep + 2);
    }

    static bool is_plain_collection_allowed_annotation(const AnnotationDescriptor& desc) {
        if (!desc.type) return false;
        const std::string local = extract_annotation_local_name(desc.type->get_name());
        return local == "external" || local == "try_construct";
    }

    // Clause 7.3.4.1: Anonymous collection is Plain unless it has annotations beyond @external / @try_construct
    static bool has_non_plain_collection_annotations(const DynamicTypePtr& t) {
        if (!t) return false;
        for (uint32_t i = 0; i < t->get_annotation_count(); ++i) {
            AnnotationDescriptor ad;
            if (t->get_annotation(ad, i) == ReturnCode_t::RETCODE_OK &&
                !is_plain_collection_allowed_annotation(ad)) {
                return true;
            }
        }
        return false;
    }

    // Clause 7.3.4.1: Non-Plain types have both a TypeIdentifier and a TypeObject.
    static bool is_non_plain_type(const DynamicTypePtr& t) {
        if (!t) return false;
        const TypeKind k = t->get_kind();
        if (k == TK_STRUCTURE || k == TK_UNION || k == TK_ENUM ||
            k == TK_BITMASK || k == TK_ALIAS || k == TK_BITSET || k == TK_ANNOTATION) {
            return true;
        }
        if ((k == TK_SEQUENCE || k == TK_ARRAY || k == TK_MAP) &&
            has_non_plain_collection_annotations(t)) {
            return true;
        }
        return false;
    }

    // Policy 2.4: Explicit error check for unsupported builtin annotations (e.g., verbatim)
    static bool has_unsupported_complete_annotations(const DynamicTypePtr& t) {
        if (!t) return false;
        for (uint32_t i = 0; i < t->get_member_count(); ++i) {
            DynamicTypeMemberPtr m;
            if (t->get_member_by_index(m, i) == ReturnCode_t::RETCODE_OK &&
                m->get_verbatim_text_count() > 0) {
                return true;
            }
        }
        return false;
    }

    // Checked serialization: refuses to silently drop unsupported builtin annotations
    static bool serialize_type_object_checked(const TypeObject& obj, Xcdr2Buffer& buf) {
        if (obj.kind == EK_COMPLETE && obj.complete.has_unsupported_builtin_annotations) {
            return false;
        }
        serialize_type_object(obj, buf);
        return !buf.overflowed();
    }

    // -------------------------------------------------------------------------
    // TypeIdentifier XCDR2 LE Codec (Annex B: @extensibility(FINAL) @nested)
    // -------------------------------------------------------------------------
    static void serialize_type_identifier(const TypeIdentifier& id, Xcdr2Buffer& buf) {
        buf.write_scalar<uint8_t>(id.discriminator);

        if (is_primitive_kind(id.discriminator) || id.discriminator == TK_NONE) {
            return;
        }

        switch (id.discriminator) {
            case TI_STRING8_SMALL:
            case TI_STRING16_SMALL:
                buf.write_scalar<uint8_t>(static_cast<uint8_t>(id.bound));
                break;
            case TI_STRING8_LARGE:
            case TI_STRING16_LARGE:
                buf.write_scalar<uint32_t>(id.bound);
                break;
            case TI_PLAIN_SEQUENCE_SMALL:
                write_plain_collection_header(id.collection_header, buf);
                buf.write_scalar<uint8_t>(static_cast<uint8_t>(id.bound));
                serialize_type_identifier(*id.element_id, buf);
                break;
            case TI_PLAIN_SEQUENCE_LARGE:
                write_plain_collection_header(id.collection_header, buf);
                buf.write_scalar<uint32_t>(id.bound);
                serialize_type_identifier(*id.element_id, buf);
                break;
            case TI_PLAIN_ARRAY_SMALL:
                write_plain_collection_header(id.collection_header, buf);
                buf.write_scalar<uint32_t>(static_cast<uint32_t>(id.array_bounds.size()));
                for (uint32_t b : id.array_bounds) buf.write_scalar<uint8_t>(static_cast<uint8_t>(b));
                serialize_type_identifier(*id.element_id, buf);
                break;
            case TI_PLAIN_ARRAY_LARGE:
                write_plain_collection_header(id.collection_header, buf);
                buf.write_scalar<uint32_t>(static_cast<uint32_t>(id.array_bounds.size()));
                for (uint32_t b : id.array_bounds) buf.write_scalar<uint32_t>(b);
                serialize_type_identifier(*id.element_id, buf);
                break;
            case TI_PLAIN_MAP_SMALL:
                write_plain_collection_header(id.collection_header, buf);
                buf.write_scalar<uint8_t>(static_cast<uint8_t>(id.bound));
                serialize_type_identifier(*id.element_id, buf);
                buf.write_scalar<uint16_t>(id.map_key_flags);
                serialize_type_identifier(*id.key_id, buf);
                break;
            case TI_PLAIN_MAP_LARGE:
                write_plain_collection_header(id.collection_header, buf);
                buf.write_scalar<uint32_t>(id.bound);
                serialize_type_identifier(*id.element_id, buf);
                buf.write_scalar<uint16_t>(id.map_key_flags);
                serialize_type_identifier(*id.key_id, buf);
                break;
            case TI_STRONGLY_CONNECTED_COMPONENT: {
                // StronglyConnectedComponentId: @extensibility(APPENDABLE)
                const size_t dh = buf.reserve_u32();
                const size_t start = buf.position();
                buf.write_scalar<uint8_t>(id.sc_component_id.sc_component_id.discriminator);
                for (uint8_t b : id.sc_component_id.sc_component_id.hash) buf.write_byte(b);
                buf.write_scalar<int32_t>(id.sc_component_id.scc_length);
                buf.write_scalar<int32_t>(id.sc_component_id.scc_index);
                buf.patch_u32(dh, static_cast<uint32_t>(buf.position() - start));
                break;
            }
            case EK_MINIMAL:
            case EK_COMPLETE:
                for (uint8_t b : id.equivalence_hash) buf.write_byte(b);
                break;
            default:
                // Annex B: default: ExtendedTypeDefn (@extensibility(MUTABLE) -> empty DHEADER=0)
                buf.write_scalar<uint32_t>(0u);
                break;
        }
    }

    static bool deserialize_type_identifier(Xcdr2Buffer& buf, TypeIdentifier& id) {
        id = TypeIdentifier{};
        if (!buf.read_scalar(id.discriminator)) return false;

        if (is_primitive_kind(id.discriminator) || id.discriminator == TK_NONE) {
            return true;
        }

        switch (id.discriminator) {
            case TI_STRING8_SMALL:
            case TI_STRING16_SMALL: {
                uint8_t b = 0;
                if (!buf.read_scalar(b)) return false;
                id.bound = b;
                return true;
            }
            case TI_STRING8_LARGE:
            case TI_STRING16_LARGE:
                return buf.read_scalar(id.bound);
            case TI_PLAIN_SEQUENCE_SMALL: {
                uint8_t b = 0;
                if (!read_plain_collection_header(buf, id.collection_header) || !buf.read_scalar(b)) return false;
                id.bound = b;
                id.element_id = std::make_shared<TypeIdentifier>();
                return deserialize_type_identifier(buf, *id.element_id);
            }
            case TI_PLAIN_SEQUENCE_LARGE: {
                if (!read_plain_collection_header(buf, id.collection_header) || !buf.read_scalar(id.bound)) return false;
                id.element_id = std::make_shared<TypeIdentifier>();
                return deserialize_type_identifier(buf, *id.element_id);
            }
            case TI_PLAIN_ARRAY_SMALL: {
                uint32_t count = 0;
                if (!read_plain_collection_header(buf, id.collection_header) || !buf.read_scalar(count)) return false;
                if (count > buf.remaining()) return false;
                id.array_bounds.resize(count);
                for (uint32_t i = 0; i < count; ++i) {
                    uint8_t b = 0;
                    if (!buf.read_scalar(b)) return false;
                    id.array_bounds[i] = b;
                }
                id.element_id = std::make_shared<TypeIdentifier>();
                return deserialize_type_identifier(buf, *id.element_id);
            }
            case TI_PLAIN_ARRAY_LARGE: {
                uint32_t count = 0;
                if (!read_plain_collection_header(buf, id.collection_header) || !buf.read_scalar(count)) return false;
                if (count > buf.remaining() / 4) return false;
                id.array_bounds.resize(count);
                for (uint32_t i = 0; i < count; ++i) {
                    if (!buf.read_scalar(id.array_bounds[i])) return false;
                }
                id.element_id = std::make_shared<TypeIdentifier>();
                return deserialize_type_identifier(buf, *id.element_id);
            }
            case TI_PLAIN_MAP_SMALL: {
                uint8_t b = 0;
                if (!read_plain_collection_header(buf, id.collection_header) || !buf.read_scalar(b)) return false;
                id.bound = b;
                id.element_id = std::make_shared<TypeIdentifier>();
                if (!deserialize_type_identifier(buf, *id.element_id)) return false;
                if (!buf.read_scalar(id.map_key_flags)) return false;
                id.key_id = std::make_shared<TypeIdentifier>();
                return deserialize_type_identifier(buf, *id.key_id);
            }
            case TI_PLAIN_MAP_LARGE: {
                if (!read_plain_collection_header(buf, id.collection_header) || !buf.read_scalar(id.bound)) return false;
                id.element_id = std::make_shared<TypeIdentifier>();
                if (!deserialize_type_identifier(buf, *id.element_id)) return false;
                if (!buf.read_scalar(id.map_key_flags)) return false;
                id.key_id = std::make_shared<TypeIdentifier>();
                return deserialize_type_identifier(buf, *id.key_id);
            }
            case TI_STRONGLY_CONNECTED_COMPONENT: {
                uint32_t dh = 0;
                if (!buf.read_scalar(dh) || dh > buf.remaining()) return false;
                const size_t end = buf.position() + dh;
                Xcdr2Buffer::ScopedReadLimit guard(buf, end);
                if (!guard.valid()) return false;
                if (!buf.read_scalar(id.sc_component_id.sc_component_id.discriminator)) return false;
                if (id.sc_component_id.sc_component_id.discriminator != EK_MINIMAL &&
                    id.sc_component_id.sc_component_id.discriminator != EK_COMPLETE) {
                    return false;
                }
                for (uint8_t& b : id.sc_component_id.sc_component_id.hash) {
                    if (!buf.read_byte(b)) return false;
                }
                if (!buf.read_scalar(id.sc_component_id.scc_length)) return false;
                if (!buf.read_scalar(id.sc_component_id.scc_index)) return false;
                if (buf.position() > end) return false;
                if (buf.position() < end && !buf.skip(end - buf.position())) return false;
                return true;
            }
            case EK_MINIMAL:
            case EK_COMPLETE:
                for (uint8_t& b : id.equivalence_hash) {
                    if (!buf.read_byte(b)) return false;
                }
                return true;
            default: {
                // Annex B: default: ExtendedTypeDefn (@extensibility(MUTABLE))
                uint32_t dh = 0;
                if (!buf.read_scalar(dh) || dh > buf.remaining()) return false;
                id.is_extended = true;
                return buf.skip(dh);
            }
        }
    }

    // -------------------------------------------------------------------------
    // Unified TypeObject Codec (Annex B: @extensibility(APPENDABLE) @nested)
    // Prepends 4-byte DHEADER before EK_MINIMAL / EK_COMPLETE!
    // -------------------------------------------------------------------------
    static void serialize_type_object(const TypeObject& obj, Xcdr2Buffer& buf) {
        const size_t dh = buf.reserve_u32();
        const size_t start = buf.position();
        if (obj.kind == EK_COMPLETE) {
            buf.write_scalar<uint8_t>(EK_COMPLETE);
            serialize_complete_type_object_body(obj.complete, buf);
        } else {
            buf.write_scalar<uint8_t>(EK_MINIMAL);
            serialize_minimal_type_object_body(obj.minimal, buf);
        }
        buf.patch_u32(dh, static_cast<uint32_t>(buf.position() - start));
    }

    static std::vector<uint8_t> serialize_type_object(const TypeObject& obj) {
        Xcdr2Buffer buf(Endianness::LITTLE);
        serialize_type_object(obj, buf);
        return buf.bytes();
    }

    static bool deserialize_type_object(Xcdr2Buffer& buf, TypeObject& obj) {
        obj = TypeObject{};
        uint32_t dh = 0;
        if (!buf.read_scalar(dh) || dh > buf.remaining()) return false;
        const size_t end = buf.position() + dh;
        Xcdr2Buffer::ScopedReadLimit guard(buf, end);
        if (!guard.valid()) return false;

        if (!buf.read_scalar(obj.kind)) return false;
        bool ok = false;
        if (obj.kind == EK_COMPLETE) {
            ok = deserialize_complete_type_object_body(buf, obj.complete);
        } else if (obj.kind == EK_MINIMAL) {
            ok = deserialize_minimal_type_object_body(buf, obj.minimal);
        } else {
            return false;
        }
        if (!ok || buf.position() > end) return false;
        if (buf.position() < end && !buf.skip(end - buf.position())) return false;
        return true;
    }

    // Convenience wrappers (encode/decode full TypeObject with outer APPENDABLE DHEADER)
    static void serialize_minimal_type_object(const MinimalTypeObject& mobj, Xcdr2Buffer& buf) {
        TypeObject wrapper;
        wrapper.kind = EK_MINIMAL;
        wrapper.minimal = mobj;
        serialize_type_object(wrapper, buf);
    }

    static std::vector<uint8_t> serialize_minimal_type_object(const MinimalTypeObject& mobj) {
        Xcdr2Buffer buf(Endianness::LITTLE);
        serialize_minimal_type_object(mobj, buf);
        return buf.bytes();
    }

    static bool deserialize_minimal_type_object(Xcdr2Buffer& buf, MinimalTypeObject& mobj) {
        TypeObject wrapper;
        if (!deserialize_type_object(buf, wrapper) || wrapper.kind != EK_MINIMAL) return false;
        mobj = std::move(wrapper.minimal);
        return true;
    }

    static void serialize_complete_type_object(const CompleteTypeObject& cobj, Xcdr2Buffer& buf) {
        TypeObject wrapper;
        wrapper.kind = EK_COMPLETE;
        wrapper.complete = cobj;
        serialize_type_object(wrapper, buf);
    }

    static std::vector<uint8_t> serialize_complete_type_object(const CompleteTypeObject& cobj) {
        Xcdr2Buffer buf(Endianness::LITTLE);
        serialize_complete_type_object(cobj, buf);
        return buf.bytes();
    }

    static bool deserialize_complete_type_object(Xcdr2Buffer& buf, CompleteTypeObject& cobj) {
        TypeObject wrapper;
        if (!deserialize_type_object(buf, wrapper) || wrapper.kind != EK_COMPLETE) return false;
        cobj = std::move(wrapper.complete);
        return true;
    }

    // ---- TypeInformation & Dependency Structures ----
    static void serialize_type_identifier_with_size(const TypeIdentifierWithSize& tws, Xcdr2Buffer& buf) {
        const size_t dh = buf.reserve_u32();
        const size_t start = buf.position();
        serialize_type_identifier(tws.type_id, buf);
        buf.write_scalar<uint32_t>(tws.typeobject_serialized_size);
        buf.patch_u32(dh, static_cast<uint32_t>(buf.position() - start));
    }

    static bool deserialize_type_identifier_with_size(Xcdr2Buffer& buf, TypeIdentifierWithSize& tws) {
        uint32_t dh = 0;
        if (!buf.read_scalar(dh) || dh > buf.remaining()) return false;
        const size_t end = buf.position() + dh;
        Xcdr2Buffer::ScopedReadLimit guard(buf, end);
        if (!guard.valid()) return false;
        if (!deserialize_type_identifier(buf, tws.type_id)) return false;
        if (!buf.read_scalar(tws.typeobject_serialized_size)) return false;
        if (buf.position() > end) return false;
        if (buf.position() < end && !buf.skip(end - buf.position())) return false;
        return true;
    }

    static void serialize_type_identifier_with_deps(const TypeIdentifierWithDependencies& td, Xcdr2Buffer& buf) {
        const size_t dh = buf.reserve_u32();
        const size_t start = buf.position();
        serialize_type_identifier_with_size(td.typeid_with_size, buf);
        buf.write_scalar<int32_t>(td.dependent_typeid_count);

        const size_t seq_dh = buf.reserve_u32();
        const size_t seq_start = buf.position();
        buf.write_scalar<uint32_t>(static_cast<uint32_t>(td.dependent_typeids.size()));
        for (const auto& dep : td.dependent_typeids) {
            serialize_type_identifier_with_size(dep, buf);
        }
        buf.patch_u32(seq_dh, static_cast<uint32_t>(buf.position() - seq_start));
        buf.patch_u32(dh, static_cast<uint32_t>(buf.position() - start));
    }

    static bool deserialize_type_identifier_with_deps(Xcdr2Buffer& buf, TypeIdentifierWithDependencies& td) {
        uint32_t dh = 0;
        if (!buf.read_scalar(dh) || dh > buf.remaining()) return false;
        const size_t end = buf.position() + dh;
        Xcdr2Buffer::ScopedReadLimit outer_guard(buf, end);
        if (!outer_guard.valid()) return false;

        if (!deserialize_type_identifier_with_size(buf, td.typeid_with_size)) return false;
        if (!buf.read_scalar(td.dependent_typeid_count)) return false;

        uint32_t seq_dh = 0, count = 0;
        if (!buf.read_scalar(seq_dh) || seq_dh > buf.remaining()) return false;
        const size_t seq_end = buf.position() + seq_dh;
        {
            Xcdr2Buffer::ScopedReadLimit seq_guard(buf, seq_end);
            if (!seq_guard.valid()) return false;
            if (!buf.read_scalar(count)) return false;
            td.dependent_typeids.resize(count);
            for (uint32_t i = 0; i < count; ++i) {
                if (!deserialize_type_identifier_with_size(buf, td.dependent_typeids[i])) return false;
            }
            if (buf.position() > seq_end) return false;
            if (buf.position() < seq_end && !buf.skip(seq_end - buf.position())) return false;
        }
        if (buf.position() > end) return false;
        if (buf.position() < end && !buf.skip(end - buf.position())) return false;
        return true;
    }

    static void serialize_type_information(const TypeInformation& info, Xcdr2Buffer& buf) {
        const size_t dh = buf.reserve_u32();
        const size_t start = buf.position();

        buf.write_scalar<uint32_t>((4u << 28) | 0x1001u);
        const size_t min_ni = buf.reserve_u32();
        const size_t min_s = buf.position();
        serialize_type_identifier_with_deps(info.minimal, buf);
        buf.patch_u32(min_ni, static_cast<uint32_t>(buf.position() - min_s));

        buf.write_scalar<uint32_t>((4u << 28) | 0x1002u);
        const size_t cmp_ni = buf.reserve_u32();
        const size_t cmp_s = buf.position();
        serialize_type_identifier_with_deps(info.complete, buf);
        buf.patch_u32(cmp_ni, static_cast<uint32_t>(buf.position() - cmp_s));

        buf.patch_u32(dh, static_cast<uint32_t>(buf.position() - start));
    }

    static bool deserialize_type_information(Xcdr2Buffer& buf, TypeInformation& info) {
        info = TypeInformation{};
        uint32_t dh = 0;
        if (!buf.read_scalar(dh) || dh > buf.remaining()) return false;
        const size_t end = buf.position() + dh;
        Xcdr2Buffer::ScopedReadLimit outer_guard(buf, end);
        if (!outer_guard.valid()) return false;

        while (buf.position() < end) {
            uint32_t em1 = 0, len = 0;
            if (!buf.read_scalar(em1)) return false;
            const uint32_t lc = (em1 >> 28) & 0x7u;
            const MemberId id = em1 & 0x0FFFFFFFu;
            size_t m_end = 0;
            if (lc == 4) {
                if (!buf.read_scalar(len) || len > buf.remaining()) return false;
                m_end = buf.position() + len;
            } else if (lc == 5) {
                const size_t ni_pos = buf.position();
                if (!buf.read_scalar(len) || (4u + static_cast<size_t>(len)) > (end - ni_pos)) return false;
                if (!buf.seek(ni_pos)) return false;
                m_end = ni_pos + 4u + static_cast<size_t>(len);
            } else {
                return false;
            }
            {
                Xcdr2Buffer::ScopedReadLimit m_guard(buf, m_end);
                if (!m_guard.valid()) return false;
                if (id == 0x1001u) {
                    if (!deserialize_type_identifier_with_deps(buf, info.minimal)) return false;
                } else if (id == 0x1002u) {
                    if (!deserialize_type_identifier_with_deps(buf, info.complete)) return false;
                }
                if (buf.position() > m_end) return false;
                if (buf.position() < m_end && !buf.skip(m_end - buf.position())) return false;
            }
        }
        return buf.position() == end;
    }

    // -------------------------------------------------------------------------
    // Clause 7.3.4.9: Kosaraju SCC-Aware Minimal & Complete TypeObject Builder
    // Covers ALL Non-Plain Types (Struct, Union, Enum, Bitmask, Alias, Bitset,
    // Annotation, and Non-Plain Collections).
    // -------------------------------------------------------------------------
    static std::unordered_map<const DynamicType*, ComputedTypeArtifacts>
    compute_all_with_scc(const DynamicTypePtr& root_type) {
        std::unordered_map<const DynamicType*, ComputedTypeArtifacts> out;
        if (!root_type) return out;

        std::vector<DynamicTypePtr> nodes;
        std::unordered_map<const DynamicType*, size_t> node_idx;
        std::vector<std::vector<size_t>> adj;

        collect_graph(root_type, nodes, node_idx, adj);
        const size_t n = nodes.size();
        if (n == 0) return out;

        // Kosaraju's algorithm -> SCCs in topological dependency-first order
        std::vector<bool> visited(n, false);
        std::vector<size_t> order;
        order.reserve(n);
        for (size_t i = 0; i < n; ++i) {
            if (!visited[i]) dfs1(i, adj, visited, order);
        }

        std::vector<std::vector<size_t>> radj(n);
        for (size_t u = 0; u < n; ++u) {
            for (size_t v : adj[u]) radj[v].push_back(u);
        }

        std::vector<int> comp_id(n, -1);
        std::vector<std::vector<size_t>> sccs;
        for (size_t i = n; i > 0; --i) {
            const size_t u = order[i - 1];
            if (comp_id[u] == -1) {
                std::vector<size_t> comp;
                dfs2(u, radj, static_cast<int>(sccs.size()), comp_id, comp);
                sccs.push_back(std::move(comp));
            }
        }
        std::reverse(sccs.begin(), sccs.end());

        for (EquivalenceKind ek : {EK_MINIMAL, EK_COMPLETE}) {
            IdentifierMap id_map;

            for (const auto& scc : sccs) {
                bool is_cyclic = (scc.size() > 1);
                if (!is_cyclic && scc.size() == 1) {
                    const size_t u = scc[0];
                    for (size_t v : adj[u]) {
                        if (v == u) { is_cyclic = true; break; }
                    }
                }

                if (!is_cyclic) {
                    const DynamicTypePtr& t = nodes[scc[0]];
                    TypeObject obj = build_type_object_with_map(t, ek, id_map);
                    auto bytes = serialize_type_object(obj);
                    TypeIdentifier tid;
                    tid.discriminator = ek;
                    tid.equivalence_hash = Md5Hasher::compute_equivalence_hash(bytes);
                    id_map[t.get()] = tid;

                    auto& art = out[t.get()];
                    if (ek == EK_MINIMAL) {
                        art.minimal_id = tid;
                        art.minimal_obj = std::move(obj);
                        art.minimal_size = static_cast<uint32_t>(bytes.size());
                    } else {
                        art.complete_id = tid;
                        art.complete_obj = std::move(obj);
                        art.complete_size = static_cast<uint32_t>(bytes.size());
                    }
                } else {
                    std::vector<DynamicTypePtr> scc_types;
                    scc_types.reserve(scc.size());
                    for (size_t idx : scc) scc_types.push_back(nodes[idx]);
                    std::sort(scc_types.begin(), scc_types.end(),
                              [](const DynamicTypePtr& a, const DynamicTypePtr& b) {
                                  return a->get_name() < b->get_name();
                              });

                    const int32_t scc_len = static_cast<int32_t>(scc_types.size());

                    // Step 4.2.1: Temporary SCC TypeIdentifiers (hash = 0, scc_index = 1..scc_len)
                    for (int32_t i = 0; i < scc_len; ++i) {
                        TypeIdentifier tmp_id;
                        tmp_id.discriminator = TI_STRONGLY_CONNECTED_COMPONENT;
                        tmp_id.sc_component_id.sc_component_id.discriminator = ek;
                        tmp_id.sc_component_id.sc_component_id.hash.fill(0x00);
                        tmp_id.sc_component_id.scc_length = scc_len;
                        tmp_id.sc_component_id.scc_index = i + 1;
                        id_map[scc_types[static_cast<size_t>(i)].get()] = tmp_id;
                    }

                    // Step 4.2.2 & 4.2.3: Build TypeObjectSeq in scc_index order
                    std::vector<TypeObject> scc_objs;
                    scc_objs.reserve(static_cast<size_t>(scc_len));
                    for (int32_t i = 0; i < scc_len; ++i) {
                        scc_objs.push_back(build_type_object_with_map(scc_types[static_cast<size_t>(i)], ek, id_map));
                    }

                    // Step 4.2.4: Serialize TypeObjectSeq (XCDR2 LE non-primitive sequence)
                    Xcdr2Buffer seq_buf(Endianness::LITTLE);
                    const size_t seq_dh = seq_buf.reserve_u32();
                    const size_t seq_start = seq_buf.position();
                    seq_buf.write_scalar<uint32_t>(static_cast<uint32_t>(scc_len));
                    for (const auto& obj : scc_objs) {
                        serialize_type_object(obj, seq_buf);
                    }
                    seq_buf.patch_u32(seq_dh, static_cast<uint32_t>(seq_buf.position() - seq_start));

                    // Step 4.2.5: MD5 first 14 bytes -> EquivalenceHash(SC)
                    const EquivalenceHash scc_hash = Md5Hasher::compute_equivalence_hash(seq_buf.bytes());

                    // Step 4.2.6: Assign final SCC TypeIdentifier
                    for (int32_t i = 0; i < scc_len; ++i) {
                        TypeIdentifier final_id;
                        final_id.discriminator = TI_STRONGLY_CONNECTED_COMPONENT;
                        final_id.sc_component_id.sc_component_id.discriminator = ek;
                        final_id.sc_component_id.sc_component_id.hash = scc_hash;
                        final_id.sc_component_id.scc_length = scc_len;
                        final_id.sc_component_id.scc_index = i + 1;
                        id_map[scc_types[static_cast<size_t>(i)].get()] = final_id;

                        auto bytes = serialize_type_object(scc_objs[static_cast<size_t>(i)]);
                        auto& art = out[scc_types[static_cast<size_t>(i)].get()];
                        if (ek == EK_MINIMAL) {
                            art.minimal_id = final_id;
                            art.minimal_obj = std::move(scc_objs[static_cast<size_t>(i)]);
                            art.minimal_size = static_cast<uint32_t>(bytes.size());
                        } else {
                            art.complete_id = final_id;
                            art.complete_obj = std::move(scc_objs[static_cast<size_t>(i)]);
                            art.complete_size = static_cast<uint32_t>(bytes.size());
                        }
                    }
                }
            }
        }
        return out;
    }

    static TypeIdentifier build_minimal_identifier(const DynamicTypePtr& raw_type,
                                                   std::vector<uint8_t>* out_serialized_obj = nullptr) {
        return build_identifier_entry(raw_type, EK_MINIMAL, out_serialized_obj);
    }

    static TypeIdentifier build_complete_identifier(const DynamicTypePtr& raw_type,
                                                    std::vector<uint8_t>* out_serialized_obj = nullptr) {
        return build_identifier_entry(raw_type, EK_COMPLETE, out_serialized_obj);
    }

    static MinimalTypeObject build_minimal_object(const DynamicTypePtr& t) {
        auto all = compute_all_with_scc(t);
        auto it = t ? all.find(t.get()) : all.end();
        return it != all.end() ? it->second.minimal_obj.minimal : MinimalTypeObject{};
    }

    static CompleteTypeObject build_complete_object(const DynamicTypePtr& t) {
        auto all = compute_all_with_scc(t);
        auto it = t ? all.find(t.get()) : all.end();
        return it != all.end() ? it->second.complete_obj.complete : CompleteTypeObject{};
    }

    static ExtensibilityKind decode_type_flags(uint16_t flags) {
        if (flags & (1u << 0)) return ExtensibilityKind::FINAL;
        if (flags & (1u << 2)) return ExtensibilityKind::MUTABLE;
        return ExtensibilityKind::APPENDABLE;
    }

private:
    static TypeIdentifier build_identifier_entry(const DynamicTypePtr& t,
                                                 EquivalenceKind ek,
                                                 std::vector<uint8_t>* out_serialized_obj) {
        if (!t) return {};
        auto all = compute_all_with_scc(t);
        IdentifierMap id_map;
        for (const auto& [ptr, art] : all) {
            id_map[ptr] = (ek == EK_COMPLETE) ? art.complete_id : art.minimal_id;
        }
        auto it = all.find(t.get());
        if (it != all.end()) {
            if (out_serialized_obj) {
                *out_serialized_obj = serialize_type_object(
                    ek == EK_COMPLETE ? it->second.complete_obj : it->second.minimal_obj);
            }
            return (ek == EK_COMPLETE) ? it->second.complete_id : it->second.minimal_id;
        }
        return resolve_identifier_with_map(t, ek, id_map);
    }

    static void collect_direct_deps(const DynamicTypePtr& t,
                                    std::vector<DynamicTypePtr>& out_deps) {
        if (!t) return;
        if (is_non_plain_type(t)) {
            out_deps.push_back(t);
            return;
        }
        const TypeKind k = t->get_kind();
        if (k == TK_SEQUENCE || k == TK_ARRAY) {
            collect_direct_deps(t->descriptor().element_type, out_deps);
        } else if (k == TK_MAP) {
            collect_direct_deps(t->descriptor().key_element_type, out_deps);
            collect_direct_deps(t->descriptor().element_type, out_deps);
        }
    }

    static void collect_graph(const DynamicTypePtr& root,
                              std::vector<DynamicTypePtr>& nodes,
                              std::unordered_map<const DynamicType*, size_t>& node_idx,
                              std::vector<std::vector<size_t>>& adj) {
        std::vector<DynamicTypePtr> initial;
        collect_direct_deps(root, initial);

        std::vector<size_t> stack;
        for (const auto& t : initial) {
            if (node_idx.find(t.get()) == node_idx.end()) {
                const size_t idx = nodes.size();
                node_idx[t.get()] = idx;
                nodes.push_back(t);
                adj.emplace_back();
                stack.push_back(idx);
            }
        }

        while (!stack.empty()) {
            const size_t u = stack.back();
            stack.pop_back();
            const DynamicTypePtr t = nodes[u];
            std::vector<DynamicTypePtr> child_types;
            const TypeKind k = t->get_kind();

            if (k == TK_ALIAS) {
                collect_direct_deps(t->descriptor().base_type, child_types);
            } else if (k == TK_STRUCTURE) {
                if (t->descriptor().base_type) collect_direct_deps(t->descriptor().base_type, child_types);
                for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                    DynamicTypeMemberPtr m; t->get_member_by_index(m, i);
                    collect_direct_deps(m->descriptor().type, child_types);
                }
            } else if (k == TK_UNION) {
                collect_direct_deps(t->descriptor().discriminator_type, child_types);
                for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                    DynamicTypeMemberPtr m; t->get_member_by_index(m, i);
                    collect_direct_deps(m->descriptor().type, child_types);
                }
            } else if (k == TK_ANNOTATION) {
                for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                    DynamicTypeMemberPtr m; t->get_member_by_index(m, i);
                    collect_direct_deps(m->descriptor().type, child_types);
                }
            } else if (k == TK_SEQUENCE || k == TK_ARRAY) {
                collect_direct_deps(t->descriptor().element_type, child_types);
            } else if (k == TK_MAP) {
                collect_direct_deps(t->descriptor().key_element_type, child_types);
                collect_direct_deps(t->descriptor().element_type, child_types);
            }

            // Also collect applied custom annotation types (Clause 7.3.4.3)
            for (uint32_t i = 0; i < t->get_annotation_count(); ++i) {
                AnnotationDescriptor ad;
                if (t->get_annotation(ad, i) == ReturnCode_t::RETCODE_OK &&
                    ad.type && !is_plain_collection_allowed_annotation(ad)) {
                    collect_direct_deps(ad.type, child_types);
                }
            }
            for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                DynamicTypeMemberPtr m;
                if (t->get_member_by_index(m, i) == ReturnCode_t::RETCODE_OK) {
                    for (uint32_t j = 0; j < m->get_annotation_count(); ++j) {
                        AnnotationDescriptor ad;
                        if (m->get_annotation(ad, j) == ReturnCode_t::RETCODE_OK && ad.type) {
                            collect_direct_deps(ad.type, child_types);
                        }
                    }
                }
            }

            for (const auto& ct : child_types) {
                size_t v = 0;
                auto it = node_idx.find(ct.get());
                if (it == node_idx.end()) {
                    v = nodes.size();
                    node_idx[ct.get()] = v;
                    nodes.push_back(ct);
                    adj.emplace_back();
                    stack.push_back(v);
                } else {
                    v = it->second;
                }
                adj[u].push_back(v);
            }
        }
    }

    static void dfs1(size_t u, const std::vector<std::vector<size_t>>& adj,
                     std::vector<bool>& visited, std::vector<size_t>& order) {
        visited[u] = true;
        for (size_t v : adj[u]) {
            if (!visited[v]) dfs1(v, adj, visited, order);
        }
        order.push_back(u);
    }

    static void dfs2(size_t u, const std::vector<std::vector<size_t>>& radj,
                     int cid, std::vector<int>& comp_id, std::vector<size_t>& comp) {
        comp_id[u] = cid;
        comp.push_back(u);
        for (size_t v : radj[u]) {
            if (comp_id[v] == -1) dfs2(v, radj, cid, comp_id, comp);
        }
    }

    static TypeIdentifier resolve_identifier_with_map(const DynamicTypePtr& t,
                                                      EquivalenceKind ek,
                                                      const IdentifierMap& id_map) {
        TypeIdentifier id;
        if (!t) return id;
        const TypeKind k = t->get_kind();

        if (is_non_plain_type(t)) {
            auto it = id_map.find(t.get());
            return (it != id_map.end()) ? it->second : id;
        }
        if (is_primitive_kind(k)) {
            id.discriminator = k;
            return id;
        }
        if (k == TK_STRING8 || k == TK_STRING16) {
            const uint32_t b = t->descriptor().bound.empty() ? 0u : t->descriptor().bound[0];
            id.bound = b;
            if (k == TK_STRING8) id.discriminator = (b < 256u) ? TI_STRING8_SMALL : TI_STRING8_LARGE;
            else                 id.discriminator = (b < 256u) ? TI_STRING16_SMALL : TI_STRING16_LARGE;
            return id;
        }
        if (k == TK_SEQUENCE) {
            const uint32_t b = t->descriptor().bound.empty() ? 0u : t->descriptor().bound[0];
            id.bound = b;
            id.discriminator = (b < 256u) ? TI_PLAIN_SEQUENCE_SMALL : TI_PLAIN_SEQUENCE_LARGE;
            id.element_id = std::make_shared<TypeIdentifier>(
                resolve_identifier_with_map(t->descriptor().element_type, ek, id_map));
            id.collection_header.equiv_kind = id.element_id->is_fully_descriptive() ? EK_BOTH : ek;
            id.collection_header.element_flags = t->descriptor().element_flags;
            return id;
        }
        if (k == TK_ARRAY) {
            id.array_bounds = t->descriptor().bound;
            const bool all_small = std::all_of(id.array_bounds.begin(), id.array_bounds.end(),
                                               [](uint32_t b) { return b < 256u; });
            id.discriminator = all_small ? TI_PLAIN_ARRAY_SMALL : TI_PLAIN_ARRAY_LARGE;
            id.element_id = std::make_shared<TypeIdentifier>(
                resolve_identifier_with_map(t->descriptor().element_type, ek, id_map));
            id.collection_header.equiv_kind = id.element_id->is_fully_descriptive() ? EK_BOTH : ek;
            id.collection_header.element_flags = t->descriptor().element_flags;
            return id;
        }
        if (k == TK_MAP) {
            const uint32_t b = t->descriptor().bound.empty() ? 0u : t->descriptor().bound[0];
            id.bound = b;
            id.discriminator = (b < 256u) ? TI_PLAIN_MAP_SMALL : TI_PLAIN_MAP_LARGE;
            id.key_id = std::make_shared<TypeIdentifier>(
                resolve_identifier_with_map(t->descriptor().key_element_type, ek, id_map));
            id.element_id = std::make_shared<TypeIdentifier>(
                resolve_identifier_with_map(t->descriptor().element_type, ek, id_map));
            id.collection_header.equiv_kind =
                (id.key_id->is_fully_descriptive() && id.element_id->is_fully_descriptive())
                    ? EK_BOTH : ek;
            id.collection_header.element_flags = t->descriptor().element_flags;
            id.map_key_flags = t->descriptor().key_flags;
            return id;
        }
        return id;
    }

    static AnnotationParameterValue parse_ann_param_literal(const DynamicTypePtr& ptype,
                                                            const std::string& raw_val) {
        AnnotationParameterValue v;
        if (!ptype) return v;
        auto rt = ptype->resolve_alias();
        v.kind = rt->get_kind();
        try {
            switch (v.kind) {
                case TK_BOOLEAN: v.bool_val = (raw_val == "true" || raw_val == "TRUE" || raw_val == "1"); break;
                case TK_BYTE:
                case TK_UINT8:   v.u8_val = static_cast<uint8_t>(std::stoul(raw_val, nullptr, 0)); break;
                case TK_INT8:    v.i8_val = static_cast<int8_t>(std::stol(raw_val, nullptr, 0)); break;
                case TK_INT16:   v.i16_val = static_cast<int16_t>(std::stol(raw_val, nullptr, 0)); break;
                case TK_UINT16:  v.u16_val = static_cast<uint16_t>(std::stoul(raw_val, nullptr, 0)); break;
                case TK_INT32:
                case TK_ENUM:    v.i32_val = static_cast<int32_t>(std::stol(raw_val, nullptr, 0)); break;
                case TK_UINT32:  v.u32_val = static_cast<uint32_t>(std::stoul(raw_val, nullptr, 0)); break;
                case TK_INT64:   v.i64_val = static_cast<int64_t>(std::stoll(raw_val, nullptr, 0)); break;
                case TK_UINT64:  v.u64_val = static_cast<uint64_t>(std::stoull(raw_val, nullptr, 0)); break;
                case TK_FLOAT32: v.f32_val = std::stof(raw_val); break;
                case TK_FLOAT64: v.f64_val = std::stod(raw_val); break;
                case TK_CHAR8:   v.char8_val = raw_val.empty() ? '\0' : raw_val[0]; break;
                case TK_STRING8: v.str8_val = raw_val; break;
                default:         v.kind = TK_NONE; break;
            }
        } catch (...) {
            v.kind = TK_NONE;
        }
        return v;
    }

    static AppliedAnnotationSeq collect_applied_annotations(const std::vector<AnnotationDescriptor>& anns,
                                                            EquivalenceKind ek,
                                                            const IdentifierMap& id_map) {
        AppliedAnnotationSeq seq;
        for (const auto& ad : anns) {
            if (!ad.type || is_plain_collection_allowed_annotation(ad)) continue;
            AppliedAnnotation aa;
            aa.annotation_typeid = resolve_identifier_with_map(ad.type, ek, id_map);
            for (const auto& [pname, pval] : ad.parameters) {
                AppliedAnnotationParameter aap;
                aap.paramname_hash = Md5Hasher::compute_name_hash(pname);
                DynamicTypeMemberPtr pm;
                if (ad.type->get_member_by_name(pm, pname) == ReturnCode_t::RETCODE_OK) {
                    aap.value = parse_ann_param_literal(pm->descriptor().type, pval);
                } else {
                    aap.value.kind = TK_STRING8;
                    aap.value.str8_val = pval;
                }
                aa.param_seq.push_back(std::move(aap));
            }
            // Clause 7.3.4.5: AppliedAnnotationParameterSeq sorted by paramname_hash
            std::sort(aa.param_seq.begin(), aa.param_seq.end(),
                      [](const AppliedAnnotationParameter& a, const AppliedAnnotationParameter& b) {
                          return a.paramname_hash < b.paramname_hash;
                      });
            seq.push_back(std::move(aa));
        }
        // Clause 7.3.4.5: AppliedAnnotationSeq sorted by annotation_typeid
        std::sort(seq.begin(), seq.end(),
                  [](const AppliedAnnotation& a, const AppliedAnnotation& b) {
                      return to_key_string(a.annotation_typeid) < to_key_string(b.annotation_typeid);
                  });
        return seq;
    }

    static AppliedAnnotationSeq collect_type_annotations(const DynamicTypePtr& t,
                                                         EquivalenceKind ek,
                                                         const IdentifierMap& id_map) {
        std::vector<AnnotationDescriptor> anns;
        for (uint32_t i = 0; i < t->get_annotation_count(); ++i) {
            AnnotationDescriptor ad;
            if (t->get_annotation(ad, i) == ReturnCode_t::RETCODE_OK) anns.push_back(std::move(ad));
        }
        return collect_applied_annotations(anns, ek, id_map);
    }

    static AppliedAnnotationSeq collect_member_annotations(const DynamicTypeMemberPtr& m,
                                                           EquivalenceKind ek,
                                                           const IdentifierMap& id_map) {
        std::vector<AnnotationDescriptor> anns;
        for (uint32_t i = 0; i < m->get_annotation_count(); ++i) {
            AnnotationDescriptor ad;
            if (m->get_annotation(ad, i) == ReturnCode_t::RETCODE_OK) anns.push_back(std::move(ad));
        }
        return collect_applied_annotations(anns, ek, id_map);
    }

    static TypeObject build_type_object_with_map(const DynamicTypePtr& t,
                                                 EquivalenceKind ek,
                                                 const IdentifierMap& id_map) {
        TypeObject obj;
        obj.kind = ek;
        const TypeKind k = t->get_kind();

        if (ek == EK_MINIMAL) {
            obj.minimal.kind = k;
            switch (k) {
                case TK_ALIAS:
                    obj.minimal.alias_type.alias_flags = 0;
                    obj.minimal.alias_type.related_flags = 0;
                    obj.minimal.alias_type.related_type =
                        resolve_identifier_with_map(t->descriptor().base_type, ek, id_map);
                    break;
                case TK_ANNOTATION:
                    obj.minimal.annotation_type.annotation_flag = 0;
                    for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                        DynamicTypeMemberPtr m; t->get_member_by_index(m, i);
                        MinimalAnnotationParameter ap;
                        ap.member_type_id = resolve_identifier_with_map(m->descriptor().type, ek, id_map);
                        ap.member_flags = 0;
                        ap.name_hash = m->descriptor().name_hash;
                        ap.default_value.kind = TK_NONE;
                        obj.minimal.annotation_type.members.push_back(std::move(ap));
                    }
                    std::sort(obj.minimal.annotation_type.members.begin(),
                              obj.minimal.annotation_type.members.end(),
                              [](const MinimalAnnotationParameter& a, const MinimalAnnotationParameter& b) {
                                  return a.name_hash < b.name_hash;
                              });
                    break;
                case TK_STRUCTURE:
                    obj.minimal.struct_type.struct_flags = encode_type_flags(t->descriptor().extensibility_kind, false);
                    if (t->descriptor().base_type) {
                        obj.minimal.struct_type.base_type =
                            resolve_identifier_with_map(t->descriptor().base_type, ek, id_map);
                    }
                    for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                        DynamicTypeMemberPtr m; t->get_member_by_index(m, i);
                        MinimalStructMember mm;
                        mm.member_id = m->get_id();
                        mm.member_flags = encode_member_flags(m->descriptor()) & MemberFlagBits::MINIMAL_MASK;
                        mm.member_type_id = resolve_identifier_with_map(m->descriptor().type, ek, id_map);
                        mm.name_hash = m->descriptor().name_hash;
                        obj.minimal.struct_type.members.push_back(std::move(mm));
                    }
                    break;
                case TK_UNION:
                    obj.minimal.union_type.union_flags = encode_type_flags(t->descriptor().extensibility_kind, false);
                    obj.minimal.union_type.discriminator_flags = t->descriptor().is_discriminator_key ? MemberFlagBits::IS_KEY : 0;
                    obj.minimal.union_type.discriminator_type_id =
                        resolve_identifier_with_map(t->descriptor().discriminator_type, ek, id_map);
                    for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                        DynamicTypeMemberPtr m; t->get_member_by_index(m, i);
                        MinimalUnionMember um;
                        um.member_id = m->get_id();
                        um.member_flags = encode_member_flags(m->descriptor());
                        um.type_id = resolve_identifier_with_map(m->descriptor().type, ek, id_map);
                        um.labels = m->descriptor().label;
                        std::sort(um.labels.begin(), um.labels.end());
                        um.name_hash = m->descriptor().name_hash;
                        obj.minimal.union_type.members.push_back(std::move(um));
                    }
                    std::sort(obj.minimal.union_type.members.begin(), obj.minimal.union_type.members.end(),
                              [](const MinimalUnionMember& a, const MinimalUnionMember& b) {
                                  return a.member_id < b.member_id;
                              });
                    break;
                case TK_BITSET:
                    obj.minimal.bitset_type.bitset_flags = 0;
                    for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                        DynamicTypeMemberPtr m; t->get_member_by_index(m, i);
                        MinimalBitfield bf;
                        bf.position = static_cast<uint16_t>(m->get_id());
                        bf.flags = 0;
                        bf.bitcount = m->descriptor().bitfield_bits > 0 ? m->descriptor().bitfield_bits : 1u;
                        bf.holder_type = m->descriptor().type ? m->descriptor().type->resolve_alias()->get_kind() : TK_UINT32;
                        bf.name_hash = m->descriptor().name_hash;
                        obj.minimal.bitset_type.fields.push_back(bf);
                    }
                    std::sort(obj.minimal.bitset_type.fields.begin(), obj.minimal.bitset_type.fields.end(),
                              [](const MinimalBitfield& a, const MinimalBitfield& b) { return a.position < b.position; });
                    break;
                case TK_SEQUENCE:
                    obj.minimal.sequence_type.collection_flag = 0;
                    obj.minimal.sequence_type.bound = t->descriptor().bound.empty() ? 0u : t->descriptor().bound[0];
                    obj.minimal.sequence_type.element_flags = t->descriptor().element_flags;
                    obj.minimal.sequence_type.element_type =
                        resolve_identifier_with_map(t->descriptor().element_type, ek, id_map);
                    break;
                case TK_ARRAY:
                    obj.minimal.array_type.collection_flag = 0;
                    obj.minimal.array_type.bound_seq = t->descriptor().bound;
                    obj.minimal.array_type.element_flags = t->descriptor().element_flags;
                    obj.minimal.array_type.element_type =
                        resolve_identifier_with_map(t->descriptor().element_type, ek, id_map);
                    break;
                case TK_MAP:
                    obj.minimal.map_type.collection_flag = 0;
                    obj.minimal.map_type.bound = t->descriptor().bound.empty() ? 0u : t->descriptor().bound[0];
                    obj.minimal.map_type.key_flags = t->descriptor().key_flags;
                    obj.minimal.map_type.key_type =
                        resolve_identifier_with_map(t->descriptor().key_element_type, ek, id_map);
                    obj.minimal.map_type.element_flags = t->descriptor().element_flags;
                    obj.minimal.map_type.element_type =
                        resolve_identifier_with_map(t->descriptor().element_type, ek, id_map);
                    break;
                case TK_ENUM:
                    obj.minimal.enumerated_type.enum_flags = 0;
                    obj.minimal.enumerated_type.bit_bound =
                        static_cast<uint16_t>(t->descriptor().bound.empty() ? 32u : t->descriptor().bound[0]);
                    for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                        DynamicTypeMemberPtr m; t->get_member_by_index(m, i);
                        MinimalEnumeratedLiteral lit;
                        lit.value = static_cast<int32_t>(m->get_id());
                        lit.flags = m->descriptor().is_default_label ? MemberFlagBits::IS_DEFAULT : 0;
                        lit.name_hash = m->descriptor().name_hash;
                        obj.minimal.enumerated_type.literals.push_back(lit);
                    }
                    std::sort(obj.minimal.enumerated_type.literals.begin(),
                              obj.minimal.enumerated_type.literals.end(),
                              [](const MinimalEnumeratedLiteral& a, const MinimalEnumeratedLiteral& b) {
                                  return a.value < b.value;
                              });
                    break;
                case TK_BITMASK:
                    obj.minimal.bitmask_type.bitmask_flags = 0;
                    obj.minimal.bitmask_type.bit_bound =
                        static_cast<uint16_t>(t->descriptor().bound.empty() ? 32u : t->descriptor().bound[0]);
                    for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                        DynamicTypeMemberPtr m; t->get_member_by_index(m, i);
                        MinimalBitflag bf;
                        bf.position = static_cast<uint16_t>(m->get_id());
                        bf.flags = 0;
                        bf.name_hash = m->descriptor().name_hash;
                        obj.minimal.bitmask_type.flags.push_back(bf);
                    }
                    std::sort(obj.minimal.bitmask_type.flags.begin(), obj.minimal.bitmask_type.flags.end(),
                              [](const MinimalBitflag& a, const MinimalBitflag& b) { return a.position < b.position; });
                    break;
                default:
                    break;
            }
        } else {
            obj.complete.kind = k;
            obj.complete.has_unsupported_builtin_annotations = has_unsupported_complete_annotations(t);
            const auto type_anns = collect_type_annotations(t, ek, id_map);
            switch (k) {
                case TK_ALIAS:
                    obj.complete.alias_type.alias_flags = 0;
                    obj.complete.alias_type.type_name = t->get_name();
                    obj.complete.alias_type.type_ann_custom = type_anns;
                    obj.complete.alias_type.related_flags = 0;
                    obj.complete.alias_type.related_type =
                        resolve_identifier_with_map(t->descriptor().base_type, ek, id_map);
                    break;
                case TK_ANNOTATION:
                    obj.complete.annotation_type.annotation_flag = 0;
                    obj.complete.annotation_type.annotation_name = t->get_name();
                    for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                        DynamicTypeMemberPtr m; t->get_member_by_index(m, i);
                        CompleteAnnotationParameter ap;
                        ap.member_type_id = resolve_identifier_with_map(m->descriptor().type, ek, id_map);
                        ap.member_flags = 0;
                        ap.name = m->get_name();
                        ap.default_value.kind = TK_NONE;
                        obj.complete.annotation_type.members.push_back(std::move(ap));
                    }
                    break;
                case TK_STRUCTURE:
                    obj.complete.struct_type.struct_flags =
                        encode_type_flags(t->descriptor().extensibility_kind, t->descriptor().is_nested);
                    obj.complete.struct_type.type_name = t->get_name();
                    obj.complete.struct_type.ann_custom = type_anns;
                    if (t->descriptor().base_type) {
                        obj.complete.struct_type.base_type =
                            resolve_identifier_with_map(t->descriptor().base_type, ek, id_map);
                    }
                    for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                        DynamicTypeMemberPtr m; t->get_member_by_index(m, i);
                        CompleteStructMember cm;
                        cm.member_id = m->get_id();
                        cm.member_flags = encode_member_flags(m->descriptor());
                        cm.member_type_id = resolve_identifier_with_map(m->descriptor().type, ek, id_map);
                        cm.name = m->get_name();
                        cm.ann_custom = collect_member_annotations(m, ek, id_map);
                        obj.complete.struct_type.members.push_back(std::move(cm));
                    }
                    break;
                case TK_UNION:
                    obj.complete.union_type.union_flags =
                        encode_type_flags(t->descriptor().extensibility_kind, t->descriptor().is_nested);
                    obj.complete.union_type.discriminator_flags = t->descriptor().is_discriminator_key ? MemberFlagBits::IS_KEY : 0;
                    obj.complete.union_type.type_name = t->get_name();
                    obj.complete.union_type.ann_custom = type_anns;
                    obj.complete.union_type.discriminator_type_id =
                        resolve_identifier_with_map(t->descriptor().discriminator_type, ek, id_map);
                    for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                        DynamicTypeMemberPtr m; t->get_member_by_index(m, i);
                        CompleteUnionMember cu;
                        cu.member_id = m->get_id();
                        cu.member_flags = encode_member_flags(m->descriptor());
                        cu.type_id = resolve_identifier_with_map(m->descriptor().type, ek, id_map);
                        cu.labels = m->descriptor().label;
                        std::sort(cu.labels.begin(), cu.labels.end());
                        cu.name = m->get_name();
                        cu.ann_custom = collect_member_annotations(m, ek, id_map);
                        obj.complete.union_type.members.push_back(std::move(cu));
                    }
                    break;
                case TK_BITSET:
                    obj.complete.bitset_type.bitset_flags = 0;
                    obj.complete.bitset_type.type_name = t->get_name();
                    obj.complete.bitset_type.ann_custom = type_anns;
                    for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                        DynamicTypeMemberPtr m; t->get_member_by_index(m, i);
                        CompleteBitfield bf;
                        bf.position = static_cast<uint16_t>(m->get_id());
                        bf.flags = 0;
                        bf.bitcount = m->descriptor().bitfield_bits > 0 ? m->descriptor().bitfield_bits : 1u;
                        bf.holder_type = m->descriptor().type ? m->descriptor().type->resolve_alias()->get_kind() : TK_UINT32;
                        bf.name = m->get_name();
                        bf.ann_custom = collect_member_annotations(m, ek, id_map);
                        obj.complete.bitset_type.fields.push_back(std::move(bf));
                    }
                    std::sort(obj.complete.bitset_type.fields.begin(), obj.complete.bitset_type.fields.end(),
                              [](const CompleteBitfield& a, const CompleteBitfield& b) { return a.position < b.position; });
                    break;
                case TK_SEQUENCE:
                    obj.complete.sequence_type.collection_flag = 0;
                    obj.complete.sequence_type.bound = t->descriptor().bound.empty() ? 0u : t->descriptor().bound[0];
                    obj.complete.sequence_type.type_name = t->get_name();
                    obj.complete.sequence_type.type_ann_custom = type_anns;
                    obj.complete.sequence_type.element_flags = t->descriptor().element_flags;
                    obj.complete.sequence_type.element_type =
                        resolve_identifier_with_map(t->descriptor().element_type, ek, id_map);
                    break;
                case TK_ARRAY:
                    obj.complete.array_type.collection_flag = 0;
                    obj.complete.array_type.bound_seq = t->descriptor().bound;
                    obj.complete.array_type.type_name = t->get_name();
                    obj.complete.array_type.type_ann_custom = type_anns;
                    obj.complete.array_type.element_flags = t->descriptor().element_flags;
                    obj.complete.array_type.element_type =
                        resolve_identifier_with_map(t->descriptor().element_type, ek, id_map);
                    break;
                case TK_MAP:
                    obj.complete.map_type.collection_flag = 0;
                    obj.complete.map_type.bound = t->descriptor().bound.empty() ? 0u : t->descriptor().bound[0];
                    obj.complete.map_type.type_name = t->get_name();
                    obj.complete.map_type.type_ann_custom = type_anns;
                    obj.complete.map_type.key_flags = t->descriptor().key_flags;
                    obj.complete.map_type.key_type =
                        resolve_identifier_with_map(t->descriptor().key_element_type, ek, id_map);
                    obj.complete.map_type.element_flags = t->descriptor().element_flags;
                    obj.complete.map_type.element_type =
                        resolve_identifier_with_map(t->descriptor().element_type, ek, id_map);
                    break;
                case TK_ENUM:
                    obj.complete.enumerated_type.enum_flags = 0;
                    obj.complete.enumerated_type.bit_bound =
                        static_cast<uint16_t>(t->descriptor().bound.empty() ? 32u : t->descriptor().bound[0]);
                    obj.complete.enumerated_type.type_name = t->get_name();
                    obj.complete.enumerated_type.ann_custom = type_anns;
                    for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                        DynamicTypeMemberPtr m; t->get_member_by_index(m, i);
                        CompleteEnumeratedLiteral lit;
                        lit.value = static_cast<int32_t>(m->get_id());
                        lit.flags = m->descriptor().is_default_label ? MemberFlagBits::IS_DEFAULT : 0;
                        lit.name = m->get_name();
                        lit.ann_custom = collect_member_annotations(m, ek, id_map);
                        obj.complete.enumerated_type.literals.push_back(std::move(lit));
                    }
                    std::sort(obj.complete.enumerated_type.literals.begin(),
                              obj.complete.enumerated_type.literals.end(),
                              [](const CompleteEnumeratedLiteral& a, const CompleteEnumeratedLiteral& b) {
                                  return a.value < b.value;
                              });
                    break;
                case TK_BITMASK:
                    obj.complete.bitmask_type.bitmask_flags = 0;
                    obj.complete.bitmask_type.bit_bound =
                        static_cast<uint16_t>(t->descriptor().bound.empty() ? 32u : t->descriptor().bound[0]);
                    obj.complete.bitmask_type.type_name = t->get_name();
                    obj.complete.bitmask_type.ann_custom = type_anns;
                    for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                        DynamicTypeMemberPtr m; t->get_member_by_index(m, i);
                        CompleteBitflag bf;
                        bf.position = static_cast<uint16_t>(m->get_id());
                        bf.flags = 0;
                        bf.name = m->get_name();
                        bf.ann_custom = collect_member_annotations(m, ek, id_map);
                        obj.complete.bitmask_type.flags.push_back(std::move(bf));
                    }
                    std::sort(obj.complete.bitmask_type.flags.begin(), obj.complete.bitmask_type.flags.end(),
                              [](const CompleteBitflag& a, const CompleteBitflag& b) { return a.position < b.position; });
                    break;
                default:
                    break;
            }
        }
        return obj;
    }

    static uint16_t encode_type_flags(ExtensibilityKind ext, bool is_nested) {
        uint16_t f = 0;
        switch (ext) {
            case ExtensibilityKind::FINAL:      f = (1u << 0); break;
            case ExtensibilityKind::APPENDABLE: f = (1u << 1); break;
            case ExtensibilityKind::MUTABLE:    f = (1u << 2); break;
        }
        if (is_nested) f |= (1u << 3);
        return f;
    }

    static uint16_t encode_member_flags(const MemberDescriptor& d) {
        uint16_t f = 0;
        if (d.try_construct_kind == TryConstructKind::DISCARD)     f |= MemberFlagBits::TRY_CONSTRUCT1;
        if (d.try_construct_kind == TryConstructKind::USE_DEFAULT) f |= MemberFlagBits::TRY_CONSTRUCT2;
        if (d.try_construct_kind == TryConstructKind::TRIM)        f |= (MemberFlagBits::TRY_CONSTRUCT1 | MemberFlagBits::TRY_CONSTRUCT2);
        if (d.is_shared)          f |= MemberFlagBits::IS_EXTERNAL;
        if (d.is_optional)        f |= MemberFlagBits::IS_OPTIONAL;
        if (d.is_must_understand) f |= MemberFlagBits::IS_MUST_UNDERSTAND;
        if (d.is_key)             f |= MemberFlagBits::IS_KEY;
        if (d.is_default_label)   f |= MemberFlagBits::IS_DEFAULT;
        return f;
    }

    static void write_string(const std::string& s, Xcdr2Buffer& buf) {
        buf.write_scalar<uint32_t>(static_cast<uint32_t>(s.size() + 1));
        buf.write_bytes(reinterpret_cast<const uint8_t*>(s.data()), s.size());
        buf.write_byte(0x00);
    }

    static bool read_string(Xcdr2Buffer& buf, std::string& s) {
        uint32_t len = 0;
        if (!buf.read_scalar(len) || len == 0 || len > buf.remaining()) return false;
        s.assign(len - 1, '\0');
        for (uint32_t i = 0; i < len - 1; ++i) {
            uint8_t c = 0;
            if (!buf.read_byte(c)) return false;
            s[i] = static_cast<char>(c);
        }
        uint8_t nul = 0;
        return buf.read_byte(nul) && nul == 0x00;
    }

    static void write_plain_collection_header(const PlainCollectionHeader& h, Xcdr2Buffer& buf) {
        buf.write_scalar<uint8_t>(h.equiv_kind);
        buf.write_scalar<uint16_t>(h.element_flags);
    }

    static bool read_plain_collection_header(Xcdr2Buffer& buf, PlainCollectionHeader& h) {
        return buf.read_scalar(h.equiv_kind) && buf.read_scalar(h.element_flags);
    }

    // Helper for APPENDABLE struct DHEADER write / scoped read
    template <typename Fn>
    static void write_appendable(Xcdr2Buffer& buf, Fn&& fn) {
        const size_t dh = buf.reserve_u32();
        const size_t start = buf.position();
        fn();
        buf.patch_u32(dh, static_cast<uint32_t>(buf.position() - start));
    }

    template <typename Fn>
    static bool read_appendable(Xcdr2Buffer& buf, Fn&& fn) {
        uint32_t dh = 0;
        if (!buf.read_scalar(dh) || dh > buf.remaining()) return false;
        const size_t end = buf.position() + dh;
        Xcdr2Buffer::ScopedReadLimit guard(buf, end);
        if (!guard.valid()) return false;
        if (!fn()) return false;
        if (buf.position() > end) return false;
        if (buf.position() < end && !buf.skip(end - buf.position())) return false;
        return true;
    }

    static void write_applied_annotation_seq(const AppliedAnnotationSeq& seq, Xcdr2Buffer& buf) {
        // Non-primitive sequence -> DHEADER + length + elements
        write_appendable(buf, [&] {
            buf.write_scalar<uint32_t>(static_cast<uint32_t>(seq.size()));
            for (const auto& aa : seq) {
                // AppliedAnnotation: @extensibility(APPENDABLE) @nested
                write_appendable(buf, [&] {
                    serialize_type_identifier(aa.annotation_typeid, buf);
                    if (aa.param_seq.empty()) {
                        buf.write_scalar<uint8_t>(0); // @optional param_seq absent
                    } else {
                        buf.write_scalar<uint8_t>(1);
                        write_appendable(buf, [&] {
                            buf.write_scalar<uint32_t>(static_cast<uint32_t>(aa.param_seq.size()));
                            for (const auto& p : aa.param_seq) {
                                // AppliedAnnotationParameter: @extensibility(APPENDABLE) @nested
                                write_appendable(buf, [&] {
                                    for (uint8_t b : p.paramname_hash) buf.write_byte(b);
                                    write_ann_param_value(p.value, buf);
                                });
                            }
                        });
                    }
                });
            }
        });
    }

    static bool read_applied_annotation_seq(Xcdr2Buffer& buf, AppliedAnnotationSeq& seq) {
        seq.clear();
        return read_appendable(buf, [&] {
            uint32_t cnt = 0;
            if (!buf.read_scalar(cnt)) return false;
            if (cnt > buf.remaining()) return false;
            seq.resize(cnt);
            for (uint32_t i = 0; i < cnt; ++i) {
                if (!read_appendable(buf, [&] {
                    auto& aa = seq[i];
                    if (!deserialize_type_identifier(buf, aa.annotation_typeid)) return false;
                    uint8_t has_params = 0;
                    if (!buf.read_scalar(has_params)) return false;
                    if (has_params) {
                        return read_appendable(buf, [&] {
                            uint32_t pcnt = 0;
                            if (!buf.read_scalar(pcnt) || pcnt > buf.remaining()) return false;
                            aa.param_seq.resize(pcnt);
                            for (uint32_t j = 0; j < pcnt; ++j) {
                                if (!read_appendable(buf, [&] {
                                    auto& p = aa.param_seq[j];
                                    for (uint8_t& b : p.paramname_hash) if (!buf.read_byte(b)) return false;
                                    return read_ann_param_value(buf, p.value);
                                })) return false;
                            }
                            return true;
                        });
                    }
                    return true;
                })) return false;
            }
            return true;
        });
    }

    static void write_optional_custom_annotations(const AppliedAnnotationSeq& seq, Xcdr2Buffer& buf) {
        if (seq.empty()) {
            buf.write_scalar<uint8_t>(0);
        } else {
            buf.write_scalar<uint8_t>(1);
            write_applied_annotation_seq(seq, buf);
        }
    }

    static bool read_optional_builtin_and_custom_annotations(Xcdr2Buffer& buf, AppliedAnnotationSeq& out_custom) {
        uint8_t has_builtin = 0;
        if (!buf.read_scalar(has_builtin)) return false;
        if (has_builtin) return false; // Explicit error: AppliedBuiltin*Annotations not yet decoded
        uint8_t has_custom = 0;
        if (!buf.read_scalar(has_custom)) return false;
        if (has_custom) {
            return read_applied_annotation_seq(buf, out_custom);
        }
        out_custom.clear();
        return true;
    }

    static void write_complete_type_detail(const ObjectName& type_name,
                                           const AppliedAnnotationSeq& ann_custom,
                                           Xcdr2Buffer& buf) {
        buf.write_scalar<uint8_t>(0); // @optional ann_builtin absent
        write_optional_custom_annotations(ann_custom, buf);
        write_string(type_name, buf);
    }

    static bool read_complete_type_detail(Xcdr2Buffer& buf,
                                          ObjectName& type_name,
                                          AppliedAnnotationSeq& ann_custom) {
        if (!read_optional_builtin_and_custom_annotations(buf, ann_custom)) return false;
        return read_string(buf, type_name);
    }

    static void write_complete_member_detail(const ObjectName& member_name,
                                             const AppliedAnnotationSeq& ann_custom,
                                             Xcdr2Buffer& buf) {
        write_string(member_name, buf);
        buf.write_scalar<uint8_t>(0); // @optional ann_builtin absent
        write_optional_custom_annotations(ann_custom, buf);
    }

    static bool read_complete_member_detail(Xcdr2Buffer& buf,
                                            ObjectName& member_name,
                                            AppliedAnnotationSeq& ann_custom) {
        if (!read_string(buf, member_name)) return false;
        return read_optional_builtin_and_custom_annotations(buf, ann_custom);
    }

    static void write_ann_param_value(const AnnotationParameterValue& v, Xcdr2Buffer& buf) {
        buf.write_scalar<uint8_t>(v.kind);
        switch (v.kind) {
            case TK_BOOLEAN: buf.write_scalar<uint8_t>(v.bool_val ? 1 : 0); break;
            case TK_BYTE:
            case TK_UINT8:   buf.write_scalar<uint8_t>(v.u8_val); break;
            case TK_INT8:    buf.write_scalar<int8_t>(v.i8_val); break;
            case TK_INT16:   buf.write_scalar<int16_t>(v.i16_val); break;
            case TK_UINT16:  buf.write_scalar<uint16_t>(v.u16_val); break;
            case TK_INT32:
            case TK_ENUM:    buf.write_scalar<int32_t>(v.i32_val); break;
            case TK_UINT32:  buf.write_scalar<uint32_t>(v.u32_val); break;
            case TK_INT64:   buf.write_scalar<int64_t>(v.i64_val); break;
            case TK_UINT64:  buf.write_scalar<uint64_t>(v.u64_val); break;
            case TK_FLOAT32: buf.write_scalar<float>(v.f32_val); break;
            case TK_FLOAT64: buf.write_scalar<double>(v.f64_val); break;
            case TK_CHAR8:   buf.write_scalar<char>(v.char8_val); break;
            case TK_CHAR16:  buf.write_scalar<uint16_t>(static_cast<uint16_t>(v.char16_val)); break;
            case TK_STRING8: write_string(v.str8_val, buf); break;
            case TK_STRING16:
                buf.write_scalar<uint32_t>(static_cast<uint32_t>(v.str16_val.size() * 2));
                for (char16_t c : v.str16_val) buf.write_scalar<uint16_t>(static_cast<uint16_t>(c));
                break;
            default:
                // default: ExtendedAnnotationParameterValue (@mutable -> DHEADER=0)
                buf.write_scalar<uint32_t>(0u);
                break;
        }
    }

    static bool read_ann_param_value(Xcdr2Buffer& buf, AnnotationParameterValue& v) {
        v = AnnotationParameterValue{};
        if (!buf.read_scalar(v.kind)) return false;
        switch (v.kind) {
            case TK_BOOLEAN: { uint8_t b = 0; if (!buf.read_scalar(b)) return false; v.bool_val = (b != 0); return true; }
            case TK_BYTE:
            case TK_UINT8:   return buf.read_scalar(v.u8_val);
            case TK_INT8:    return buf.read_scalar(v.i8_val);
            case TK_INT16:   return buf.read_scalar(v.i16_val);
            case TK_UINT16:  return buf.read_scalar(v.u16_val);
            case TK_INT32:
            case TK_ENUM:    return buf.read_scalar(v.i32_val);
            case TK_UINT32:  return buf.read_scalar(v.u32_val);
            case TK_INT64:   return buf.read_scalar(v.i64_val);
            case TK_UINT64:  return buf.read_scalar(v.u64_val);
            case TK_FLOAT32: return buf.read_scalar(v.f32_val);
            case TK_FLOAT64: return buf.read_scalar(v.f64_val);
            case TK_CHAR8:   return buf.read_scalar(v.char8_val);
            case TK_CHAR16:  { uint16_t c = 0; if (!buf.read_scalar(c)) return false; v.char16_val = static_cast<char16_t>(c); return true; }
            case TK_STRING8: return read_string(buf, v.str8_val);
            case TK_STRING16: {
                uint32_t blen = 0;
                if (!buf.read_scalar(blen) || (blen % 2) != 0 || blen > buf.remaining()) return false;
                v.str16_val.resize(blen / 2);
                for (size_t i = 0; i < v.str16_val.size(); ++i) {
                    uint16_t c = 0; if (!buf.read_scalar(c)) return false;
                    v.str16_val[i] = static_cast<char16_t>(c);
                }
                return true;
            }
            default: {
                uint32_t dh = 0;
                if (!buf.read_scalar(dh) || dh > buf.remaining()) return false;
                return buf.skip(dh);
            }
        }
    }

    // -------------------------------------------------------------------------
    // MinimalTypeObject Body Codec (All 10 Types + Extended)
    // -------------------------------------------------------------------------
    static void serialize_minimal_type_object_body(const MinimalTypeObject& obj, Xcdr2Buffer& buf) {
        buf.write_scalar<uint8_t>(obj.kind);
        switch (obj.kind) {
            case TK_ALIAS: {
                const auto& a = obj.alias_type;
                buf.write_scalar<uint16_t>(a.alias_flags);
                write_appendable(buf, [] {}); // MinimalAliasHeader (empty)
                write_appendable(buf, [&] {   // MinimalAliasBody
                    buf.write_scalar<uint16_t>(a.related_flags);
                    serialize_type_identifier(a.related_type, buf);
                });
                break;
            }
            case TK_ANNOTATION: {
                const auto& an = obj.annotation_type;
                buf.write_scalar<uint16_t>(an.annotation_flag);
                write_appendable(buf, [] {}); // MinimalAnnotationHeader (empty)
                write_appendable(buf, [&] {   // MinimalAnnotationParameterSeq
                    buf.write_scalar<uint32_t>(static_cast<uint32_t>(an.members.size()));
                    for (const auto& m : an.members) {
                        write_appendable(buf, [&] {
                            // Annex B CommonAnnotationParameter: 1. member_flags, 2. member_type_id
                            buf.write_scalar<uint16_t>(m.member_flags);
                            serialize_type_identifier(m.member_type_id, buf);
                            // 3. name_hash, 4. default_value
                            for (uint8_t b : m.name_hash) buf.write_byte(b);
                            write_ann_param_value(m.default_value, buf);
                        });
                    }
                });
                break;
            }
            case TK_STRUCTURE: {
                const auto& st = obj.struct_type;
                buf.write_scalar<uint16_t>(st.struct_flags);
                write_appendable(buf, [&] { serialize_type_identifier(st.base_type, buf); });
                write_appendable(buf, [&] {
                    buf.write_scalar<uint32_t>(static_cast<uint32_t>(st.members.size()));
                    for (const auto& m : st.members) {
                        write_appendable(buf, [&] {
                            buf.write_scalar<uint32_t>(m.member_id);
                            buf.write_scalar<uint16_t>(m.member_flags);
                            serialize_type_identifier(m.member_type_id, buf);
                            for (uint8_t b : m.name_hash) buf.write_byte(b);
                        });
                    }
                });
                break;
            }
            case TK_UNION: {
                const auto& ut = obj.union_type;
                buf.write_scalar<uint16_t>(ut.union_flags);
                write_appendable(buf, [] {}); // MinimalUnionHeader
                write_appendable(buf, [&] {   // MinimalDiscriminatorMember
                    buf.write_scalar<uint16_t>(ut.discriminator_flags);
                    serialize_type_identifier(ut.discriminator_type_id, buf);
                });
                write_appendable(buf, [&] {   // MinimalUnionMemberSeq
                    buf.write_scalar<uint32_t>(static_cast<uint32_t>(ut.members.size()));
                    for (const auto& m : ut.members) {
                        write_appendable(buf, [&] {
                            buf.write_scalar<uint32_t>(m.member_id);
                            buf.write_scalar<uint16_t>(m.member_flags);
                            serialize_type_identifier(m.type_id, buf);
                            buf.write_scalar<uint32_t>(static_cast<uint32_t>(m.labels.size()));
                            for (int32_t lbl : m.labels) buf.write_scalar<int32_t>(lbl);
                            for (uint8_t b : m.name_hash) buf.write_byte(b);
                        });
                    }
                });
                break;
            }
            case TK_BITSET: {
                // Annex B: MinimalBitsetType is @extensibility(APPENDABLE) @nested
                const auto& bs = obj.bitset_type;
                write_appendable(buf, [&] {
                    buf.write_scalar<uint16_t>(bs.bitset_flags);
                    write_appendable(buf, [] {}); // MinimalBitsetHeader
                    write_appendable(buf, [&] {   // MinimalBitfieldSeq
                        buf.write_scalar<uint32_t>(static_cast<uint32_t>(bs.fields.size()));
                        for (const auto& f : bs.fields) {
                            write_appendable(buf, [&] {
                                buf.write_scalar<uint16_t>(f.position);
                                buf.write_scalar<uint16_t>(f.flags);
                                buf.write_scalar<uint8_t>(f.bitcount);
                                buf.write_scalar<uint8_t>(f.holder_type);
                                for (uint8_t b : f.name_hash) buf.write_byte(b);
                            });
                        }
                    });
                });
                break;
            }
            case TK_SEQUENCE: {
                const auto& sq = obj.sequence_type;
                buf.write_scalar<uint16_t>(sq.collection_flag);
                write_appendable(buf, [&] { buf.write_scalar<uint32_t>(sq.bound); }); // MinimalCollectionHeader
                write_appendable(buf, [&] {                                           // MinimalCollectionElement
                    buf.write_scalar<uint16_t>(sq.element_flags);
                    serialize_type_identifier(sq.element_type, buf);
                });
                break;
            }
            case TK_ARRAY: {
                // MinimalArrayType: @extensibility(FINAL)
                const auto& ar = obj.array_type;
                buf.write_scalar<uint16_t>(ar.collection_flag);
                write_appendable(buf, [&] { // MinimalArrayHeader
                    buf.write_scalar<uint32_t>(static_cast<uint32_t>(ar.bound_seq.size()));
                    for (uint32_t b : ar.bound_seq) buf.write_scalar<uint32_t>(b);
                });
                write_appendable(buf, [&] { // MinimalCollectionElement
                    buf.write_scalar<uint16_t>(ar.element_flags);
                    serialize_type_identifier(ar.element_type, buf);
                });
                break;
            }
            case TK_MAP: {
                const auto& mp = obj.map_type;
                buf.write_scalar<uint16_t>(mp.collection_flag);
                write_appendable(buf, [&] { buf.write_scalar<uint32_t>(mp.bound); });
                write_appendable(buf, [&] {
                    buf.write_scalar<uint16_t>(mp.key_flags);
                    serialize_type_identifier(mp.key_type, buf);
                });
                write_appendable(buf, [&] {
                    buf.write_scalar<uint16_t>(mp.element_flags);
                    serialize_type_identifier(mp.element_type, buf);
                });
                break;
            }
            case TK_ENUM: {
                const auto& en = obj.enumerated_type;
                buf.write_scalar<uint16_t>(en.enum_flags);
                write_appendable(buf, [&] { buf.write_scalar<uint16_t>(en.bit_bound); });
                write_appendable(buf, [&] {
                    buf.write_scalar<uint32_t>(static_cast<uint32_t>(en.literals.size()));
                    for (const auto& lit : en.literals) {
                        write_appendable(buf, [&] {
                            write_appendable(buf, [&] { // CommonEnumeratedLiteral (@appendable in Annex B)
                                buf.write_scalar<int32_t>(lit.value);
                                buf.write_scalar<uint16_t>(lit.flags);
                            });
                            for (uint8_t b : lit.name_hash) buf.write_byte(b);
                        });
                    }
                });
                break;
            }
            case TK_BITMASK: {
                // MinimalBitmaskType: @extensibility(FINAL)
                const auto& bm = obj.bitmask_type;
                buf.write_scalar<uint16_t>(bm.bitmask_flags);
                write_appendable(buf, [&] { buf.write_scalar<uint16_t>(bm.bit_bound); });
                write_appendable(buf, [&] {
                    buf.write_scalar<uint32_t>(static_cast<uint32_t>(bm.flags.size()));
                    for (const auto& fl : bm.flags) {
                        write_appendable(buf, [&] {
                            buf.write_scalar<uint16_t>(fl.position);
                            buf.write_scalar<uint16_t>(fl.flags);
                            for (uint8_t b : fl.name_hash) buf.write_byte(b);
                        });
                    }
                });
                break;
            }
            default:
                // MinimalExtendedType (@mutable -> DHEADER=0)
                buf.write_scalar<uint32_t>(0u);
                break;
        }
    }

    static bool deserialize_minimal_type_object_body(Xcdr2Buffer& buf, MinimalTypeObject& obj) {
        obj = MinimalTypeObject{};
        if (!buf.read_scalar(obj.kind)) return false;

        switch (obj.kind) {
            case TK_ALIAS: {
                auto& a = obj.alias_type;
                if (!buf.read_scalar(a.alias_flags)) return false;
                if (!read_appendable(buf, [] { return true; })) return false;
                return read_appendable(buf, [&] {
                    return buf.read_scalar(a.related_flags) &&
                           deserialize_type_identifier(buf, a.related_type);
                });
            }
            case TK_ANNOTATION: {
                auto& an = obj.annotation_type;
                if (!buf.read_scalar(an.annotation_flag)) return false;
                if (!read_appendable(buf, [] { return true; })) return false;
                return read_appendable(buf, [&] {
                    uint32_t cnt = 0;
                    if (!buf.read_scalar(cnt)) return false;
                    an.members.resize(cnt);
                    for (uint32_t i = 0; i < cnt; ++i) {
                        if (!read_appendable(buf, [&] {
                            auto& m = an.members[i];
                            // Annex B CommonAnnotationParameter: 1. member_flags, 2. member_type_id
                            if (!buf.read_scalar(m.member_flags)) return false;
                            if (!deserialize_type_identifier(buf, m.member_type_id)) return false;
                            // 3. name_hash, 4. default_value
                            for (uint8_t& b : m.name_hash) if (!buf.read_byte(b)) return false;
                            return read_ann_param_value(buf, m.default_value);
                        })) return false;
                    }
                    return true;
                });
            }
            case TK_STRUCTURE: {
                auto& st = obj.struct_type;
                if (!buf.read_scalar(st.struct_flags)) return false;
                if (!read_appendable(buf, [&] { return deserialize_type_identifier(buf, st.base_type); })) return false;
                return read_appendable(buf, [&] {
                    uint32_t cnt = 0;
                    if (!buf.read_scalar(cnt)) return false;
                    st.members.resize(cnt);
                    for (uint32_t i = 0; i < cnt; ++i) {
                        if (!read_appendable(buf, [&] {
                            auto& m = st.members[i];
                            if (!buf.read_scalar(m.member_id)) return false;
                            if (!buf.read_scalar(m.member_flags)) return false;
                            if (!deserialize_type_identifier(buf, m.member_type_id)) return false;
                            for (uint8_t& b : m.name_hash) if (!buf.read_byte(b)) return false;
                            return true;
                        })) return false;
                    }
                    return true;
                });
            }
            case TK_UNION: {
                auto& ut = obj.union_type;
                if (!buf.read_scalar(ut.union_flags)) return false;
                if (!read_appendable(buf, [] { return true; })) return false;
                if (!read_appendable(buf, [&] {
                    return buf.read_scalar(ut.discriminator_flags) &&
                           deserialize_type_identifier(buf, ut.discriminator_type_id);
                })) return false;
                return read_appendable(buf, [&] {
                    uint32_t cnt = 0;
                    if (!buf.read_scalar(cnt)) return false;
                    ut.members.resize(cnt);
                    for (uint32_t i = 0; i < cnt; ++i) {
                        if (!read_appendable(buf, [&] {
                            auto& m = ut.members[i];
                            if (!buf.read_scalar(m.member_id)) return false;
                            if (!buf.read_scalar(m.member_flags)) return false;
                            if (!deserialize_type_identifier(buf, m.type_id)) return false;
                            uint32_t lcnt = 0;
                            if (!buf.read_scalar(lcnt) || lcnt > buf.remaining() / 4) return false;
                            m.labels.resize(lcnt);
                            for (uint32_t j = 0; j < lcnt; ++j) if (!buf.read_scalar(m.labels[j])) return false;
                            for (uint8_t& b : m.name_hash) if (!buf.read_byte(b)) return false;
                            return true;
                        })) return false;
                    }
                    return true;
                });
            }
            case TK_BITSET: {
                auto& bs = obj.bitset_type;
                return read_appendable(buf, [&] {
                    if (!buf.read_scalar(bs.bitset_flags)) return false;
                    if (!read_appendable(buf, [] { return true; })) return false;
                    return read_appendable(buf, [&] {
                        uint32_t cnt = 0;
                        if (!buf.read_scalar(cnt)) return false;
                        bs.fields.resize(cnt);
                        for (uint32_t i = 0; i < cnt; ++i) {
                            if (!read_appendable(buf, [&] {
                                auto& f = bs.fields[i];
                                if (!buf.read_scalar(f.position) || !buf.read_scalar(f.flags) ||
                                    !buf.read_scalar(f.bitcount) || !buf.read_scalar(f.holder_type)) return false;
                                for (uint8_t& b : f.name_hash) if (!buf.read_byte(b)) return false;
                                return true;
                            })) return false;
                        }
                        return true;
                    });
                });
            }
            case TK_SEQUENCE: {
                auto& sq = obj.sequence_type;
                if (!buf.read_scalar(sq.collection_flag)) return false;
                if (!read_appendable(buf, [&] { return buf.read_scalar(sq.bound); })) return false;
                return read_appendable(buf, [&] {
                    return buf.read_scalar(sq.element_flags) &&
                           deserialize_type_identifier(buf, sq.element_type);
                });
            }
            case TK_ARRAY: {
                auto& ar = obj.array_type;
                if (!buf.read_scalar(ar.collection_flag)) return false;
                if (!read_appendable(buf, [&] {
                    uint32_t cnt = 0;
                    if (!buf.read_scalar(cnt) || cnt > buf.remaining() / 4) return false;
                    ar.bound_seq.resize(cnt);
                    for (uint32_t i = 0; i < cnt; ++i) if (!buf.read_scalar(ar.bound_seq[i])) return false;
                    return true;
                })) return false;
                return read_appendable(buf, [&] {
                    return buf.read_scalar(ar.element_flags) &&
                           deserialize_type_identifier(buf, ar.element_type);
                });
            }
            case TK_MAP: {
                auto& mp = obj.map_type;
                if (!buf.read_scalar(mp.collection_flag)) return false;
                if (!read_appendable(buf, [&] { return buf.read_scalar(mp.bound); })) return false;
                if (!read_appendable(buf, [&] {
                    return buf.read_scalar(mp.key_flags) && deserialize_type_identifier(buf, mp.key_type);
                })) return false;
                return read_appendable(buf, [&] {
                    return buf.read_scalar(mp.element_flags) && deserialize_type_identifier(buf, mp.element_type);
                });
            }
            case TK_ENUM: {
                auto& en = obj.enumerated_type;
                if (!buf.read_scalar(en.enum_flags)) return false;
                if (!read_appendable(buf, [&] { return buf.read_scalar(en.bit_bound); })) return false;
                return read_appendable(buf, [&] {
                    uint32_t cnt = 0;
                    if (!buf.read_scalar(cnt)) return false;
                    en.literals.resize(cnt);
                    for (uint32_t i = 0; i < cnt; ++i) {
                        if (!read_appendable(buf, [&] {
                            auto& lit = en.literals[i];
                            if (!read_appendable(buf, [&] {
                                return buf.read_scalar(lit.value) && buf.read_scalar(lit.flags);
                            })) return false;
                            for (uint8_t& b : lit.name_hash) if (!buf.read_byte(b)) return false;
                            return true;
                        })) return false;
                    }
                    return true;
                });
            }
            case TK_BITMASK: {
                auto& bm = obj.bitmask_type;
                if (!buf.read_scalar(bm.bitmask_flags)) return false;
                if (!read_appendable(buf, [&] { return buf.read_scalar(bm.bit_bound); })) return false;
                return read_appendable(buf, [&] {
                    uint32_t cnt = 0;
                    if (!buf.read_scalar(cnt)) return false;
                    bm.flags.resize(cnt);
                    for (uint32_t i = 0; i < cnt; ++i) {
                        if (!read_appendable(buf, [&] {
                            auto& fl = bm.flags[i];
                            if (!buf.read_scalar(fl.position) || !buf.read_scalar(fl.flags)) return false;
                            for (uint8_t& b : fl.name_hash) if (!buf.read_byte(b)) return false;
                            return true;
                        })) return false;
                    }
                    return true;
                });
            }
            case TK_NONE:
                return false;
            default: {
                uint32_t dh = 0;
                if (!buf.read_scalar(dh) || dh > buf.remaining()) return false;
                obj.is_extended = true;
                return buf.skip(dh);
            }
        }
    }

    // -------------------------------------------------------------------------
    // CompleteTypeObject Body Codec (All 10 Types + Extended)
    // -------------------------------------------------------------------------
    static void serialize_complete_type_object_body(const CompleteTypeObject& obj, Xcdr2Buffer& buf) {
        buf.write_scalar<uint8_t>(obj.kind);
        switch (obj.kind) {
            case TK_ALIAS: {
                const auto& a = obj.alias_type;
                buf.write_scalar<uint16_t>(a.alias_flags);
                write_appendable(buf, [&] { write_complete_type_detail(a.type_name, a.type_ann_custom, buf); });
                write_appendable(buf, [&] {
                    buf.write_scalar<uint16_t>(a.related_flags);
                    serialize_type_identifier(a.related_type, buf);
                    buf.write_scalar<uint8_t>(0); // ann_builtin absent
                    write_optional_custom_annotations(a.body_ann_custom, buf);
                });
                break;
            }
            case TK_ANNOTATION: {
                const auto& an = obj.annotation_type;
                buf.write_scalar<uint16_t>(an.annotation_flag);
                write_appendable(buf, [&] { write_string(an.annotation_name, buf); });
                write_appendable(buf, [&] {
                    buf.write_scalar<uint32_t>(static_cast<uint32_t>(an.members.size()));
                    for (const auto& m : an.members) {
                        write_appendable(buf, [&] {
                            // Annex B CommonAnnotationParameter: 1. member_flags, 2. member_type_id
                            buf.write_scalar<uint16_t>(m.member_flags);
                            serialize_type_identifier(m.member_type_id, buf);
                            // 3. name, 4. default_value
                            write_string(m.name, buf);
                            write_ann_param_value(m.default_value, buf);
                        });
                    }
                });
                break;
            }
            case TK_STRUCTURE: {
                const auto& st = obj.struct_type;
                buf.write_scalar<uint16_t>(st.struct_flags);
                write_appendable(buf, [&] {
                    serialize_type_identifier(st.base_type, buf);
                    write_complete_type_detail(st.type_name, st.ann_custom, buf);
                });
                write_appendable(buf, [&] {
                    buf.write_scalar<uint32_t>(static_cast<uint32_t>(st.members.size()));
                    for (const auto& m : st.members) {
                        write_appendable(buf, [&] {
                            buf.write_scalar<uint32_t>(m.member_id);
                            buf.write_scalar<uint16_t>(m.member_flags);
                            serialize_type_identifier(m.member_type_id, buf);
                            write_complete_member_detail(m.name, m.ann_custom, buf);
                        });
                    }
                });
                break;
            }
            case TK_UNION: {
                const auto& ut = obj.union_type;
                buf.write_scalar<uint16_t>(ut.union_flags);
                write_appendable(buf, [&] { write_complete_type_detail(ut.type_name, ut.ann_custom, buf); });
                write_appendable(buf, [&] {
                    buf.write_scalar<uint16_t>(ut.discriminator_flags);
                    serialize_type_identifier(ut.discriminator_type_id, buf);
                    buf.write_scalar<uint8_t>(0);
                    write_optional_custom_annotations(ut.disc_ann_custom, buf);
                });
                write_appendable(buf, [&] {
                    buf.write_scalar<uint32_t>(static_cast<uint32_t>(ut.members.size()));
                    for (const auto& m : ut.members) {
                        write_appendable(buf, [&] {
                            buf.write_scalar<uint32_t>(m.member_id);
                            buf.write_scalar<uint16_t>(m.member_flags);
                            serialize_type_identifier(m.type_id, buf);
                            buf.write_scalar<uint32_t>(static_cast<uint32_t>(m.labels.size()));
                            for (int32_t lbl : m.labels) buf.write_scalar<int32_t>(lbl);
                            write_complete_member_detail(m.name, m.ann_custom, buf);
                        });
                    }
                });
                break;
            }
            case TK_BITSET: {
                // Annex B: CompleteBitsetType is @extensibility(APPENDABLE) @nested
                const auto& bs = obj.bitset_type;
                write_appendable(buf, [&] {
                    buf.write_scalar<uint16_t>(bs.bitset_flags);
                    write_appendable(buf, [&] { write_complete_type_detail(bs.type_name, bs.ann_custom, buf); });
                    write_appendable(buf, [&] {
                        buf.write_scalar<uint32_t>(static_cast<uint32_t>(bs.fields.size()));
                        for (const auto& f : bs.fields) {
                            write_appendable(buf, [&] {
                                buf.write_scalar<uint16_t>(f.position);
                                buf.write_scalar<uint16_t>(f.flags);
                                buf.write_scalar<uint8_t>(f.bitcount);
                                buf.write_scalar<uint8_t>(f.holder_type);
                                write_complete_member_detail(f.name, f.ann_custom, buf);
                            });
                        }
                    });
                });
                break;
            }
            case TK_SEQUENCE: {
                const auto& sq = obj.sequence_type;
                buf.write_scalar<uint16_t>(sq.collection_flag);
                write_appendable(buf, [&] {
                    buf.write_scalar<uint32_t>(sq.bound);
                    if (sq.type_name.empty() && sq.type_ann_custom.empty()) {
                        buf.write_scalar<uint8_t>(0); // @optional CompleteTypeDetail absent
                    } else {
                        buf.write_scalar<uint8_t>(1);
                        write_complete_type_detail(sq.type_name, sq.type_ann_custom, buf);
                    }
                });
                write_appendable(buf, [&] {
                    buf.write_scalar<uint16_t>(sq.element_flags);
                    serialize_type_identifier(sq.element_type, buf);
                    buf.write_scalar<uint8_t>(0);
                    write_optional_custom_annotations(sq.elem_ann_custom, buf);
                });
                break;
            }
            case TK_ARRAY: {
                // Annex B: CompleteArrayType is @extensibility(APPENDABLE)
                const auto& ar = obj.array_type;
                write_appendable(buf, [&] {
                    buf.write_scalar<uint16_t>(ar.collection_flag);
                    write_appendable(buf, [&] {
                        buf.write_scalar<uint32_t>(static_cast<uint32_t>(ar.bound_seq.size()));
                        for (uint32_t b : ar.bound_seq) buf.write_scalar<uint32_t>(b);
                        write_complete_type_detail(ar.type_name, ar.type_ann_custom, buf);
                    });
                    write_appendable(buf, [&] {
                        buf.write_scalar<uint16_t>(ar.element_flags);
                        serialize_type_identifier(ar.element_type, buf);
                        buf.write_scalar<uint8_t>(0);
                        write_optional_custom_annotations(ar.elem_ann_custom, buf);
                    });
                });
                break;
            }
            case TK_MAP: {
                const auto& mp = obj.map_type;
                buf.write_scalar<uint16_t>(mp.collection_flag);
                write_appendable(buf, [&] {
                    buf.write_scalar<uint32_t>(mp.bound);
                    if (mp.type_name.empty() && mp.type_ann_custom.empty()) {
                        buf.write_scalar<uint8_t>(0);
                    } else {
                        buf.write_scalar<uint8_t>(1);
                        write_complete_type_detail(mp.type_name, mp.type_ann_custom, buf);
                    }
                });
                write_appendable(buf, [&] {
                    buf.write_scalar<uint16_t>(mp.key_flags);
                    serialize_type_identifier(mp.key_type, buf);
                    buf.write_scalar<uint8_t>(0);
                    write_optional_custom_annotations(mp.key_ann_custom, buf);
                });
                write_appendable(buf, [&] {
                    buf.write_scalar<uint16_t>(mp.element_flags);
                    serialize_type_identifier(mp.element_type, buf);
                    buf.write_scalar<uint8_t>(0);
                    write_optional_custom_annotations(mp.elem_ann_custom, buf);
                });
                break;
            }
            case TK_ENUM: {
                const auto& en = obj.enumerated_type;
                buf.write_scalar<uint16_t>(en.enum_flags);
                write_appendable(buf, [&] {
                    buf.write_scalar<uint16_t>(en.bit_bound);
                    write_complete_type_detail(en.type_name, en.ann_custom, buf);
                });
                write_appendable(buf, [&] {
                    buf.write_scalar<uint32_t>(static_cast<uint32_t>(en.literals.size()));
                    for (const auto& lit : en.literals) {
                        write_appendable(buf, [&] {
                            write_appendable(buf, [&] {
                                buf.write_scalar<int32_t>(lit.value);
                                buf.write_scalar<uint16_t>(lit.flags);
                            });
                            write_complete_member_detail(lit.name, lit.ann_custom, buf);
                        });
                    }
                });
                break;
            }
            case TK_BITMASK: {
                // Annex B: CompleteBitmaskType is @extensibility(APPENDABLE)
                const auto& bm = obj.bitmask_type;
                write_appendable(buf, [&] {
                    buf.write_scalar<uint16_t>(bm.bitmask_flags);
                    write_appendable(buf, [&] {
                        buf.write_scalar<uint16_t>(bm.bit_bound);
                        write_complete_type_detail(bm.type_name, bm.ann_custom, buf);
                    });
                    write_appendable(buf, [&] {
                        buf.write_scalar<uint32_t>(static_cast<uint32_t>(bm.flags.size()));
                        for (const auto& fl : bm.flags) {
                            write_appendable(buf, [&] {
                                buf.write_scalar<uint16_t>(fl.position);
                                buf.write_scalar<uint16_t>(fl.flags);
                                write_complete_member_detail(fl.name, fl.ann_custom, buf);
                            });
                        }
                    });
                });
                break;
            }
            default:
                buf.write_scalar<uint32_t>(0u);
                break;
        }
    }

    static bool deserialize_complete_type_object_body(Xcdr2Buffer& buf, CompleteTypeObject& obj) {
        obj = CompleteTypeObject{};
        if (!buf.read_scalar(obj.kind)) return false;

        switch (obj.kind) {
            case TK_ALIAS: {
                auto& a = obj.alias_type;
                if (!buf.read_scalar(a.alias_flags)) return false;
                if (!read_appendable(buf, [&] { return read_complete_type_detail(buf, a.type_name, a.type_ann_custom); })) return false;
                return read_appendable(buf, [&] {
                    return buf.read_scalar(a.related_flags) &&
                           deserialize_type_identifier(buf, a.related_type) &&
                           read_optional_builtin_and_custom_annotations(buf, a.body_ann_custom);
                });
            }
            case TK_ANNOTATION: {
                auto& an = obj.annotation_type;
                if (!buf.read_scalar(an.annotation_flag)) return false;
                if (!read_appendable(buf, [&] { return read_string(buf, an.annotation_name); })) return false;
                return read_appendable(buf, [&] {
                    uint32_t cnt = 0;
                    if (!buf.read_scalar(cnt)) return false;
                    an.members.resize(cnt);
                    for (uint32_t i = 0; i < cnt; ++i) {
                        if (!read_appendable(buf, [&] {
                            auto& m = an.members[i];
                            // Annex B CommonAnnotationParameter: 1. member_flags, 2. member_type_id
                            return buf.read_scalar(m.member_flags) &&
                                   deserialize_type_identifier(buf, m.member_type_id) &&
                                   read_string(buf, m.name) &&
                                   read_ann_param_value(buf, m.default_value);
                        })) return false;
                    }
                    return true;
                });
            }
            case TK_STRUCTURE: {
                auto& st = obj.struct_type;
                if (!buf.read_scalar(st.struct_flags)) return false;
                if (!read_appendable(buf, [&] {
                    return deserialize_type_identifier(buf, st.base_type) &&
                           read_complete_type_detail(buf, st.type_name, st.ann_custom);
                })) return false;
                return read_appendable(buf, [&] {
                    uint32_t cnt = 0;
                    if (!buf.read_scalar(cnt)) return false;
                    st.members.resize(cnt);
                    for (uint32_t i = 0; i < cnt; ++i) {
                        if (!read_appendable(buf, [&] {
                            auto& m = st.members[i];
                            return buf.read_scalar(m.member_id) &&
                                   buf.read_scalar(m.member_flags) &&
                                   deserialize_type_identifier(buf, m.member_type_id) &&
                                   read_complete_member_detail(buf, m.name, m.ann_custom);
                        })) return false;
                    }
                    return true;
                });
            }
            case TK_UNION: {
                auto& ut = obj.union_type;
                if (!buf.read_scalar(ut.union_flags)) return false;
                if (!read_appendable(buf, [&] { return read_complete_type_detail(buf, ut.type_name, ut.ann_custom); })) return false;
                if (!read_appendable(buf, [&] {
                    return buf.read_scalar(ut.discriminator_flags) &&
                           deserialize_type_identifier(buf, ut.discriminator_type_id) &&
                           read_optional_builtin_and_custom_annotations(buf, ut.disc_ann_custom);
                })) return false;
                return read_appendable(buf, [&] {
                    uint32_t cnt = 0;
                    if (!buf.read_scalar(cnt)) return false;
                    ut.members.resize(cnt);
                    for (uint32_t i = 0; i < cnt; ++i) {
                        if (!read_appendable(buf, [&] {
                            auto& m = ut.members[i];
                            if (!buf.read_scalar(m.member_id) || !buf.read_scalar(m.member_flags) ||
                                !deserialize_type_identifier(buf, m.type_id)) return false;
                            uint32_t lcnt = 0;
                            if (!buf.read_scalar(lcnt) || lcnt > buf.remaining() / 4) return false;
                            m.labels.resize(lcnt);
                            for (uint32_t j = 0; j < lcnt; ++j) if (!buf.read_scalar(m.labels[j])) return false;
                            return read_complete_member_detail(buf, m.name, m.ann_custom);
                        })) return false;
                    }
                    return true;
                });
            }
            case TK_BITSET: {
                auto& bs = obj.bitset_type;
                return read_appendable(buf, [&] {
                    if (!buf.read_scalar(bs.bitset_flags)) return false;
                    if (!read_appendable(buf, [&] { return read_complete_type_detail(buf, bs.type_name, bs.ann_custom); })) return false;
                    return read_appendable(buf, [&] {
                        uint32_t cnt = 0;
                        if (!buf.read_scalar(cnt)) return false;
                        bs.fields.resize(cnt);
                        for (uint32_t i = 0; i < cnt; ++i) {
                            if (!read_appendable(buf, [&] {
                                auto& f = bs.fields[i];
                                return buf.read_scalar(f.position) && buf.read_scalar(f.flags) &&
                                       buf.read_scalar(f.bitcount) && buf.read_scalar(f.holder_type) &&
                                       read_complete_member_detail(buf, f.name, f.ann_custom);
                            })) return false;
                        }
                        return true;
                    });
                });
            }
            case TK_SEQUENCE: {
                auto& sq = obj.sequence_type;
                if (!buf.read_scalar(sq.collection_flag)) return false;
                if (!read_appendable(buf, [&] {
                    uint8_t has_detail = 0;
                    if (!buf.read_scalar(sq.bound) || !buf.read_scalar(has_detail)) return false;
                    if (has_detail) return read_complete_type_detail(buf, sq.type_name, sq.type_ann_custom);
                    return true;
                })) return false;
                return read_appendable(buf, [&] {
                    return buf.read_scalar(sq.element_flags) &&
                           deserialize_type_identifier(buf, sq.element_type) &&
                           read_optional_builtin_and_custom_annotations(buf, sq.elem_ann_custom);
                });
            }
            case TK_ARRAY: {
                auto& ar = obj.array_type;
                return read_appendable(buf, [&] {
                    if (!buf.read_scalar(ar.collection_flag)) return false;
                    if (!read_appendable(buf, [&] {
                        uint32_t cnt = 0;
                        if (!buf.read_scalar(cnt) || cnt > buf.remaining() / 4) return false;
                        ar.bound_seq.resize(cnt);
                        for (uint32_t i = 0; i < cnt; ++i) if (!buf.read_scalar(ar.bound_seq[i])) return false;
                        return read_complete_type_detail(buf, ar.type_name, ar.type_ann_custom);
                    })) return false;
                    return read_appendable(buf, [&] {
                        return buf.read_scalar(ar.element_flags) &&
                               deserialize_type_identifier(buf, ar.element_type) &&
                               read_optional_builtin_and_custom_annotations(buf, ar.elem_ann_custom);
                    });
                });
            }
            case TK_MAP: {
                auto& mp = obj.map_type;
                if (!buf.read_scalar(mp.collection_flag)) return false;
                if (!read_appendable(buf, [&] {
                    uint8_t has_detail = 0;
                    if (!buf.read_scalar(mp.bound) || !buf.read_scalar(has_detail)) return false;
                    if (has_detail) return read_complete_type_detail(buf, mp.type_name, mp.type_ann_custom);
                    return true;
                })) return false;
                if (!read_appendable(buf, [&] {
                    return buf.read_scalar(mp.key_flags) &&
                           deserialize_type_identifier(buf, mp.key_type) &&
                           read_optional_builtin_and_custom_annotations(buf, mp.key_ann_custom);
                })) return false;
                return read_appendable(buf, [&] {
                    return buf.read_scalar(mp.element_flags) &&
                           deserialize_type_identifier(buf, mp.element_type) &&
                           read_optional_builtin_and_custom_annotations(buf, mp.elem_ann_custom);
                });
            }
            case TK_ENUM: {
                auto& en = obj.enumerated_type;
                if (!buf.read_scalar(en.enum_flags)) return false;
                if (!read_appendable(buf, [&] {
                    return buf.read_scalar(en.bit_bound) && read_complete_type_detail(buf, en.type_name, en.ann_custom);
                })) return false;
                return read_appendable(buf, [&] {
                    uint32_t cnt = 0;
                    if (!buf.read_scalar(cnt)) return false;
                    en.literals.resize(cnt);
                    for (uint32_t i = 0; i < cnt; ++i) {
                        if (!read_appendable(buf, [&] {
                            auto& lit = en.literals[i];
                            if (!read_appendable(buf, [&] {
                                return buf.read_scalar(lit.value) && buf.read_scalar(lit.flags);
                            })) return false;
                            return read_complete_member_detail(buf, lit.name, lit.ann_custom);
                        })) return false;
                    }
                    return true;
                });
            }
            case TK_BITMASK: {
                auto& bm = obj.bitmask_type;
                return read_appendable(buf, [&] {
                    if (!buf.read_scalar(bm.bitmask_flags)) return false;
                    if (!read_appendable(buf, [&] {
                        return buf.read_scalar(bm.bit_bound) && read_complete_type_detail(buf, bm.type_name, bm.ann_custom);
                    })) return false;
                    return read_appendable(buf, [&] {
                        uint32_t cnt = 0;
                        if (!buf.read_scalar(cnt)) return false;
                        bm.flags.resize(cnt);
                        for (uint32_t i = 0; i < cnt; ++i) {
                            if (!read_appendable(buf, [&] {
                                auto& fl = bm.flags[i];
                                return buf.read_scalar(fl.position) && buf.read_scalar(fl.flags) &&
                                       read_complete_member_detail(buf, fl.name, fl.ann_custom);
                            })) return false;
                        }
                        return true;
                    });
                });
            }
            case TK_NONE:
                return false;
            default: {
                uint32_t dh = 0;
                if (!buf.read_scalar(dh) || dh > buf.remaining()) return false;
                obj.is_extended = true;
                return buf.skip(dh);
            }
        }
    }
};

} // namespace smartdds::xtypes
