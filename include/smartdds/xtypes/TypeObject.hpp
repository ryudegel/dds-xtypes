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

    bool is_direct_hash() const {
        return discriminator == EK_MINIMAL || discriminator == EK_COMPLETE;
    }

    bool is_scc() const {
        return discriminator == TI_STRONGLY_CONNECTED_COMPONENT;
    }

    bool is_hash_based() const {
        return is_direct_hash() || is_scc();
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
               ptr_eq(element_id, rhs.element_id) &&
               ptr_eq(key_id, rhs.key_id);
    }

    bool operator!=(const TypeIdentifier& rhs) const { return !(*this == rhs); }
};

// -----------------------------------------------------------------------------
// Annex B: Minimal TypeObject Structures
// -----------------------------------------------------------------------------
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

// -----------------------------------------------------------------------------
// Annex B: Complete TypeObject Structures (Clause 7.3.4.3)
// -----------------------------------------------------------------------------
struct CompleteStructMember {
    MemberId member_id = 0;
    uint16_t member_flags = 0;
    TypeIdentifier member_type_id;
    ObjectName name;
};

struct CompleteStructType {
    uint16_t struct_flags = 0;
    TypeIdentifier base_type;
    ObjectName type_name;
    std::vector<CompleteStructMember> members;
};

struct CompleteUnionMember {
    MemberId member_id = 0;
    uint16_t member_flags = 0;
    TypeIdentifier type_id;
    std::vector<int32_t> labels;
    ObjectName name;
};

struct CompleteUnionType {
    uint16_t union_flags = 0;
    ObjectName type_name;
    uint16_t discriminator_flags = 0;
    TypeIdentifier discriminator_type_id;
    std::vector<CompleteUnionMember> members;
};

struct CompleteTypeObject {
    TypeKind kind = TK_NONE;
    CompleteStructType struct_type;
    CompleteUnionType union_type;
};

