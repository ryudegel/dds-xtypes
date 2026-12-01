#pragma once

#include "TypeRegistry.hpp"
#include <array>
#include <cstdint>
#include <functional>
#include <iomanip>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace smartdds::xtypes {

// -----------------------------------------------------------------------------
// Clause 7.6.3.3.2: Types reused from DDS-RPC & RTPS
// -----------------------------------------------------------------------------
using GuidPrefix_t = std::array<uint8_t, 12>;

struct EntityId_t {
    std::array<uint8_t, 3> entityKey{};
    uint8_t entityKind = 0;

    bool operator==(const EntityId_t& rhs) const {
        return entityKey == rhs.entityKey && entityKind == rhs.entityKind;
    }
};

struct GUID_t {
    GuidPrefix_t guidPrefix{};
    EntityId_t entityId{};

    bool operator==(const GUID_t& rhs) const {
        return guidPrefix == rhs.guidPrefix && entityId == rhs.entityId;
    }
};

struct SequenceNumber_t {
    int32_t high = 0;
    uint32_t low = 0;

    bool operator==(const SequenceNumber_t& rhs) const {
        return high == rhs.high && low == rhs.low;
    }
};

struct SampleIdentity {
    GUID_t writer_guid{};
    SequenceNumber_t sequence_number{};

    bool operator==(const SampleIdentity& rhs) const {
        return writer_guid == rhs.writer_guid && sequence_number == rhs.sequence_number;
    }
};

enum class RemoteExceptionCode_t : int32_t {
    REMOTE_EX_OK = 0,
    REMOTE_EX_UNSUPPORTED = 1,
    REMOTE_EX_INVALID_ARGUMENT = 2,
    REMOTE_EX_OUT_OF_RESOURCES = 3,
    REMOTE_EX_UNKNOWN_OPERATION = 4,
    REMOTE_EX_UNKNOWN_EXCEPTION = 5
};

struct RequestHeader {
    SampleIdentity requestId{};
    std::string instanceName; // max 255 chars
};

struct ReplyHeader {
    SampleIdentity relatedRequestId{};
    RemoteExceptionCode_t remoteEx = RemoteExceptionCode_t::REMOTE_EX_OK;
};

// -----------------------------------------------------------------------------
// Table 61 & Table 62: Built-in TypeLookup Service Endpoints & Bitmasks
// -----------------------------------------------------------------------------
namespace BuiltinTypeLookupEndpoints {
    constexpr EntityId_t ENTITYID_TL_SVC_REQ_WRITER   = {{0x00, 0x03, 0x00}, 0xC3};
    constexpr EntityId_t ENTITYID_TL_SVC_REQ_READER   = {{0x00, 0x03, 0x00}, 0xC4};
    constexpr EntityId_t ENTITYID_TL_SVC_REPLY_WRITER = {{0x00, 0x03, 0x01}, 0xC3};
    constexpr EntityId_t ENTITYID_TL_SVC_REPLY_READER = {{0x00, 0x03, 0x01}, 0xC4};

    // ParticipantBuiltinTopicData::availableBuiltinEndpoints bits (Table 62)
    constexpr uint32_t BUILTIN_ENDPOINT_TL_SVC_REQ_WRITER   = (1u << 12);
    constexpr uint32_t BUILTIN_ENDPOINT_TL_SVC_REQ_READER   = (1u << 13);
    constexpr uint32_t BUILTIN_ENDPOINT_TL_SVC_REPLY_WRITER = (1u << 14);
    constexpr uint32_t BUILTIN_ENDPOINT_TL_SVC_REPLY_READER = (1u << 15);
    constexpr uint32_t BUILTIN_ENDPOINT_TL_SVC_ALL          = (0xFu << 12);

    // Clause 7.6.3.3.4: "dds.builtin.TOS." + lowercase hex GUID
    inline std::string make_instance_name(const GuidPrefix_t& prefix) {
        std::ostringstream oss;
        oss << "dds.builtin.TOS.";
        for (uint8_t b : prefix) {
            oss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(b);
        }
        return oss.str();
    }
}

// -----------------------------------------------------------------------------
// Clause 7.6.3.3.3: TypeLookup Operation HashIds & Message Structures
// -----------------------------------------------------------------------------
constexpr uint32_t TypeLookup_getTypes_HashId        = 0x018252d3u; // @hashid("getTypes")
constexpr uint32_t TypeLookup_getDependencies_HashId = 0x05aafb31u; // @hashid("getDependencies")

