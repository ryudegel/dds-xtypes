#pragma once

#include "DynamicData.hpp"
#include <cctype>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

namespace smartdds::xtypes {

enum class XmlDataVariant : uint8_t {
    WELL_FORMED = 0, // Clause 7.4.4.2: No namespace declaration required
    VALID       = 1  // Clause 7.4.4.1: Includes ddstype://www.omg.org/<module_path> namespace
};

// -----------------------------------------------------------------------------
// Clause 7.4.4: XML Data Representation Serializer / Deserializer
// - Supports both Valid XML and Well-formed XML
// - Supports RTPS XML Encapsulation {0x00, 0x04, 0x00, 0x00} + UTF-8 XML payload
// -----------------------------------------------------------------------------
class XmlDataSerializer {
public:
    static ReturnCode_t serialize(const DynamicData& data,
                                  std::string& out_xml,
                                  XmlDataVariant variant = XmlDataVariant::VALID) {
        auto type = data.type();
        if (!type || (type->get_kind() != TK_STRUCTURE && type->get_kind() != TK_UNION)) {
            return ReturnCode_t::RETCODE_BAD_PARAMETER;
        }

        const std::string full_name = type->get_name();
        const std::string local_name = extract_local_name(full_name);
        const std::string module_path = extract_module_path(full_name);

        std::ostringstream oss;
        oss << "<" << local_name;
        if (variant == XmlDataVariant::VALID) {
            oss << " xmlns=\"ddstype://www.omg.org/" << module_path << "\"";
        }
        oss << ">";

        auto rc = write_object_body(data, oss);
        if (rc != ReturnCode_t::RETCODE_OK) return rc;

        oss << "</" << local_name << ">";
        out_xml = oss.str();
        return ReturnCode_t::RETCODE_OK;
    }

    static ReturnCode_t deserialize(const std::string& xml, DynamicData& out_data) {
        auto type = out_data.type();
        if (!type || (type->get_kind() != TK_STRUCTURE && type->get_kind() != TK_UNION)) {
            return ReturnCode_t::RETCODE_BAD_PARAMETER;
        }

        XmlNode root;
        size_t pos = 0;
        if (!parse_nodes(xml, pos, root) || root.children.empty()) {
            return ReturnCode_t::RETCODE_ERROR;
        }

        return read_object_body(root.children[0], out_data);
    }

    // RTPS Encapsulation {0x00, 0x04, 0x00, 0x00} + UTF-8 XML (Table 60)
    static ReturnCode_t serialize_wire(const DynamicData& data,
                                       std::vector<uint8_t>& out_wire,
                                       XmlDataVariant variant = XmlDataVariant::VALID) {
        std::string xml;
        auto rc = serialize(data, xml, variant);
        if (rc != ReturnCode_t::RETCODE_OK) return rc;

        out_wire.clear();
        out_wire.reserve(4 + xml.size());
        out_wire.push_back(EncapsulationId::XML[0]);
        out_wire.push_back(EncapsulationId::XML[1]);
        out_wire.push_back(0x00);
        out_wire.push_back(0x00);
        out_wire.insert(out_wire.end(), xml.begin(), xml.end());
        return ReturnCode_t::RETCODE_OK;
    }

    static ReturnCode_t deserialize_wire(const std::vector<uint8_t>& wire, DynamicData& out_data) {
        if (wire.size() < 4) return ReturnCode_t::RETCODE_ERROR;
        if (wire[0] != EncapsulationId::XML[0] || wire[1] != EncapsulationId::XML[1]) {
            return ReturnCode_t::RETCODE_UNSUPPORTED;
        }
        std::string xml(reinterpret_cast<const char*>(wire.data() + 4), wire.size() - 4);
        return deserialize(xml, out_data);
    }

private:
    struct XmlNode {
        std::string tag;
        std::string text;
        std::vector<XmlNode> children;
    };

    static std::string extract_local_name(const std::string& qname) {
        const size_t sep = qname.rfind("::");
        return sep == std::string::npos ? qname : qname.substr(sep + 2);
    }

    static std::string extract_module_path(const std::string& qname) {
        const size_t sep = qname.rfind("::");
        if (sep == std::string::npos) return "";
        std::string mods = qname.substr(0, sep);
        std::string path;
        for (size_t i = 0; i < mods.size(); ++i) {
            if (i + 1 < mods.size() && mods[i] == ':' && mods[i + 1] == ':') {
                path.push_back('/');
                ++i;
            } else {
                path.push_back(mods[i]);
            }
        }
        return path;
    }

    static std::string strip_ns(const std::string& name) {
        const size_t colon = name.rfind(':');
        return colon == std::string::npos ? name : name.substr(colon + 1);
    }

