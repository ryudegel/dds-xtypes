#pragma once

#include "Md5Hash.hpp"
#include "Xcdr2Serializer.hpp"
#include <algorithm>
#include <iomanip>
#include <memory>
#include <sstream>
#include <vector>

namespace smartdds::xtypes {

// -----------------------------------------------------------------------------
// Annex B: Plain Collection, TypeIdentifier, TypeObject & TypeInformation
// -----------------------------------------------------------------------------
struct PlainCollectionHeader {
    EquivalenceKind equiv_kind = EK_BOTH;
    uint16_t element_flags = 0;

    bool operator==(const PlainCollectionHeader& rhs) const {
        return equiv_kind == rhs.equiv_kind && element_flags == rhs.element_flags;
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

    bool is_direct_hash() const {
        return discriminator == EK_MINIMAL || discriminator == EK_COMPLETE;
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
               ptr_eq(element_id, rhs.element_id) &&
               ptr_eq(key_id, rhs.key_id);
    }

    bool operator!=(const TypeIdentifier& rhs) const { return !(*this == rhs); }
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

struct MinimalTypeObject {
    TypeKind kind = TK_NONE;
    MinimalStructType struct_type;
    MinimalUnionType union_type;
};

struct TypeIdentifierTypeObjectPair {
    TypeIdentifier type_identifier;
    MinimalTypeObject type_object;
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
// Annex B XCDR2 Little Endian Serialization / Deserialization & MD5 Hash Codec
// -----------------------------------------------------------------------------
class TypeObjectCodec {
public:
    static std::string to_key_string(const TypeIdentifier& id) {
        Xcdr2Buffer buf(Endianness::LITTLE);
        serialize_type_identifier(id, buf);
        std::ostringstream oss;
        for (uint8_t b : buf.bytes()) {
            oss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(b);
        }
        return oss.str();
    }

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
            case EK_MINIMAL:
            case EK_COMPLETE:
                for (uint8_t b : id.equivalence_hash) buf.write_byte(b);
                break;
            default:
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
            case EK_MINIMAL:
            case EK_COMPLETE:
                for (uint8_t& b : id.equivalence_hash) {
                    if (!buf.read_byte(b)) return false;
                }
                return true;
            default:
                return false;
        }
    }

    static void serialize_minimal_type_object(const MinimalTypeObject& obj, Xcdr2Buffer& buf) {
        buf.write_scalar<uint8_t>(EK_MINIMAL);
        buf.write_scalar<uint8_t>(obj.kind);

        if (obj.kind == TK_STRUCTURE) {
            write_minimal_struct(obj.struct_type, buf);
        } else if (obj.kind == TK_UNION) {
            write_minimal_union(obj.union_type, buf);
        }
    }

    static std::vector<uint8_t> serialize_minimal_type_object(const MinimalTypeObject& obj) {
        Xcdr2Buffer buf(Endianness::LITTLE);
        serialize_minimal_type_object(obj, buf);
        return buf.bytes();
    }

    static bool deserialize_minimal_type_object(Xcdr2Buffer& buf, MinimalTypeObject& obj) {
        obj = MinimalTypeObject{};
        uint8_t ek = 0;
        if (!buf.read_scalar(ek) || ek != EK_MINIMAL) return false;
        if (!buf.read_scalar(obj.kind)) return false;

        if (obj.kind == TK_STRUCTURE) {
            return read_minimal_struct(buf, obj.struct_type);
        }
        if (obj.kind == TK_UNION) {
            return read_minimal_union(buf, obj.union_type);
        }
        return false;
    }

    static void serialize_type_identifier_with_size(const TypeIdentifierWithSize& tws, Xcdr2Buffer& buf) {
        // @extensibility(APPENDABLE)
        const size_t dh = buf.reserve_u32();
        const size_t start = buf.position();
        serialize_type_identifier(tws.type_id, buf);
        buf.write_scalar<uint32_t>(tws.typeobject_serialized_size);
        buf.patch_u32(dh, static_cast<uint32_t>(buf.position() - start));
    }

    static bool deserialize_type_identifier_with_size(Xcdr2Buffer& buf, TypeIdentifierWithSize& tws) {
        uint32_t dh = 0;
        if (!buf.read_scalar(dh)) return false;
        const size_t end = buf.position() + dh;
        if (!deserialize_type_identifier(buf, tws.type_id)) return false;
        if (!buf.read_scalar(tws.typeobject_serialized_size)) return false;
        if (buf.position() < end) return buf.skip(end - buf.position());
        return true;
    }

    static void serialize_type_identifier_with_deps(const TypeIdentifierWithDependencies& td, Xcdr2Buffer& buf) {
        // @extensibility(APPENDABLE)
        const size_t dh = buf.reserve_u32();
        const size_t start = buf.position();
        serialize_type_identifier_with_size(td.typeid_with_size, buf);
        buf.write_scalar<int32_t>(td.dependent_typeid_count);

        // Non-primitive sequence<TypeIdentifierWithSize>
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
        if (!buf.read_scalar(dh)) return false;
        const size_t end = buf.position() + dh;
        if (!deserialize_type_identifier_with_size(buf, td.typeid_with_size)) return false;
        if (!buf.read_scalar(td.dependent_typeid_count)) return false;

        uint32_t seq_dh = 0, count = 0;
        if (!buf.read_scalar(seq_dh)) return false;
        const size_t seq_end = buf.position() + seq_dh;
        if (!buf.read_scalar(count)) return false;
        td.dependent_typeids.resize(count);
        for (uint32_t i = 0; i < count; ++i) {
            if (!deserialize_type_identifier_with_size(buf, td.dependent_typeids[i])) return false;
        }
        if (buf.position() < seq_end && !buf.skip(seq_end - buf.position())) return false;
        if (buf.position() < end && !buf.skip(end - buf.position())) return false;
        return true;
    }

    // TypeInformation: @extensibility(MUTABLE) @id(0x1001) minimal, @id(0x1002) complete
    static void serialize_type_information(const TypeInformation& info, Xcdr2Buffer& buf) {
        const size_t dh = buf.reserve_u32();
        const size_t start = buf.position();

        // @id(0x1001) minimal
        buf.write_scalar<uint32_t>((4u << 28) | 0x1001u);
        const size_t min_ni = buf.reserve_u32();
        const size_t min_s = buf.position();
        serialize_type_identifier_with_deps(info.minimal, buf);
        buf.patch_u32(min_ni, static_cast<uint32_t>(buf.position() - min_s));

        // @id(0x1002) complete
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
        if (!buf.read_scalar(dh)) return false;
        const size_t end = buf.position() + dh;

        while (buf.position() < end) {
            uint32_t em1 = 0, len = 0;
            if (!buf.read_scalar(em1)) return false;
            const uint32_t lc = (em1 >> 28) & 0x7u;
            const MemberId id = em1 & 0x0FFFFFFFu;
            if (lc == 4) {
                if (!buf.read_scalar(len)) return false;
            } else {
                return false;
            }
            const size_t m_end = buf.position() + len;
            if (id == 0x1001u) {
                if (!deserialize_type_identifier_with_deps(buf, info.minimal)) return false;
            } else if (id == 0x1002u) {
                if (!deserialize_type_identifier_with_deps(buf, info.complete)) return false;
            }
            if (buf.position() < m_end && !buf.skip(m_end - buf.position())) return false;
        }
        return true;
    }

    static TypeIdentifier build_minimal_identifier(const DynamicTypePtr& raw_type,
                                                   std::vector<uint8_t>* out_serialized_obj = nullptr) {
        TypeIdentifier id;
        if (!raw_type) return id;
        auto t = raw_type->resolve_alias();
        const TypeKind k = t->get_kind();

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
            id.element_id = std::make_shared<TypeIdentifier>(build_minimal_identifier(t->descriptor().element_type));
            id.collection_header.equiv_kind = is_fully_descriptive(*id.element_id) ? EK_BOTH : EK_MINIMAL;
            return id;
        }
        if (k == TK_ARRAY) {
            id.array_bounds = t->descriptor().bound;
            const bool all_small = std::all_of(id.array_bounds.begin(), id.array_bounds.end(),
                                               [](uint32_t b) { return b < 256u; });
            id.discriminator = all_small ? TI_PLAIN_ARRAY_SMALL : TI_PLAIN_ARRAY_LARGE;
            id.element_id = std::make_shared<TypeIdentifier>(build_minimal_identifier(t->descriptor().element_type));
            id.collection_header.equiv_kind = is_fully_descriptive(*id.element_id) ? EK_BOTH : EK_MINIMAL;
            return id;
        }
        if (k == TK_MAP) {
            const uint32_t b = t->descriptor().bound.empty() ? 0u : t->descriptor().bound[0];
            id.bound = b;
            id.discriminator = (b < 256u) ? TI_PLAIN_MAP_SMALL : TI_PLAIN_MAP_LARGE;
            id.key_id = std::make_shared<TypeIdentifier>(build_minimal_identifier(t->descriptor().key_element_type));
            id.element_id = std::make_shared<TypeIdentifier>(build_minimal_identifier(t->descriptor().element_type));
            id.collection_header.equiv_kind =
                (is_fully_descriptive(*id.key_id) && is_fully_descriptive(*id.element_id))
                    ? EK_BOTH : EK_MINIMAL;
            return id;
        }

        MinimalTypeObject mobj = build_minimal_object(t);
        auto bytes = serialize_minimal_type_object(mobj);
        if (out_serialized_obj) *out_serialized_obj = bytes;

        id.discriminator = EK_MINIMAL;
        id.equivalence_hash = Md5Hasher::compute_equivalence_hash(bytes);
        return id;
    }