namespace TypeLookupMemberHashId {
    constexpr MemberId TYPE_IDS            = 0x0c536065u; // @hashid("type_ids")
    constexpr MemberId TYPES               = 0x02804ad1u; // @hashid("types")
    constexpr MemberId COMPLETE_TO_MINIMAL = 0x0b8e6577u; // @hashid("complete_to_minimal")
    constexpr MemberId CONTINUATION_POINT  = 0x0508e3d2u; // @hashid("continuation_point")
    constexpr MemberId DEPENDENT_TYPEIDS   = 0x0ba4dfc9u; // @hashid("dependent_typeids")
}

struct TypeLookup_getTypes_In {
    std::vector<TypeIdentifier> type_ids;
};

struct TypeLookup_getTypes_Out {
    std::vector<TypeIdentifierTypeObjectPair> types;
    std::vector<TypeIdentifierPair> complete_to_minimal;
};

struct TypeLookup_getTypes_Result {
    int32_t discriminator = static_cast<int32_t>(ReturnCode_t::RETCODE_OK);
    TypeLookup_getTypes_Out result;
};

struct TypeLookup_getTypeDependencies_In {
    std::vector<TypeIdentifier> type_ids;
    std::vector<uint8_t> continuation_point; // max 32 octets
};

struct TypeLookup_getTypeDependencies_Out {
    std::vector<TypeIdentifierWithSize> dependent_typeids;
    std::vector<uint8_t> continuation_point; // max 32 octets
};

struct TypeLookup_getTypeDependencies_Result {
    int32_t discriminator = static_cast<int32_t>(ReturnCode_t::RETCODE_OK);
    TypeLookup_getTypeDependencies_Out result;
};

struct TypeLookup_Call {
    uint32_t discriminator = TypeLookup_getTypes_HashId;
    TypeLookup_getTypes_In getTypes;
    TypeLookup_getTypeDependencies_In getTypeDependencies;
};

struct TypeLookup_Request {
    RequestHeader header;
    TypeLookup_Call data;
};

struct TypeLookup_Return {
    uint32_t discriminator = TypeLookup_getTypes_HashId;
    TypeLookup_getTypes_Result getType;
    TypeLookup_getTypeDependencies_Result getTypeDependencies;
};

struct TypeLookup_Reply {
    ReplyHeader header; // DDS-RPC ReplyHeader (spec IDL typo errata 보정)
    TypeLookup_Return return_data;
};

// -----------------------------------------------------------------------------
// TypeLookupCodec: XCDR2 Wire Codec for TypeLookup_Request & TypeLookup_Reply
// -----------------------------------------------------------------------------
class TypeLookupCodec {
public:
    static std::vector<uint8_t> serialize_request(const TypeLookup_Request& req) {
        Xcdr2Buffer buf(Endianness::LITTLE);
        // RTPS Encapsulation (D_CDR2_LE)
        buf.write_byte(EncapsulationId::D_CDR2_LE[0]);
        buf.write_byte(EncapsulationId::D_CDR2_LE[1]);
        buf.write_byte(0x00);
        buf.write_byte(0x00);
        buf.reset_origin();

        write_request_header(req.header, buf);
        buf.write_scalar<uint32_t>(req.data.discriminator);

        if (req.data.discriminator == TypeLookup_getTypes_HashId) {
            write_get_types_in(req.data.getTypes, buf);
        } else if (req.data.discriminator == TypeLookup_getDependencies_HashId) {
            write_get_deps_in(req.data.getTypeDependencies, buf);
        }
        return buf.bytes();
    }

    static bool deserialize_request(const std::vector<uint8_t>& wire, TypeLookup_Request& req) {
        Xcdr2Buffer buf;
        buf.load(wire);
        uint8_t h0 = 0, h1 = 0, o0 = 0, o1 = 0;
        if (!buf.read_byte(h0) || !buf.read_byte(h1) || !buf.read_byte(o0) || !buf.read_byte(o1)) {
            return false;
        }
        buf.set_endianness((h1 & 0x01u) ? Endianness::LITTLE : Endianness::BIG);
        buf.reset_origin();

        if (!read_request_header(buf, req.header)) return false;
        if (!buf.read_scalar(req.data.discriminator)) return false;

        if (req.data.discriminator == TypeLookup_getTypes_HashId) {
            return read_get_types_in(buf, req.data.getTypes);
        }
        if (req.data.discriminator == TypeLookup_getDependencies_HashId) {
            return read_get_deps_in(buf, req.data.getTypeDependencies);
        }
        return false;
    }

