#pragma once

#include "DynamicData.hpp"
#include <algorithm>
#include <cstring>
#include <limits>
#include <vector>

namespace smartdds::xtypes {

enum class Endianness : uint8_t {
    LITTLE = 0,
    BIG    = 1
};

enum class WireContext : uint8_t {
    RTPS_SERIALIZED_PAYLOAD = 0, // Table 60: 0x0006~0x000B
    XTYPES_ENC_HEADER       = 1  // Table 39: 0x0010~0x0015
};

// -----------------------------------------------------------------------------
// Xcdr2Buffer: Little/Big Endian, XCDR2 Max 4-Byte Alignment, Scoped Read Limits
// -----------------------------------------------------------------------------
class Xcdr2Buffer {
public:
    static constexpr size_t MAX_ALIGN = 4;
    static constexpr size_t DEFAULT_MAX_SIZE = 64u * 1024u * 1024u; // 64 MiB

    // RAII guard enforcing a strict upper read boundary (for DHEADER / EMHEADER)
    class ScopedReadLimit {
    public:
        ScopedReadLimit(Xcdr2Buffer& buf, size_t end_pos) : buf_(buf) {
            active_ = buf_.push_read_limit(end_pos);
        }
        ~ScopedReadLimit() {
            if (active_) buf_.pop_read_limit();
        }
        ScopedReadLimit(const ScopedReadLimit&) = delete;
        ScopedReadLimit& operator=(const ScopedReadLimit&) = delete;
        bool valid() const { return active_; }

    private:
        Xcdr2Buffer& buf_;
        bool active_ = false;
    };

    explicit Xcdr2Buffer(Endianness endian = Endianness::LITTLE,
                         size_t max_size = DEFAULT_MAX_SIZE)
        : endian_(endian), max_size_(max_size) {}

    void set_endianness(Endianness e) { endian_ = e; }
    Endianness endianness() const { return endian_; }

    void set_max_size(size_t max_size) { max_size_ = max_size; }
    size_t max_size() const { return max_size_; }
    bool overflowed() const { return overflowed_; }

    void reset_origin() { origin_ = pos_; }
    size_t origin() const { return origin_; }
    size_t position() const { return pos_; }
    size_t size() const { return data_.size(); }

    size_t read_limit() const {
        return read_limit_stack_.empty() ? data_.size() : read_limit_stack_.back();
    }

    size_t remaining() const {
        const size_t lim = read_limit();
        return pos_ <= lim ? (lim - pos_) : 0;
    }

    const std::vector<uint8_t>& bytes() const { return data_; }

    bool push_read_limit(size_t end_pos) {
        if (end_pos < pos_ || end_pos > read_limit()) return false;
        read_limit_stack_.push_back(end_pos);
        return true;
    }

    void pop_read_limit() {
        if (!read_limit_stack_.empty()) read_limit_stack_.pop_back();
    }

    bool seek(size_t new_pos) {
        if (new_pos > read_limit()) return false;
        pos_ = new_pos;
        return true;
    }

    void load(std::vector<uint8_t> raw, Endianness endian = Endianness::LITTLE) {
        data_ = std::move(raw);
        pos_ = 0;
        origin_ = 0;
        endian_ = endian;
        overflowed_ = false;
        read_limit_stack_.clear();
    }

    bool can_write(size_t count) const {
        if (overflowed_) return false;
        if (count > max_size_ || pos_ > max_size_ - count) return false;
        return true;
    }

    bool align_write(size_t align) {
        const size_t eff = std::min(align, MAX_ALIGN);
        if (eff <= 1) return true;
        const size_t pad = (eff - ((pos_ - origin_) % eff)) % eff;
        if (!can_write(pad)) {
            overflowed_ = true;
            return false;
        }
        for (size_t i = 0; i < pad; ++i) write_byte(0x00);
        return true;
    }

    bool align_read(size_t align) {
        const size_t eff = std::min(align, MAX_ALIGN);
        if (eff <= 1) return true;
        const size_t pad = (eff - ((pos_ - origin_) % eff)) % eff;
        if (pad > remaining()) return false;
        pos_ += pad;
        return true;
    }

    bool write_byte(uint8_t b) {
        if (!can_write(1)) {
            overflowed_ = true;
            return false;
        }
        if (pos_ == data_.size()) data_.push_back(b);
        else data_[pos_] = b;
        ++pos_;
        return true;
    }

    bool read_byte(uint8_t& b) {
        if (remaining() < 1) return false;
        b = data_[pos_++];
        return true;
    }

    bool write_bytes(const uint8_t* src, size_t n) {
        if (n == 0) return true;
        if (!src || !can_write(n)) {
            overflowed_ = true;
            return false;
        }
        if (pos_ == data_.size()) {
            data_.insert(data_.end(), src, src + n);
        } else {
            if (pos_ + n > data_.size()) data_.resize(pos_ + n);
            std::memcpy(data_.data() + pos_, src, n);
        }
        pos_ += n;
        return true;
    }