    static MinimalTypeObject build_minimal_object(const DynamicTypePtr& t) {
        MinimalTypeObject obj;
        obj.kind = t->get_kind();

        if (obj.kind == TK_STRUCTURE) {
            obj.struct_type.struct_flags = encode_type_flags(t->descriptor().extensibility_kind);
            if (t->descriptor().base_type) {
                obj.struct_type.base_type = build_minimal_identifier(t->descriptor().base_type);
            }
            for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                DynamicTypeMemberPtr m;
                t->get_member_by_index(m, i);
                MinimalStructMember mm;
                mm.member_id = m->get_id();
                mm.member_flags = encode_member_flags(m->descriptor()) & MemberFlagBits::MINIMAL_MASK;
                mm.member_type_id = build_minimal_identifier(m->descriptor().type);
                mm.name_hash = m->descriptor().name_hash;
                obj.struct_type.members.push_back(std::move(mm));
            }
        } else if (obj.kind == TK_UNION) {
            obj.union_type.union_flags = encode_type_flags(t->descriptor().extensibility_kind);
            obj.union_type.discriminator_type_id = build_minimal_identifier(t->descriptor().discriminator_type);
            for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                DynamicTypeMemberPtr m;
                t->get_member_by_index(m, i);
                MinimalUnionMember um;
                um.member_id = m->get_id();
                um.member_flags = encode_member_flags(m->descriptor());
                um.type_id = build_minimal_identifier(m->descriptor().type);
                um.labels = m->descriptor().label;
                std::sort(um.labels.begin(), um.labels.end());
                um.name_hash = m->descriptor().name_hash;
                obj.union_type.members.push_back(std::move(um));
            }
            std::sort(obj.union_type.members.begin(), obj.union_type.members.end(),
                      [](const MinimalUnionMember& a, const MinimalUnionMember& b) {
                          return a.member_id < b.member_id;
                      });
        }
        return obj;
    }

    static ExtensibilityKind decode_type_flags(uint16_t flags) {
        if (flags & (1u << 0)) return ExtensibilityKind::FINAL;
        if (flags & (1u << 2)) return ExtensibilityKind::MUTABLE;
        return ExtensibilityKind::APPENDABLE;
    }

