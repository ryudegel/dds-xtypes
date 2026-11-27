#pragma once

#include "DynamicData.hpp"
#include <algorithm>
#include <cstring>

namespace smartdds::xtypes {

enum class Endianness : uint8_t {
    LITTLE = 0,
    BIG    = 1
};

// -----------------------------------------------------------------------------
// Xcdr2Buffer: Little/Big Endian & XCDR2 Max 4-Byte Alignment Stream
// -----------------------------------------------------------------------------
class Xcdr2Buffer {
public:
    static constexpr size_t MAX_ALIGN = 4;

    explicit Xcdr2Buffer(Endianness endian = Endianness::LITTLE) : endian_(endian) {}

    void set_endianness(Endianness e) { endian_ = e; }
    Endianness endianness() const { return endian_; }

    void reset_origin() { origin_ = pos_; }
    size_t position() const { return pos_; }
    size_t size() const { return data_.size(); }
    const std::vector<uint8_t>& bytes() const { return data_; }

    void load(std::vector<uint8_t> raw, Endianness endian = Endianness::LITTLE) {
        data_ = std::move(raw);
        pos_ = 0;
        origin_ = 0;
        endian_ = endian;
    }

    void align_write(size_t align) {
        const size_t eff = std::min(align, MAX_ALIGN);
        if (eff <= 1) return;
        const size_t pad = (eff - ((pos_ - origin_) % eff)) % eff;
        for (size_t i = 0; i < pad; ++i) write_byte(0x00);
    }

    bool align_read(size_t align) {
        const size_t eff = std::min(align, MAX_ALIGN);
        if (eff <= 1) return true;
        const size_t pad = (eff - ((pos_ - origin_) % eff)) % eff;
        if (pos_ + pad > data_.size()) return false;
        pos_ += pad;
        return true;
    }

    void write_byte(uint8_t b) {
        if (pos_ == data_.size()) data_.push_back(b);
        else data_[pos_] = b;
        ++pos_;
    }

    bool read_byte(uint8_t& b) {
        if (pos_ >= data_.size()) return false;
        b = data_[pos_++];
        return true;
    }

    template <typename T>
    void write_scalar(T val) {
        align_write(sizeof(T));
        uint8_t raw[sizeof(T)];
        std::memcpy(raw, &val, sizeof(T));
        if (needs_swap() && sizeof(T) > 1) {
            std::reverse(raw, raw + sizeof(T));
        }
        for (size_t i = 0; i < sizeof(T); ++i) write_byte(raw[i]);
    }

    template <typename T>
    bool read_scalar(T& val) {
        if (!align_read(sizeof(T))) return false;
        if (pos_ + sizeof(T) > data_.size()) return false;
        uint8_t raw[sizeof(T)];
        std::memcpy(raw, data_.data() + pos_, sizeof(T));
        pos_ += sizeof(T);
        if (needs_swap() && sizeof(T) > 1) {
            std::reverse(raw, raw + sizeof(T));
        }
        std::memcpy(&val, raw, sizeof(T));
        return true;
    }

    size_t reserve_u32() {
        align_write(4);
        const size_t p = pos_;
        write_scalar<uint32_t>(0);
        return p;
    }

    void patch_u32(size_t patch_pos, uint32_t val) {
        uint8_t raw[4];
        std::memcpy(raw, &val, 4);
        if (needs_swap()) std::reverse(raw, raw + 4);
        std::memcpy(data_.data() + patch_pos, raw, 4);
    }

    bool skip(size_t n) {
        if (pos_ + n > data_.size()) return false;
        pos_ += n;
        return true;
    }

private:
    static bool host_is_little_endian() {
        const uint16_t probe = 0x0001u;
        return *reinterpret_cast<const uint8_t*>(&probe) == 0x01u;
    }

    bool needs_swap() const {
        return host_is_little_endian() != (endian_ == Endianness::LITTLE);
    }