    template <typename T>
    bool write_scalar(T val) {
        if (!align_write(sizeof(T)) || !can_write(sizeof(T))) {
            overflowed_ = true;
            return false;
        }
        uint8_t raw[sizeof(T)];
        std::memcpy(raw, &val, sizeof(T));
        if (needs_swap() && sizeof(T) > 1) {
            std::reverse(raw, raw + sizeof(T));
        }
        for (size_t i = 0; i < sizeof(T); ++i) {
            if (!write_byte(raw[i])) return false;
        }
        return true;
    }

    template <typename T>
    bool read_scalar(T& val) {
        if (!align_read(sizeof(T))) return false;
        if (sizeof(T) > remaining()) return false;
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
        if (patch_pos + 4 > data_.size()) return;
        uint8_t raw[4];
        std::memcpy(raw, &val, 4);
        if (needs_swap()) std::reverse(raw, raw + 4);
        std::memcpy(data_.data() + patch_pos, raw, 4);
    }

    bool skip(size_t n) {
        if (n > remaining()) return false;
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
    size_t max_size_ = DEFAULT_MAX_SIZE;
    bool overflowed_ = false;
    std::vector<size_t> read_limit_stack_;
};

// -----------------------------------------------------------------------------
// Xcdr2Serializer: OMG DDS-XTypes 1.3 XCDR2 Serializer / Deserializer
// -----------------------------------------------------------------------------
class Xcdr2Serializer {
public:
    static ReturnCode_t serialize_top_level(
        const DynamicData& data,
        Xcdr2Buffer& buf,
        Endianness endian = Endianness::LITTLE,
        WireContext context = WireContext::RTPS_SERIALIZED_PAYLOAD) {
        auto type = data.type();
        if (!type || (type->get_kind() != TK_STRUCTURE && type->get_kind() != TK_UNION)) {
            return ReturnCode_t::RETCODE_BAD_PARAMETER;
        }
        buf.set_endianness(endian);

        const auto enc = select_encapsulation(type->descriptor().extensibility_kind, endian, context);
        if (!buf.write_byte(enc[0]) || !buf.write_byte(enc[1]) ||
            !buf.write_byte(0x00) || !buf.write_byte(0x00)) {
            return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
        }

        buf.reset_origin();
        auto rc = serialize_object(data, buf);
        if (buf.overflowed()) return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
        return rc;
    }

    static ReturnCode_t deserialize_top_level(
        Xcdr2Buffer& buf,
        DynamicData& out,
        WireContext context = WireContext::RTPS_SERIALIZED_PAYLOAD) {
        uint8_t h0 = 0, h1 = 0, o0 = 0, o1 = 0;
        if (!buf.read_byte(h0) || !buf.read_byte(h1) ||
            !buf.read_byte(o0) || !buf.read_byte(o1)) {
            return ReturnCode_t::RETCODE_ERROR;
        }
        if (!validate_xcdr2_header(h0, h1, context)) {
            return ReturnCode_t::RETCODE_UNSUPPORTED;
        }
        buf.set_endianness((h1 & 0x01u) ? Endianness::LITTLE : Endianness::BIG);
        buf.reset_origin();
        return deserialize_object(buf, out);
    }

    static ReturnCode_t serialize(const DynamicData& data, Xcdr2Buffer& buf) {
        return serialize_top_level(data, buf, Endianness::LITTLE, WireContext::RTPS_SERIALIZED_PAYLOAD);
    }