    static std::vector<uint8_t> serialize_reply(const TypeLookup_Reply& rep) {
        Xcdr2Buffer buf(Endianness::LITTLE);
        buf.write_byte(EncapsulationId::D_CDR2_LE[0]);
        buf.write_byte(EncapsulationId::D_CDR2_LE[1]);
        buf.write_byte(0x00);
        buf.write_byte(0x00);
        buf.reset_origin();

        write_reply_header(rep.header, buf);
        buf.write_scalar<uint32_t>(rep.return_data.discriminator);

        if (rep.return_data.discriminator == TypeLookup_getTypes_HashId) {
            buf.write_scalar<int32_t>(rep.return_data.getType.discriminator);
            if (rep.return_data.getType.discriminator == static_cast<int32_t>(ReturnCode_t::RETCODE_OK)) {
                write_get_types_out(rep.return_data.getType.result, buf);
            }
        } else if (rep.return_data.discriminator == TypeLookup_getDependencies_HashId) {
            buf.write_scalar<int32_t>(rep.return_data.getTypeDependencies.discriminator);
            if (rep.return_data.getTypeDependencies.discriminator == static_cast<int32_t>(ReturnCode_t::RETCODE_OK)) {
                write_get_deps_out(rep.return_data.getTypeDependencies.result, buf);
            }
        }
        return buf.bytes();
    }

    static bool deserialize_reply(const std::vector<uint8_t>& wire, TypeLookup_Reply& rep) {
        Xcdr2Buffer buf;
        buf.load(wire);
        uint8_t h0 = 0, h1 = 0, o0 = 0, o1 = 0;
        if (!buf.read_byte(h0) || !buf.read_byte(h1) || !buf.read_byte(o0) || !buf.read_byte(o1)) {
            return false;
        }
        buf.set_endianness((h1 & 0x01u) ? Endianness::LITTLE : Endianness::BIG);
        buf.reset_origin();

        if (!read_reply_header(buf, rep.header)) return false;
        if (!buf.read_scalar(rep.return_data.discriminator)) return false;

        if (rep.return_data.discriminator == TypeLookup_getTypes_HashId) {
            if (!buf.read_scalar(rep.return_data.getType.discriminator)) return false;
            if (rep.return_data.getType.discriminator == static_cast<int32_t>(ReturnCode_t::RETCODE_OK)) {
                return read_get_types_out(buf, rep.return_data.getType.result);
            }
            return true;
        }
        if (rep.return_data.discriminator == TypeLookup_getDependencies_HashId) {
            if (!buf.read_scalar(rep.return_data.getTypeDependencies.discriminator)) return false;
            if (rep.return_data.getTypeDependencies.discriminator == static_cast<int32_t>(ReturnCode_t::RETCODE_OK)) {
                return read_get_deps_out(buf, rep.return_data.getTypeDependencies.result);
            }
            return true;
        }
        return false;
    }

private:
    static void write_sample_identity(const SampleIdentity& sid, Xcdr2Buffer& buf) {
        for (uint8_t b : sid.writer_guid.guidPrefix) buf.write_byte(b);
        for (uint8_t b : sid.writer_guid.entityId.entityKey) buf.write_byte(b);
        buf.write_byte(sid.writer_guid.entityId.entityKind);
        buf.write_scalar<int32_t>(sid.sequence_number.high);
        buf.write_scalar<uint32_t>(sid.sequence_number.low);
    }

    static bool read_sample_identity(Xcdr2Buffer& buf, SampleIdentity& sid) {
        for (uint8_t& b : sid.writer_guid.guidPrefix) if (!buf.read_byte(b)) return false;
        for (uint8_t& b : sid.writer_guid.entityId.entityKey) if (!buf.read_byte(b)) return false;
        if (!buf.read_byte(sid.writer_guid.entityId.entityKind)) return false;
        return buf.read_scalar(sid.sequence_number.high) &&
               buf.read_scalar(sid.sequence_number.low);
    }

    static void write_string(const std::string& s, Xcdr2Buffer& buf) {
        buf.write_scalar<uint32_t>(static_cast<uint32_t>(s.size() + 1));
        for (char c : s) buf.write_byte(static_cast<uint8_t>(c));
        buf.write_byte(0x00);
    }