    static std::string escape_xml(const std::string& s) {
        std::string out;
        out.reserve(s.size());
        for (char c : s) {
            switch (c) {
                case '&':  out += "&amp;";  break;
                case '<':  out += "&lt;";   break;
                case '>':  out += "&gt;";   break;
                case '"':  out += "&quot;"; break;
                case '\'': out += "&apos;"; break;
                default:   out.push_back(c); break;
            }
        }
        return out;
    }

    static std::string unescape_xml(const std::string& s) {
        std::string out;
        out.reserve(s.size());
        for (size_t i = 0; i < s.size(); ++i) {
            if (s[i] == '&') {
                if (s.compare(i, 5, "&amp;") == 0)       { out.push_back('&');  i += 4; }
                else if (s.compare(i, 4, "&lt;") == 0)   { out.push_back('<');  i += 3; }
                else if (s.compare(i, 4, "&gt;") == 0)   { out.push_back('>');  i += 3; }
                else if (s.compare(i, 6, "&quot;") == 0) { out.push_back('"');  i += 5; }
                else if (s.compare(i, 6, "&apos;") == 0) { out.push_back('\''); i += 5; }
                else out.push_back('&');
            } else {
                out.push_back(s[i]);
            }
        }
        return out;
    }

    static std::string trim(const std::string& s) {
        size_t a = 0;
        while (a < s.size() && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
        size_t b = s.size();
        while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
        return s.substr(a, b - a);
    }

    static bool parse_nodes(const std::string& xml, size_t& pos, XmlNode& parent) {
        while (pos < xml.size()) {
            const size_t lt = xml.find('<', pos);
            if (lt == std::string::npos) {
                parent.text += unescape_xml(xml.substr(pos));
                pos = xml.size();
                break;
            }
            if (lt > pos) {
                parent.text += unescape_xml(xml.substr(pos, lt - pos));
            }
            pos = lt;

            if (xml.compare(pos, 4, "<!--") == 0) {
                const size_t end = xml.find("-->", pos + 4);
                if (end == std::string::npos) return false;
                pos = end + 3;
                continue;
            }
            if (xml.compare(pos, 2, "<?") == 0) {
                const size_t end = xml.find("?>", pos + 2);
                if (end == std::string::npos) return false;
                pos = end + 2;
                continue;
            }
            if (xml.compare(pos, 2, "</") == 0) {
                const size_t gt = xml.find('>', pos + 2);
                if (gt == std::string::npos) return false;
                pos = gt + 1;
                return true;
            }

            ++pos; // skip '<'
            const size_t name_start = pos;
            while (pos < xml.size() && !std::isspace(static_cast<unsigned char>(xml[pos])) &&
                   xml[pos] != '>' && xml[pos] != '/') {
                ++pos;
            }
            XmlNode node;
            node.tag = strip_ns(xml.substr(name_start, pos - name_start));

            // Skip attributes until '>' or '/>'
            bool self_closing = false;
            bool in_quote = false;
            char qch = 0;
            while (pos < xml.size()) {
                const char c = xml[pos];
                if (in_quote) {
                    if (c == qch) in_quote = false;
                    ++pos;
                } else if (c == '"' || c == '\'') {
                    in_quote = true;
                    qch = c;
                    ++pos;
                } else if (c == '/' && pos + 1 < xml.size() && xml[pos + 1] == '>') {
                    self_closing = true;
                    pos += 2;
                    break;
                } else if (c == '>') {
                    ++pos;
                    break;
                } else {
                    ++pos;
                }
            }

            if (!self_closing) {
                if (!parse_nodes(xml, pos, node)) return false;
            }
            parent.children.push_back(std::move(node));
        }
        return true;
    }

    static ReturnCode_t write_value(const DynamicData::ValueVariant& val,
                                    const DynamicTypePtr& raw_type,
                                    std::ostringstream& oss) {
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
            case TK_CHAR8:    oss << escape_xml(std::string(1, std::get<char>(val))); return ReturnCode_t::RETCODE_OK;
            case TK_STRING8:  oss << escape_xml(std::get<std::string>(val)); return ReturnCode_t::RETCODE_OK;
            case TK_STRUCTURE:
            case TK_UNION:
            case TK_SEQUENCE:
            case TK_ARRAY:
            case TK_MAP: {
                const auto& nested = std::get<DynamicDataPtr>(val);
                if (!nested) return ReturnCode_t::RETCODE_ERROR;
                return write_object_body(*nested, oss);
            }
            default:
                return ReturnCode_t::RETCODE_UNSUPPORTED;
        }
    }