    static ReturnCode_t deserialize(Xcdr2Buffer& buf, DynamicData& out) {
        return deserialize_top_level(buf, out, WireContext::RTPS_SERIALIZED_PAYLOAD);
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

    static ReturnCode_t deserialize_object(Xcdr2Buffer& buf, DynamicData& out,
                                           TryConstructKind try_construct = TryConstructKind::DISCARD) {
        auto type = out.type();
        if (!type) return ReturnCode_t::RETCODE_BAD_PARAMETER;
        switch (type->get_kind()) {
            case TK_STRUCTURE: return deserialize_struct(buf, out);
            case TK_UNION:     return deserialize_union(buf, out);
            case TK_SEQUENCE:  return deserialize_sequence(buf, out, try_construct);
            case TK_ARRAY:     return deserialize_array(buf, out);
            case TK_MAP:       return deserialize_map(buf, out, try_construct);
            default:           return ReturnCode_t::RETCODE_UNSUPPORTED;
        }
    }

private:
    static std::array<uint8_t, 2> select_encapsulation(ExtensibilityKind ext,
                                                       Endianness endian,
                                                       WireContext ctx) {
        const bool le = (endian == Endianness::LITTLE);
        if (ctx == WireContext::XTYPES_ENC_HEADER) {
            switch (ext) {
                case ExtensibilityKind::FINAL:      return le ? std::array<uint8_t, 2>{0x00, 0x11} : std::array<uint8_t, 2>{0x00, 0x10};
                case ExtensibilityKind::MUTABLE:    return le ? std::array<uint8_t, 2>{0x00, 0x13} : std::array<uint8_t, 2>{0x00, 0x12};
                case ExtensibilityKind::APPENDABLE: return le ? std::array<uint8_t, 2>{0x00, 0x15} : std::array<uint8_t, 2>{0x00, 0x14};
            }
        }
        switch (ext) {
            case ExtensibilityKind::FINAL:      return le ? EncapsulationId::CDR2_LE    : EncapsulationId::CDR2_BE;
            case ExtensibilityKind::APPENDABLE: return le ? EncapsulationId::D_CDR2_LE  : EncapsulationId::D_CDR2_BE;
            case ExtensibilityKind::MUTABLE:    return le ? EncapsulationId::PL_CDR2_LE : EncapsulationId::PL_CDR2_BE;
        }
        return EncapsulationId::D_CDR2_LE;
    }

    static bool validate_xcdr2_header(uint8_t h0, uint8_t h1, WireContext ctx) {
        if (h0 != 0x00) return false;
        if (ctx == WireContext::XTYPES_ENC_HEADER) {
            return h1 >= 0x10 && h1 <= 0x15;
        }
        return h1 >= 0x06 && h1 <= 0x0B;
    }

    // ---- PL_CDR2 Compact Length Code (LC 0..7) ----
    static uint8_t reusable_nextint_lc(const DynamicTypePtr& raw_type) {
        auto t = raw_type->resolve_alias();
        const TypeKind k = t->get_kind();
        if (k == TK_STRING8) return 5u; // UInt32 length (incl NUL) * 1 byte
        if (k == TK_STRUCTURE || k == TK_UNION) {
            if (t->descriptor().extensibility_kind != ExtensibilityKind::FINAL) {
                return 5u; // Starts with DHEADER (byte length * 1)
            }
        }
        if (k == TK_SEQUENCE) {
            auto et = t->descriptor().element_type->resolve_alias();
            const TypeKind ek = et->get_kind();
            if (!is_primitive_kind(ek)) return 5u; // Starts with DHEADER
            switch (ek) {
                case TK_BOOLEAN: case TK_BYTE: case TK_INT8: case TK_UINT8: case TK_CHAR8:
                    return 5u; // count * 1
                case TK_INT32: case TK_UINT32: case TK_FLOAT32:
                    return 6u; // count * 4
                case TK_INT64: case TK_UINT64: case TK_FLOAT64:
                    return 7u; // count * 8
                default:
                    return 4u; // 2-byte elements -> LC=4
            }
        }
        if (k == TK_ARRAY) {
            auto et = t->descriptor().element_type->resolve_alias();
            if (!is_primitive_kind(et->get_kind())) return 5u; // Starts with DHEADER
        }
        if (k == TK_MAP) {
            auto kt = t->descriptor().key_element_type->resolve_alias();
            auto vt = t->descriptor().element_type->resolve_alias();
            const bool is_pmap = is_primitive_kind(kt->get_kind()) && is_primitive_kind(vt->get_kind());
            if (!is_pmap) return 5u; // Non-primitive map starts with DHEADER
        }
        return 4u;
    }

    static ReturnCode_t serialize_value(const DynamicData::ValueVariant& val,
                                        const DynamicTypePtr& raw_type,
                                        Xcdr2Buffer& buf) {
        auto t = raw_type->resolve_alias();
        bool ok = true;
        switch (t->get_kind()) {
            case TK_BOOLEAN:  ok = buf.write_scalar<uint8_t>(std::get<bool>(val) ? 1 : 0); break;
            case TK_BYTE:
            case TK_UINT8:    ok = buf.write_scalar<uint8_t>(std::get<uint8_t>(val)); break;
            case TK_INT8:     ok = buf.write_scalar<int8_t>(std::get<int8_t>(val)); break;
            case TK_INT16:    ok = buf.write_scalar<int16_t>(std::get<int16_t>(val)); break;
            case TK_UINT16:   ok = buf.write_scalar<uint16_t>(std::get<uint16_t>(val)); break;
            case TK_INT32:    ok = buf.write_scalar<int32_t>(std::get<int32_t>(val)); break;
            case TK_UINT32:   ok = buf.write_scalar<uint32_t>(std::get<uint32_t>(val)); break;
            case TK_INT64:    ok = buf.write_scalar<int64_t>(std::get<int64_t>(val)); break;
            case TK_UINT64:   ok = buf.write_scalar<uint64_t>(std::get<uint64_t>(val)); break;
            case TK_FLOAT32:  ok = buf.write_scalar<float>(std::get<float>(val)); break;
            case TK_FLOAT64:  ok = buf.write_scalar<double>(std::get<double>(val)); break;
            case TK_CHAR8:    ok = buf.write_scalar<char>(std::get<char>(val)); break;
            case TK_CHAR16:   ok = buf.write_scalar<uint16_t>(static_cast<uint16_t>(std::get<char16_t>(val))); break;
            case TK_ENUM: {
                const uint32_t bits = t->descriptor().bound.empty() ? 32u : t->descriptor().bound[0];
                const int32_t v = std::get<int32_t>(val);
                if (bits <= 8)       ok = buf.write_scalar<int8_t>(static_cast<int8_t>(v));
                else if (bits <= 16) ok = buf.write_scalar<int16_t>(static_cast<int16_t>(v));
                else                 ok = buf.write_scalar<int32_t>(v);
                break;
            }
            case TK_BITMASK: {
                const uint32_t bits = t->descriptor().bound.empty() ? 32u : t->descriptor().bound[0];
                const uint64_t v = std::get<uint64_t>(val);
                if (bits <= 8)       ok = buf.write_scalar<uint8_t>(static_cast<uint8_t>(v));
                else if (bits <= 16) ok = buf.write_scalar<uint16_t>(static_cast<uint16_t>(v));
                else if (bits <= 32) ok = buf.write_scalar<uint32_t>(static_cast<uint32_t>(v));
                else                 ok = buf.write_scalar<uint64_t>(v);
                break;
            }
            case TK_STRING8: {
                const auto& s = std::get<std::string>(val);
                if (s.size() >= std::numeric_limits<uint32_t>::max()) return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
                ok = buf.write_scalar<uint32_t>(static_cast<uint32_t>(s.size() + 1)) &&
                     buf.write_bytes(reinterpret_cast<const uint8_t*>(s.data()), s.size()) &&
                     buf.write_byte(0x00);
                break;
            }
            case TK_STRING16: {
                const auto& ws = std::get<std::u16string>(val);
                if (ws.size() > std::numeric_limits<uint32_t>::max() / 2) return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
                ok = buf.write_scalar<uint32_t>(static_cast<uint32_t>(ws.size() * 2));
                for (char16_t ch : ws) ok = ok && buf.write_scalar<uint16_t>(static_cast<uint16_t>(ch));
                break;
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
        return ok ? ReturnCode_t::RETCODE_OK : ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
    }

    static ReturnCode_t deserialize_value(Xcdr2Buffer& buf,
                                          const DynamicTypePtr& raw_type,
                                          DynamicData::ValueVariant& out_val,
                                          TryConstructKind try_construct = TryConstructKind::DISCARD) {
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
                int32_t v = 0;
                if (bits <= 8)       { int8_t tmp = 0; if (!buf.read_scalar(tmp)) return ReturnCode_t::RETCODE_ERROR; v = tmp; }
                else if (bits <= 16) { int16_t tmp = 0; if (!buf.read_scalar(tmp)) return ReturnCode_t::RETCODE_ERROR; v = tmp; }
                else                 { if (!buf.read_scalar(v)) return ReturnCode_t::RETCODE_ERROR; }

                // Clause 7.2.2.7: Check if enum literal exists in target enum type
                if (t->get_member_count() > 0) {
                    DynamicTypeMemberPtr lit;
                    if (t->get_member(lit, static_cast<MemberId>(v)) != ReturnCode_t::RETCODE_OK) {
                        if (try_construct == TryConstructKind::USE_DEFAULT) {
                            DynamicTypeMemberPtr first_lit;
                            if (t->get_member_by_index(first_lit, 0) == ReturnCode_t::RETCODE_OK) {
                                v = static_cast<int32_t>(first_lit->get_id());
                            }
                        } else {
                            return ReturnCode_t::RETCODE_ERROR;
                        }
                    }
                }
                out_val = v;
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
                if (!buf.read_scalar(len) || len == 0 || len > buf.remaining()) return ReturnCode_t::RETCODE_ERROR;
                std::string s(len - 1, '\0');
                for (uint32_t i = 0; i < len - 1; ++i) {
                    uint8_t b = 0;
                    if (!buf.read_byte(b)) return ReturnCode_t::RETCODE_ERROR;
                    s[i] = static_cast<char>(b);
                }
                uint8_t nul = 0;
                if (!buf.read_byte(nul) || nul != 0x00) return ReturnCode_t::RETCODE_ERROR;

                // Clause 7.2.2.7: TryConstruct on bounded string overflow
                const auto& b = t->descriptor().bound;
                if (!b.empty() && b[0] != BOUND_UNLIMITED && s.size() > b[0]) {
                    if (try_construct == TryConstructKind::TRIM) {
                        s.resize(b[0]);
                    } else if (try_construct == TryConstructKind::USE_DEFAULT) {
                        s.clear();
                    } else {
                        return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
                    }
                }
                out_val = std::move(s);
                return ReturnCode_t::RETCODE_OK;
            }
            case TK_STRING16: {
                uint32_t byte_len = 0;
                if (!buf.read_scalar(byte_len) || (byte_len % 2) != 0 || byte_len > buf.remaining()) {
                    return ReturnCode_t::RETCODE_ERROR;
                }
                std::u16string ws(byte_len / 2, u'\0');
                for (size_t i = 0; i < ws.size(); ++i) {
                    uint16_t ch = 0;
                    if (!buf.read_scalar(ch)) return ReturnCode_t::RETCODE_ERROR;
                    ws[i] = static_cast<char16_t>(ch);
                }
                const auto& b = t->descriptor().bound;
                if (!b.empty() && b[0] != BOUND_UNLIMITED && ws.size() > b[0]) {
                    if (try_construct == TryConstructKind::TRIM) {
                        ws.resize(b[0]);
                    } else if (try_construct == TryConstructKind::USE_DEFAULT) {
                        ws.clear();
                    } else {
                        return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
                    }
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
                auto rc = deserialize_object(buf, *nested, try_construct);
                if (rc != ReturnCode_t::RETCODE_OK) return rc;
                out_val = nested;
                return ReturnCode_t::RETCODE_OK;
            }
            default:
                return ReturnCode_t::RETCODE_UNSUPPORTED;
        }
    }

    // ---- PL_CDR2 EMHEADER Writer ----
    static ReturnCode_t write_mutable_member(MemberId id,
                                             bool must_understand,
                                             const DynamicData::ValueVariant& val,
                                             const DynamicTypePtr& type,
                                             Xcdr2Buffer& buf) {
        if (id > 0x0FFFFFFFu) return ReturnCode_t::RETCODE_BAD_PARAMETER;
        const uint32_t m_flag = must_understand ? 1u : 0u;

        const uint8_t reuse_lc = reusable_nextint_lc(type);
        if (reuse_lc >= 5u) {
            const uint32_t emheader1 = (m_flag << 31) | (static_cast<uint32_t>(reuse_lc) << 28) | id;
            if (!buf.write_scalar<uint32_t>(emheader1)) return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
            return serialize_value(val, type, buf);
        }

        Xcdr2Buffer tmp(buf.endianness(), buf.max_size());
        auto rc = serialize_value(val, type, tmp);
        if (rc != ReturnCode_t::RETCODE_OK) return rc;
        const size_t sz = tmp.size();
        if (sz > std::numeric_limits<uint32_t>::max()) return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;

        uint32_t lc = 4u;
        if (sz == 1)      lc = 0u;
        else if (sz == 2) lc = 1u;
        else if (sz == 4) lc = 2u;
        else if (sz == 8) lc = 3u;

        const uint32_t emheader1 = (m_flag << 31) | (lc << 28) | id;
        if (!buf.write_scalar<uint32_t>(emheader1)) return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
        if (lc == 4u) {
            if (!buf.write_scalar<uint32_t>(static_cast<uint32_t>(sz))) {
                return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
            }
        }
        if (!buf.write_bytes(tmp.bytes().data(), sz)) return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
        return ReturnCode_t::RETCODE_OK;
    }

    // ---- PL_CDR2 EMHEADER Reader (strictly bounded by active ScopedReadLimit) ----
    static bool read_emheader(Xcdr2Buffer& buf,
                              MemberId& id,
                              bool& must_understand,
                              size_t& out_member_end) {
        uint32_t em1 = 0;
        if (!buf.read_scalar(em1)) return false;
        must_understand = (em1 >> 31) != 0;
        const uint32_t lc = (em1 >> 28) & 0x7u;
        id = em1 & 0x0FFFFFFFu;

        if (lc <= 3u) {
            const size_t len = static_cast<size_t>(1u) << lc;
            if (len > buf.remaining()) return false;
            out_member_end = buf.position() + len;
            return true;
        }

        const size_t nextint_pos = buf.position();
        uint32_t nextint = 0;
        if (!buf.read_scalar(nextint)) return false;

        if (lc == 4u) {
            if (static_cast<size_t>(nextint) > buf.remaining()) return false;
            out_member_end = buf.position() + static_cast<size_t>(nextint);
            return true;
        }

        const size_t width = (lc == 5u) ? 1u : (lc == 6u ? 4u : 8u);
        if (static_cast<size_t>(nextint) > (std::numeric_limits<size_t>::max() - 4u) / width) {
            return false;
        }
        const size_t total_size = 4u + static_cast<size_t>(nextint) * width;
        if (total_size > buf.read_limit() - nextint_pos) return false;

        if (!buf.seek(nextint_pos)) return false;
        out_member_end = nextint_pos + total_size;
        return true;
    }

    // ---- Sequence (Rules 11 & 12) ----
    static ReturnCode_t serialize_sequence(const DynamicData& data, Xcdr2Buffer& buf) {
        auto elem_type = data.type()->descriptor().element_type->resolve_alias();
        const bool is_prim = is_primitive_kind(elem_type->get_kind());

        size_t dheader_pos = 0, body_start = 0;
        if (!is_prim) {
            dheader_pos = buf.reserve_u32();
            body_start = buf.position();
        }
        if (!buf.write_scalar<uint32_t>(static_cast<uint32_t>(data.elements().size()))) {
            return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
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

    static ReturnCode_t deserialize_sequence(Xcdr2Buffer& buf, DynamicData& out,
                                             TryConstructKind try_construct) {
        auto elem_type = out.type()->descriptor().element_type->resolve_alias();
        const bool is_prim = is_primitive_kind(elem_type->get_kind());

        if (!is_prim) {
            uint32_t dheader = 0;
            if (!buf.read_scalar(dheader) || dheader > buf.remaining()) return ReturnCode_t::RETCODE_ERROR;
            const size_t end_pos = buf.position() + dheader;
            Xcdr2Buffer::ScopedReadLimit guard(buf, end_pos);
            if (!guard.valid()) return ReturnCode_t::RETCODE_ERROR;

            auto rc = deserialize_sequence_body(buf, out, elem_type, try_construct);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
            if (buf.position() > end_pos) return ReturnCode_t::RETCODE_ERROR;
            if (buf.position() < end_pos && !buf.skip(end_pos - buf.position())) return ReturnCode_t::RETCODE_ERROR;
            return ReturnCode_t::RETCODE_OK;
        }

        return deserialize_sequence_body(buf, out, elem_type, try_construct);
    }

    static ReturnCode_t deserialize_sequence_body(Xcdr2Buffer& buf,
                                                  DynamicData& out,
                                                  const DynamicTypePtr& elem_type,
                                                  TryConstructKind try_construct) {
        uint32_t count = 0;
        if (!buf.read_scalar(count)) return ReturnCode_t::RETCODE_ERROR;

        const auto& b = out.type()->descriptor().bound;
        const uint32_t max_bound = (!b.empty() && b[0] != BOUND_UNLIMITED) ? b[0] : 0u;
        const bool exceeds = (max_bound > 0 && count > max_bound);

        if (exceeds && try_construct == TryConstructKind::DISCARD) {
            return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
        }

        out.resize_sequence(std::min<size_t>(exceeds ? max_bound : count, 1024u));
        for (uint32_t i = 0; i < count; ++i) {
            DynamicData::ValueVariant elem;
            auto rc = deserialize_value(buf, elem_type, elem, try_construct);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;

            if (!exceeds || (try_construct == TryConstructKind::TRIM && i < max_bound)) {
                rc = out.append_element(elem);
                if (rc != ReturnCode_t::RETCODE_OK) return rc;
            }
        }
        if (exceeds && try_construct == TryConstructKind::USE_DEFAULT) {
            out.resize_sequence(0);
        }
        return ReturnCode_t::RETCODE_OK;
    }

    // ---- Array (PARRAY vs Non-Primitive ARRAY) ----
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
        const uint32_t total = out.get_item_count();

        if (!is_prim) {
            uint32_t dheader = 0;
            if (!buf.read_scalar(dheader) || dheader > buf.remaining()) return ReturnCode_t::RETCODE_ERROR;
            const size_t end_pos = buf.position() + dheader;
            Xcdr2Buffer::ScopedReadLimit guard(buf, end_pos);
            if (!guard.valid()) return ReturnCode_t::RETCODE_ERROR;

            for (uint32_t i = 0; i < total; ++i) {
                DynamicData::ValueVariant elem;
                auto rc = deserialize_value(buf, elem_type, elem);
                if (rc != ReturnCode_t::RETCODE_OK) return rc;
                rc = out.set_element(i, elem);
                if (rc != ReturnCode_t::RETCODE_OK) return rc;
            }
            if (buf.position() > end_pos) return ReturnCode_t::RETCODE_ERROR;
            if (buf.position() < end_pos && !buf.skip(end_pos - buf.position())) return ReturnCode_t::RETCODE_ERROR;
            return ReturnCode_t::RETCODE_OK;
        }

        for (uint32_t i = 0; i < total; ++i) {
            DynamicData::ValueVariant elem;
            auto rc = deserialize_value(buf, elem_type, elem);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
            rc = out.set_element(i, elem);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
        }
        return ReturnCode_t::RETCODE_OK;
    }

    // ---- Map (OMG DDS-XTypes 1.3 Rules 14 & 15) ----
    // Rule 14 (PMAP_TYPE, both key & element primitive): O.length(UInt32) + (key, element)*
    // Rule 15 (MAP_TYPE, XCDR2 non-primitive key or element): DHEADER(UInt32) + (key, element)* (NO O.length!)
    static ReturnCode_t serialize_map(const DynamicData& data, Xcdr2Buffer& buf) {
        auto key_type = data.type()->descriptor().key_element_type->resolve_alias();
        auto val_type = data.type()->descriptor().element_type->resolve_alias();
        const bool is_pmap = is_primitive_kind(key_type->get_kind()) &&
                             is_primitive_kind(val_type->get_kind());

        if (is_pmap) {
            if (!buf.write_scalar<uint32_t>(static_cast<uint32_t>(data.map_entries().size()))) {
                return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
            }
            for (const auto& entry : data.map_entries()) {
                auto rc = serialize_value(entry.key, key_type, buf);
                if (rc != ReturnCode_t::RETCODE_OK) return rc;
                rc = serialize_value(entry.value, val_type, buf);
                if (rc != ReturnCode_t::RETCODE_OK) return rc;
            }
            return ReturnCode_t::RETCODE_OK;
        }

        // Non-primitive Map (XTypes 1.3 Rule 15): DHEADER only, followed directly by (key, value)*
        const size_t dheader_pos = buf.reserve_u32();
        const size_t body_start = buf.position();
        for (const auto& entry : data.map_entries()) {
            auto rc = serialize_value(entry.key, key_type, buf);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
            rc = serialize_value(entry.value, val_type, buf);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
        }
        buf.patch_u32(dheader_pos, static_cast<uint32_t>(buf.position() - body_start));
        return ReturnCode_t::RETCODE_OK;
    }

    static ReturnCode_t deserialize_map(Xcdr2Buffer& buf, DynamicData& out,
                                        TryConstructKind try_construct) {
        auto key_type = out.type()->descriptor().key_element_type->resolve_alias();
        auto val_type = out.type()->descriptor().element_type->resolve_alias();
        const bool is_pmap = is_primitive_kind(key_type->get_kind()) &&
                             is_primitive_kind(val_type->get_kind());

        const auto& b = out.type()->descriptor().bound;
        const uint32_t max_bound = (!b.empty() && b[0] != BOUND_UNLIMITED) ? b[0] : 0u;

        out.clear_map();

        if (is_pmap) {
            uint32_t count = 0;
            if (!buf.read_scalar(count)) return ReturnCode_t::RETCODE_ERROR;
            const bool exceeds = (max_bound > 0 && count > max_bound);
            if (exceeds && try_construct == TryConstructKind::DISCARD) {
                return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
            }
            for (uint32_t i = 0; i < count; ++i) {
                DynamicData::ValueVariant k, v;
                auto rc = deserialize_value(buf, key_type, k);
                if (rc != ReturnCode_t::RETCODE_OK) return rc;
                rc = deserialize_value(buf, val_type, v);
                if (rc != ReturnCode_t::RETCODE_OK) return rc;
                if (!exceeds || (try_construct == TryConstructKind::TRIM && i < max_bound)) {
                    rc = out.put_map_entry(k, v);
                    if (rc != ReturnCode_t::RETCODE_OK) return rc;
                }
            }
            if (exceeds && try_construct == TryConstructKind::USE_DEFAULT) out.clear_map();
            return ReturnCode_t::RETCODE_OK;
        }

        // Non-primitive Map (XTypes 1.3 Rule 15): read (key, value) pairs until DHEADER end
        uint32_t dheader = 0;
        if (!buf.read_scalar(dheader) || dheader > buf.remaining()) return ReturnCode_t::RETCODE_ERROR;
        const size_t end_pos = buf.position() + dheader;
        Xcdr2Buffer::ScopedReadLimit guard(buf, end_pos);
        if (!guard.valid()) return ReturnCode_t::RETCODE_ERROR;

        uint32_t count = 0;
        bool exceeded = false;
        while (buf.position() < end_pos) {
            DynamicData::ValueVariant k, v;
            auto rc = deserialize_value(buf, key_type, k, try_construct);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
            rc = deserialize_value(buf, val_type, v, try_construct);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;

            if (max_bound > 0 && count >= max_bound) {
                exceeded = true;
                if (try_construct == TryConstructKind::DISCARD) {
                    return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
                }
                // TRIM or USE_DEFAULT: consume remaining entries without inserting
            } else {
                rc = out.put_map_entry(k, v);
                if (rc != ReturnCode_t::RETCODE_OK) return rc;
            }
            ++count;
        }
        if (buf.position() != end_pos) return ReturnCode_t::RETCODE_ERROR;
        if (exceeded && try_construct == TryConstructKind::USE_DEFAULT) out.clear_map();
        return ReturnCode_t::RETCODE_OK;
    }

    // ---- Union (FINAL / APPENDABLE / MUTABLE) ----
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
            if (!buf.read_scalar(dheader) || dheader > buf.remaining()) return ReturnCode_t::RETCODE_ERROR;
            const size_t end_pos = buf.position() + dheader;
            Xcdr2Buffer::ScopedReadLimit outer_guard(buf, end_pos);
            if (!outer_guard.valid()) return ReturnCode_t::RETCODE_ERROR;

            while (buf.position() < end_pos) {
                MemberId id = 0;
                bool must_understand = false;
                size_t m_end = 0;
                if (!read_emheader(buf, id, must_understand, m_end)) {
                    return ReturnCode_t::RETCODE_ERROR;
                }
                Xcdr2Buffer::ScopedReadLimit member_guard(buf, m_end);
                if (!member_guard.valid()) return ReturnCode_t::RETCODE_ERROR;

                if (id == DISCRIMINATOR_MEMBER_ID) {
                    DynamicData::ValueVariant dv;
                    auto rc = deserialize_value(buf, disc_type, dv);
                    if (rc != ReturnCode_t::RETCODE_OK) return rc;
                    out.set_union_discriminator(dv);
                } else {
                    DynamicTypeMemberPtr m;
                    if (type->get_member(m, id) == ReturnCode_t::RETCODE_OK) {
                        DynamicData::ValueVariant mv;
                        auto rc = deserialize_value(buf, m->descriptor().type, mv, m->descriptor().try_construct_kind);
                        if (rc != ReturnCode_t::RETCODE_OK) return rc;
                        out.set_member_variant(id, mv);
                    } else if (must_understand) {
                        return ReturnCode_t::RETCODE_INCONSISTENT_POLICY;
                    }
                }
                if (buf.position() > m_end) return ReturnCode_t::RETCODE_ERROR;
                if (buf.position() < m_end && !buf.skip(m_end - buf.position())) return ReturnCode_t::RETCODE_ERROR;
            }
            return (buf.position() == end_pos) ? ReturnCode_t::RETCODE_OK : ReturnCode_t::RETCODE_ERROR;
        }

        if (ext == ExtensibilityKind::APPENDABLE) {
            uint32_t dheader = 0;
            if (!buf.read_scalar(dheader) || dheader > buf.remaining()) return ReturnCode_t::RETCODE_ERROR;
            const size_t end_pos = buf.position() + dheader;
            Xcdr2Buffer::ScopedReadLimit guard(buf, end_pos);
            if (!guard.valid()) return ReturnCode_t::RETCODE_ERROR;

            DynamicData::ValueVariant dv;
            auto rc = deserialize_value(buf, disc_type, dv);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
            out.set_union_discriminator(dv);

            const MemberId active_id = out.active_union_member_id();
            if (active_id != MEMBER_ID_INVALID && buf.position() < end_pos) {
                DynamicTypeMemberPtr m;
                type->get_member(m, active_id);
                DynamicData::ValueVariant mv;
                rc = deserialize_value(buf, m->descriptor().type, mv, m->descriptor().try_construct_kind);
                if (rc != ReturnCode_t::RETCODE_OK) return rc;
                out.set_member_variant(active_id, mv);
            }
            if (buf.position() > end_pos) return ReturnCode_t::RETCODE_ERROR;
            if (buf.position() < end_pos && !buf.skip(end_pos - buf.position())) return ReturnCode_t::RETCODE_ERROR;
            return ReturnCode_t::RETCODE_OK;
        }

        // FINAL Union
        DynamicData::ValueVariant dv;
        auto rc = deserialize_value(buf, disc_type, dv);
        if (rc != ReturnCode_t::RETCODE_OK) return rc;
        out.set_union_discriminator(dv);

        const MemberId active_id = out.active_union_member_id();
        if (active_id != MEMBER_ID_INVALID) {
            DynamicTypeMemberPtr m;
            type->get_member(m, active_id);
            DynamicData::ValueVariant mv;
            rc = deserialize_value(buf, m->descriptor().type, mv, m->descriptor().try_construct_kind);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
            out.set_member_variant(active_id, mv);
        }
        return ReturnCode_t::RETCODE_OK;
    }

    // ---- Struct (FINAL / APPENDABLE / MUTABLE) ----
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
                if (!buf.write_scalar<uint8_t>(present ? 1 : 0)) return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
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
            if (!buf.read_scalar(dheader) || dheader > buf.remaining()) return ReturnCode_t::RETCODE_ERROR;
            const size_t end_pos = buf.position() + dheader;
            Xcdr2Buffer::ScopedReadLimit outer_guard(buf, end_pos);
            if (!outer_guard.valid()) return ReturnCode_t::RETCODE_ERROR;

            while (buf.position() < end_pos) {
                MemberId id = 0;
                bool must_understand = false;
                size_t m_end = 0;
                if (!read_emheader(buf, id, must_understand, m_end)) {
                    return ReturnCode_t::RETCODE_ERROR;
                }
                Xcdr2Buffer::ScopedReadLimit member_guard(buf, m_end);
                if (!member_guard.valid()) return ReturnCode_t::RETCODE_ERROR;

                DynamicTypeMemberPtr m;
                if (type->get_member(m, id) == ReturnCode_t::RETCODE_OK) {
                    DynamicData::ValueVariant mv;
                    auto rc = deserialize_value(buf, m->descriptor().type, mv, m->descriptor().try_construct_kind);
                    if (rc != ReturnCode_t::RETCODE_OK) return rc;
                    out.set_member_variant(id, mv);
                } else if (must_understand) {
                    return ReturnCode_t::RETCODE_INCONSISTENT_POLICY;
                }
                if (buf.position() > m_end) return ReturnCode_t::RETCODE_ERROR;
                if (buf.position() < m_end && !buf.skip(m_end - buf.position())) return ReturnCode_t::RETCODE_ERROR;
            }
            return (buf.position() == end_pos) ? ReturnCode_t::RETCODE_OK : ReturnCode_t::RETCODE_ERROR;
        }