    static bool read_string(Xcdr2Buffer& buf, std::string& s) {
        uint32_t len = 0;
        if (!buf.read_scalar(len) || len == 0) return false;
        s.assign(len - 1, '\0');
        for (uint32_t i = 0; i < len - 1; ++i) {
            uint8_t c = 0;
            if (!buf.read_byte(c)) return false;
            s[i] = static_cast<char>(c);
        }
        uint8_t nul = 0;
        return buf.read_byte(nul);
    }

    static void write_request_header(const RequestHeader& h, Xcdr2Buffer& buf) {
        write_sample_identity(h.requestId, buf);
        write_string(h.instanceName, buf);
    }

    static bool read_request_header(Xcdr2Buffer& buf, RequestHeader& h) {
        return read_sample_identity(buf, h.requestId) && read_string(buf, h.instanceName);
    }

    static void write_reply_header(const ReplyHeader& h, Xcdr2Buffer& buf) {
        write_sample_identity(h.relatedRequestId, buf);
        buf.write_scalar<int32_t>(static_cast<int32_t>(h.remoteEx));
    }

    static bool read_reply_header(Xcdr2Buffer& buf, ReplyHeader& h) {
        int32_t code = 0;
        if (!read_sample_identity(buf, h.relatedRequestId) || !buf.read_scalar(code)) return false;
        h.remoteEx = static_cast<RemoteExceptionCode_t>(code);
        return true;
    }

    static void write_tid_seq(const std::vector<TypeIdentifier>& ids, Xcdr2Buffer& buf) {
        const size_t dh = buf.reserve_u32();
        const size_t start = buf.position();
        buf.write_scalar<uint32_t>(static_cast<uint32_t>(ids.size()));
        for (const auto& id : ids) TypeObjectCodec::serialize_type_identifier(id, buf);
        buf.patch_u32(dh, static_cast<uint32_t>(buf.position() - start));
    }

    static bool read_tid_seq(Xcdr2Buffer& buf, std::vector<TypeIdentifier>& ids) {
        uint32_t dh = 0, cnt = 0;
        if (!buf.read_scalar(dh)) return false;
        const size_t end = buf.position() + dh;
        if (!buf.read_scalar(cnt)) return false;
        ids.resize(cnt);
        for (uint32_t i = 0; i < cnt; ++i) {
            if (!TypeObjectCodec::deserialize_type_identifier(buf, ids[i])) return false;
        }
        if (buf.position() < end && !buf.skip(end - buf.position())) return false;
        return true;
    }

    static void write_get_types_in(const TypeLookup_getTypes_In& in, Xcdr2Buffer& buf) {
        // MUTABLE struct
        const size_t dh = buf.reserve_u32();
        const size_t start = buf.position();
        buf.write_scalar<uint32_t>((4u << 28) | TypeLookupMemberHashId::TYPE_IDS);
        const size_t ni = buf.reserve_u32();
        const size_t ms = buf.position();
        write_tid_seq(in.type_ids, buf);
        buf.patch_u32(ni, static_cast<uint32_t>(buf.position() - ms));
        buf.patch_u32(dh, static_cast<uint32_t>(buf.position() - start));
    }

    static bool read_get_types_in(Xcdr2Buffer& buf, TypeLookup_getTypes_In& in) {
        uint32_t dh = 0;
        if (!buf.read_scalar(dh)) return false;
        const size_t end = buf.position() + dh;
        while (buf.position() < end) {
            uint32_t em1 = 0, len = 0;
            if (!buf.read_scalar(em1) || !buf.read_scalar(len)) return false;
            const MemberId id = em1 & 0x0FFFFFFFu;
            const size_t m_end = buf.position() + len;
            if (id == TypeLookupMemberHashId::TYPE_IDS) {
                if (!read_tid_seq(buf, in.type_ids)) return false;
            }
            if (buf.position() < m_end && !buf.skip(m_end - buf.position())) return false;
        }
        return true;
    }