    static ReturnCode_t write_object_body(const DynamicData& data, std::ostringstream& oss) {
        auto type = data.type();
        if (!type) return ReturnCode_t::RETCODE_BAD_PARAMETER;

        switch (type->get_kind()) {
            case TK_STRUCTURE: {
                for (const auto& m : type->get_all_members_flattened()) {
                    const MemberId id = m->get_id();
                    if (m->descriptor().is_optional && !data.has_value(id)) continue;
                    const auto* val = data.raw_member_value(id);
                    if (!val) return ReturnCode_t::RETCODE_ERROR;
                    oss << "<" << m->get_name() << ">";
                    auto rc = write_value(*val, m->descriptor().type, oss);
                    if (rc != ReturnCode_t::RETCODE_OK) return rc;
                    oss << "</" << m->get_name() << ">";
                }
                return ReturnCode_t::RETCODE_OK;
            }
            case TK_UNION: {
                const auto* dv = data.raw_member_value(DISCRIMINATOR_MEMBER_ID);
                if (!dv) return ReturnCode_t::RETCODE_ERROR;
                oss << "<discriminator>";
                auto rc = write_value(*dv, type->descriptor().discriminator_type, oss);
                if (rc != ReturnCode_t::RETCODE_OK) return rc;
                oss << "</discriminator>";

                const MemberId active = data.active_union_member_id();
                if (active != MEMBER_ID_INVALID) {
                    DynamicTypeMemberPtr m;
                    if (type->get_member(m, active) == ReturnCode_t::RETCODE_OK) {
                        const auto* mv = data.raw_member_value(active);
                        if (!mv) return ReturnCode_t::RETCODE_ERROR;
                        oss << "<" << m->get_name() << ">";
                        rc = write_value(*mv, m->descriptor().type, oss);
                        if (rc != ReturnCode_t::RETCODE_OK) return rc;
                        oss << "</" << m->get_name() << ">";
                    }
                }
                return ReturnCode_t::RETCODE_OK;
            }
            case TK_SEQUENCE:
            case TK_ARRAY: {
                auto elem_t = type->descriptor().element_type;
                for (const auto& elem : data.elements()) {
                    oss << "<item>";
                    auto rc = write_value(elem, elem_t, oss);
                    if (rc != ReturnCode_t::RETCODE_OK) return rc;
                    oss << "</item>";
                }
                return ReturnCode_t::RETCODE_OK;
            }
            case TK_MAP: {
                auto kt = type->descriptor().key_element_type;
                auto vt = type->descriptor().element_type;
                for (const auto& entry : data.map_entries()) {
                    oss << "<entry><key>";
                    auto rc = write_value(entry.key, kt, oss);
                    if (rc != ReturnCode_t::RETCODE_OK) return rc;
                    oss << "</key><value>";
                    rc = write_value(entry.value, vt, oss);
                    if (rc != ReturnCode_t::RETCODE_OK) return rc;
                    oss << "</value></entry>";
                }
                return ReturnCode_t::RETCODE_OK;
            }
            default:
                return ReturnCode_t::RETCODE_UNSUPPORTED;
        }
    }