        if (ext == ExtensibilityKind::APPENDABLE) {
            uint32_t dheader = 0;
            if (!buf.read_scalar(dheader) || dheader > buf.remaining()) return ReturnCode_t::RETCODE_ERROR;
            const size_t end_pos = buf.position() + dheader;
            Xcdr2Buffer::ScopedReadLimit guard(buf, end_pos);
            if (!guard.valid()) return ReturnCode_t::RETCODE_ERROR;

            for (const auto& m : members) {
                if (buf.position() >= end_pos) break;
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
                auto rc = deserialize_value(buf, m->descriptor().type, mv, m->descriptor().try_construct_kind);
                if (rc != ReturnCode_t::RETCODE_OK) return rc;
                out.set_member_variant(id, mv);
            }
            if (buf.position() > end_pos) return ReturnCode_t::RETCODE_ERROR;
            if (buf.position() < end_pos && !buf.skip(end_pos - buf.position())) return ReturnCode_t::RETCODE_ERROR;
            return ReturnCode_t::RETCODE_OK;
        }

        // FINAL Struct (no DHEADER)
        for (const auto& m : members) {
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
            auto rc = deserialize_value(buf, m->descriptor().type, mv, m->descriptor().try_construct_kind);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
            out.set_member_variant(id, mv);
        }
        return ReturnCode_t::RETCODE_OK;
    }
};

} // namespace smartdds::xtypes
