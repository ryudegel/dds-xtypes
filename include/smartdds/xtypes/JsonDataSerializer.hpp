#pragma once

#include "DynamicData.hpp"
#include <cctype>
#include <iomanip>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace smartdds::xtypes {

// -----------------------------------------------------------------------------
// Zero-Dependency DynamicData <-> JSON Serializer / Deserializer
// Useful for REST/WebSocket bridges, logging, and runtime debugging
// -----------------------------------------------------------------------------
class JsonDataSerializer {
public:
    static ReturnCode_t serialize(const DynamicData& data,
                                  std::string& out_json,
                                  bool pretty = false) {
        std::ostringstream oss;
        auto rc = write_object(data, oss, pretty, 0);
        if (rc != ReturnCode_t::RETCODE_OK) return rc;
        out_json = oss.str();
        return ReturnCode_t::RETCODE_OK;
    }

    static ReturnCode_t deserialize(const std::string& json, DynamicData& out_data) {
        JVal root;
        size_t pos = 0;
        if (!parse_jval(json, pos, root)) return ReturnCode_t::RETCODE_ERROR;
        return read_object(root, out_data);
    }

private:
    struct JVal {
        enum class Kind { Null, Bool, Number, String, Array, Object } kind = Kind::Null;
        bool b = false;
        std::string num_str;
        std::string str;
        std::vector<JVal> arr;
        std::vector<std::pair<std::string, JVal>> obj; // preserves insertion order

        const JVal* find(const std::string& k) const {
            for (const auto& kv : obj) {
                if (kv.first == k) return &kv.second;
            }
            return nullptr;
        }
    };

    static void indent(std::ostringstream& oss, bool pretty, int depth) {
        if (!pretty) return;
        for (int i = 0; i < depth * 2; ++i) oss << ' ';
    }

    static std::string escape_json(const std::string& s) {
        std::string out;
        out.reserve(s.size() + 2);
        out.push_back('"');
        for (unsigned char c : s) {
            switch (c) {
                case '"':  out += "\\\""; break;
                case '\\': out += "\\\\"; break;
                case '\b': out += "\\b";  break;
                case '\f': out += "\\f";  break;
                case '\n': out += "\\n";  break;
                case '\r': out += "\\r";  break;
                case '\t': out += "\\t";  break;
                default:   out.push_back(static_cast<char>(c)); break;
            }
        }
        out.push_back('"');
        return out;
    }