    static void write_get_types_out(const TypeLookup_getTypes_Out& out, Xcdr2Buffer& buf) {
        const size_t dh = buf.reserve_u32();
        const size_t start = buf.position();

        // @hashid("types")
        buf.write_scalar<uint32_t>((4u << 28) | TypeLookupMemberHashId::TYPES);
        const size_t ni1 = buf.reserve_u32();
        const size_t ms1 = buf.position();
        {
            const size_t sdh = buf.reserve_u32();
            const size_t ss = buf.position();
            buf.write_scalar<uint32_t>(static_cast<uint32_t>(out.types.size()));
            for (const auto& pair : out.types) {
                TypeObjectCodec::serialize_type_identifier(pair.type_identifier, buf);
                TypeObjectCodec::serialize_type_object(pair.type_object, buf);
            }
            buf.patch_u32(sdh, static_cast<uint32_t>(buf.position() - ss));
        }
        buf.patch_u32(ni1, static_cast<uint32_t>(buf.position() - ms1));

        // @hashid("complete_to_minimal")
        buf.write_scalar<uint32_t>((4u << 28) | TypeLookupMemberHashId::COMPLETE_TO_MINIMAL);
        const size_t ni2 = buf.reserve_u32();
        const size_t ms2 = buf.position();
        {
            const size_t sdh = buf.reserve_u32();
            const size_t ss = buf.position();
            buf.write_scalar<uint32_t>(static_cast<uint32_t>(out.complete_to_minimal.size()));
            for (const auto& p : out.complete_to_minimal) {
                TypeObjectCodec::serialize_type_identifier(p.type_identifier1, buf);
                TypeObjectCodec::serialize_type_identifier(p.type_identifier2, buf);
            }
            buf.patch_u32(sdh, static_cast<uint32_t>(buf.position() - ss));
        }
        buf.patch_u32(ni2, static_cast<uint32_t>(buf.position() - ms2));

        buf.patch_u32(dh, static_cast<uint32_t>(buf.position() - start));
    }

    static bool read_get_types_out(Xcdr2Buffer& buf, TypeLookup_getTypes_Out& out) {
        uint32_t dh = 0;
        if (!buf.read_scalar(dh)) return false;
        const size_t end = buf.position() + dh;
        while (buf.position() < end) {
            uint32_t em1 = 0, len = 0;
            if (!buf.read_scalar(em1) || !buf.read_scalar(len)) return false;
            const MemberId id = em1 & 0x0FFFFFFFu;
            const size_t m_end = buf.position() + len;
            if (id == TypeLookupMemberHashId::TYPES) {
                uint32_t sdh = 0, cnt = 0;
                if (!buf.read_scalar(sdh)) return false;
                const size_t send = buf.position() + sdh;
                if (!buf.read_scalar(cnt)) return false;
                out.types.resize(cnt);
                for (uint32_t i = 0; i < cnt; ++i) {
                    if (!TypeObjectCodec::deserialize_type_identifier(buf, out.types[i].type_identifier)) return false;
                    if (!TypeObjectCodec::deserialize_type_object(buf, out.types[i].type_object)) return false;
                }
                if (buf.position() < send && !buf.skip(send - buf.position())) return false;
            } else if (id == TypeLookupMemberHashId::COMPLETE_TO_MINIMAL) {
                uint32_t sdh = 0, cnt = 0;
                if (!buf.read_scalar(sdh)) return false;
                const size_t send = buf.position() + sdh;
                if (!buf.read_scalar(cnt)) return false;
                out.complete_to_minimal.resize(cnt);
                for (uint32_t i = 0; i < cnt; ++i) {
                    if (!TypeObjectCodec::deserialize_type_identifier(buf, out.complete_to_minimal[i].type_identifier1)) return false;
                    if (!TypeObjectCodec::deserialize_type_identifier(buf, out.complete_to_minimal[i].type_identifier2)) return false;
                }
                if (buf.position() < send && !buf.skip(send - buf.position())) return false;
            }
            if (buf.position() < m_end && !buf.skip(m_end - buf.position())) return false;
        }
        return true;
    }

    static void write_get_deps_in(const TypeLookup_getTypeDependencies_In& in, Xcdr2Buffer& buf) {
        const size_t dh = buf.reserve_u32();
        const size_t start = buf.position();

        buf.write_scalar<uint32_t>((4u << 28) | TypeLookupMemberHashId::TYPE_IDS);
        const size_t ni1 = buf.reserve_u32();
        const size_t ms1 = buf.position();
        write_tid_seq(in.type_ids, buf);
        buf.patch_u32(ni1, static_cast<uint32_t>(buf.position() - ms1));

        buf.write_scalar<uint32_t>((4u << 28) | TypeLookupMemberHashId::CONTINUATION_POINT);
        const size_t ni2 = buf.reserve_u32();
        const size_t ms2 = buf.position();
        buf.write_scalar<uint32_t>(static_cast<uint32_t>(in.continuation_point.size()));
        for (uint8_t b : in.continuation_point) buf.write_byte(b);
        buf.patch_u32(ni2, static_cast<uint32_t>(buf.position() - ms2));

        buf.patch_u32(dh, static_cast<uint32_t>(buf.position() - start));
    }

