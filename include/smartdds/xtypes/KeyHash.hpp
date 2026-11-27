#pragma once

#include "Md5Hash.hpp"
#include "Xcdr2Serializer.hpp"
#include <array>
#include <cstdint>
#include <cstring>
#include <limits>

namespace smartdds::xtypes {

using KeyHash = std::array<uint8_t, 16>;

// -----------------------------------------------------------------------------
// Clause 7.6.8: Interoperability of Keyed Topics (PID_KEY_HASH)
// - Extract key members recursively in declaration order
// - Serialize using PLAIN_CDR2 Big Endian (no encapsulation/DHEADER/EMHEADER, max align 4)
// - If max_serialized_size <= 16: zero-pad to 16 bytes
// - If max_serialized_size > 16: MD5(serialized bytes)
// -----------------------------------------------------------------------------
class KeyHashCalculator {
public:
    static bool has_key(const DynamicTypePtr& raw_type) {
        if (!raw_type) return false;
        auto t = raw_type->resolve_alias();
        if (t->get_kind() == TK_STRUCTURE) {
            for (const auto& m : t->get_all_members_flattened()) {
                if (m->descriptor().is_key) return true;
            }
        }
        return false;
    }

    static ReturnCode_t compute(const DynamicData& data, KeyHash& out_hash) {
        out_hash.fill(0x00);
        auto type = data.type();
        if (!type || type->get_kind() != TK_STRUCTURE) {
            return ReturnCode_t::RETCODE_BAD_PARAMETER;
        }
        if (!has_key(type)) {
            return ReturnCode_t::RETCODE_OK;
        }

        Xcdr2Buffer key_buf(Endianness::BIG);
        key_buf.reset_origin();
        auto rc = serialize_key_members(data, key_buf);
        if (rc != ReturnCode_t::RETCODE_OK) return rc;

        size_t max_size = 0;
        const bool bounded = compute_max_key_size(type, max_size);

        if (bounded && max_size <= 16) {
            const auto& bytes = key_buf.bytes();
            const size_t copy_len = std::min<size_t>(bytes.size(), 16);
            std::memcpy(out_hash.data(), bytes.data(), copy_len);
        } else {
            out_hash = Md5Hasher::compute(key_buf.bytes());
        }
        return ReturnCode_t::RETCODE_OK;
    }

private:
    static size_t align_up_xcdr2(size_t offset, size_t alignment) {
        const size_t eff = std::min<size_t>(alignment, Xcdr2Buffer::MAX_ALIGN);
        if (eff <= 1) return offset;
        const size_t rem = offset % eff;
        return rem == 0 ? offset : offset + (eff - rem);
    }

    static bool compute_max_type_size(const DynamicTypePtr& raw_type, size_t& offset) {
        if (!raw_type) return false;
        auto t = raw_type->resolve_alias();
        switch (t->get_kind()) {
            case TK_BOOLEAN:
            case TK_BYTE:
            case TK_INT8:
            case TK_UINT8:
            case TK_CHAR8:
                offset += 1;
                return true;
            case TK_INT16:
            case TK_UINT16:
            case TK_CHAR16:
                offset = align_up_xcdr2(offset, 2) + 2;
                return true;
            case TK_INT32:
            case TK_UINT32:
            case TK_FLOAT32:
            case TK_ENUM:
                offset = align_up_xcdr2(offset, 4) + 4;
                return true;
            case TK_INT64:
            case TK_UINT64:
            case TK_FLOAT64:
                offset = align_up_xcdr2(offset, 4) + 8;
                return true;
            case TK_BITMASK: {
                const uint32_t bits = t->descriptor().bound.empty() ? 32u : t->descriptor().bound[0];
                const size_t sz = (bits <= 8) ? 1 : (bits <= 16) ? 2 : (bits <= 32) ? 4 : 8;
                offset = align_up_xcdr2(offset, sz) + sz;
                return true;
            }
            case TK_STRING8: {
                const auto& b = t->descriptor().bound;
                if (b.empty() || b[0] == BOUND_UNLIMITED) return false;
                offset = align_up_xcdr2(offset, 4) + 4 + b[0] + 1; // UInt32 len + chars + NUL
                return true;
            }
            case TK_ARRAY: {
                size_t total = 1;
                for (uint32_t d : t->descriptor().bound) total *= d;
                for (size_t i = 0; i < total; ++i) {
                    if (!compute_max_type_size(t->descriptor().element_type, offset)) return false;
                }
                return true;
            }
            case TK_STRUCTURE:
                return compute_max_key_size(t, offset);
            default:
                return false; // Unbounded or dynamic sequence
        }
    }

