#pragma once

#include "DynamicData.hpp"
#include "Xcdr2Serializer.hpp"
#include <algorithm>
#include <cstring>
#include <limits>
#include <vector>

namespace smartdds::xtypes {

// -----------------------------------------------------------------------------
// Clause 7.4.1.2: Reserved Parameter IDs & Flags for XCDR1 PL_CDR
// -----------------------------------------------------------------------------
namespace Xcdr1Pid {
    constexpr uint16_t PID_EXTENDED        = 0x3F01u;
    constexpr uint16_t PID_LIST_END        = 0x3F02u;
    constexpr uint16_t PID_IGNORE          = 0x3F03u;
    constexpr uint16_t PID_LEGACY_LIST_END = 0x0001u; // RTPS Simple Discovery legacy sentinel
    constexpr uint16_t FLAG_IMPL_EXTENSION = 0x8000u;
    constexpr uint16_t FLAG_MUST_UNDERSTAND= 0x4000u;
    constexpr uint16_t SHORT_ID_MAX        = 0x3F00u;
    constexpr uint32_t EXT_FLAG_MUST_UNDERSTAND = 0x40000000u;
    constexpr uint32_t MEMBER_ID_MASK_28   = 0x0FFFFFFFu;
}

// -----------------------------------------------------------------------------
// Xcdr1Buffer: 8-byte Max Alignment Stream for OMG XCDR Encoding Version 1
// -----------------------------------------------------------------------------
class Xcdr1Buffer {
public:
    static constexpr size_t MAX_ALIGN = 8;
    static constexpr size_t DEFAULT_MAX_SIZE = 64u * 1024u * 1024u;

    class ScopedReadLimit {
    public:
        ScopedReadLimit(Xcdr1Buffer& buf, size_t end_pos) : buf_(buf) {
            active_ = buf_.push_read_limit(end_pos);
        }
        ~ScopedReadLimit() {
            if (active_) buf_.pop_read_limit();
        }
        ScopedReadLimit(const ScopedReadLimit&) = delete;
        ScopedReadLimit& operator=(const ScopedReadLimit&) = delete;
        bool valid() const { return active_; }
    private:
        Xcdr1Buffer& buf_;
        bool active_ = false;
    };

    explicit Xcdr1Buffer(Endianness endian = Endianness::LITTLE,
                         size_t max_size = DEFAULT_MAX_SIZE)
        : endian_(endian), max_size_(max_size) {}

    void set_endianness(Endianness e) { endian_ = e; }
    Endianness endianness() const { return endian_; }
    size_t max_size() const { return max_size_; }
    bool overflowed() const { return overflowed_; }

    void reset_origin() { origin_ = pos_; }
    void set_origin(size_t o) { origin_ = o; }
    size_t origin() const { return origin_; }
    size_t position() const { return pos_; }
    size_t size() const { return data_.size(); }
    size_t read_limit() const { return read_limit_stack_.empty() ? data_.size() : read_limit_stack_.back(); }
    size_t remaining() const { const size_t lim = read_limit(); return pos_ <= lim ? (lim - pos_) : 0; }
    bool push_read_limit(size_t end_pos) {
        if (end_pos < pos_ || end_pos > read_limit()) return false;
        read_limit_stack_.push_back(end_pos);
        return true;
    }
    void pop_read_limit() { if (!read_limit_stack_.empty()) read_limit_stack_.pop_back(); }
    const std::vector<uint8_t>& bytes() const { return data_; }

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
        return count <= max_size_ && pos_ <= max_size_ - count;
    }

    bool align_write(size_t align) {
        const size_t eff = std::min(align, MAX_ALIGN);
        if (eff <= 1) return true;
        const size_t pad = (eff - ((pos_ - origin_) % eff)) % eff;
        if (!can_write(pad)) { overflowed_ = true; return false; }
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
        if (!can_write(1)) { overflowed_ = true; return false; }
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
        if (!src || !can_write(n)) { overflowed_ = true; return false; }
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
        if (needs_swap() && sizeof(T) > 1) std::reverse(raw, raw + sizeof(T));
        for (size_t i = 0; i < sizeof(T); ++i) {
            if (!write_byte(raw[i])) return false;
        }
        return true;
    }