    static bool read_get_deps_in(Xcdr2Buffer& buf, TypeLookup_getTypeDependencies_In& in) {
        uint32_t dh = 0;
        if (!buf.read_scalar(dh)) return false;
        const size_t end = buf.position() + dh;
        while (buf.position() < end) {
            uint32_t em1 = 0, len = 0;
            if (!buf.read_scalar(em1) || !buf.read_scalar(len)) return false;
            const MemberId id = em1 & 0x0FFFFFFFu;
            const size_t m_end = buf.position() + len;
            if (id == TypeLookupMemberHashId::TYPE_IDS) {
                if (!read_tid_seq(buf, in.type_ids)) return false;
            } else if (id == TypeLookupMemberHashId::CONTINUATION_POINT) {
                uint32_t cnt = 0;
                if (!buf.read_scalar(cnt)) return false;
                in.continuation_point.resize(cnt);
                for (uint32_t i = 0; i < cnt; ++i) {
                    if (!buf.read_byte(in.continuation_point[i])) return false;
                }
            }
            if (buf.position() < m_end && !buf.skip(m_end - buf.position())) return false;
        }
        return true;
    }

    static void write_get_deps_out(const TypeLookup_getTypeDependencies_Out& out, Xcdr2Buffer& buf) {
        const size_t dh = buf.reserve_u32();
        const size_t start = buf.position();

        buf.write_scalar<uint32_t>((4u << 28) | TypeLookupMemberHashId::DEPENDENT_TYPEIDS);
        const size_t ni1 = buf.reserve_u32();
        const size_t ms1 = buf.position();
        {
            const size_t sdh = buf.reserve_u32();
            const size_t ss = buf.position();
            buf.write_scalar<uint32_t>(static_cast<uint32_t>(out.dependent_typeids.size()));
            for (const auto& d : out.dependent_typeids) {
                TypeObjectCodec::serialize_type_identifier_with_size(d, buf);
            }
            buf.patch_u32(sdh, static_cast<uint32_t>(buf.position() - ss));
        }
        buf.patch_u32(ni1, static_cast<uint32_t>(buf.position() - ms1));

        if (!out.continuation_point.empty()) {
            buf.write_scalar<uint32_t>((4u << 28) | TypeLookupMemberHashId::CONTINUATION_POINT);
            const size_t ni2 = buf.reserve_u32();
            const size_t ms2 = buf.position();
            buf.write_scalar<uint32_t>(static_cast<uint32_t>(out.continuation_point.size()));
            for (uint8_t b : out.continuation_point) buf.write_byte(b);
            buf.patch_u32(ni2, static_cast<uint32_t>(buf.position() - ms2));
        }

        buf.patch_u32(dh, static_cast<uint32_t>(buf.position() - start));
    }

    static bool read_get_deps_out(Xcdr2Buffer& buf, TypeLookup_getTypeDependencies_Out& out) {
        uint32_t dh = 0;
        if (!buf.read_scalar(dh)) return false;
        const size_t end = buf.position() + dh;
        while (buf.position() < end) {
            uint32_t em1 = 0, len = 0;
            if (!buf.read_scalar(em1) || !buf.read_scalar(len)) return false;
            const MemberId id = em1 & 0x0FFFFFFFu;
            const size_t m_end = buf.position() + len;
            if (id == TypeLookupMemberHashId::DEPENDENT_TYPEIDS) {
                uint32_t sdh = 0, cnt = 0;
                if (!buf.read_scalar(sdh)) return false;
                const size_t send = buf.position() + sdh;
                if (!buf.read_scalar(cnt)) return false;
                out.dependent_typeids.resize(cnt);
                for (uint32_t i = 0; i < cnt; ++i) {
                    if (!TypeObjectCodec::deserialize_type_identifier_with_size(buf, out.dependent_typeids[i])) return false;
                }
                if (buf.position() < send && !buf.skip(send - buf.position())) return false;
            } else if (id == TypeLookupMemberHashId::CONTINUATION_POINT) {
                uint32_t cnt = 0;
                if (!buf.read_scalar(cnt)) return false;
                out.continuation_point.resize(cnt);
                for (uint32_t i = 0; i < cnt; ++i) {
                    if (!buf.read_byte(out.continuation_point[i])) return false;
                }
            }
            if (buf.position() < m_end && !buf.skip(m_end - buf.position())) return false;
        }
        return true;
    }
};