    static ReturnCode_t write_value(const DynamicData::ValueVariant& val,
                                    const DynamicTypePtr& raw_type,
                                    std::ostringstream& oss,
                                    bool pretty,
                                    int depth) {
        auto t = raw_type->resolve_alias();
        switch (t->get_kind()) {
            case TK_BOOLEAN:  oss << (std::get<bool>(val) ? "true" : "false"); return ReturnCode_t::RETCODE_OK;
            case TK_BYTE:
            case TK_UINT8:    oss << static_cast<unsigned>(std::get<uint8_t>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_INT8:     oss << static_cast<int>(std::get<int8_t>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_INT16:    oss << std::get<int16_t>(val); return ReturnCode_t::RETCODE_OK;
            case TK_UINT16:   oss << std::get<uint16_t>(val); return ReturnCode_t::RETCODE_OK;
            case TK_INT32:
            case TK_ENUM:     oss << std::get<int32_t>(val); return ReturnCode_t::RETCODE_OK;
            case TK_UINT32:   oss << std::get<uint32_t>(val); return ReturnCode_t::RETCODE_OK;
            case TK_INT64:    oss << std::get<int64_t>(val); return ReturnCode_t::RETCODE_OK;
            case TK_UINT64:
            case TK_BITMASK:  oss << std::get<uint64_t>(val); return ReturnCode_t::RETCODE_OK;
            case TK_FLOAT32:  oss << std::setprecision(9) << std::get<float>(val); return ReturnCode_t::RETCODE_OK;
            case TK_FLOAT64:  oss << std::setprecision(17) << std::get<double>(val); return ReturnCode_t::RETCODE_OK;
            case TK_CHAR8:    oss << escape_json(std::string(1, std::get<char>(val))); return ReturnCode_t::RETCODE_OK;
            case TK_STRING8:  oss << escape_json(std::get<std::string>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_STRUCTURE:
            case TK_UNION:
            case TK_SEQUENCE:
            case TK_ARRAY:
            case TK_MAP: {
                const auto& nested = std::get<DynamicDataPtr>(val);
                if (!nested) { oss << "null"; return ReturnCode_t::RETCODE_OK; }
                return write_object(*nested, oss, pretty, depth);
            }
            default:
                return ReturnCode_t::RETCODE_UNSUPPORTED;
        }
    }

    static ReturnCode_t write_object(const DynamicData& data,
                                     std::ostringstream& oss,
                                     bool pretty,
                                     int depth) {
        auto type = data.type();
        if (!type) return ReturnCode_t::RETCODE_BAD_PARAMETER;

        switch (type->get_kind()) {
            case TK_STRUCTURE: {
                oss << "{";
                bool first = true;
                for (const auto& m : type->get_all_members_flattened()) {
                    const MemberId id = m->get_id();
                    if (m->descriptor().is_optional && !data.has_value(id)) continue;
                    const auto* val = data.raw_member_value(id);
                    if (!val) return ReturnCode_t::RETCODE_ERROR;

                    if (!first) oss << ",";
                    first = false;
                    if (pretty) { oss << "\n"; indent(oss, true, depth + 1); }
                    oss << escape_json(m->get_name()) << (pretty ? ": " : ":");
                    auto rc = write_value(*val, m->descriptor().type, oss, pretty, depth + 1);
                    if (rc != ReturnCode_t::RETCODE_OK) return rc;
                }
                if (pretty && !first) { oss << "\n"; indent(oss, true, depth); }
                oss << "}";
                return ReturnCode_t::RETCODE_OK;
            }
            case TK_UNION: {
                oss << "{";
                const auto* dv = data.raw_member_value(DISCRIMINATOR_MEMBER_ID);
                if (!dv) return ReturnCode_t::RETCODE_ERROR;
                if (pretty) { oss << "\n"; indent(oss, true, depth + 1); }
                oss << "\"$discriminator\"" << (pretty ? ": " : ":");
                auto rc = write_value(*dv, type->descriptor().discriminator_type, oss, pretty, depth + 1);
                if (rc != ReturnCode_t::RETCODE_OK) return rc;

                const MemberId active = data.active_union_member_id();
                if (active != MEMBER_ID_INVALID) {
                    DynamicTypeMemberPtr m;
                    if (type->get_member(m, active) == ReturnCode_t::RETCODE_OK) {
                        const auto* mv = data.raw_member_value(active);
                        if (!mv) return ReturnCode_t::RETCODE_ERROR;
                        oss << ",";
                        if (pretty) { oss << "\n"; indent(oss, true, depth + 1); }
                        oss << escape_json(m->get_name()) << (pretty ? ": " : ":");
                        rc = write_value(*mv, m->descriptor().type, oss, pretty, depth + 1);
                        if (rc != ReturnCode_t::RETCODE_OK) return rc;
                    }
                }
                if (pretty) { oss << "\n"; indent(oss, true, depth); }
                oss << "}";
                return ReturnCode_t::RETCODE_OK;
            }
            case TK_SEQUENCE:
            case TK_ARRAY: {
                oss << "[";
                auto et = type->descriptor().element_type;
                for (size_t i = 0; i < data.elements().size(); ++i) {
                    if (i > 0) oss << (pretty ? ", " : ",");
                    auto rc = write_value(data.elements()[i], et, oss, pretty, depth + 1);
                    if (rc != ReturnCode_t::RETCODE_OK) return rc;
                }
                oss << "]";
                return ReturnCode_t::RETCODE_OK;
            }
            case TK_MAP: {
                auto kt = type->descriptor().key_element_type->resolve_alias();
                auto vt = type->descriptor().element_type;
                if (kt->get_kind() == TK_STRING8) {
                    oss << "{";
                    for (size_t i = 0; i < data.map_entries().size(); ++i) {
                        if (i > 0) oss << ",";
                        if (pretty) { oss << "\n"; indent(oss, true, depth + 1); }
                        oss << escape_json(std::get<std::string>(data.map_entries()[i].key))
                            << (pretty ? ": " : ":");
                        auto rc = write_value(data.map_entries()[i].value, vt, oss, pretty, depth + 1);
                        if (rc != ReturnCode_t::RETCODE_OK) return rc;
                    }
                    if (pretty && !data.map_entries().empty()) { oss << "\n"; indent(oss, true, depth); }
                    oss << "}";
                } else {
                    oss << "[";
                    for (size_t i = 0; i < data.map_entries().size(); ++i) {
                        if (i > 0) oss << ",";
                        oss << "{\"key\":";
                        auto rc = write_value(data.map_entries()[i].key, kt, oss, false, depth + 1);
                        if (rc != ReturnCode_t::RETCODE_OK) return rc;
                        oss << ",\"value\":";
                        rc = write_value(data.map_entries()[i].value, vt, oss, false, depth + 1);
                        if (rc != ReturnCode_t::RETCODE_OK) return rc;
                        oss << "}";
                    }
                    oss << "]";
                }
                return ReturnCode_t::RETCODE_OK;
            }
            default:
                return ReturnCode_t::RETCODE_UNSUPPORTED;
        }
    }

    static void skip_ws(const std::string& s, size_t& pos) {
        while (pos < s.size() && std::isspace(static_cast<unsigned char>(s[pos]))) ++pos;
    }

    static bool parse_jstring(const std::string& s, size_t& pos, std::string& out) {
        if (pos >= s.size() || s[pos] != '"') return false;
        ++pos;
        out.clear();
        while (pos < s.size()) {
            const char c = s[pos++];
            if (c == '"') return true;
            if (c == '\\') {
                if (pos >= s.size()) return false;
                const char esc = s[pos++];
                switch (esc) {
                    case '"':  out.push_back('"');  break;
                    case '\\': out.push_back('\\'); break;
                    case '/':  out.push_back('/');  break;
                    case 'b':  out.push_back('\b'); break;
                    case 'f':  out.push_back('\f'); break;
                    case 'n':  out.push_back('\n'); break;
                    case 'r':  out.push_back('\r'); break;
                    case 't':  out.push_back('\t'); break;
                    default:   out.push_back(esc);  break;
                }
            } else {
                out.push_back(c);
            }
        }
        return false;
    }

    static bool parse_jval(const std::string& s, size_t& pos, JVal& out) {
        skip_ws(s, pos);
        if (pos >= s.size()) return false;
        const char c = s[pos];

        if (c == '"') {
            out.kind = JVal::Kind::String;
            return parse_jstring(s, pos, out.str);
        }
        if (c == '{') {
            ++pos;
            out.kind = JVal::Kind::Object;
            skip_ws(s, pos);
            if (pos < s.size() && s[pos] == '}') { ++pos; return true; }
            while (pos < s.size()) {
                skip_ws(s, pos);
                std::string key;
                if (!parse_jstring(s, pos, key)) return false;
                skip_ws(s, pos);
                if (pos >= s.size() || s[pos++] != ':') return false;
                JVal val;
                if (!parse_jval(s, pos, val)) return false;
                out.obj.emplace_back(std::move(key), std::move(val));
                skip_ws(s, pos);
                if (pos < s.size() && s[pos] == ',') { ++pos; continue; }
                if (pos < s.size() && s[pos] == '}') { ++pos; return true; }
                return false;
            }
            return false;
        }
        if (c == '[') {
            ++pos;
            out.kind = JVal::Kind::Array;
            skip_ws(s, pos);
            if (pos < s.size() && s[pos] == ']') { ++pos; return true; }
            while (pos < s.size()) {
                JVal elem;
                if (!parse_jval(s, pos, elem)) return false;
                out.arr.push_back(std::move(elem));
                skip_ws(s, pos);
                if (pos < s.size() && s[pos] == ',') { ++pos; continue; }
                if (pos < s.size() && s[pos] == ']') { ++pos; return true; }
                return false;
            }
            return false;
        }
        if (s.compare(pos, 4, "true") == 0)  { pos += 4; out.kind = JVal::Kind::Bool; out.b = true; return true; }
        if (s.compare(pos, 5, "false") == 0) { pos += 5; out.kind = JVal::Kind::Bool; out.b = false; return true; }
        if (s.compare(pos, 4, "null") == 0)  { pos += 4; out.kind = JVal::Kind::Null; return true; }

        // Number
        const size_t start = pos;
        if (s[pos] == '-') ++pos;
        while (pos < s.size() && (std::isdigit(static_cast<unsigned char>(s[pos])) ||
               s[pos] == '.' || s[pos] == 'e' || s[pos] == 'E' || s[pos] == '+' || s[pos] == '-')) {
            ++pos;
        }
        if (pos == start) return false;
        out.kind = JVal::Kind::Number;
        out.num_str = s.substr(start, pos - start);
        return true;
    }

    static ReturnCode_t read_value(const JVal& jv,
                                   const DynamicTypePtr& raw_type,
                                   DynamicData::ValueVariant& out_val) {
        auto t = raw_type->resolve_alias();
        try {
            switch (t->get_kind()) {
                case TK_BOOLEAN:  if (jv.kind != JVal::Kind::Bool) return ReturnCode_t::RETCODE_ERROR; out_val = jv.b; return ReturnCode_t::RETCODE_OK;
                case TK_BYTE:
                case TK_UINT8:    out_val = static_cast<uint8_t>(std::stoul(jv.num_str)); return ReturnCode_t::RETCODE_OK;
                case TK_INT8:     out_val = static_cast<int8_t>(std::stol(jv.num_str)); return ReturnCode_t::RETCODE_OK;
                case TK_INT16:    out_val = static_cast<int16_t>(std::stol(jv.num_str)); return ReturnCode_t::RETCODE_OK;
                case TK_UINT16:   out_val = static_cast<uint16_t>(std::stoul(jv.num_str)); return ReturnCode_t::RETCODE_OK;
                case TK_INT32:
                case TK_ENUM:     out_val = static_cast<int32_t>(std::stol(jv.num_str)); return ReturnCode_t::RETCODE_OK;
                case TK_UINT32:   out_val = static_cast<uint32_t>(std::stoul(jv.num_str)); return ReturnCode_t::RETCODE_OK;
                case TK_INT64:    out_val = static_cast<int64_t>(std::stoll(jv.num_str)); return ReturnCode_t::RETCODE_OK;
                case TK_UINT64:
                case TK_BITMASK:  out_val = static_cast<uint64_t>(std::stoull(jv.num_str)); return ReturnCode_t::RETCODE_OK;
                case TK_FLOAT32:  out_val = std::stof(jv.num_str); return ReturnCode_t::RETCODE_OK;
                case TK_FLOAT64:  out_val = std::stod(jv.num_str); return ReturnCode_t::RETCODE_OK;
                case TK_CHAR8:    out_val = jv.str.empty() ? '\0' : jv.str[0]; return ReturnCode_t::RETCODE_OK;
                case TK_STRING8:  if (jv.kind != JVal::Kind::String) return ReturnCode_t::RETCODE_ERROR; out_val = jv.str; return ReturnCode_t::RETCODE_OK;
                case TK_STRUCTURE:
                case TK_UNION:
                case TK_SEQUENCE:
                case TK_ARRAY:
                case TK_MAP: {
                    auto nested = std::make_shared<DynamicData>(t);
                    auto rc = read_object(jv, *nested);
                    if (rc != ReturnCode_t::RETCODE_OK) return rc;
                    out_val = nested;
                    return ReturnCode_t::RETCODE_OK;
                }
                default:
                    return ReturnCode_t::RETCODE_UNSUPPORTED;
            }
        } catch (...) {
            return ReturnCode_t::RETCODE_ERROR;
        }
    }

    static ReturnCode_t read_object(const JVal& jv, DynamicData& out) {
        auto type = out.type();
        if (!type) return ReturnCode_t::RETCODE_BAD_PARAMETER;

        switch (type->get_kind()) {
            case TK_STRUCTURE: {
                if (jv.kind != JVal::Kind::Object) return ReturnCode_t::RETCODE_ERROR;
                for (const auto& m : type->get_all_members_flattened()) {
                    if (m->descriptor().is_optional) out.clear_value(m->get_id());
                }
                for (const auto& [k, v] : jv.obj) {
                    DynamicTypeMemberPtr m;
                    if (type->get_member_by_name(m, k) != ReturnCode_t::RETCODE_OK) continue;
                    if (v.kind == JVal::Kind::Null && m->descriptor().is_optional) continue;
                    DynamicData::ValueVariant mv;
                    auto rc = read_value(v, m->descriptor().type, mv);
                    if (rc != ReturnCode_t::RETCODE_OK) return rc;
                    out.set_member_variant(m->get_id(), mv);
                }
                return ReturnCode_t::RETCODE_OK;
            }
            case TK_UNION: {
                if (jv.kind != JVal::Kind::Object) return ReturnCode_t::RETCODE_ERROR;
                if (const JVal* d = jv.find("$discriminator")) {
                    DynamicData::ValueVariant dv;
                    auto rc = read_value(*d, type->descriptor().discriminator_type, dv);
                    if (rc != ReturnCode_t::RETCODE_OK) return rc;
                    out.set_union_discriminator(dv);
                }
                for (const auto& [k, v] : jv.obj) {
                    if (k == "$discriminator") continue;
                    DynamicTypeMemberPtr m;
                    if (type->get_member_by_name(m, k) == ReturnCode_t::RETCODE_OK) {
                        DynamicData::ValueVariant mv;
                        auto rc = read_value(v, m->descriptor().type, mv);
                        if (rc != ReturnCode_t::RETCODE_OK) return rc;
                        out.set_member_variant(m->get_id(), mv);
                    }
                }
                return ReturnCode_t::RETCODE_OK;
            }
            case TK_SEQUENCE: {
                if (jv.kind != JVal::Kind::Array) return ReturnCode_t::RETCODE_ERROR;
                out.resize_sequence(jv.arr.size());
                auto et = type->descriptor().element_type;
                for (const auto& item : jv.arr) {
                    DynamicData::ValueVariant ev;
                    auto rc = read_value(item, et, ev);
                    if (rc != ReturnCode_t::RETCODE_OK) return rc;
                    rc = out.append_element(ev);
                    if (rc != ReturnCode_t::RETCODE_OK) return rc;
                }
                return ReturnCode_t::RETCODE_OK;
            }
            case TK_ARRAY: {
                if (jv.kind != JVal::Kind::Array) return ReturnCode_t::RETCODE_ERROR;
                auto et = type->descriptor().element_type;
                const uint32_t total = out.get_item_count();
                for (uint32_t i = 0; i < total && i < jv.arr.size(); ++i) {
                    DynamicData::ValueVariant ev;
                    auto rc = read_value(jv.arr[i], et, ev);
                    if (rc != ReturnCode_t::RETCODE_OK) return rc;
                    rc = out.set_element(i, ev);
                    if (rc != ReturnCode_t::RETCODE_OK) return rc;
                }
                return ReturnCode_t::RETCODE_OK;
            }
            case TK_MAP: {
                out.clear_map();
                auto kt = type->descriptor().key_element_type->resolve_alias();
                auto vt = type->descriptor().element_type;
                if (jv.kind == JVal::Kind::Object && kt->get_kind() == TK_STRING8) {
                    for (const auto& [k, v] : jv.obj) {
                        DynamicData::ValueVariant vv;
                        auto rc = read_value(v, vt, vv);
                        if (rc != ReturnCode_t::RETCODE_OK) return rc;
                        rc = out.put_map_entry(k, vv);
                        if (rc != ReturnCode_t::RETCODE_OK) return rc;
                    }
                    return ReturnCode_t::RETCODE_OK;
                }
                if (jv.kind == JVal::Kind::Array) {
                    for (const auto& item : jv.arr) {
                        const JVal* jk = item.find("key");
                        const JVal* jval = item.find("value");
                        if (!jk || !jval) continue;
                        DynamicData::ValueVariant kv, vv;
                        auto rc = read_value(*jk, kt, kv);
                        if (rc != ReturnCode_t::RETCODE_OK) return rc;
                        rc = read_value(*jval, vt, vv);
                        if (rc != ReturnCode_t::RETCODE_OK) return rc;
                        rc = out.put_map_entry(kv, vv);
                        if (rc != ReturnCode_t::RETCODE_OK) return rc;
                    }
                    return ReturnCode_t::RETCODE_OK;
                }
                return ReturnCode_t::RETCODE_ERROR;
            }
            default:
                return ReturnCode_t::RETCODE_UNSUPPORTED;
        }
    }
};

} // namespace smartdds::xtypes