    template <typename T>
    bool read_scalar(T& val) {
        if (!align_read(sizeof(T)) || sizeof(T) > remaining()) return false;
        uint8_t raw[sizeof(T)];
        std::memcpy(raw, data_.data() + pos_, sizeof(T));
        pos_ += sizeof(T);
        if (needs_swap() && sizeof(T) > 1) std::reverse(raw, raw + sizeof(T));
        std::memcpy(&val, raw, sizeof(T));
        return true;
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
// Xcdr1Serializer: Clause 7.4.1 (PLAIN_CDR & PL_CDR) Backward-Compat Layer
// -----------------------------------------------------------------------------
class Xcdr1Serializer {
public:
    static ReturnCode_t serialize_top_level(const DynamicData& data,
                                            Xcdr1Buffer& buf,
                                            Endianness endian = Endianness::LITTLE) {
        auto type = data.type();
        if (!type || (type->get_kind() != TK_STRUCTURE && type->get_kind() != TK_UNION)) {
            return ReturnCode_t::RETCODE_BAD_PARAMETER;
        }
        buf.set_endianness(endian);

        const bool is_mut = (type->descriptor().extensibility_kind == ExtensibilityKind::MUTABLE);
        const auto enc = is_mut
            ? (endian == Endianness::LITTLE ? EncapsulationId::PL_CDR_LE : EncapsulationId::PL_CDR_BE)
            : (endian == Endianness::LITTLE ? EncapsulationId::CDR_LE    : EncapsulationId::CDR_BE);

        if (!buf.write_byte(enc[0]) || !buf.write_byte(enc[1]) ||
            !buf.write_byte(0x00) || !buf.write_byte(0x00)) {
            return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
        }

        buf.reset_origin();
        auto rc = serialize_object(data, buf);
        if (buf.overflowed()) return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
        return rc;
    }

    static ReturnCode_t deserialize_top_level(Xcdr1Buffer& buf, DynamicData& out) {
        uint8_t h0 = 0, h1 = 0, o0 = 0, o1 = 0;
        if (!buf.read_byte(h0) || !buf.read_byte(h1) ||
            !buf.read_byte(o0) || !buf.read_byte(o1)) {
            return ReturnCode_t::RETCODE_ERROR;
        }
        if (h0 != 0x00 || h1 > 0x03) return ReturnCode_t::RETCODE_UNSUPPORTED;
        buf.set_endianness((h1 & 0x01u) ? Endianness::LITTLE : Endianness::BIG);
        buf.reset_origin();
        return deserialize_object(buf, out);
    }

    static ReturnCode_t serialize_object(const DynamicData& data, Xcdr1Buffer& buf) {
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

    static ReturnCode_t deserialize_object(Xcdr1Buffer& buf, DynamicData& out) {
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
    // Clause 7.4.1.2: Parameter header length is EXACT unpadded member size;
    // padding is emitted after the member so the next PID starts on a 4-byte boundary.
    static ReturnCode_t write_pl_member(MemberId id,
                                        bool must_understand,
                                        const DynamicData::ValueVariant* val, // nullptr => empty (len=0)
                                        const DynamicTypePtr& type,
                                        Xcdr1Buffer& buf) {
        if (id > Xcdr1Pid::MEMBER_ID_MASK_28) return ReturnCode_t::RETCODE_BAD_PARAMETER;

        Xcdr1Buffer member_buf(buf.endianness(), buf.max_size());
        if (val != nullptr) {
            auto rc = serialize_value(*val, type, member_buf);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
        }
        const size_t exact_len = member_buf.size();
        if (exact_len > std::numeric_limits<uint32_t>::max()) return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;

        if (!buf.align_write(4)) return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;

        const bool use_short = (id <= Xcdr1Pid::SHORT_ID_MAX) &&
                               (exact_len <= std::numeric_limits<uint16_t>::max());
        if (use_short) {
            uint16_t pid = static_cast<uint16_t>(id);
            if (must_understand) pid |= Xcdr1Pid::FLAG_MUST_UNDERSTAND;
            if (!buf.write_scalar<uint16_t>(pid) ||
                !buf.write_scalar<uint16_t>(static_cast<uint16_t>(exact_len))) {
                return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
            }
        } else {
            const uint16_t ext_pid = Xcdr1Pid::PID_EXTENDED | Xcdr1Pid::FLAG_MUST_UNDERSTAND;
            uint32_t eheader = id & Xcdr1Pid::MEMBER_ID_MASK_28;
            if (must_understand) eheader |= Xcdr1Pid::EXT_FLAG_MUST_UNDERSTAND;
            if (!buf.write_scalar<uint16_t>(ext_pid) ||
                !buf.write_scalar<uint16_t>(8u) ||
                !buf.write_scalar<uint32_t>(eheader) ||
                !buf.write_scalar<uint32_t>(static_cast<uint32_t>(exact_len))) {
                return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
            }
        }

        if (exact_len > 0 && !buf.write_bytes(member_buf.bytes().data(), exact_len)) {
            return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
        }
        // Pad to 4-byte boundary so next PID is 4-byte aligned (exact_len excludes this padding)
        if (!buf.align_write(4)) return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
        return ReturnCode_t::RETCODE_OK;
    }

    struct PlParamHeader {
        bool is_list_end = false;
        bool is_ignored = false;
        MemberId member_id = 0;
        bool must_understand = false;
        uint32_t exact_len = 0;
    };

    static bool read_pl_header(Xcdr1Buffer& buf, PlParamHeader& hdr) {
        hdr = PlParamHeader{};
        if (!buf.align_read(4)) return false;

        uint16_t raw_pid = 0, slen = 0;
        if (!buf.read_scalar(raw_pid) || !buf.read_scalar(slen)) return false;

        const bool impl_ext = (raw_pid & Xcdr1Pid::FLAG_IMPL_EXTENSION) != 0;
        const bool mu = (raw_pid & Xcdr1Pid::FLAG_MUST_UNDERSTAND) != 0;
        const uint16_t pid = raw_pid & 0x3FFFu;

        if (!impl_ext && pid == Xcdr1Pid::PID_LIST_END) {
            hdr.is_list_end = true;
            return true;
        }
        if (!impl_ext && pid == Xcdr1Pid::PID_IGNORE) {
            hdr.is_ignored = true;
            hdr.exact_len = slen;
            return slen <= buf.remaining();
        }
        if (impl_ext) {
            hdr.is_ignored = true;
            hdr.exact_len = slen;
            return slen <= buf.remaining();
        }
        if (pid == Xcdr1Pid::PID_EXTENDED) {
            if (slen < 8u || slen > buf.remaining()) return false;
            const size_t ext_start = buf.position();
            uint32_t eheader = 0, llen = 0;
            if (!buf.read_scalar(eheader) || !buf.read_scalar(llen)) return false;
            if (slen > 8u && !buf.skip(slen - 8u)) return false;
            (void)ext_start;
            if (llen > buf.remaining()) return false;
            hdr.member_id = eheader & Xcdr1Pid::MEMBER_ID_MASK_28;
            hdr.must_understand = (eheader & Xcdr1Pid::EXT_FLAG_MUST_UNDERSTAND) != 0;
            hdr.exact_len = llen;
            return true;
        }
        if (pid >= 0x3F04u || slen > buf.remaining()) return false;

        hdr.member_id = pid;
        hdr.must_understand = mu;
        hdr.exact_len = slen;
        return true;
    }

    static ReturnCode_t serialize_value(const DynamicData::ValueVariant& val,
                                        const DynamicTypePtr& raw_type,
                                        Xcdr1Buffer& buf) {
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
                ok = buf.write_scalar<uint32_t>(static_cast<uint32_t>(s.size() + 1)) &&
                     buf.write_bytes(reinterpret_cast<const uint8_t*>(s.data()), s.size()) &&
                     buf.write_byte(0x00);
                break;
            }
            case TK_STRING16: {
                const auto& ws = std::get<std::u16string>(val);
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

    static ReturnCode_t deserialize_value(Xcdr1Buffer& buf,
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
                if (!buf.read_scalar(len) || len == 0 || len > buf.remaining()) return ReturnCode_t::RETCODE_ERROR;
                std::string s(len - 1, '\0');
                for (uint32_t i = 0; i < len - 1; ++i) {
                    uint8_t b = 0;
                    if (!buf.read_byte(b)) return ReturnCode_t::RETCODE_ERROR;
                    s[i] = static_cast<char>(b);
                }
                uint8_t nul = 0;
                if (!buf.read_byte(nul) || nul != 0x00) return ReturnCode_t::RETCODE_ERROR;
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

    static ReturnCode_t serialize_sequence(const DynamicData& data, Xcdr1Buffer& buf) {
        auto elem_type = data.type()->descriptor().element_type->resolve_alias();
        if (!buf.write_scalar<uint32_t>(static_cast<uint32_t>(data.elements().size()))) {
            return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
        }
        for (const auto& elem : data.elements()) {
            auto rc = serialize_value(elem, elem_type, buf);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
        }
        return ReturnCode_t::RETCODE_OK;
    }

    static ReturnCode_t deserialize_sequence(Xcdr1Buffer& buf, DynamicData& out) {
        auto elem_type = out.type()->descriptor().element_type->resolve_alias();
        uint32_t count = 0;
        if (!buf.read_scalar(count)) return ReturnCode_t::RETCODE_ERROR;
        out.resize_sequence(std::min<size_t>(count, 1024u));
        for (uint32_t i = 0; i < count; ++i) {
            DynamicData::ValueVariant elem;
            auto rc = deserialize_value(buf, elem_type, elem);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
            rc = out.append_element(elem);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
        }
        return ReturnCode_t::RETCODE_OK;
    }

    static ReturnCode_t serialize_array(const DynamicData& data, Xcdr1Buffer& buf) {
        auto elem_type = data.type()->descriptor().element_type->resolve_alias();
        for (const auto& elem : data.elements()) {
            auto rc = serialize_value(elem, elem_type, buf);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
        }
        return ReturnCode_t::RETCODE_OK;
    }

    static ReturnCode_t deserialize_array(Xcdr1Buffer& buf, DynamicData& out) {
        auto elem_type = out.type()->descriptor().element_type->resolve_alias();
        const uint32_t total = out.get_item_count();
        for (uint32_t i = 0; i < total; ++i) {
            DynamicData::ValueVariant elem;
            auto rc = deserialize_value(buf, elem_type, elem);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
            rc = out.set_element(i, elem);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
        }
        return ReturnCode_t::RETCODE_OK;
    }

    static ReturnCode_t serialize_map(const DynamicData& data, Xcdr1Buffer& buf) {
        auto key_type = data.type()->descriptor().key_element_type->resolve_alias();
        auto val_type = data.type()->descriptor().element_type->resolve_alias();
        if (!buf.write_scalar<uint32_t>(static_cast<uint32_t>(data.map_entries().size()))) {
            return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
        }
        for (const auto& e : data.map_entries()) {
            auto rc = serialize_value(e.key, key_type, buf);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
            rc = serialize_value(e.value, val_type, buf);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
        }
        return ReturnCode_t::RETCODE_OK;
    }

    static ReturnCode_t deserialize_map(Xcdr1Buffer& buf, DynamicData& out) {
        auto key_type = out.type()->descriptor().key_element_type->resolve_alias();
        auto val_type = out.type()->descriptor().element_type->resolve_alias();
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
        return ReturnCode_t::RETCODE_OK;
    }

    static ReturnCode_t serialize_union(const DynamicData& data, Xcdr1Buffer& buf) {
        auto type = data.type();
        auto disc_type = type->descriptor().discriminator_type;
        const auto* disc_val = data.raw_member_value(DISCRIMINATOR_MEMBER_ID);
        if (!disc_val) return ReturnCode_t::RETCODE_ERROR;

        const MemberId active_id = data.active_union_member_id();
        DynamicTypeMemberPtr active_member;
        if (active_id != MEMBER_ID_INVALID) type->get_member(active_member, active_id);

        if (type->descriptor().extensibility_kind == ExtensibilityKind::MUTABLE) {
            auto rc = write_pl_member(DISCRIMINATOR_MEMBER_ID, true, disc_val, disc_type, buf);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
            if (active_member) {
                const auto* mv = data.raw_member_value(active_id);
                if (!mv) return ReturnCode_t::RETCODE_ERROR;
                rc = write_pl_member(active_id, active_member->descriptor().is_must_understand,
                                     mv, active_member->descriptor().type, buf);
                if (rc != ReturnCode_t::RETCODE_OK) return rc;
            }
            const uint16_t end_pid = Xcdr1Pid::PID_LIST_END | Xcdr1Pid::FLAG_MUST_UNDERSTAND;
            if (!buf.write_scalar<uint16_t>(end_pid) || !buf.write_scalar<uint16_t>(0u)) {
                return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
            }
            return ReturnCode_t::RETCODE_OK;
        }

        auto rc = serialize_value(*disc_val, disc_type, buf);
        if (rc != ReturnCode_t::RETCODE_OK) return rc;
        if (active_member) {
            const auto* mv = data.raw_member_value(active_id);
            if (!mv) return ReturnCode_t::RETCODE_ERROR;
            return serialize_value(*mv, active_member->descriptor().type, buf);
        }
        return ReturnCode_t::RETCODE_OK;
    }

    static ReturnCode_t deserialize_union(Xcdr1Buffer& buf, DynamicData& out) {
        auto type = out.type();
        auto disc_type = type->descriptor().discriminator_type;

        if (type->descriptor().extensibility_kind == ExtensibilityKind::MUTABLE) {
            while (true) {
                PlParamHeader hdr;
                if (!read_pl_header(buf, hdr)) return ReturnCode_t::RETCODE_ERROR;
                if (hdr.is_list_end) return ReturnCode_t::RETCODE_OK;

                const size_t saved_origin = buf.origin();
                const size_t m_start = buf.position();
                const size_t m_end = m_start + hdr.exact_len;
                Xcdr1Buffer::ScopedReadLimit m_guard(buf, m_end);
                if (!m_guard.valid()) return ReturnCode_t::RETCODE_ERROR;
                buf.set_origin(m_start);

                if (!hdr.is_ignored) {
                    if (hdr.member_id == DISCRIMINATOR_MEMBER_ID) {
                        DynamicData::ValueVariant dv;
                        auto rc = deserialize_value(buf, disc_type, dv);
                        if (rc != ReturnCode_t::RETCODE_OK) return rc;
                        out.set_union_discriminator(dv);
                    } else {
                        DynamicTypeMemberPtr m;
                        if (type->get_member(m, hdr.member_id) == ReturnCode_t::RETCODE_OK) {
                            DynamicData::ValueVariant mv;
                            auto rc = deserialize_value(buf, m->descriptor().type, mv);
                            if (rc != ReturnCode_t::RETCODE_OK) return rc;
                            out.set_member_variant(hdr.member_id, mv);
                        } else if (hdr.must_understand) {
                            return ReturnCode_t::RETCODE_INCONSISTENT_POLICY;
                        }
                    }
                }
                if (buf.position() < m_end) buf.skip(m_end - buf.position());
                buf.set_origin(saved_origin);
            }
        }

        DynamicData::ValueVariant dv;
        auto rc = deserialize_value(buf, disc_type, dv);
        if (rc != ReturnCode_t::RETCODE_OK) return rc;
        out.set_union_discriminator(dv);

        const MemberId active_id = out.active_union_member_id();
        if (active_id != MEMBER_ID_INVALID && buf.remaining() > 0) {
            DynamicTypeMemberPtr m;
            type->get_member(m, active_id);
            DynamicData::ValueVariant mv;
            rc = deserialize_value(buf, m->descriptor().type, mv);
            if (rc != ReturnCode_t::RETCODE_OK) return rc;
            out.set_member_variant(active_id, mv);
        }
        return ReturnCode_t::RETCODE_OK;
    }

    static ReturnCode_t serialize_struct(const DynamicData& data, Xcdr1Buffer& buf) {
        auto type = data.type();
        auto members = type->get_all_members_flattened();

        if (type->descriptor().extensibility_kind == ExtensibilityKind::MUTABLE) {
            for (const auto& m : members) {
                const MemberId id = m->get_id();
                if (m->descriptor().is_optional && !data.has_value(id)) continue;
                const auto* mv = data.raw_member_value(id);
                if (!mv) return ReturnCode_t::RETCODE_ERROR;
                auto rc = write_pl_member(id, m->descriptor().is_must_understand,
                                          mv, m->descriptor().type, buf);
                if (rc != ReturnCode_t::RETCODE_OK) return rc;
            }
            const uint16_t end_pid = Xcdr1Pid::PID_LIST_END | Xcdr1Pid::FLAG_MUST_UNDERSTAND;
            if (!buf.write_scalar<uint16_t>(end_pid) || !buf.write_scalar<uint16_t>(0u)) {
                return ReturnCode_t::RETCODE_OUT_OF_RESOURCES;
            }
            return ReturnCode_t::RETCODE_OK;
        }

        // PLAIN_CDR (FINAL / APPENDABLE): Optional members use PL member header (Clause 7.4.3.5.2)
        for (const auto& m : members) {
            const MemberId id = m->get_id();
            if (m->descriptor().is_optional) {
                const auto* mv = data.has_value(id) ? data.raw_member_value(id) : nullptr;
                auto rc = write_pl_member(id, m->descriptor().is_must_understand,
                                          mv, m->descriptor().type, buf);
                if (rc != ReturnCode_t::RETCODE_OK) return rc;
            } else {
                const auto* mv = data.raw_member_value(id);
                if (!mv) return ReturnCode_t::RETCODE_ERROR;
                auto rc = serialize_value(*mv, m->descriptor().type, buf);
                if (rc != ReturnCode_t::RETCODE_OK) return rc;
            }
        }
        return ReturnCode_t::RETCODE_OK;
    }

    static ReturnCode_t deserialize_struct(Xcdr1Buffer& buf, DynamicData& out) {
        auto type = out.type();
        auto members = type->get_all_members_flattened();

        if (type->descriptor().extensibility_kind == ExtensibilityKind::MUTABLE) {
            while (true) {
                PlParamHeader hdr;
                if (!read_pl_header(buf, hdr)) return ReturnCode_t::RETCODE_ERROR;
                if (hdr.is_list_end) return ReturnCode_t::RETCODE_OK;

                const size_t saved_origin = buf.origin();
                const size_t m_start = buf.position();
                const size_t m_end = m_start + hdr.exact_len;
                Xcdr1Buffer::ScopedReadLimit m_guard(buf, m_end);
                if (!m_guard.valid()) return ReturnCode_t::RETCODE_ERROR;
                buf.set_origin(m_start);

                if (!hdr.is_ignored) {
                    DynamicTypeMemberPtr m;
                    if (type->get_member(m, hdr.member_id) == ReturnCode_t::RETCODE_OK) {
                        DynamicData::ValueVariant mv;
                        auto rc = deserialize_value(buf, m->descriptor().type, mv);
                        if (rc != ReturnCode_t::RETCODE_OK) return rc;
                        out.set_member_variant(hdr.member_id, mv);
                    } else if (hdr.must_understand) {
                        return ReturnCode_t::RETCODE_INCONSISTENT_POLICY;
                    }
                }
                if (buf.position() < m_end) buf.skip(m_end - buf.position());
                buf.set_origin(saved_origin);
            }
        }

        // PLAIN_CDR (FINAL / APPENDABLE)
        for (const auto& m : members) {
            if (buf.remaining() == 0 &&
                type->descriptor().extensibility_kind == ExtensibilityKind::APPENDABLE) {
                break;
            }
            const MemberId id = m->get_id();
            if (m->descriptor().is_optional) {
                PlParamHeader hdr;
                if (!read_pl_header(buf, hdr)) return ReturnCode_t::RETCODE_ERROR;
                if (hdr.exact_len == 0) {
                    out.clear_value(id);
                } else {
                    const size_t saved_origin = buf.origin();
                    const size_t m_start = buf.position();
                    const size_t m_end = m_start + hdr.exact_len;
                    Xcdr1Buffer::ScopedReadLimit opt_guard(buf, m_end);
                    if (!opt_guard.valid()) return ReturnCode_t::RETCODE_ERROR;
                    buf.set_origin(m_start);
                    DynamicData::ValueVariant mv;
                    auto rc = deserialize_value(buf, m->descriptor().type, mv);
                    if (rc != ReturnCode_t::RETCODE_OK) return rc;
                    out.set_member_variant(id, mv);
                    if (buf.position() < m_end) buf.skip(m_end - buf.position());
                    buf.set_origin(saved_origin);
                }
            } else {
                DynamicData::ValueVariant mv;
                auto rc = deserialize_value(buf, m->descriptor().type, mv);
                if (rc != ReturnCode_t::RETCODE_OK) return rc;
                out.set_member_variant(id, mv);
            }
        }
        return ReturnCode_t::RETCODE_OK;
    }
};

} // namespace smartdds::xtypes