// Unified Annex B TypeObject (union switch (octet): EK_COMPLETE | EK_MINIMAL)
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
            case TI_STRONGLY_CONNECTED_COMPONENT: {
                uint32_t dh = 0;
                if (!buf.read_scalar(dh) || dh > buf.remaining()) return false;
                const size_t end = buf.position() + dh;
                if (!buf.read_scalar(id.sc_component_id.sc_component_id.discriminator)) return false;
                for (uint8_t& b : id.sc_component_id.sc_component_id.hash) {
                    if (!buf.read_byte(b)) return false;
                }
                if (!buf.read_scalar(id.sc_component_id.scc_length)) return false;
                if (!buf.read_scalar(id.sc_component_id.scc_index)) return false;
                if (buf.position() < end && !buf.skip(end - buf.position())) return false;
                return true;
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

    // ---- Unified TypeObject Serialization / Deserialization ----
    static void serialize_type_object(const TypeObject& obj, Xcdr2Buffer& buf) {
        if (obj.kind == EK_COMPLETE) {
            serialize_complete_type_object(obj.complete, buf);
        } else {
            serialize_minimal_type_object(obj.minimal, buf);
        }
    }

    static std::vector<uint8_t> serialize_type_object(const TypeObject& obj) {
        Xcdr2Buffer buf(Endianness::LITTLE);
        serialize_type_object(obj, buf);
        return buf.bytes();
    }

    static bool deserialize_type_object(Xcdr2Buffer& buf, TypeObject& obj) {
        obj = TypeObject{};
        const size_t start = buf.position();
        uint8_t ek = 0;
        if (!buf.read_scalar(ek)) return false;
        if (!buf.seek(start)) return false;

        obj.kind = ek;
        if (ek == EK_COMPLETE) {
            return deserialize_complete_type_object(buf, obj.complete);
        }
        if (ek == EK_MINIMAL) {
            return deserialize_minimal_type_object(buf, obj.minimal);
        }
        return false;
    }

    // ---- MinimalTypeObject Serialization / Deserialization ----
    static void serialize_minimal_type_object(const MinimalTypeObject& obj, Xcdr2Buffer& buf) {
        buf.write_scalar<uint8_t>(EK_MINIMAL);
        buf.write_scalar<uint8_t>(obj.kind);
        if (obj.kind == TK_STRUCTURE) write_minimal_struct(obj.struct_type, buf);
        else if (obj.kind == TK_UNION) write_minimal_union(obj.union_type, buf);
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
        if (obj.kind == TK_STRUCTURE) return read_minimal_struct(buf, obj.struct_type);
        if (obj.kind == TK_UNION)     return read_minimal_union(buf, obj.union_type);
        return false;
    }

    // ---- CompleteTypeObject Serialization / Deserialization ----
    static void serialize_complete_type_object(const CompleteTypeObject& obj, Xcdr2Buffer& buf) {
        buf.write_scalar<uint8_t>(EK_COMPLETE);
        buf.write_scalar<uint8_t>(obj.kind);
        if (obj.kind == TK_STRUCTURE) write_complete_struct(obj.struct_type, buf);
        else if (obj.kind == TK_UNION) write_complete_union(obj.union_type, buf);
    }

    static std::vector<uint8_t> serialize_complete_type_object(const CompleteTypeObject& obj) {
        Xcdr2Buffer buf(Endianness::LITTLE);
        serialize_complete_type_object(obj, buf);
        return buf.bytes();
    }

    static bool deserialize_complete_type_object(Xcdr2Buffer& buf, CompleteTypeObject& obj) {
        obj = CompleteTypeObject{};
        uint8_t ek = 0;
        if (!buf.read_scalar(ek) || ek != EK_COMPLETE) return false;
        if (!buf.read_scalar(obj.kind)) return false;
        if (obj.kind == TK_STRUCTURE) return read_complete_struct(buf, obj.struct_type);
        if (obj.kind == TK_UNION)     return read_complete_union(buf, obj.union_type);
        return false;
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
        if (!deserialize_type_identifier(buf, tws.type_id)) return false;
        if (!buf.read_scalar(tws.typeobject_serialized_size)) return false;
        if (buf.position() < end) return buf.skip(end - buf.position());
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
        if (!deserialize_type_identifier_with_size(buf, td.typeid_with_size)) return false;
        if (!buf.read_scalar(td.dependent_typeid_count)) return false;

        uint32_t seq_dh = 0, count = 0;
        if (!buf.read_scalar(seq_dh) || seq_dh > buf.remaining()) return false;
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

        while (buf.position() < end) {
            uint32_t em1 = 0, len = 0;
            if (!buf.read_scalar(em1)) return false;
            const uint32_t lc = (em1 >> 28) & 0x7u;
            const MemberId id = em1 & 0x0FFFFFFFu;
            if (lc == 4) {
                if (!buf.read_scalar(len) || len > buf.remaining()) return false;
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

    // -------------------------------------------------------------------------
    // Clause 7.3.4.9: Kosaraju SCC-Aware Minimal & Complete TypeObject Builder
    // Computes TypeIdentifiers and TypeObjects for the entire reachable type graph
    // starting from `root_type`, handling both acyclic and cyclic/mutual dependencies.
    // -------------------------------------------------------------------------
    static std::unordered_map<const DynamicType*, ComputedTypeArtifacts>
    compute_all_with_scc(const DynamicTypePtr& root_type) {
        std::unordered_map<const DynamicType*, ComputedTypeArtifacts> out;
        if (!root_type) return out;

        // 1. Collect reachable non-plain aggregated types (Structure / Union) and direct dependency edges
        std::vector<DynamicTypePtr> nodes;
        std::unordered_map<const DynamicType*, size_t> node_idx;
        std::vector<std::vector<size_t>> adj;

        collect_graph(root_type, nodes, node_idx, adj);
        const size_t n = nodes.size();
        if (n == 0) return out;

        // 2. Kosaraju's algorithm -> SCCs in dependency-first order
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
        // In Kosaraju, sinks (types with no dependencies) appear LAST in `sccs`,
        // so iterating `sccs` in reverse gives topological dependency-first order!
        std::reverse(sccs.begin(), sccs.end());

        // 3. Compute both EK_MINIMAL and EK_COMPLETE in dependency-first order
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
                    // Clause 7.3.4.9 step 4.2: sort SCC members lexicographically by fully qualified name
                    std::vector<DynamicTypePtr> scc_types;
                    scc_types.reserve(scc.size());
                    for (size_t idx : scc) scc_types.push_back(nodes[idx]);
                    std::sort(scc_types.begin(), scc_types.end(),
                              [](const DynamicTypePtr& a, const DynamicTypePtr& b) {
                                  return a->get_name() < b->get_name();
                              });

                    const int32_t scc_len = static_cast<int32_t>(scc_types.size());

                    // Step 4.2.1: Assign temporary SCC TypeIdentifiers (hash = 0, scc_index = 1..scc_len)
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

                    // Step 4.2.4: Serialize TypeObjectSeq (non-primitive sequence -> DHEADER + length + elements)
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

                    // Step 4.2.6: Set final SCC TypeIdentifier for each member in SCC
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
        auto resolved = t ? t->resolve_alias() : nullptr;
        auto it = resolved ? all.find(resolved.get()) : all.end();
        return it != all.end() ? it->second.minimal_obj.minimal : MinimalTypeObject{};
    }

    static CompleteTypeObject build_complete_object(const DynamicTypePtr& t) {
        auto all = compute_all_with_scc(t);
        auto resolved = t ? t->resolve_alias() : nullptr;
        auto it = resolved ? all.find(resolved.get()) : all.end();
        return it != all.end() ? it->second.complete_obj.complete : CompleteTypeObject{};
    }

    static ExtensibilityKind decode_type_flags(uint16_t flags) {
        if (flags & (1u << 0)) return ExtensibilityKind::FINAL;
        if (flags & (1u << 2)) return ExtensibilityKind::MUTABLE;
        return ExtensibilityKind::APPENDABLE;
    }

private:
    static TypeIdentifier build_identifier_entry(const DynamicTypePtr& raw_type,
                                                 EquivalenceKind ek,
                                                 std::vector<uint8_t>* out_serialized_obj) {
        if (!raw_type) return {};
        auto t = raw_type->resolve_alias();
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

    static void collect_direct_deps(const DynamicTypePtr& raw_type,
                                    std::vector<DynamicTypePtr>& out_deps) {
        if (!raw_type) return;
        auto t = raw_type->resolve_alias();
        const TypeKind k = t->get_kind();
        if (k == TK_SEQUENCE || k == TK_ARRAY) {
            collect_direct_deps(t->descriptor().element_type, out_deps);
        } else if (k == TK_MAP) {
            collect_direct_deps(t->descriptor().key_element_type, out_deps);
            collect_direct_deps(t->descriptor().element_type, out_deps);
        } else if (k == TK_STRUCTURE || k == TK_UNION) {
            out_deps.push_back(t);
        }
    }

    static void collect_graph(const DynamicTypePtr& raw_root,
                              std::vector<DynamicTypePtr>& nodes,
                              std::unordered_map<const DynamicType*, size_t>& node_idx,
                              std::vector<std::vector<size_t>>& adj) {
        std::vector<DynamicTypePtr> initial;
        collect_direct_deps(raw_root, initial);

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

            if (t->get_kind() == TK_STRUCTURE) {
                if (t->descriptor().base_type) {
                    collect_direct_deps(t->descriptor().base_type, child_types);
                }
                for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                    DynamicTypeMemberPtr m;
                    t->get_member_by_index(m, i);
                    collect_direct_deps(m->descriptor().type, child_types);
                }
            } else if (t->get_kind() == TK_UNION) {
                collect_direct_deps(t->descriptor().discriminator_type, child_types);
                for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                    DynamicTypeMemberPtr m;
                    t->get_member_by_index(m, i);
                    collect_direct_deps(m->descriptor().type, child_types);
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

    static TypeIdentifier resolve_identifier_with_map(const DynamicTypePtr& raw_type,
                                                      EquivalenceKind ek,
                                                      const IdentifierMap& id_map) {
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
            id.element_id = std::make_shared<TypeIdentifier>(
                resolve_identifier_with_map(t->descriptor().element_type, ek, id_map));
            id.collection_header.equiv_kind = is_fully_descriptive(*id.element_id) ? EK_BOTH : ek;
            return id;
        }
        if (k == TK_ARRAY) {
            id.array_bounds = t->descriptor().bound;
            const bool all_small = std::all_of(id.array_bounds.begin(), id.array_bounds.end(),
                                               [](uint32_t b) { return b < 256u; });
            id.discriminator = all_small ? TI_PLAIN_ARRAY_SMALL : TI_PLAIN_ARRAY_LARGE;
            id.element_id = std::make_shared<TypeIdentifier>(
                resolve_identifier_with_map(t->descriptor().element_type, ek, id_map));
            id.collection_header.equiv_kind = is_fully_descriptive(*id.element_id) ? EK_BOTH : ek;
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
                (is_fully_descriptive(*id.key_id) && is_fully_descriptive(*id.element_id))
                    ? EK_BOTH : ek;
            return id;
        }

        auto it = id_map.find(t.get());
        if (it != id_map.end()) return it->second;
        return id;
    }

    static TypeObject build_type_object_with_map(const DynamicTypePtr& t,
                                                 EquivalenceKind ek,
                                                 const IdentifierMap& id_map) {
        TypeObject obj;
        obj.kind = ek;

        if (ek == EK_MINIMAL) {
            obj.minimal.kind = t->get_kind();
            if (t->get_kind() == TK_STRUCTURE) {
                obj.minimal.struct_type.struct_flags = encode_type_flags(t->descriptor().extensibility_kind, false);
                if (t->descriptor().base_type) {
                    obj.minimal.struct_type.base_type =
                        resolve_identifier_with_map(t->descriptor().base_type, ek, id_map);
                }
                for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                    DynamicTypeMemberPtr m;
                    t->get_member_by_index(m, i);
                    MinimalStructMember mm;
                    mm.member_id = m->get_id();
                    mm.member_flags = encode_member_flags(m->descriptor()) & MemberFlagBits::MINIMAL_MASK;
                    mm.member_type_id = resolve_identifier_with_map(m->descriptor().type, ek, id_map);
                    mm.name_hash = m->descriptor().name_hash;
                    obj.minimal.struct_type.members.push_back(std::move(mm));
                }
            } else if (t->get_kind() == TK_UNION) {
                obj.minimal.union_type.union_flags = encode_type_flags(t->descriptor().extensibility_kind, false);
                obj.minimal.union_type.discriminator_flags = t->descriptor().is_discriminator_key ? MemberFlagBits::IS_KEY : 0;
                obj.minimal.union_type.discriminator_type_id =
                    resolve_identifier_with_map(t->descriptor().discriminator_type, ek, id_map);
                for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                    DynamicTypeMemberPtr m;
                    t->get_member_by_index(m, i);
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
            }
        } else {
            obj.complete.kind = t->get_kind();
            if (t->get_kind() == TK_STRUCTURE) {
                obj.complete.struct_type.struct_flags =
                    encode_type_flags(t->descriptor().extensibility_kind, t->descriptor().is_nested);
                obj.complete.struct_type.type_name = t->get_name();
                if (t->descriptor().base_type) {
                    obj.complete.struct_type.base_type =
                        resolve_identifier_with_map(t->descriptor().base_type, ek, id_map);
                }
                for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                    DynamicTypeMemberPtr m;
                    t->get_member_by_index(m, i);
                    CompleteStructMember cm;
                    cm.member_id = m->get_id();
                    cm.member_flags = encode_member_flags(m->descriptor());
                    cm.member_type_id = resolve_identifier_with_map(m->descriptor().type, ek, id_map);
                    cm.name = m->get_name();
                    obj.complete.struct_type.members.push_back(std::move(cm));
                }
            } else if (t->get_kind() == TK_UNION) {
                obj.complete.union_type.union_flags =
                    encode_type_flags(t->descriptor().extensibility_kind, t->descriptor().is_nested);
                obj.complete.union_type.discriminator_flags = t->descriptor().is_discriminator_key ? MemberFlagBits::IS_KEY : 0;
                obj.complete.union_type.type_name = t->get_name();
                obj.complete.union_type.discriminator_type_id =
                    resolve_identifier_with_map(t->descriptor().discriminator_type, ek, id_map);
                for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                    DynamicTypeMemberPtr m;
                    t->get_member_by_index(m, i);
                    CompleteUnionMember cu;
                    cu.member_id = m->get_id();
                    cu.member_flags = encode_member_flags(m->descriptor());
                    cu.type_id = resolve_identifier_with_map(m->descriptor().type, ek, id_map);
                    cu.labels = m->descriptor().label;
                    std::sort(cu.labels.begin(), cu.labels.end());
                    cu.name = m->get_name();
                    obj.complete.union_type.members.push_back(std::move(cu));
                }
            }
        }
        return obj;
    }

    static bool is_fully_descriptive(const TypeIdentifier& id) {
        if (is_primitive_kind(id.discriminator)) return true;
        if (id.discriminator >= TI_STRING8_SMALL && id.discriminator <= TI_STRING16_LARGE) return true;
        if (id.discriminator >= TI_PLAIN_SEQUENCE_SMALL && id.discriminator <= TI_PLAIN_MAP_LARGE) {
            return id.collection_header.equiv_kind == EK_BOTH;
        }
        return false;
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

    // ---- Minimal Struct/Union Binary Codecs ----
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
            if (!buf.read_scalar(dh) || dh > buf.remaining()) return false;
            const size_t end = buf.position() + dh;
            if (!deserialize_type_identifier(buf, st.base_type)) return false;
            if (buf.position() < end && !buf.skip(end - buf.position())) return false;
        }
        {
            uint32_t seq_dh = 0, count = 0;
            if (!buf.read_scalar(seq_dh) || seq_dh > buf.remaining()) return false;
            const size_t seq_end = buf.position() + seq_dh;
            if (!buf.read_scalar(count)) return false;
            st.members.resize(count);
            for (uint32_t i = 0; i < count; ++i) {
                uint32_t m_dh = 0;
                if (!buf.read_scalar(m_dh) || m_dh > buf.remaining()) return false;
                const size_t m_end = buf.position() + m_dh;
                auto& m = st.members[i];
                if (!buf.read_scalar(m.member_id)) return false;
                if (!buf.read_scalar(m.member_flags)) return false;
                if (!deserialize_type_identifier(buf, m.member_type_id)) return false;
                for (uint8_t& b : m.name_hash) if (!buf.read_byte(b)) return false;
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
            if (!buf.read_scalar(hdr_dh) || hdr_dh > buf.remaining()) return false;
            if (hdr_dh > 0 && !buf.skip(hdr_dh)) return false;
        }
        {
            uint32_t dh = 0;
            if (!buf.read_scalar(dh) || dh > buf.remaining()) return false;
            const size_t end = buf.position() + dh;
            if (!buf.read_scalar(ut.discriminator_flags)) return false;
            if (!deserialize_type_identifier(buf, ut.discriminator_type_id)) return false;
            if (buf.position() < end && !buf.skip(end - buf.position())) return false;
        }
        {
            uint32_t seq_dh = 0, count = 0;
            if (!buf.read_scalar(seq_dh) || seq_dh > buf.remaining()) return false;
            const size_t seq_end = buf.position() + seq_dh;
            if (!buf.read_scalar(count)) return false;
            ut.members.resize(count);
            for (uint32_t i = 0; i < count; ++i) {
                uint32_t m_dh = 0;
                if (!buf.read_scalar(m_dh) || m_dh > buf.remaining()) return false;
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
                for (uint8_t& b : m.name_hash) if (!buf.read_byte(b)) return false;
                if (buf.position() < m_end && !buf.skip(m_end - buf.position())) return false;
            }
            if (buf.position() < seq_end && !buf.skip(seq_end - buf.position())) return false;
        }
        return true;
    }

    // ---- Complete Struct/Union Binary Codecs (Annex B) ----
    // CompleteTypeDetail (@final): @optional ann_builtin (bool=0), @optional ann_custom (bool=0), QualifiedTypeName
    static void write_complete_type_detail(const ObjectName& type_name, Xcdr2Buffer& buf) {
        buf.write_scalar<uint8_t>(0); // ann_builtin absent
        buf.write_scalar<uint8_t>(0); // ann_custom absent
        write_string(type_name, buf);
    }

    static bool read_complete_type_detail(Xcdr2Buffer& buf, ObjectName& type_name) {
        uint8_t has_builtin = 0, has_custom = 0;
        if (!buf.read_scalar(has_builtin) || !buf.read_scalar(has_custom)) return false;
        if (has_builtin || has_custom) return false; // optional custom annotations not yet populated
        return read_string(buf, type_name);
    }

    // CompleteMemberDetail (@final): MemberName, @optional ann_builtin (bool=0), @optional ann_custom (bool=0)
    static void write_complete_member_detail(const ObjectName& member_name, Xcdr2Buffer& buf) {
        write_string(member_name, buf);
        buf.write_scalar<uint8_t>(0); // ann_builtin absent
        buf.write_scalar<uint8_t>(0); // ann_custom absent
    }

    static bool read_complete_member_detail(Xcdr2Buffer& buf, ObjectName& member_name) {
        if (!read_string(buf, member_name)) return false;
        uint8_t has_builtin = 0, has_custom = 0;
        if (!buf.read_scalar(has_builtin) || !buf.read_scalar(has_custom)) return false;
        return !has_builtin && !has_custom;
    }

    static void write_complete_struct(const CompleteStructType& st, Xcdr2Buffer& buf) {
        buf.write_scalar<uint16_t>(st.struct_flags);
        {
            // CompleteStructHeader (@appendable)
            const size_t dh = buf.reserve_u32();
            const size_t start = buf.position();
            serialize_type_identifier(st.base_type, buf);
            write_complete_type_detail(st.type_name, buf);
            buf.patch_u32(dh, static_cast<uint32_t>(buf.position() - start));
        }
        {
            // CompleteStructMemberSeq (non-primitive sequence)
            const size_t seq_dh = buf.reserve_u32();
            const size_t seq_start = buf.position();
            buf.write_scalar<uint32_t>(static_cast<uint32_t>(st.members.size()));
            for (const auto& m : st.members) {
                const size_t m_dh = buf.reserve_u32();
                const size_t m_start = buf.position();
                buf.write_scalar<uint32_t>(m.member_id);
                buf.write_scalar<uint16_t>(m.member_flags);
                serialize_type_identifier(m.member_type_id, buf);
                write_complete_member_detail(m.name, buf);
                buf.patch_u32(m_dh, static_cast<uint32_t>(buf.position() - m_start));
            }
            buf.patch_u32(seq_dh, static_cast<uint32_t>(buf.position() - seq_start));
        }
    }

    static bool read_complete_struct(Xcdr2Buffer& buf, CompleteStructType& st) {
        if (!buf.read_scalar(st.struct_flags)) return false;
        {
            uint32_t dh = 0;
            if (!buf.read_scalar(dh) || dh > buf.remaining()) return false;
            const size_t end = buf.position() + dh;
            if (!deserialize_type_identifier(buf, st.base_type)) return false;
            if (!read_complete_type_detail(buf, st.type_name)) return false;
            if (buf.position() < end && !buf.skip(end - buf.position())) return false;
        }
        {
            uint32_t seq_dh = 0, count = 0;
            if (!buf.read_scalar(seq_dh) || seq_dh > buf.remaining()) return false;
            const size_t seq_end = buf.position() + seq_dh;
            if (!buf.read_scalar(count)) return false;
            st.members.resize(count);
            for (uint32_t i = 0; i < count; ++i) {
                uint32_t m_dh = 0;
                if (!buf.read_scalar(m_dh) || m_dh > buf.remaining()) return false;
                const size_t m_end = buf.position() + m_dh;
                auto& m = st.members[i];
                if (!buf.read_scalar(m.member_id)) return false;
                if (!buf.read_scalar(m.member_flags)) return false;
                if (!deserialize_type_identifier(buf, m.member_type_id)) return false;
                if (!read_complete_member_detail(buf, m.name)) return false;
                if (buf.position() < m_end && !buf.skip(m_end - buf.position())) return false;
            }
            if (buf.position() < seq_end && !buf.skip(seq_end - buf.position())) return false;
        }
        return true;
    }

    static void write_complete_union(const CompleteUnionType& ut, Xcdr2Buffer& buf) {
        buf.write_scalar<uint16_t>(ut.union_flags);
        {
            // CompleteUnionHeader (@appendable)
            const size_t dh = buf.reserve_u32();
            const size_t start = buf.position();
            write_complete_type_detail(ut.type_name, buf);
            buf.patch_u32(dh, static_cast<uint32_t>(buf.position() - start));
        }
        {
            // CompleteDiscriminatorMember (@appendable)
            const size_t dh = buf.reserve_u32();
            const size_t start = buf.position();
            buf.write_scalar<uint16_t>(ut.discriminator_flags);
            serialize_type_identifier(ut.discriminator_type_id, buf);
            buf.write_scalar<uint8_t>(0); // ann_builtin absent
            buf.write_scalar<uint8_t>(0); // ann_custom absent
            buf.patch_u32(dh, static_cast<uint32_t>(buf.position() - start));
        }
        {
            // CompleteUnionMemberSeq (non-primitive sequence)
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
                write_complete_member_detail(m.name, buf);
                buf.patch_u32(m_dh, static_cast<uint32_t>(buf.position() - m_start));
            }
            buf.patch_u32(seq_dh, static_cast<uint32_t>(buf.position() - seq_start));
        }
    }

    static bool read_complete_union(Xcdr2Buffer& buf, CompleteUnionType& ut) {
        if (!buf.read_scalar(ut.union_flags)) return false;
        {
            uint32_t dh = 0;
            if (!buf.read_scalar(dh) || dh > buf.remaining()) return false;
            const size_t end = buf.position() + dh;
            if (!read_complete_type_detail(buf, ut.type_name)) return false;
            if (buf.position() < end && !buf.skip(end - buf.position())) return false;
        }
        {
            uint32_t dh = 0;
            if (!buf.read_scalar(dh) || dh > buf.remaining()) return false;
            const size_t end = buf.position() + dh;
            if (!buf.read_scalar(ut.discriminator_flags)) return false;
            if (!deserialize_type_identifier(buf, ut.discriminator_type_id)) return false;
            if (buf.position() < end && !buf.skip(end - buf.position())) return false;
        }
        {
            uint32_t seq_dh = 0, count = 0;
            if (!buf.read_scalar(seq_dh) || seq_dh > buf.remaining()) return false;
            const size_t seq_end = buf.position() + seq_dh;
            if (!buf.read_scalar(count)) return false;
            ut.members.resize(count);
            for (uint32_t i = 0; i < count; ++i) {
                uint32_t m_dh = 0;
                if (!buf.read_scalar(m_dh) || m_dh > buf.remaining()) return false;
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
                if (!read_complete_member_detail(buf, m.name)) return false;
                if (buf.position() < m_end && !buf.skip(m_end - buf.position())) return false;
            }
            if (buf.position() < seq_end && !buf.skip(seq_end - buf.position())) return false;
        }
        return true;
    }
};

} // namespace smartdds::xtypes