    std::vector<uint8_t> data_;
    size_t pos_ = 0;
    size_t origin_ = 0;
    Endianness endian_ = Endianness::LITTLE;
};

// -----------------------------------------------------------------------------
// Xcdr2Serializer: Full XTypes XCDR2 Serializer / Deserializer
// -----------------------------------------------------------------------------
class Xcdr2Serializer {
public:
    static ReturnCode_t serialize_top_level(const DynamicData& data,
                                            Xcdr2Buffer& buf,
                                            Endianness endian = Endianness::LITTLE) {
        auto type = data.type();
        if (!type || (type->get_kind() != TK_STRUCTURE && type->get_kind() != TK_UNION)) {
            return ReturnCode_t::RETCODE_BAD_PARAMETER;
        }
        buf.set_endianness(endian);

        const auto enc = select_encapsulation(type->descriptor().extensibility_kind, endian);
        buf.write_byte(enc[0]);
        buf.write_byte(enc[1]);
        buf.write_byte(0x00);
        buf.write_byte(0x00);

        buf.reset_origin();
        return serialize_object(data, buf);
    }

    static ReturnCode_t deserialize_top_level(Xcdr2Buffer& buf, DynamicData& out) {
        uint8_t h0 = 0, h1 = 0, o0 = 0, o1 = 0;
        if (!buf.read_byte(h0) || !buf.read_byte(h1) ||
            !buf.read_byte(o0) || !buf.read_byte(o1)) {
            return ReturnCode_t::RETCODE_ERROR;
        }
        buf.set_endianness((h1 & 0x01u) ? Endianness::LITTLE : Endianness::BIG);
        buf.reset_origin();
        return deserialize_object(buf, out);
    }

    // Convenience aliases matching earlier prototype API
    static ReturnCode_t serialize(const DynamicData& data, Xcdr2Buffer& buf) {
        return serialize_top_level(data, buf, Endianness::LITTLE);
    }

    static ReturnCode_t deserialize(Xcdr2Buffer& buf, DynamicData& out) {
        return deserialize_top_level(buf, out);
    }

    static ReturnCode_t serialize_object(const DynamicData& data, Xcdr2Buffer& buf) {
        auto type = data.type();
        if (!type) return ReturnCode_t::RETCODE_BAD_PARAMETER;
        switch (type->get_kind()) {
            case TK_STRUCTURE: return serialize_struct(data, buf);
            case TK_UNION:     return serialize_union(data, buf);
            case TK_SEQUENCE:  return serialize_sequence(data, buf);
            case TK_ARRAY:     return serialize_array(data, buf);
            case TK_MAP:       return serialize_map(data, buf);
            default:           return ReturnCode_t::RETCODE_UNSUPPORTED;
        }
    }

    static ReturnCode_t deserialize_object(Xcdr2Buffer& buf, DynamicData& out) {
        auto type = out.type();
        if (!type) return ReturnCode_t::RETCODE_BAD_PARAMETER;
        switch (type->get_kind()) {
            case TK_STRUCTURE: return deserialize_struct(buf, out);
            case TK_UNION:     return deserialize_union(buf, out);
            case TK_SEQUENCE:  return deserialize_sequence(buf, out);
            case TK_ARRAY:     return deserialize_array(buf, out);
            case TK_MAP:       return deserialize_map(buf, out);
            default:           return ReturnCode_t::RETCODE_UNSUPPORTED;
        }
    }

private:
    static std::array<uint8_t, 2> select_encapsulation(ExtensibilityKind ext, Endianness endian) {
        const bool le = (endian == Endianness::LITTLE);
        switch (ext) {
            case ExtensibilityKind::FINAL:      return le ? EncapsulationId::CDR2_LE    : EncapsulationId::CDR2_BE;
            case ExtensibilityKind::APPENDABLE: return le ? EncapsulationId::D_CDR2_LE  : EncapsulationId::D_CDR2_BE;
            case ExtensibilityKind::MUTABLE:    return le ? EncapsulationId::PL_CDR2_LE : EncapsulationId::PL_CDR2_BE;
        }
        return EncapsulationId::D_CDR2_LE;
    }