private:
    static bool is_fully_descriptive(const TypeIdentifier& id) {
        if (is_primitive_kind(id.discriminator)) return true;
        if (id.discriminator >= TI_STRING8_SMALL && id.discriminator <= TI_STRING16_LARGE) return true;
        if (id.discriminator >= TI_PLAIN_SEQUENCE_SMALL && id.discriminator <= TI_PLAIN_MAP_LARGE) {
            return id.collection_header.equiv_kind == EK_BOTH;
        }
        return false;
    }

    static uint16_t encode_type_flags(ExtensibilityKind ext) {
        switch (ext) {
            case ExtensibilityKind::FINAL:      return (1u << 0);
            case ExtensibilityKind::APPENDABLE: return (1u << 1);
            case ExtensibilityKind::MUTABLE:    return (1u << 2);
        }
        return (1u << 1);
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

    static void write_plain_collection_header(const PlainCollectionHeader& h, Xcdr2Buffer& buf) {
        buf.write_scalar<uint8_t>(h.equiv_kind);
        buf.write_scalar<uint16_t>(h.element_flags);
    }

    static bool read_plain_collection_header(Xcdr2Buffer& buf, PlainCollectionHeader& h) {
        return buf.read_scalar(h.equiv_kind) && buf.read_scalar(h.element_flags);
    }

    static void write_minimal_struct(const MinimalStructType& st, Xcdr2Buffer& buf) {
        buf.write_scalar<uint16_t>(st.struct_flags);
        {
            const size_t dh = buf.reserve_u32();
            const size_t start = buf.position();
            serialize_type_identifier(st.base_type, buf);
            buf.patch_u32(dh, static_cast<uint32_t>(buf.position() - start));
        }
        {
            const size_t seq_dh = buf.reserve_u32();
            const size_t seq_start = buf.position();
            buf.write_scalar<uint32_t>(static_cast<uint32_t>(st.members.size()));
            for (const auto& m : st.members) {
                const size_t m_dh = buf.reserve_u32();
                const size_t m_start = buf.position();
                buf.write_scalar<uint32_t>(m.member_id);
                buf.write_scalar<uint16_t>(m.member_flags);
                serialize_type_identifier(m.member_type_id, buf);
                for (uint8_t b : m.name_hash) buf.write_byte(b);
                buf.patch_u32(m_dh, static_cast<uint32_t>(buf.position() - m_start));
            }
            buf.patch_u32(seq_dh, static_cast<uint32_t>(buf.position() - seq_start));
        }
    }

    static bool read_minimal_struct(Xcdr2Buffer& buf, MinimalStructType& st) {
        if (!buf.read_scalar(st.struct_flags)) return false;
        {
            uint32_t dh = 0;
            if (!buf.read_scalar(dh)) return false;
            const size_t end = buf.position() + dh;
            if (!deserialize_type_identifier(buf, st.base_type)) return false;
            if (buf.position() < end && !buf.skip(end - buf.position())) return false;
        }
        {
            uint32_t seq_dh = 0, count = 0;
            if (!buf.read_scalar(seq_dh)) return false;
            const size_t seq_end = buf.position() + seq_dh;
            if (!buf.read_scalar(count)) return false;
            st.members.resize(count);
            for (uint32_t i = 0; i < count; ++i) {
                uint32_t m_dh = 0;
                if (!buf.read_scalar(m_dh)) return false;
                const size_t m_end = buf.position() + m_dh;
                auto& m = st.members[i];
                if (!buf.read_scalar(m.member_id)) return false;
                if (!buf.read_scalar(m.member_flags)) return false;
                if (!deserialize_type_identifier(buf, m.member_type_id)) return false;
                for (uint8_t& b : m.name_hash) {
                    if (!buf.read_byte(b)) return false;
                }
                if (buf.position() < m_end && !buf.skip(m_end - buf.position())) return false;
            }
            if (buf.position() < seq_end && !buf.skip(seq_end - buf.position())) return false;
        }
        return true;
    }

    static void write_minimal_union(const MinimalUnionType& ut, Xcdr2Buffer& buf) {
        buf.write_scalar<uint16_t>(ut.union_flags);
        buf.write_scalar<uint32_t>(0);
        {
            const size_t dh = buf.reserve_u32();
            const size_t start = buf.position();
            buf.write_scalar<uint16_t>(ut.discriminator_flags);
            serialize_type_identifier(ut.discriminator_type_id, buf);
            buf.patch_u32(dh, static_cast<uint32_t>(buf.position() - start));
        }
        {
            const size_t seq_dh = buf.reserve_u32();
            const size_t seq_start = buf.position();
            buf.write_scalar<uint32_t>(static_cast<uint32_t>(ut.members.size()));
            for (const auto& m : ut.members) {
                const size_t m_dh = buf.reserve_u32();
                const size_t m_start = buf.position();
                buf.write_scalar<uint32_t>(m.member_id);
                buf.write_scalar<uint16_t>(m.member_flags);
                serialize_type_identifier(m.type_id, buf);
                buf.write_scalar<uint32_t>(static_cast<uint32_t>(m.labels.size()));
                for (int32_t lbl : m.labels) buf.write_scalar<int32_t>(lbl);
                for (uint8_t b : m.name_hash) buf.write_byte(b);
                buf.patch_u32(m_dh, static_cast<uint32_t>(buf.position() - m_start));
            }
            buf.patch_u32(seq_dh, static_cast<uint32_t>(buf.position() - seq_start));
        }
    }

    static bool read_minimal_union(Xcdr2Buffer& buf, MinimalUnionType& ut) {
        if (!buf.read_scalar(ut.union_flags)) return false;
        {
            uint32_t hdr_dh = 0;
            if (!buf.read_scalar(hdr_dh)) return false;
            if (hdr_dh > 0 && !buf.skip(hdr_dh)) return false;
        }
        {
            uint32_t dh = 0;
            if (!buf.read_scalar(dh)) return false;
            const size_t end = buf.position() + dh;
            if (!buf.read_scalar(ut.discriminator_flags)) return false;
            if (!deserialize_type_identifier(buf, ut.discriminator_type_id)) return false;
            if (buf.position() < end && !buf.skip(end - buf.position())) return false;
        }
        {
            uint32_t seq_dh = 0, count = 0;
            if (!buf.read_scalar(seq_dh)) return false;
            const size_t seq_end = buf.position() + seq_dh;
            if (!buf.read_scalar(count)) return false;
            ut.members.resize(count);
            for (uint32_t i = 0; i < count; ++i) {
                uint32_t m_dh = 0;
                if (!buf.read_scalar(m_dh)) return false;
                const size_t m_end = buf.position() + m_dh;
                auto& m = ut.members[i];
                if (!buf.read_scalar(m.member_id)) return false;
                if (!buf.read_scalar(m.member_flags)) return false;
                if (!deserialize_type_identifier(buf, m.type_id)) return false;
                uint32_t lbl_cnt = 0;
                if (!buf.read_scalar(lbl_cnt)) return false;
                m.labels.resize(lbl_cnt);
                for (uint32_t j = 0; j < lbl_cnt; ++j) {
                    if (!buf.read_scalar(m.labels[j])) return false;
                }
                for (uint8_t& b : m.name_hash) {
                    if (!buf.read_byte(b)) return false;
                }
                if (buf.position() < m_end && !buf.skip(m_end - buf.position())) return false;
            }
            if (buf.position() < seq_end && !buf.skip(seq_end - buf.position())) return false;
        }
        return true;
    }
};

} // namespace smartdds::xtypes