    static ReturnCode_t read_value(const XmlNode& node,
                                   const DynamicTypePtr& raw_type,
                                   DynamicData::ValueVariant& out_val) {
        auto t = raw_type->resolve_alias();
        const std::string trimmed = trim(node.text);
        try {
            switch (t->get_kind()) {
                case TK_BOOLEAN:  out_val = (trimmed == "true" || trimmed == "1"); return ReturnCode_t::RETCODE_OK;
                case TK_BYTE:
                case TK_UINT8:    out_val = static_cast<uint8_t>(std::stoul(trimmed)); return ReturnCode_t::RETCODE_OK;
                case TK_INT8:     out_val = static_cast<int8_t>(std::stol(trimmed)); return ReturnCode_t::RETCODE_OK;
                case TK_INT16:    out_val = static_cast<int16_t>(std::stol(trimmed)); return ReturnCode_t::RETCODE_OK;
                case TK_UINT16:   out_val = static_cast<uint16_t>(std::stoul(trimmed)); return ReturnCode_t::RETCODE_OK;
                case TK_INT32:
                case TK_ENUM:     out_val = static_cast<int32_t>(std::stol(trimmed)); return ReturnCode_t::RETCODE_OK;
                case TK_UINT32:   out_val = static_cast<uint32_t>(std::stoul(trimmed)); return ReturnCode_t::RETCODE_OK;
                case TK_INT64:    out_val = static_cast<int64_t>(std::stoll(trimmed)); return ReturnCode_t::RETCODE_OK;
                case TK_UINT64:
                case TK_BITMASK:  out_val = static_cast<uint64_t>(std::stoull(trimmed)); return ReturnCode_t::RETCODE_OK;
                case TK_FLOAT32:  out_val = std::stof(trimmed); return ReturnCode_t::RETCODE_OK;
                case TK_FLOAT64:  out_val = std::stod(trimmed); return ReturnCode_t::RETCODE_OK;
                case TK_CHAR8:    out_val = node.text.empty() ? '\0' : node.text[0]; return ReturnCode_t::RETCODE_OK;
                case TK_STRING8:  out_val = node.text; return ReturnCode_t::RETCODE_OK;
                case TK_STRUCTURE:
                case TK_UNION:
                case TK_SEQUENCE:
                case TK_ARRAY:
                case TK_MAP: {
                    auto nested = std::make_shared<DynamicData>(t);
                    auto rc = read_object_body(node, *nested);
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

    static ReturnCode_t read_object_body(const XmlNode& node, DynamicData& out) {
        auto type = out.type();
        if (!type) return ReturnCode_t::RETCODE_BAD_PARAMETER;

        switch (type->get_kind()) {
            case TK_STRUCTURE: {
                // Reset optional members to absent before populating
                for (const auto& m : type->get_all_members_flattened()) {
                    if (m->descriptor().is_optional) out.clear_value(m->get_id());
                }
                for (const auto& ch : node.children) {
                    DynamicTypeMemberPtr m;
                    if (type->get_member_by_name(m, ch.tag) != ReturnCode_t::RETCODE_OK) {
                        continue; // Ignore unknown fields (schema evolution)
                    }
                    DynamicData::ValueVariant val;
                    auto rc = read_value(ch, m->descriptor().type, val);
                    if (rc != ReturnCode_t::RETCODE_OK) return rc;
                    out.set_member_variant(m->get_id(), val);
                }
                return ReturnCode_t::RETCODE_OK;
            }
            case TK_UNION: {
                for (const auto& ch : node.children) {
                    if (ch.tag == "discriminator") {
                        DynamicData::ValueVariant dv;
                        auto rc = read_value(ch, type->descriptor().discriminator_type, dv);
                        if (rc != ReturnCode_t::RETCODE_OK) return rc;
                        out.set_union_discriminator(dv);
                    } else {
                        DynamicTypeMemberPtr m;
                        if (type->get_member_by_name(m, ch.tag) == ReturnCode_t::RETCODE_OK) {
                            DynamicData::ValueVariant mv;
                            auto rc = read_value(ch, m->descriptor().type, mv);
                            if (rc != ReturnCode_t::RETCODE_OK) return rc;
                            out.set_member_variant(m->get_id(), mv);
                        }
                    }
                }
                return ReturnCode_t::RETCODE_OK;
            }
            case TK_SEQUENCE: {
                out.resize_sequence(node.children.size());
                auto elem_t = type->descriptor().element_type;
                for (const auto& ch : node.children) {
                    DynamicData::ValueVariant ev;
                    auto rc = read_value(ch, elem_t, ev);
                    if (rc != ReturnCode_t::RETCODE_OK) return rc;
                    rc = out.append_element(ev);
                    if (rc != ReturnCode_t::RETCODE_OK) return rc;
                }
                return ReturnCode_t::RETCODE_OK;
            }
            case TK_ARRAY: {
                auto elem_t = type->descriptor().element_type;
                const uint32_t total = out.get_item_count();
                for (uint32_t i = 0; i < total && i < node.children.size(); ++i) {
                    DynamicData::ValueVariant ev;
                    auto rc = read_value(node.children[i], elem_t, ev);
                    if (rc != ReturnCode_t::RETCODE_OK) return rc;
                    rc = out.set_element(i, ev);
                    if (rc != ReturnCode_t::RETCODE_OK) return rc;
                }
                return ReturnCode_t::RETCODE_OK;
            }
            case TK_MAP: {
                out.clear_map();
                auto kt = type->descriptor().key_element_type;
                auto vt = type->descriptor().element_type;
                for (const auto& entry_node : node.children) {
                    const XmlNode* k_node = nullptr;
                    const XmlNode* v_node = nullptr;
                    for (const auto& sub : entry_node.children) {
                        if (sub.tag == "key") k_node = &sub;
                        else if (sub.tag == "value") v_node = &sub;
                    }
                    if (!k_node || !v_node) continue;
                    DynamicData::ValueVariant kv, vv;
                    auto rc = read_value(*k_node, kt, kv);
                    if (rc != ReturnCode_t::RETCODE_OK) return rc;
                    rc = read_value(*v_node, vt, vv);
                    if (rc != ReturnCode_t::RETCODE_OK) return rc;
                    rc = out.put_map_entry(kv, vv);
                    if (rc != ReturnCode_t::RETCODE_OK) return rc;
                }
                return ReturnCode_t::RETCODE_OK;
            }
            default:
                return ReturnCode_t::RETCODE_UNSUPPORTED;
        }
    }
};

} // namespace smartdds::xtypes