    static bool compute_max_key_size(const DynamicTypePtr& struct_type, size_t& offset) {
        auto members = struct_type->get_all_members_flattened();
        const bool explicit_keys = has_key(struct_type);
        for (const auto& m : members) {
            if (explicit_keys && !m->descriptor().is_key) continue;
            if (!compute_max_type_size(m->descriptor().type, offset)) return false;
        }
        return true;
    }

    static ReturnCode_t serialize_plain_value(const DynamicData::ValueVariant& val,
                                              const DynamicTypePtr& raw_type,
                                              Xcdr2Buffer& buf) {
        auto t = raw_type->resolve_alias();
        switch (t->get_kind()) {
            case TK_BOOLEAN: buf.write_scalar<uint8_t>(std::get<bool>(val) ? 1 : 0); return ReturnCode_t::RETCODE_OK;
            case TK_BYTE:
            case TK_UINT8:   buf.write_scalar<uint8_t>(std::get<uint8_t>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_INT8:    buf.write_scalar<int8_t>(std::get<int8_t>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_INT16:   buf.write_scalar<int16_t>(std::get<int16_t>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_UINT16:  buf.write_scalar<uint16_t>(std::get<uint16_t>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_INT32:
            case TK_ENUM:    buf.write_scalar<int32_t>(std::get<int32_t>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_UINT32:  buf.write_scalar<uint32_t>(std::get<uint32_t>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_INT64:   buf.write_scalar<int64_t>(std::get<int64_t>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_UINT64:  buf.write_scalar<uint64_t>(std::get<uint64_t>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_FLOAT32: buf.write_scalar<float>(std::get<float>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_FLOAT64: buf.write_scalar<double>(std::get<double>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_CHAR8:   buf.write_scalar<char>(std::get<char>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_STRING8: {
                const auto& s = std::get<std::string>(val);
                buf.write_scalar<uint32_t>(static_cast<uint32_t>(s.size() + 1));
                for (char c : s) buf.write_byte(static_cast<uint8_t>(c));
                buf.write_byte(0x00);
                return ReturnCode_t::RETCODE_OK;
            }
            case TK_ARRAY: {
                const auto& nested = std::get<DynamicDataPtr>(val);
                if (!nested) return ReturnCode_t::RETCODE_ERROR;
                for (const auto& elem : nested->elements()) {
                    auto rc = serialize_plain_value(elem, t->descriptor().element_type, buf);
                    if (rc != ReturnCode_t::RETCODE_OK) return rc;
                }
                return ReturnCode_t::RETCODE_OK;
            }
            case TK_STRUCTURE: {
                const auto& nested = std::get<DynamicDataPtr>(val);
                if (!nested) return ReturnCode_t::RETCODE_ERROR;
                return serialize_key_members(*nested, buf);
            }
            default:
                return ReturnCode_t::RETCODE_UNSUPPORTED;
        }
    }

    static ReturnCode_t serialize_key_members(const DynamicData& data, Xcdr2Buffer& buf) {
        auto type = data.type();
        auto members = type->get_all_members_flattened();
        const bool explicit_keys = has_key(type);
        for (const auto& m : members) {
            if (explicit_keys && !m->descriptor().is_key) continue;
            const auto* val = data.raw_member_value(m->get_id());
            if (!val) return ReturnCode_t::RETCODE_ERROR;
            auto rc = serialize_plain_value(*val, m->descriptor().type, buf);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
        }
        return ReturnCode_t::RETCODE_OK;
    }
};

} // namespace smartdds::xtypes
