#pragma once

#include "Md5Hash.hpp"
#include "Xcdr2Serializer.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <limits>
#include <vector>

namespace smartdds::xtypes {

using KeyHash = std::array<uint8_t, 16>;

// -----------------------------------------------------------------------------
// Clause 7.6.8 & Clause 7.2.2.4.7: Interoperability of Keyed Topics (PID_KEY_HASH)
// Step 1: FooKeyHolder -> extensibility FINAL, remove non-key members if any key
//         members exist (else keep all), reorder members in ascending memberId order.
//         For Union: if discriminator is @key, remove all branches (discriminator only);
//         otherwise (nested non-keyed union), keep entire union.
// Step 2-3: Apply recursively to nested AggregatedTypes.
// Step 4: PLAIN_CDR2 Big Endian serialization (max align 4, zero padding, no headers).
// Step 5.1: max_serialized_size <= 16 -> zero-pad serialized bytes to 16 bytes.
// Step 5.2: max_serialized_size > 16 (or unbounded) -> MD5(serialized bytes).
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
        } else if (t->get_kind() == TK_UNION) {
            return t->descriptor().is_discriminator_key;
        }
        return false;
    }

    static ReturnCode_t compute(const DynamicData& data, KeyHash& out_hash) {
        out_hash.fill(0x00);
        auto type = data.type();
        if (!type) return ReturnCode_t::RETCODE_BAD_PARAMETER;
        auto resolved = type->resolve_alias();
        if (resolved->get_kind() != TK_STRUCTURE && resolved->get_kind() != TK_UNION) {
            return ReturnCode_t::RETCODE_BAD_PARAMETER;
        }
        if (!has_key(resolved)) {
            return ReturnCode_t::RETCODE_OK;
        }

        Xcdr2Buffer key_buf(Endianness::BIG);
        key_buf.reset_origin();
        auto rc = (resolved->get_kind() == TK_STRUCTURE)
            ? serialize_struct_key_holder(data, key_buf)
            : serialize_union_key_holder(data, key_buf);
        if (rc != ReturnCode_t::RETCODE_OK) return rc;

        size_t max_size = 0;
        const bool bounded = (resolved->get_kind() == TK_STRUCTURE)
            ? compute_max_struct_key_size(resolved, max_size)
            : compute_max_union_key_size(resolved, max_size);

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

    static std::vector<DynamicTypeMemberPtr> extract_ordered_key_members(const DynamicTypePtr& struct_type) {
        auto all = struct_type->get_all_members_flattened();
        const bool explicit_keys = has_key(struct_type);

        std::vector<DynamicTypeMemberPtr> selected;
        selected.reserve(all.size());
        for (const auto& m : all) {
            if (!explicit_keys || m->descriptor().is_key) {
                selected.push_back(m);
            }
        }
        std::sort(selected.begin(), selected.end(),
                  [](const DynamicTypeMemberPtr& a, const DynamicTypeMemberPtr& b) {
                      return a->get_id() < b->get_id();
                  });
        return selected;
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
                offset = align_up_xcdr2(offset, 4) + 4;
                return true;
            case TK_INT64:
            case TK_UINT64:
            case TK_FLOAT64:
                offset = align_up_xcdr2(offset, 4) + 8;
                return true;
            case TK_ENUM: {
                const uint32_t bits = t->descriptor().bound.empty() ? 32u : t->descriptor().bound[0];
                const size_t sz = (bits <= 8) ? 1 : (bits <= 16) ? 2 : 4;
                offset = align_up_xcdr2(offset, sz) + sz;
                return true;
            }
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
            case TK_STRING16: {
                const auto& b = t->descriptor().bound;
                if (b.empty() || b[0] == BOUND_UNLIMITED) return false;
                offset = align_up_xcdr2(offset, 4) + 4 + static_cast<size_t>(b[0]) * 2;
                return true;
            }
            case TK_SEQUENCE: {
                const auto& b = t->descriptor().bound;
                if (b.empty() || b[0] == BOUND_UNLIMITED) return false;
                offset = align_up_xcdr2(offset, 4) + 4; // UInt32 length
                for (uint32_t i = 0; i < b[0]; ++i) {
                    if (!compute_max_type_size(t->descriptor().element_type, offset)) return false;
                    if (offset > 16) return true;
                }
                return true;
            }
            case TK_ARRAY: {
                size_t total = 1;
                for (uint32_t d : t->descriptor().bound) total *= d;
                for (size_t i = 0; i < total; ++i) {
                    if (!compute_max_type_size(t->descriptor().element_type, offset)) return false;
                    if (offset > 16) return true;
                }
                return true;
            }
            case TK_STRUCTURE:
                return compute_max_struct_key_size(t, offset);
            case TK_UNION:
                return compute_max_union_key_size(t, offset);
            case TK_MAP:
            default:
                return false; // Clause 7.2.2.4.4.4.8: Map cannot be part of a key
        }
    }

    static bool compute_max_struct_key_size(const DynamicTypePtr& struct_type, size_t& offset) {
        auto key_members = extract_ordered_key_members(struct_type);
        for (const auto& m : key_members) {
            if (!compute_max_type_size(m->descriptor().type, offset)) return false;
        }
        return true;
    }

    static bool compute_max_union_key_size(const DynamicTypePtr& union_type, size_t& offset) {
        if (!compute_max_type_size(union_type->descriptor().discriminator_type, offset)) return false;
        // Clause 7.2.2.4.7: If discriminator is @key, KeyHolder removes all case branches!
        if (union_type->descriptor().is_discriminator_key) {
            return true;
        }
        // Otherwise (non-keyed union nested in a keyed struct), KeyHolder(T) == T (max over all branches)
        size_t max_branch_end = offset;
        for (uint32_t i = 0; i < union_type->get_member_count(); ++i) {
            DynamicTypeMemberPtr m;
            union_type->get_member_by_index(m, i);
            size_t branch_off = offset;
            if (!compute_max_type_size(m->descriptor().type, branch_off)) return false;
            if (branch_off > max_branch_end) max_branch_end = branch_off;
        }
        offset = max_branch_end;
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
            case TK_INT32:   buf.write_scalar<int32_t>(std::get<int32_t>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_UINT32:  buf.write_scalar<uint32_t>(std::get<uint32_t>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_INT64:   buf.write_scalar<int64_t>(std::get<int64_t>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_UINT64:  buf.write_scalar<uint64_t>(std::get<uint64_t>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_FLOAT32: buf.write_scalar<float>(std::get<float>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_FLOAT64: buf.write_scalar<double>(std::get<double>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_CHAR8:   buf.write_scalar<char>(std::get<char>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_CHAR16:  buf.write_scalar<uint16_t>(static_cast<uint16_t>(std::get<char16_t>(val))); return ReturnCode_t::RETCODE_OK;
            case TK_ENUM: {
                const uint32_t bits = t->descriptor().bound.empty() ? 32u : t->descriptor().bound[0];
                const int32_t v = std::get<int32_t>(val);
                if (bits <= 8)       buf.write_scalar<int8_t>(static_cast<int8_t>(v));
                else if (bits <= 16) buf.write_scalar<int16_t>(static_cast<int16_t>(v));
                else                 buf.write_scalar<int32_t>(v);
                return ReturnCode_t::RETCODE_OK;
            }
            case TK_BITMASK: {
                const uint32_t bits = t->descriptor().bound.empty() ? 32u : t->descriptor().bound[0];
                const uint64_t v = std::get<uint64_t>(val);
                if (bits <= 8)       buf.write_scalar<uint8_t>(static_cast<uint8_t>(v));
                else if (bits <= 16) buf.write_scalar<uint16_t>(static_cast<uint16_t>(v));
                else if (bits <= 32) buf.write_scalar<uint32_t>(static_cast<uint32_t>(v));
                else                 buf.write_scalar<uint64_t>(v);
                return ReturnCode_t::RETCODE_OK;
            }
            case TK_STRING8: {
                const auto& s = std::get<std::string>(val);
                buf.write_scalar<uint32_t>(static_cast<uint32_t>(s.size() + 1));
                for (char c : s) buf.write_byte(static_cast<uint8_t>(c));
                buf.write_byte(0x00);
                return ReturnCode_t::RETCODE_OK;
            }
            case TK_STRING16: {
                const auto& ws = std::get<std::u16string>(val);
                buf.write_scalar<uint32_t>(static_cast<uint32_t>(ws.size() * 2));
                for (char16_t ch : ws) buf.write_scalar<uint16_t>(static_cast<uint16_t>(ch));
                return ReturnCode_t::RETCODE_OK;
            }
            case TK_SEQUENCE: {
                const auto& nested = std::get<DynamicDataPtr>(val);
                if (!nested) return ReturnCode_t::RETCODE_ERROR;
                buf.write_scalar<uint32_t>(static_cast<uint32_t>(nested->elements().size()));
                for (const auto& elem : nested->elements()) {
                    auto rc = serialize_plain_value(elem, t->descriptor().element_type, buf);
                    if (rc != ReturnCode_t::RETCODE_OK) return rc;
                }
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
                return serialize_struct_key_holder(*nested, buf);
            }
            case TK_UNION: {
                const auto& nested = std::get<DynamicDataPtr>(val);
                if (!nested) return ReturnCode_t::RETCODE_ERROR;
                return serialize_union_key_holder(*nested, buf);
            }
            case TK_MAP:
            default:
                return ReturnCode_t::RETCODE_UNSUPPORTED; // Map prohibited in key (Clause 7.2.2.4.4.4.8)
        }
    }

    static ReturnCode_t serialize_struct_key_holder(const DynamicData& data, Xcdr2Buffer& buf) {
        auto type = data.type()->resolve_alias();
        auto key_members = extract_ordered_key_members(type);
        for (const auto& m : key_members) {
            const auto* val = data.raw_member_value(m->get_id());
            if (!val) return ReturnCode_t::RETCODE_ERROR;
            auto rc = serialize_plain_value(*val, m->descriptor().type, buf);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
        }
        return ReturnCode_t::RETCODE_OK;
    }

    static ReturnCode_t serialize_union_key_holder(const DynamicData& data, Xcdr2Buffer& buf) {
        auto type = data.type()->resolve_alias();
        const auto* dv = data.raw_member_value(DISCRIMINATOR_MEMBER_ID);
        if (!dv) return ReturnCode_t::RETCODE_ERROR;
        auto rc = serialize_plain_value(*dv, type->descriptor().discriminator_type, buf);
        if (rc != ReturnCode_t::RETCODE_OK) return rc;

        // Clause 7.2.2.4.7: If discriminator is @key, KeyHolder contains ONLY the discriminator
        if (type->descriptor().is_discriminator_key) {
            return ReturnCode_t::RETCODE_OK;
        }

        // Otherwise (non-keyed union nested in keyed struct), serialize selected branch as well
        const MemberId active = data.active_union_member_id();
        if (active != MEMBER_ID_INVALID) {
            DynamicTypeMemberPtr m;
            if (type->get_member(m, active) == ReturnCode_t::RETCODE_OK) {
                const auto* mv = data.raw_member_value(active);
                if (!mv) return ReturnCode_t::RETCODE_ERROR;
                rc = serialize_plain_value(*mv, m->descriptor().type, buf);
                if (rc != ReturnCode_t::RETCODE_OK) return rc;
            }
        }
        return ReturnCode_t::RETCODE_OK;
    }
};

} // namespace smartdds::xtypes