// -----------------------------------------------------------------------------
// Built-in TypeLookup Server (RequestDataReader + ReplyDataWriter 역할)
// -----------------------------------------------------------------------------
class TypeLookupServer {
public:
    TypeLookupServer(GuidPrefix_t local_prefix,
                     TypeRegistry& registry,
                     size_t max_deps_per_reply = 64)
        : local_instance_name_(BuiltinTypeLookupEndpoints::make_instance_name(local_prefix)),
          registry_(registry),
          max_deps_per_reply_(max_deps_per_reply) {}

    const std::string& instance_name() const { return local_instance_name_; }

    // RTPS RequestDataReader 수신 콜백 진입점 -> 직렬화된 Reply 바이트 반환
    bool handle_wire_request(const std::vector<uint8_t>& req_wire,
                             std::vector<uint8_t>& out_reply_wire) const {
        TypeLookup_Request req;
        if (!TypeLookupCodec::deserialize_request(req_wire, req)) return false;

        // 타겟 Participant가 일치하는 요청만 처리 (빈 instanceName은 브로드캐스트 허용)
        if (!req.header.instanceName.empty() && req.header.instanceName != local_instance_name_) {
            return false;
        }

        TypeLookup_Reply rep = process_request(req);
        out_reply_wire = TypeLookupCodec::serialize_reply(rep);
        return true;
    }

    TypeLookup_Reply process_request(const TypeLookup_Request& req) const {
        TypeLookup_Reply rep;
        rep.header.relatedRequestId = req.header.requestId;
        rep.header.remoteEx = RemoteExceptionCode_t::REMOTE_EX_OK;
        rep.return_data.discriminator = req.data.discriminator;

        if (req.data.discriminator == TypeLookup_getTypes_HashId) {
            rep.return_data.getType.discriminator = static_cast<int32_t>(ReturnCode_t::RETCODE_OK);
            for (const auto& tid : req.data.getTypes.type_ids) {
                auto pairs = registry_.lookup_type_objects_atomic(tid);
                for (auto& pair : pairs) {
                    if (pair.type_object.kind == EK_COMPLETE) {
                        TypeIdentifier min_id;
                        if (registry_.lookup_complete_to_minimal(pair.type_identifier, min_id)) {
                            rep.return_data.getType.result.complete_to_minimal.push_back(
                                {pair.type_identifier, min_id});
                        }
                    }
                    rep.return_data.getType.result.types.push_back(std::move(pair));
                }
            }
            return rep;
        }

        if (req.data.discriminator == TypeLookup_getDependencies_HashId) {
            rep.return_data.getTypeDependencies.discriminator =
                static_cast<int32_t>(ReturnCode_t::RETCODE_OK);
            auto all_deps = registry_.get_dependencies(req.data.getTypeDependencies.type_ids);

            size_t start_index = 0;
            const auto& cp = req.data.getTypeDependencies.continuation_point;
            if (cp.size() == 4) {
                start_index = static_cast<uint32_t>(cp[0]) |
                              (static_cast<uint32_t>(cp[1]) << 8) |
                              (static_cast<uint32_t>(cp[2]) << 16) |
                              (static_cast<uint32_t>(cp[3]) << 24);
            }

            if (start_index < all_deps.size()) {
                const size_t end_index = std::min(all_deps.size(), start_index + max_deps_per_reply_);
                auto& out_deps = rep.return_data.getTypeDependencies.result.dependent_typeids;
                out_deps.insert(out_deps.end(),
                                all_deps.begin() + static_cast<std::ptrdiff_t>(start_index),
                                all_deps.begin() + static_cast<std::ptrdiff_t>(end_index));

                if (end_index < all_deps.size()) {
                    const uint32_t next_idx = static_cast<uint32_t>(end_index);
                    rep.return_data.getTypeDependencies.result.continuation_point = {
                        static_cast<uint8_t>(next_idx & 0xFFu),
                        static_cast<uint8_t>((next_idx >> 8) & 0xFFu),
                        static_cast<uint8_t>((next_idx >> 16) & 0xFFu),
                        static_cast<uint8_t>((next_idx >> 24) & 0xFFu)
                    };
                }
            }
            return rep;
        }

        rep.header.remoteEx = RemoteExceptionCode_t::REMOTE_EX_UNKNOWN_OPERATION;
        return rep;
    }

private:
    std::string local_instance_name_;
    TypeRegistry& registry_;
    size_t max_deps_per_reply_;
};

