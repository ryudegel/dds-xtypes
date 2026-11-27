#pragma once

#include <array>
#include <cstdint>
#include <limits>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace smartdds::xtypes {

// DDS Standard Return Codes
enum class ReturnCode_t : int32_t {
    RETCODE_OK = 0,
    RETCODE_ERROR = 1,
    RETCODE_UNSUPPORTED = 2,
    RETCODE_BAD_PARAMETER = 3,
    RETCODE_PRECONDITION_NOT_MET = 4,
    RETCODE_OUT_OF_RESOURCES = 5,
    RETCODE_NOT_ENABLED = 6,
    RETCODE_IMMUTABLE_POLICY = 7,
    RETCODE_INCONSISTENT_POLICY = 8,
    RETCODE_ALREADY_DELETED = 9,
    RETCODE_TIMEOUT = 10,
    RETCODE_NO_DATA = 11,
    RETCODE_ILLEGAL_OPERATION = 12
};

using ObjectName = std::string;  // max 256 chars (Annex C)
using MemberId = uint32_t;
using BoundSeq = std::vector<uint32_t>;
using UnionCaseLabelSeq = std::vector<int32_t>;
using IncludePathSeq = std::vector<std::string>;
using Parameters = std::map<ObjectName, ObjectName>;

constexpr uint32_t BOUND_UNLIMITED = 0;
constexpr MemberId MEMBER_ID_INVALID = 0x0FFFFFFFu;
constexpr MemberId DISCRIMINATOR_MEMBER_ID = 0;
constexpr size_t OBJECT_NAME_MAX_LENGTH = 256;

// OMG DDS-XTypes 1.3 Annex B / Annex C TypeKind
using TypeKind = uint8_t;

constexpr TypeKind TK_NONE       = 0x00;
constexpr TypeKind TK_BOOLEAN    = 0x01;
constexpr TypeKind TK_BYTE       = 0x02;
constexpr TypeKind TK_INT16      = 0x03;
constexpr TypeKind TK_INT32      = 0x04;
constexpr TypeKind TK_INT64      = 0x05;
constexpr TypeKind TK_UINT16     = 0x06;
constexpr TypeKind TK_UINT32     = 0x07;
constexpr TypeKind TK_UINT64     = 0x08;
constexpr TypeKind TK_FLOAT32    = 0x09;
constexpr TypeKind TK_FLOAT64    = 0x0A;
constexpr TypeKind TK_FLOAT128   = 0x0B;
constexpr TypeKind TK_INT8       = 0x0C;
constexpr TypeKind TK_UINT8      = 0x0D;
constexpr TypeKind TK_CHAR8      = 0x10;
constexpr TypeKind TK_CHAR16     = 0x11;

constexpr TypeKind TK_STRING8    = 0x20;
constexpr TypeKind TK_STRING16   = 0x21;

constexpr TypeKind TK_ALIAS      = 0x30;

constexpr TypeKind TK_ENUM       = 0x40;
constexpr TypeKind TK_BITMASK    = 0x41;

constexpr TypeKind TK_ANNOTATION = 0x50;
constexpr TypeKind TK_STRUCTURE  = 0x51;
constexpr TypeKind TK_UNION      = 0x52;
constexpr TypeKind TK_BITSET     = 0x53;

constexpr TypeKind TK_SEQUENCE   = 0x60;
constexpr TypeKind TK_ARRAY      = 0x61;
constexpr TypeKind TK_MAP        = 0x62;

// Annex B EquivalenceKind & TypeIdentifierKind
using EquivalenceKind = uint8_t;
constexpr EquivalenceKind EK_MINIMAL  = 0xF1;
constexpr EquivalenceKind EK_COMPLETE = 0xF2;
constexpr EquivalenceKind EK_BOTH     = 0xF3;