    static ReturnCode_t serialize_value(const DynamicData::ValueVariant& val,
                                        const DynamicTypePtr& raw_type,
                                        Xcdr2Buffer& buf) {
        auto t = raw_type->resolve_alias();
        switch (t->get_kind()) {
            case TK_BOOLEAN:  buf.write_scalar<uint8_t>(std::get<bool>(val) ? 1 : 0); return ReturnCode_t::RETCODE_OK;
            case TK_BYTE:
            case TK_UINT8:    buf.write_scalar<uint8_t>(std::get<uint8_t>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_INT8:     buf.write_scalar<int8_t>(std::get<int8_t>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_INT16:    buf.write_scalar<int16_t>(std::get<int16_t>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_UINT16:   buf.write_scalar<uint16_t>(std::get<uint16_t>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_INT32:    buf.write_scalar<int32_t>(std::get<int32_t>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_UINT32:   buf.write_scalar<uint32_t>(std::get<uint32_t>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_INT64:    buf.write_scalar<int64_t>(std::get<int64_t>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_UINT64:   buf.write_scalar<uint64_t>(std::get<uint64_t>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_FLOAT32:  buf.write_scalar<float>(std::get<float>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_FLOAT64:  buf.write_scalar<double>(std::get<double>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_CHAR8:    buf.write_scalar<char>(std::get<char>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_CHAR16:   buf.write_scalar<uint16_t>(static_cast<uint16_t>(std::get<char16_t>(val))); return ReturnCode_t::RETCODE_OK;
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
            case TK_STRUCTURE:
            case TK_UNION:
            case TK_SEQUENCE:
            case TK_ARRAY:
            case TK_MAP: {
                const auto& nested = std::get<DynamicDataPtr>(val);
                if (!nested) return ReturnCode_t::RETCODE_ERROR;
                return serialize_object(*nested, buf);
            }
            default:
                return ReturnCode_t::RETCODE_UNSUPPORTED;
        }
    }

    static ReturnCode_t deserialize_value(Xcdr2Buffer& buf,
                                          const DynamicTypePtr& raw_type,
                                          DynamicData::ValueVariant& out_val) {
        auto t = raw_type->resolve_alias();
        switch (t->get_kind()) {
            case TK_BOOLEAN: { uint8_t v = 0; if (!buf.read_scalar(v)) return ReturnCode_t::RETCODE_ERROR; out_val = (v != 0); return ReturnCode_t::RETCODE_OK; }
            case TK_BYTE:
            case TK_UINT8:   { uint8_t v = 0; if (!buf.read_scalar(v)) return ReturnCode_t::RETCODE_ERROR; out_val = v; return ReturnCode_t::RETCODE_OK; }
            case TK_INT8:    { int8_t v = 0; if (!buf.read_scalar(v)) return ReturnCode_t::RETCODE_ERROR; out_val = v; return ReturnCode_t::RETCODE_OK; }
            case TK_INT16:   { int16_t v = 0; if (!buf.read_scalar(v)) return ReturnCode_t::RETCODE_ERROR; out_val = v; return ReturnCode_t::RETCODE_OK; }
            case TK_UINT16:  { uint16_t v = 0; if (!buf.read_scalar(v)) return ReturnCode_t::RETCODE_ERROR; out_val = v; return ReturnCode_t::RETCODE_OK; }
            case TK_INT32:   { int32_t v = 0; if (!buf.read_scalar(v)) return ReturnCode_t::RETCODE_ERROR; out_val = v; return ReturnCode_t::RETCODE_OK; }
            case TK_UINT32:  { uint32_t v = 0; if (!buf.read_scalar(v)) return ReturnCode_t::RETCODE_ERROR; out_val = v; return ReturnCode_t::RETCODE_OK; }
            case TK_INT64:   { int64_t v = 0; if (!buf.read_scalar(v)) return ReturnCode_t::RETCODE_ERROR; out_val = v; return ReturnCode_t::RETCODE_OK; }
            case TK_UINT64:  { uint64_t v = 0; if (!buf.read_scalar(v)) return ReturnCode_t::RETCODE_ERROR; out_val = v; return ReturnCode_t::RETCODE_OK; }
            case TK_FLOAT32: { float v = 0; if (!buf.read_scalar(v)) return ReturnCode_t::RETCODE_ERROR; out_val = v; return ReturnCode_t::RETCODE_OK; }
            case TK_FLOAT64: { double v = 0; if (!buf.read_scalar(v)) return ReturnCode_t::RETCODE_ERROR; out_val = v; return ReturnCode_t::RETCODE_OK; }
            case TK_CHAR8:   { char v = 0; if (!buf.read_scalar(v)) return ReturnCode_t::RETCODE_ERROR; out_val = v; return ReturnCode_t::RETCODE_OK; }
            case TK_CHAR16:  { uint16_t v = 0; if (!buf.read_scalar(v)) return ReturnCode_t::RETCODE_ERROR; out_val = static_cast<char16_t>(v); return ReturnCode_t::RETCODE_OK; }
            case TK_ENUM: {
                const uint32_t bits = t->descriptor().bound.empty() ? 32u : t->descriptor().bound[0];
                if (bits <= 8)       { int8_t v = 0; if (!buf.read_scalar(v)) return ReturnCode_t::RETCODE_ERROR; out_val = static_cast<int32_t>(v); }
                else if (bits <= 16) { int16_t v = 0; if (!buf.read_scalar(v)) return ReturnCode_t::RETCODE_ERROR; out_val = static_cast<int32_t>(v); }
                else                 { int32_t v = 0; if (!buf.read_scalar(v)) return ReturnCode_t::RETCODE_ERROR; out_val = v; }
                return ReturnCode_t::RETCODE_OK;
            }
            case TK_BITMASK: {
                const uint32_t bits = t->descriptor().bound.empty() ? 32u : t->descriptor().bound[0];
                if (bits <= 8)       { uint8_t v = 0; if (!buf.read_scalar(v)) return ReturnCode_t::RETCODE_ERROR; out_val = static_cast<uint64_t>(v); }
                else if (bits <= 16) { uint16_t v = 0; if (!buf.read_scalar(v)) return ReturnCode_t::RETCODE_ERROR; out_val = static_cast<uint64_t>(v); }
                else if (bits <= 32) { uint32_t v = 0; if (!buf.read_scalar(v)) return ReturnCode_t::RETCODE_ERROR; out_val = static_cast<uint64_t>(v); }
                else                 { uint64_t v = 0; if (!buf.read_scalar(v)) return ReturnCode_t::RETCODE_ERROR; out_val = v; }
                return ReturnCode_t::RETCODE_OK;
            }
            case TK_STRING8: {
                uint32_t len = 0;
                if (!buf.read_scalar(len) || len == 0) return ReturnCode_t::RETCODE_ERROR;
                std::string s(len - 1, '\0');
                for (uint32_t i = 0; i < len - 1; ++i) {
                    uint8_t b = 0;
                    if (!buf.read_byte(b)) return ReturnCode_t::RETCODE_ERROR;
                    s[i] = static_cast<char>(b);
                }
                uint8_t nul = 0;
                if (!buf.read_byte(nul)) return ReturnCode_t::RETCODE_ERROR;
                out_val = std::move(s);
                return ReturnCode_t::RETCODE_OK;
            }
            case TK_STRING16: {
                uint32_t byte_len = 0;
                if (!buf.read_scalar(byte_len) || (byte_len % 2) != 0) return ReturnCode_t::RETCODE_ERROR;
                std::u16string ws(byte_len / 2, u'\0');
                for (size_t i = 0; i < ws.size(); ++i) {
                    uint16_t ch = 0;
                    if (!buf.read_scalar(ch)) return ReturnCode_t::RETCODE_ERROR;
                    ws[i] = static_cast<char16_t>(ch);
                }
                out_val = std::move(ws);
                return ReturnCode_t::RETCODE_OK;
            }
            case TK_STRUCTURE:
            case TK_UNION:
            case TK_SEQUENCE:
            case TK_ARRAY:
            case TK_MAP: {
                auto nested = std::make_shared<DynamicData>(t);
                auto rc = deserialize_object(buf, *nested);
                if (rc != ReturnCode_t::RETCODE_OK) return rc;
                out_val = nested;
                return ReturnCode_t::RETCODE_OK;
            }
            default:
                return ReturnCode_t::RETCODE_UNSUPPORTED;
        }
    }

    static ReturnCode_t write_mutable_member(MemberId id,
                                             bool must_understand,
                                             const DynamicData::ValueVariant& val,
                                             const DynamicTypePtr& type,
                                             Xcdr2Buffer& buf) {
        const uint32_t m_flag = must_understand ? 1u : 0u;
        const uint32_t lc = 4u;
        const uint32_t emheader1 = (m_flag << 31) | (lc << 28) | (id & 0x0FFFFFFFu);
        buf.write_scalar<uint32_t>(emheader1);

        const size_t nextint_pos = buf.reserve_u32();
        const size_t start = buf.position();
        auto rc = serialize_value(val, type, buf);
        if (rc != ReturnCode_t::RETCODE_OK) return rc;
        buf.patch_u32(nextint_pos, static_cast<uint32_t>(buf.position() - start));
        return ReturnCode_t::RETCODE_OK;
    }

    static bool read_emheader(Xcdr2Buffer& buf, MemberId& id, bool& must_understand, uint32_t& member_len) {
        uint32_t em1 = 0;
        if (!buf.read_scalar(em1)) return false;
        must_understand = (em1 >> 31) != 0;
        const uint32_t lc = (em1 >> 28) & 0x7u;
        id = em1 & 0x0FFFFFFFu;
        switch (lc) {
            case 0: member_len = 1; return true;
            case 1: member_len = 2; return true;
            case 2: member_len = 4; return true;
            case 3: member_len = 8; return true;
            case 4: return buf.read_scalar(member_len);
            default: return false;
        }
    }

    static ReturnCode_t serialize_sequence(const DynamicData& data, Xcdr2Buffer& buf) {
        auto elem_type = data.type()->descriptor().element_type->resolve_alias();
        const bool is_prim = is_primitive_kind(elem_type->get_kind());

        size_t dheader_pos = 0, body_start = 0;
        if (!is_prim) {
            dheader_pos = buf.reserve_u32();
            body_start = buf.position();
        }
        buf.write_scalar<uint32_t>(static_cast<uint32_t>(data.elements().size()));
        for (const auto& elem : data.elements()) {
            auto rc = serialize_value(elem, elem_type, buf);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
        }
        if (!is_prim) {
            buf.patch_u32(dheader_pos, static_cast<uint32_t>(buf.position() - body_start));
        }
        return ReturnCode_t::RETCODE_OK;
    }

    static ReturnCode_t deserialize_sequence(Xcdr2Buffer& buf, DynamicData& out) {
        auto elem_type = out.type()->descriptor().element_type->resolve_alias();
        const bool is_prim = is_primitive_kind(elem_type->get_kind());

        size_t end_pos = 0;
        if (!is_prim) {
            uint32_t dheader = 0;
            if (!buf.read_scalar(dheader)) return ReturnCode_t::RETCODE_ERROR;
            end_pos = buf.position() + dheader;
        }
        uint32_t count = 0;
        if (!buf.read_scalar(count)) return ReturnCode_t::RETCODE_ERROR;

        out.resize_sequence(count);
        for (uint32_t i = 0; i < count; ++i) {
            DynamicData::ValueVariant elem;
            auto rc = deserialize_value(buf, elem_type, elem);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
            rc = out.append_element(elem);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
        }
        if (!is_prim && buf.position() < end_pos) {
            if (!buf.skip(end_pos - buf.position())) return ReturnCode_t::RETCODE_ERROR;
        }
        return ReturnCode_t::RETCODE_OK;
    }

    static ReturnCode_t serialize_array(const DynamicData& data, Xcdr2Buffer& buf) {
        auto elem_type = data.type()->descriptor().element_type->resolve_alias();
        const bool is_prim = is_primitive_kind(elem_type->get_kind());

        size_t dheader_pos = 0, body_start = 0;
        if (!is_prim) {
            dheader_pos = buf.reserve_u32();
            body_start = buf.position();
        }
        for (const auto& elem : data.elements()) {
            auto rc = serialize_value(elem, elem_type, buf);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
        }
        if (!is_prim) {
            buf.patch_u32(dheader_pos, static_cast<uint32_t>(buf.position() - body_start));
        }
        return ReturnCode_t::RETCODE_OK;
    }

    static ReturnCode_t deserialize_array(Xcdr2Buffer& buf, DynamicData& out) {
        auto elem_type = out.type()->descriptor().element_type->resolve_alias();
        const bool is_prim = is_primitive_kind(elem_type->get_kind());

        size_t end_pos = 0;
        if (!is_prim) {
            uint32_t dheader = 0;
            if (!buf.read_scalar(dheader)) return ReturnCode_t::RETCODE_ERROR;
            end_pos = buf.position() + dheader;
        }
        const uint32_t total = out.get_item_count();
        for (uint32_t i = 0; i < total; ++i) {
            DynamicData::ValueVariant elem;
            auto rc = deserialize_value(buf, elem_type, elem);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
            rc = out.set_element(i, elem);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
        }
        if (!is_prim && buf.position() < end_pos) {
            if (!buf.skip(end_pos - buf.position())) return ReturnCode_t::RETCODE_ERROR;
        }
        return ReturnCode_t::RETCODE_OK;
    }

    static ReturnCode_t serialize_map(const DynamicData& data, Xcdr2Buffer& buf) {
        auto key_type = data.type()->descriptor().key_element_type->resolve_alias();
        auto val_type = data.type()->descriptor().element_type->resolve_alias();
        const bool is_pmap = is_primitive_kind(key_type->get_kind()) &&
                             is_primitive_kind(val_type->get_kind());

        size_t dheader_pos = 0, body_start = 0;
        if (!is_pmap) {
            dheader_pos = buf.reserve_u32();
            body_start = buf.position();
        }
        buf.write_scalar<uint32_t>(static_cast<uint32_t>(data.map_entries().size()));
        for (const auto& entry : data.map_entries()) {
            auto rc = serialize_value(entry.key, key_type, buf);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
            rc = serialize_value(entry.value, val_type, buf);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
        }
        if (!is_pmap) {
            buf.patch_u32(dheader_pos, static_cast<uint32_t>(buf.position() - body_start));
        }
        return ReturnCode_t::RETCODE_OK;
    }

    static ReturnCode_t deserialize_map(Xcdr2Buffer& buf, DynamicData& out) {
        auto key_type = out.type()->descriptor().key_element_type->resolve_alias();
        auto val_type = out.type()->descriptor().element_type->resolve_alias();
        const bool is_pmap = is_primitive_kind(key_type->get_kind()) &&
                             is_primitive_kind(val_type->get_kind());

        size_t end_pos = 0;
        if (!is_pmap) {
            uint32_t dheader = 0;
            if (!buf.read_scalar(dheader)) return ReturnCode_t::RETCODE_ERROR;
            end_pos = buf.position() + dheader;
        }
        uint32_t count = 0;
        if (!buf.read_scalar(count)) return ReturnCode_t::RETCODE_ERROR;

        out.clear_map();
        for (uint32_t i = 0; i < count; ++i) {
            DynamicData::ValueVariant k, v;
            auto rc = deserialize_value(buf, key_type, k);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
            rc = deserialize_value(buf, val_type, v);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
            rc = out.put_map_entry(k, v);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
        }
        if (!is_pmap && buf.position() < end_pos) {
            if (!buf.skip(end_pos - buf.position())) return ReturnCode_t::RETCODE_ERROR;
        }
        return ReturnCode_t::RETCODE_OK;
    }

    static ReturnCode_t serialize_union(const DynamicData& data, Xcdr2Buffer& buf) {
        auto type = data.type();
        auto disc_type = type->descriptor().discriminator_type;
        const ExtensibilityKind ext = type->descriptor().extensibility_kind;
        const auto* disc_val = data.raw_member_value(DISCRIMINATOR_MEMBER_ID);
        if (!disc_val) return ReturnCode_t::RETCODE_ERROR;

        const MemberId active_id = data.active_union_member_id();
        DynamicTypeMemberPtr active_member;
        if (active_id != MEMBER_ID_INVALID) {
            type->get_member(active_member, active_id);
        }

        if (ext == ExtensibilityKind::MUTABLE) {
            const size_t dheader_pos = buf.reserve_u32();
            const size_t body_start = buf.position();
            auto rc = write_mutable_member(DISCRIMINATOR_MEMBER_ID, true, *disc_val, disc_type, buf);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
            if (active_member) {
                const auto* mv = data.raw_member_value(active_id);
                if (!mv) return ReturnCode_t::RETCODE_ERROR;
                rc = write_mutable_member(active_id, active_member->descriptor().is_must_understand,
                                          *mv, active_member->descriptor().type, buf);
                if (rc != ReturnCode_t::RETCODE_OK) return rc;
            }
            buf.patch_u32(dheader_pos, static_cast<uint32_t>(buf.position() - body_start));
            return ReturnCode_t::RETCODE_OK;
        }

        size_t dheader_pos = 0, body_start = 0;
        if (ext == ExtensibilityKind::APPENDABLE) {
            dheader_pos = buf.reserve_u32();
            body_start = buf.position();
        }
        auto rc = serialize_value(*disc_val, disc_type, buf);
        if (rc != ReturnCode_t::RETCODE_OK) return rc;
        if (active_member) {
            const auto* mv = data.raw_member_value(active_id);
            if (!mv) return ReturnCode_t::RETCODE_ERROR;
            rc = serialize_value(*mv, active_member->descriptor().type, buf);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
        }
        if (ext == ExtensibilityKind::APPENDABLE) {
            buf.patch_u32(dheader_pos, static_cast<uint32_t>(buf.position() - body_start));
        }
        return ReturnCode_t::RETCODE_OK;
    }

    static ReturnCode_t deserialize_union(Xcdr2Buffer& buf, DynamicData& out) {
        auto type = out.type();
        auto disc_type = type->descriptor().discriminator_type;
        const ExtensibilityKind ext = type->descriptor().extensibility_kind;

        if (ext == ExtensibilityKind::MUTABLE) {
            uint32_t dheader = 0;
            if (!buf.read_scalar(dheader)) return ReturnCode_t::RETCODE_ERROR;
            const size_t end_pos = buf.position() + dheader;

            while (buf.position() < end_pos) {
                MemberId id = 0;
                bool must_understand = false;
                uint32_t len = 0;
                if (!read_emheader(buf, id, must_understand, len)) return ReturnCode_t::RETCODE_ERROR;
                const size_t m_end = buf.position() + len;

                if (id == DISCRIMINATOR_MEMBER_ID) {
                    DynamicData::ValueVariant dv;
                    auto rc = deserialize_value(buf, disc_type, dv);
                    if (rc != ReturnCode_t::RETCODE_OK) return rc;
                    out.set_union_discriminator(dv);
                } else {
                    DynamicTypeMemberPtr m;
                    if (type->get_member(m, id) == ReturnCode_t::RETCODE_OK) {
                        DynamicData::ValueVariant mv;
                        auto rc = deserialize_value(buf, m->descriptor().type, mv);
                        if (rc != ReturnCode_t::RETCODE_OK) return rc;
                        out.set_member_variant(id, mv);
                    } else if (must_understand) {
                        return ReturnCode_t::RETCODE_INCONSISTENT_POLICY;
                    }
                }
                if (buf.position() < m_end) buf.skip(m_end - buf.position());
            }
            return ReturnCode_t::RETCODE_OK;
        }

        size_t end_pos = 0;
        if (ext == ExtensibilityKind::APPENDABLE) {
            uint32_t dheader = 0;
            if (!buf.read_scalar(dheader)) return ReturnCode_t::RETCODE_ERROR;
            end_pos = buf.position() + dheader;
        }

        DynamicData::ValueVariant dv;
        auto rc = deserialize_value(buf, disc_type, dv);
        if (rc != ReturnCode_t::RETCODE_OK) return rc;
        out.set_union_discriminator(dv);

        const MemberId active_id = out.active_union_member_id();
        if (active_id != MEMBER_ID_INVALID) {
            if (ext != ExtensibilityKind::APPENDABLE || buf.position() < end_pos) {
                DynamicTypeMemberPtr m;
                type->get_member(m, active_id);
                DynamicData::ValueVariant mv;
                rc = deserialize_value(buf, m->descriptor().type, mv);
                if (rc != ReturnCode_t::RETCODE_OK) return rc;
                out.set_member_variant(active_id, mv);
            }
        }
        if (ext == ExtensibilityKind::APPENDABLE && buf.position() < end_pos) {
            if (!buf.skip(end_pos - buf.position())) return ReturnCode_t::RETCODE_ERROR;
        }
        return ReturnCode_t::RETCODE_OK;
    }

    static ReturnCode_t serialize_struct(const DynamicData& data, Xcdr2Buffer& buf) {
        auto type = data.type();
        const ExtensibilityKind ext = type->descriptor().extensibility_kind;
        auto members = type->get_all_members_flattened();

        if (ext == ExtensibilityKind::MUTABLE) {
            const size_t dheader_pos = buf.reserve_u32();
            const size_t body_start = buf.position();
            for (const auto& m : members) {
                const MemberId id = m->get_id();
                if (m->descriptor().is_optional && !data.has_value(id)) continue;
                const auto* mv = data.raw_member_value(id);
                if (!mv) return ReturnCode_t::RETCODE_ERROR;
                auto rc = write_mutable_member(id, m->descriptor().is_must_understand,
                                               *mv, m->descriptor().type, buf);
                if (rc != ReturnCode_t::RETCODE_OK) return rc;
            }
            buf.patch_u32(dheader_pos, static_cast<uint32_t>(buf.position() - body_start));
            return ReturnCode_t::RETCODE_OK;
        }

        size_t dheader_pos = 0, body_start = 0;
        if (ext == ExtensibilityKind::APPENDABLE) {
            dheader_pos = buf.reserve_u32();
            body_start = buf.position();
        }
        for (const auto& m : members) {
            const MemberId id = m->get_id();
            if (m->descriptor().is_optional) {
                const bool present = data.has_value(id);
                buf.write_scalar<uint8_t>(present ? 1 : 0);
                if (!present) continue;
            }
            const auto* mv = data.raw_member_value(id);
            if (!mv) return ReturnCode_t::RETCODE_ERROR;
            auto rc = serialize_value(*mv, m->descriptor().type, buf);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
        }
        if (ext == ExtensibilityKind::APPENDABLE) {
            buf.patch_u32(dheader_pos, static_cast<uint32_t>(buf.position() - body_start));
        }
        return ReturnCode_t::RETCODE_OK;
    }

    static ReturnCode_t deserialize_struct(Xcdr2Buffer& buf, DynamicData& out) {
        auto type = out.type();
        const ExtensibilityKind ext = type->descriptor().extensibility_kind;
        auto members = type->get_all_members_flattened();

        if (ext == ExtensibilityKind::MUTABLE) {
            uint32_t dheader = 0;
            if (!buf.read_scalar(dheader)) return ReturnCode_t::RETCODE_ERROR;
            const size_t end_pos = buf.position() + dheader;

            while (buf.position() < end_pos) {
                MemberId id = 0;
                bool must_understand = false;
                uint32_t len = 0;
                if (!read_emheader(buf, id, must_understand, len)) return ReturnCode_t::RETCODE_ERROR;
                const size_t m_end = buf.position() + len;

                DynamicTypeMemberPtr m;
                if (type->get_member(m, id) == ReturnCode_t::RETCODE_OK) {
                    DynamicData::ValueVariant mv;
                    auto rc = deserialize_value(buf, m->descriptor().type, mv);
                    if (rc != ReturnCode_t::RETCODE_OK) return rc;
                    out.set_member_variant(id, mv);
                } else if (must_understand) {
                    return ReturnCode_t::RETCODE_INCONSISTENT_POLICY;
                }
                if (buf.position() < m_end) buf.skip(m_end - buf.position());
            }
            return ReturnCode_t::RETCODE_OK;
        }

        size_t end_pos = 0;
        if (ext == ExtensibilityKind::APPENDABLE) {
            uint32_t dheader = 0;
            if (!buf.read_scalar(dheader)) return ReturnCode_t::RETCODE_ERROR;
            end_pos = buf.position() + dheader;
        }
        for (const auto& m : members) {
            if (ext == ExtensibilityKind::APPENDABLE && buf.position() >= end_pos) break;
            const MemberId id = m->get_id();
            if (m->descriptor().is_optional) {
                uint8_t present = 0;
                if (!buf.read_scalar(present)) return ReturnCode_t::RETCODE_ERROR;
                if (!present) {
                    out.clear_value(id);
                    continue;
                }
            }
            DynamicData::ValueVariant mv;
            auto rc = deserialize_value(buf, m->descriptor().type, mv);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
            out.set_member_variant(id, mv);
        }
        if (ext == ExtensibilityKind::APPENDABLE && buf.position() < end_pos) {
            if (!buf.skip(end_pos - buf.position())) return ReturnCode_t::RETCODE_ERROR;
        }
        return ReturnCode_t::RETCODE_OK;
    }
};

} // namespace smartdds::xtypes