// -----------------------------------------------------------------------------
// Built-in TypeLookup Client (RequestDataWriter + ReplyDataReader 역할)
// -----------------------------------------------------------------------------
class TypeLookupClient {
public:
    TypeLookupClient(GuidPrefix_t local_prefix, TypeRegistry& registry)
        : local_prefix_(local_prefix), registry_(registry) {}

    std::vector<uint8_t> create_get_types_request(const GuidPrefix_t& target_prefix,
                                                  const std::vector<TypeIdentifier>& type_ids,
                                                  SampleIdentity* out_req_id = nullptr) {
        TypeLookup_Request req;
        req.header.requestId = next_request_id();
        req.header.instanceName = BuiltinTypeLookupEndpoints::make_instance_name(target_prefix);
        req.data.discriminator = TypeLookup_getTypes_HashId;
        req.data.getTypes.type_ids = type_ids;
        if (out_req_id) *out_req_id = req.header.requestId;
        return TypeLookupCodec::serialize_request(req);
    }

    std::vector<uint8_t> create_get_dependencies_request(
        const GuidPrefix_t& target_prefix,
        const std::vector<TypeIdentifier>& type_ids,
        const std::vector<uint8_t>& continuation_point = {},
        SampleIdentity* out_req_id = nullptr) {
        TypeLookup_Request req;
        req.header.requestId = next_request_id();
        req.header.instanceName = BuiltinTypeLookupEndpoints::make_instance_name(target_prefix);
        req.data.discriminator = TypeLookup_getDependencies_HashId;
        req.data.getTypeDependencies.type_ids = type_ids;
        req.data.getTypeDependencies.continuation_point = continuation_point;
        if (out_req_id) *out_req_id = req.header.requestId;
        return TypeLookupCodec::serialize_request(req);
    }

    // Reply 수신 시 자동으로 로컬 TypeRegistry에 원격 MinimalTypeObject 등록
    bool handle_wire_reply(const std::vector<uint8_t>& rep_wire,
                           TypeLookup_Reply* out_parsed = nullptr) {
        TypeLookup_Reply rep;
        if (!TypeLookupCodec::deserialize_reply(rep_wire, rep)) return false;
        if (rep.header.remoteEx != RemoteExceptionCode_t::REMOTE_EX_OK) return false;

        if (rep.return_data.discriminator == TypeLookup_getTypes_HashId &&
            rep.return_data.getType.discriminator == static_cast<int32_t>(ReturnCode_t::RETCODE_OK)) {
            std::unordered_map<std::string, std::vector<TypeIdentifierTypeObjectPair>> scc_groups;
            for (const auto& pair : rep.return_data.getType.result.types) {
                if (pair.type_identifier.is_scc()) {
                    const std::string scc_key = TypeObjectCodec::to_key_string(
                        pair.type_identifier.as_whole_scc_identifier());
                    scc_groups[scc_key].push_back(pair);
                } else {
                    if (!registry_.register_remote_type_object(pair.type_identifier, pair.type_object)) {
                        return false;
                    }
                }
            }
            for (const auto& [k, grp] : scc_groups) {
                (void)k;
                if (!registry_.register_remote_scc(grp)) {
                    return false;
                }
            }
            for (const auto& c2m : rep.return_data.getType.result.complete_to_minimal) {
                registry_.register_complete_to_minimal(c2m.type_identifier1, c2m.type_identifier2);
            }
        }
        if (out_parsed) *out_parsed = std::move(rep);
        return true;
    }

private:
    SampleIdentity next_request_id() {
        SampleIdentity sid;
        sid.writer_guid.guidPrefix = local_prefix_;
        sid.writer_guid.entityId = BuiltinTypeLookupEndpoints::ENTITYID_TL_SVC_REQ_WRITER;
        sid.sequence_number.high = 0;
        sid.sequence_number.low = ++next_seq_low_;
        return sid;
    }

    GuidPrefix_t local_prefix_;
    TypeRegistry& registry_;
    uint32_t next_seq_low_ = 0;
};

} // namespace smartdds::xtypes