using TypeIdentifierKind = uint8_t;
constexpr TypeIdentifierKind TI_STRING8_SMALL                = 0x70;
constexpr TypeIdentifierKind TI_STRING8_LARGE                = 0x71;
constexpr TypeIdentifierKind TI_STRING16_SMALL               = 0x72;
constexpr TypeIdentifierKind TI_STRING16_LARGE               = 0x73;
constexpr TypeIdentifierKind TI_PLAIN_SEQUENCE_SMALL         = 0x80;
constexpr TypeIdentifierKind TI_PLAIN_SEQUENCE_LARGE         = 0x81;
constexpr TypeIdentifierKind TI_PLAIN_ARRAY_SMALL            = 0x90;
constexpr TypeIdentifierKind TI_PLAIN_ARRAY_LARGE            = 0x91;
constexpr TypeIdentifierKind TI_PLAIN_MAP_SMALL              = 0xA0;
constexpr TypeIdentifierKind TI_PLAIN_MAP_LARGE              = 0xA1;
constexpr TypeIdentifierKind TI_STRONGLY_CONNECTED_COMPONENT = 0xB0;

// Annex C ExtensibilityKind & TryConstructKind
enum class ExtensibilityKind : uint8_t {
    FINAL = 0,
    APPENDABLE = 1,
    MUTABLE = 2
};

enum class TryConstructKind : uint8_t {
    USE_DEFAULT = 0,
    DISCARD = 1,
    TRIM = 2
};

// Annex B MemberFlag bitmask (16-bit)
namespace MemberFlagBits {
    constexpr uint16_t TRY_CONSTRUCT1     = (1u << 0);
    constexpr uint16_t TRY_CONSTRUCT2     = (1u << 1);
    constexpr uint16_t IS_EXTERNAL        = (1u << 2);
    constexpr uint16_t IS_OPTIONAL        = (1u << 3);
    constexpr uint16_t IS_MUST_UNDERSTAND = (1u << 4);
    constexpr uint16_t IS_KEY             = (1u << 5);
    constexpr uint16_t IS_DEFAULT         = (1u << 6);
    constexpr uint16_t MINIMAL_MASK       = 0x003Fu;
}

// Table 60: RTPS Encapsulation Identifiers
struct EncapsulationId {
    static constexpr std::array<uint8_t, 2> CDR_BE     = {0x00, 0x00};
    static constexpr std::array<uint8_t, 2> CDR_LE     = {0x00, 0x01};
    static constexpr std::array<uint8_t, 2> PL_CDR_BE  = {0x00, 0x02};
    static constexpr std::array<uint8_t, 2> PL_CDR_LE  = {0x00, 0x03};
    static constexpr std::array<uint8_t, 2> XML        = {0x00, 0x04};
    static constexpr std::array<uint8_t, 2> CDR2_BE    = {0x00, 0x06};
    static constexpr std::array<uint8_t, 2> CDR2_LE    = {0x00, 0x07};
    static constexpr std::array<uint8_t, 2> D_CDR2_BE  = {0x00, 0x08};
    static constexpr std::array<uint8_t, 2> D_CDR2_LE  = {0x00, 0x09};
    static constexpr std::array<uint8_t, 2> PL_CDR2_BE = {0x00, 0x0A};
    static constexpr std::array<uint8_t, 2> PL_CDR2_LE = {0x00, 0x0B};
};

// DataRepresentationQosPolicy (Clause 7.6.3.1)
using DataRepresentationId_t = int16_t;
constexpr DataRepresentationId_t XCDR_DATA_REPRESENTATION  = 0;
constexpr DataRepresentationId_t XML_DATA_REPRESENTATION   = 1;
constexpr DataRepresentationId_t XCDR2_DATA_REPRESENTATION = 2;

inline bool is_primitive_kind(TypeKind k) {
    return (k >= TK_BOOLEAN && k <= TK_UINT8) || k == TK_CHAR8 || k == TK_CHAR16;
}

inline bool is_string_kind(TypeKind k) {
    return k == TK_STRING8 || k == TK_STRING16;
}

inline bool is_aggregated_kind(TypeKind k) {
    return k == TK_STRUCTURE || k == TK_UNION || k == TK_ANNOTATION;
}

inline bool is_collection_kind(TypeKind k) {
    return k == TK_SEQUENCE || k == TK_ARRAY || k == TK_MAP;
}

// Forward declarations
class DynamicType;
class DynamicTypeMember;
class DynamicTypeBuilder;
class DynamicData;

using DynamicTypePtr = std::shared_ptr<DynamicType>;
using DynamicTypeMemberPtr = std::shared_ptr<DynamicTypeMember>;
using DynamicTypeBuilderPtr = std::shared_ptr<DynamicTypeBuilder>;
using DynamicDataPtr = std::shared_ptr<DynamicData>;

} // namespace smartdds::xtypes
