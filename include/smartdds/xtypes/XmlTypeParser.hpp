#pragma once

#include "DynamicType.hpp"
#include "Md5Hash.hpp"
#include <cctype>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace smartdds::xtypes {

// -----------------------------------------------------------------------------
// Clause 7.3.2 & Annex A: Zero-Dependency XML Type Representation Parser
// -----------------------------------------------------------------------------
class XmlTypeParser {
public:
    struct ParseResult {
        bool ok = false;
        std::string error;
        std::unordered_map<std::string, DynamicTypePtr> types; // fully-qualified name -> DynamicType

        DynamicTypePtr find(const std::string& type_name) const {
            auto it = types.find(type_name);
            if (it != types.end()) return it->second;
            return nullptr;
        }
    };

    static ParseResult parse(const std::string& xml_doc,
                             const IncludePathSeq& include_paths = {}) {
        ParseResult res;
        Node root;
        size_t pos = 0;
        if (!parse_nodes(xml_doc, pos, root, res.error)) {
            res.ok = false;
            return res;
        }

        Context ctx;
        ctx.include_paths = include_paths;
        for (const auto& child : root.children) {
            if (!process_node(child, "", ctx, res.error)) {
                res.ok = false;
                return res;
            }
        }

        res.types = std::move(ctx.types);
        res.ok = true;
        return res;
    }

private:
    struct Node {
        std::string tag; // namespace prefix stripped (e.g., "dds:struct" -> "struct")
        std::map<std::string, std::string> attrs;
        std::string text;
        std::vector<Node> children;

        bool has_attr(const std::string& k) const { return attrs.find(k) != attrs.end(); }
        std::string attr(const std::string& k, const std::string& def = "") const {
            auto it = attrs.find(k);
            return it == attrs.end() ? def : it->second;
        }
    };

    struct Context {
        IncludePathSeq include_paths;
        std::unordered_map<std::string, DynamicTypePtr> types;
        std::unordered_map<std::string, int64_t> constants;
    };

    static std::string strip_ns(const std::string& name) {
        const size_t colon = name.rfind(':');
        return (colon == std::string::npos) ? name : name.substr(colon + 1);
    }

    static std::string trim(const std::string& s) {
        size_t a = 0;
        while (a < s.size() && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
        size_t b = s.size();
        while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
        return s.substr(a, b - a);
    }

    static bool parse_bool(const std::string& s, bool def = false) {
        if (s == "true" || s == "TRUE" || s == "1") return true;
        if (s == "false" || s == "FALSE" || s == "0") return false;
        return def;
    }

    static int64_t eval_int_expr(const std::string& expr, const Context& ctx) {
        std::string t = trim(expr);
        if (t.empty()) return 0;
        if (t == "-1") return 0; // XML unbounded sentinel "-1" -> BOUND_UNLIMITED (0)
        auto it = ctx.constants.find(t);
        if (it != ctx.constants.end()) return it->second;

        // Simple binary + or * support (e.g., "6 * 3", "2 + 3")
        const size_t plus_pos = t.find('+');
        if (plus_pos != std::string::npos) {
            return eval_int_expr(t.substr(0, plus_pos), ctx) +
                   eval_int_expr(t.substr(plus_pos + 1), ctx);
        }
        const size_t mul_pos = t.find('*');
        if (mul_pos != std::string::npos) {
            return eval_int_expr(t.substr(0, mul_pos), ctx) *
                   eval_int_expr(t.substr(mul_pos + 1), ctx);
        }
        try {
            return std::stoll(t, nullptr, 0);
        } catch (...) {
            return 0;
        }
    }

    static void skip_ws(const std::string& s, size_t& pos) {
        while (pos < s.size() && std::isspace(static_cast<unsigned char>(s[pos]))) ++pos;
    }

    static bool parse_nodes(const std::string& xml, size_t& pos, Node& parent, std::string& err) {
        while (pos < xml.size()) {
            skip_ws(xml, pos);
            if (pos >= xml.size()) break;

            if (xml[pos] != '<') {
                const size_t next = xml.find('<', pos);
                parent.text += trim(xml.substr(pos, next == std::string::npos ? xml.size() - pos : next - pos));
                if (next == std::string::npos) break;
                pos = next;
                continue;
            }

            // Comment <!-- ... -->
            if (xml.compare(pos, 4, "<!--") == 0) {
                const size_t end = xml.find("-->", pos + 4);
                if (end == std::string::npos) { err = "Unterminated XML comment"; return false; }
                pos = end + 3;
                continue;
            }
            // Processing instruction <? ... ?>
            if (xml.compare(pos, 2, "<?") == 0) {
                const size_t end = xml.find("?>", pos + 2);
                if (end == std::string::npos) { err = "Unterminated XML PI"; return false; }
                pos = end + 2;
                continue;
            }
            // Closing tag </...>
            if (xml.compare(pos, 2, "</") == 0) {
                const size_t end = xml.find('>', pos + 2);
                if (end == std::string::npos) { err = "Unterminated closing tag"; return false; }
                pos = end + 1;
                return true;
            }

            // Opening tag <tag attr="val" ...>
            ++pos;
            const size_t name_start = pos;
            while (pos < xml.size() && !std::isspace(static_cast<unsigned char>(xml[pos])) &&
                   xml[pos] != '>' && xml[pos] != '/') {
                ++pos;
            }
            Node node;
            node.tag = strip_ns(xml.substr(name_start, pos - name_start));

            bool self_closing = false;
            while (pos < xml.size()) {
                skip_ws(xml, pos);
                if (pos >= xml.size()) { err = "Unexpected EOF in tag"; return false; }
                if (xml[pos] == '>') { ++pos; break; }
                if (xml.compare(pos, 2, "/>") == 0) { self_closing = true; pos += 2; break; }

                const size_t a_start = pos;
                while (pos < xml.size() && xml[pos] != '=' &&
                       !std::isspace(static_cast<unsigned char>(xml[pos]))) {
                    ++pos;
                }
                const std::string attr_name = strip_ns(xml.substr(a_start, pos - a_start));
                skip_ws(xml, pos);
                if (pos >= xml.size() || xml[pos] != '=') { err = "Expected '=' in attribute"; return false; }
                ++pos;
                skip_ws(xml, pos);
                if (pos >= xml.size() || (xml[pos] != '"' && xml[pos] != '\'')) {
                    err = "Expected quote in attribute";
                    return false;
                }
                const char quote = xml[pos++];
                const size_t v_start = pos;
                while (pos < xml.size() && xml[pos] != quote) ++pos;
                if (pos >= xml.size()) { err = "Unterminated attribute value"; return false; }
                node.attrs[attr_name] = xml.substr(v_start, pos - v_start);
                ++pos;
            }

            if (!self_closing) {
                if (!parse_nodes(xml, pos, node, err)) return false;
            }
            parent.children.push_back(std::move(node));
        }
        return true;
    }

    static std::string qualify(const std::string& scope, const std::string& name) {
        if (name.find("::") != std::string::npos || scope.empty()) return name;
        return scope + "::" + name;
    }

    static ExtensibilityKind parse_extensibility(const std::string& s) {
        if (s == "final" || s == "FINAL") return ExtensibilityKind::FINAL;
        if (s == "mutable" || s == "MUTABLE") return ExtensibilityKind::MUTABLE;
        return ExtensibilityKind::APPENDABLE;
    }

    static TryConstructKind parse_try_construct(const std::string& s) {
        if (s == "use_default" || s == "USE_DEFAULT") return TryConstructKind::USE_DEFAULT;
        if (s == "trim" || s == "TRIM") return TryConstructKind::TRIM;
        return TryConstructKind::DISCARD;
    }

    static DynamicTypePtr resolve_basic_or_named(const std::string& type_attr,
                                                 const std::string& non_basic_name,
                                                 uint32_t str_bound,
                                                 const std::string& scope,
                                                 const Context& ctx) {
        auto& f = DynamicTypeBuilderFactory::get_instance();
        if (type_attr == "boolean" || type_attr == "bool")  return f.get_primitive_type(TK_BOOLEAN);
        if (type_attr == "byte" || type_attr == "octet")    return f.get_primitive_type(TK_BYTE);
        if (type_attr == "int8")                            return f.get_primitive_type(TK_INT8);
        if (type_attr == "uint8")                           return f.get_primitive_type(TK_UINT8);
        if (type_attr == "int16" || type_attr == "short")   return f.get_primitive_type(TK_INT16);
        if (type_attr == "uint16" || type_attr == "unsignedShort") return f.get_primitive_type(TK_UINT16);
        if (type_attr == "int32" || type_attr == "long")    return f.get_primitive_type(TK_INT32);
        if (type_attr == "uint32" || type_attr == "unsignedLong")  return f.get_primitive_type(TK_UINT32);
        if (type_attr == "int64" || type_attr == "longLong")return f.get_primitive_type(TK_INT64);
        if (type_attr == "uint64" || type_attr == "unsignedLongLong") return f.get_primitive_type(TK_UINT64);
        if (type_attr == "float32" || type_attr == "float") return f.get_primitive_type(TK_FLOAT32);
        if (type_attr == "float64" || type_attr == "double")return f.get_primitive_type(TK_FLOAT64);
        if (type_attr == "float128" || type_attr == "longDouble") return f.get_primitive_type(TK_FLOAT128);
        if (type_attr == "char8" || type_attr == "char")    return f.get_primitive_type(TK_CHAR8);
        if (type_attr == "char16" || type_attr == "wchar")  return f.get_primitive_type(TK_CHAR16);
        if (type_attr == "string")  return f.create_string_type(str_bound)->build();
        if (type_attr == "wstring") return f.create_wstring_type(str_bound)->build();

        const std::string lookup = (type_attr == "nonBasic") ? non_basic_name : type_attr;
        if (lookup.empty()) return nullptr;

        // Try current scope first, then progressively outer scopes, then global
        std::string cur = scope;
        while (!cur.empty()) {
            auto it = ctx.types.find(cur + "::" + lookup);
            if (it != ctx.types.end()) return it->second;
            const size_t sep = cur.rfind("::");
            cur = (sep == std::string::npos) ? "" : cur.substr(0, sep);
        }
        auto it = ctx.types.find(lookup);
        return (it != ctx.types.end()) ? it->second : nullptr;
    }

    // Clause 7.3.2.4.4: sequence (tightest) -> array -> map (loosest)
    static DynamicTypePtr resolve_member_type(const Node& node,
                                              const std::string& scope,
                                              const Context& ctx) {
        auto& f = DynamicTypeBuilderFactory::get_instance();
        uint32_t str_bound = BOUND_UNLIMITED;
        if (node.has_attr("stringMaxLength")) {
            const int64_t v = eval_int_expr(node.attr("stringMaxLength"), ctx);
            str_bound = v > 0 ? static_cast<uint32_t>(v) : BOUND_UNLIMITED;
        }

        DynamicTypePtr t = resolve_basic_or_named(
            node.attr("type"), node.attr("nonBasicTypeName"), str_bound, scope, ctx);
        if (!t) return nullptr;

        if (node.has_attr("sequenceMaxLength")) {
            const int64_t v = eval_int_expr(node.attr("sequenceMaxLength"), ctx);
            const uint32_t b = v > 0 ? static_cast<uint32_t>(v) : BOUND_UNLIMITED;
            t = f.create_sequence_type(t, b)->build();
        }
        if (node.has_attr("arrayDimensions")) {
            BoundSeq dims;
            std::stringstream ss(node.attr("arrayDimensions"));
            std::string item;
            while (std::getline(ss, item, ',')) {
                const int64_t d = eval_int_expr(item, ctx);
                if (d > 0) dims.push_back(static_cast<uint32_t>(d));
            }
            if (!dims.empty()) {
                t = f.create_array_type(t, dims)->build();
            }
        }
        if (node.has_attr("mapKeyType")) {
            uint32_t k_str_b = BOUND_UNLIMITED;
            if (node.has_attr("mapKeyStringMaxLength")) {
                const int64_t v = eval_int_expr(node.attr("mapKeyStringMaxLength"), ctx);
                k_str_b = v > 0 ? static_cast<uint32_t>(v) : BOUND_UNLIMITED;
            }
            auto key_t = resolve_basic_or_named(
                node.attr("mapKeyType"), node.attr("mapKeyNonBasicTypeName"), k_str_b, scope, ctx);
            if (!key_t) return nullptr;
            uint32_t mb = BOUND_UNLIMITED;
            if (node.has_attr("mapMaxLength")) {
                const int64_t v = eval_int_expr(node.attr("mapMaxLength"), ctx);
                mb = v > 0 ? static_cast<uint32_t>(v) : BOUND_UNLIMITED;
            }
            t = f.create_map_type(key_t, t, mb)->build();
        }
        return t;
    }

    static bool process_include(const std::string& file, const std::string& scope,
                                Context& ctx, std::string& err) {
        std::vector<std::string> candidates = {file};
        for (const auto& dir : ctx.include_paths) {
            candidates.push_back(dir + "/" + file);
        }
        for (const auto& path : candidates) {
            std::ifstream ifs(path);
            if (ifs.good()) {
                std::ostringstream oss;
                oss << ifs.rdbuf();
                Node inc_root;
                size_t p = 0;
                if (!parse_nodes(oss.str(), p, inc_root, err)) return false;
                for (const auto& ch : inc_root.children) {
                    if (!process_node(ch, scope, ctx, err)) return false;
                }
                return true;
            }
        }
        err = "XML include file not found: " + file;
        return false;
    }

    static bool process_node(const Node& node, const std::string& scope,
                             Context& ctx, std::string& err) {
        auto& f = DynamicTypeBuilderFactory::get_instance();

        if (node.tag == "dds" || node.tag == "types") {
            for (const auto& ch : node.children) {
                if (!process_node(ch, scope, ctx, err)) return false;
            }
            return true;
        }
        if (node.tag == "include") {
            return process_include(node.attr("file"), scope, ctx, err);
        }
        if (node.tag == "forward_dcl") {
            return true;
        }
        if (node.tag == "const") {
            const std::string qname = qualify(scope, node.attr("name"));
            const int64_t val = eval_int_expr(node.attr("value"), ctx);
            ctx.constants[node.attr("name")] = val;
            ctx.constants[qname] = val;
            return true;
        }
        if (node.tag == "module") {
            const std::string next_scope = qualify(scope, node.attr("name"));
            for (const auto& ch : node.children) {
                if (!process_node(ch, next_scope, ctx, err)) return false;
            }
            return true;
        }
        if (node.tag == "typedef") {
            auto base_t = resolve_member_type(node, scope, ctx);
            if (!base_t) { err = "Unresolved typedef base type: " + node.attr("name"); return false; }
            TypeDescriptor td;
            td.kind = TK_ALIAS;
            td.name = qualify(scope, node.attr("name"));
            td.base_type = base_t;
            auto b = f.create_type(td);
            if (!b) { err = "Failed to create typedef: " + td.name; return false; }
            ctx.types[td.name] = b->build();
            return true;
        }
        if (node.tag == "enum") {
            TypeDescriptor td;
            td.kind = TK_ENUM;
            td.name = qualify(scope, node.attr("name"));
            td.extensibility_kind = parse_extensibility(node.attr("extensibility", "appendable"));
            if (node.has_attr("bitBound")) {
                td.bound = {static_cast<uint32_t>(eval_int_expr(node.attr("bitBound"), ctx))};
            }
            auto b = f.create_type(td);
            if (!b) { err = "Invalid enum descriptor: " + td.name; return false; }
            auto i32_t = f.get_primitive_type(TK_INT32);
            int32_t next_val = 0;
            for (const auto& ch : node.children) {
                if (ch.tag != "enumerator") continue;
                MemberDescriptor md;
                md.name = ch.attr("name");
                md.type = i32_t;
                if (ch.has_attr("value")) {
                    next_val = static_cast<int32_t>(eval_int_expr(ch.attr("value"), ctx));
                }
                md.id = static_cast<MemberId>(next_val++);
                if (b->add_member(md) != ReturnCode_t::RETCODE_OK) {
                    err = "Failed to add enumerator: " + md.name;
                    return false;
                }
            }
            ctx.types[td.name] = b->build();
            return true;
        }
        if (node.tag == "bitmask") {
            TypeDescriptor td;
            td.kind = TK_BITMASK;
            td.name = qualify(scope, node.attr("name"));
            td.extensibility_kind = parse_extensibility(node.attr("extensibility", "appendable"));
            uint32_t bit_bound = 32;
            if (node.has_attr("bitBound")) {
                bit_bound = static_cast<uint32_t>(eval_int_expr(node.attr("bitBound"), ctx));
            }
            td.bound = {bit_bound};
            auto b = f.create_type(td);
            if (!b) { err = "Invalid bitmask descriptor: " + td.name; return false; }
            auto bool_t = f.get_primitive_type(TK_BOOLEAN);
            uint32_t next_pos = 0;
            for (const auto& ch : node.children) {
                if (ch.tag != "flag") continue;
                MemberDescriptor md;
                md.name = ch.attr("name");
                md.type = bool_t;
                if (ch.has_attr("position")) {
                    next_pos = static_cast<uint32_t>(eval_int_expr(ch.attr("position"), ctx));
                }
                md.id = next_pos++;
                if (b->add_member(md) != ReturnCode_t::RETCODE_OK) {
                    err = "Failed to add bitmask flag: " + md.name;
                    return false;
                }
            }
            ctx.types[td.name] = b->build();
            return true;
        }
        if (node.tag == "struct") {
            TypeDescriptor td;
            td.kind = TK_STRUCTURE;
            td.name = qualify(scope, node.attr("name"));
            td.extensibility_kind = parse_extensibility(node.attr("extensibility", "appendable"));
            td.is_nested = parse_bool(node.attr("nested", "false"));
            const bool autoid_hash = (node.attr("autoid") == "hash");

            if (node.has_attr("baseType")) {
                td.base_type = resolve_basic_or_named("nonBasic", node.attr("baseType"), 0, scope, ctx);
                if (!td.base_type) {
                    err = "Unresolved struct baseType: " + node.attr("baseType");
                    return false;
                }
            }

            auto b = f.create_type(td);
            if (!b) { err = "Invalid struct descriptor: " + td.name; return false; }

            for (const auto& ch : node.children) {
                if (ch.tag != "member") continue;
                auto mt = resolve_member_type(ch, scope, ctx);
                if (!mt) { err = "Unresolved member type for: " + ch.attr("name"); return false; }

                MemberDescriptor md;
                md.name = ch.attr("name");
                md.type = mt;
                if (ch.has_attr("id")) {
                    md.id = static_cast<MemberId>(eval_int_expr(ch.attr("id"), ctx));
                } else if (autoid_hash) {
                    md.id = Md5Hasher::compute_hash_member_id(md.name);
                }
                md.is_key = parse_bool(ch.attr("key", "false"));
                md.is_optional = parse_bool(ch.attr("optional", "false"));
                md.is_must_understand = parse_bool(ch.attr("mustUnderstand", "false"));
                md.is_shared = parse_bool(ch.attr("external", "false"));
                if (ch.has_attr("tryConstruct")) {
                    md.try_construct_kind = parse_try_construct(ch.attr("tryConstruct"));
                }
                if (b->add_member(md) != ReturnCode_t::RETCODE_OK) {
                    err = "Failed to add struct member: " + md.name;
                    return false;
                }
            }
            ctx.types[td.name] = b->build();
            return true;
        }
        if (node.tag == "union") {
            TypeDescriptor td;
            td.kind = TK_UNION;
            td.name = qualify(scope, node.attr("name"));
            td.extensibility_kind = parse_extensibility(node.attr("extensibility", "appendable"));
            td.is_nested = parse_bool(node.attr("nested", "false"));
            const bool autoid_hash = (node.attr("autoid") == "hash");

            for (const auto& ch : node.children) {
                if (ch.tag == "discriminator") {
                    td.discriminator_type = resolve_basic_or_named(
                        ch.attr("type"), ch.attr("nonBasicTypeName"), 0, scope, ctx);
                    td.is_discriminator_key = parse_bool(ch.attr("key", "false"));
                }
            }
            auto b = f.create_type(td);
            if (!b) { err = "Invalid union descriptor: " + td.name; return false; }

            for (const auto& ch : node.children) {
                if (ch.tag != "case") continue;
                UnionCaseLabelSeq labels;
                bool is_default = false;
                const Node* member_node = nullptr;
                for (const auto& sub : ch.children) {
                    if (sub.tag == "caseDiscriminator") {
                        const std::string v = sub.attr("value");
                        if (v == "default") is_default = true;
                        else labels.push_back(static_cast<int32_t>(eval_int_expr(v, ctx)));
                    } else if (sub.tag == "member") {
                        member_node = &sub;
                    }
                }
                if (!member_node) continue;
                auto mt = resolve_member_type(*member_node, scope, ctx);
                if (!mt) { err = "Unresolved union member type: " + member_node->attr("name"); return false; }

                MemberDescriptor md;
                md.name = member_node->attr("name");
                md.type = mt;
                md.label = labels;
                md.is_default_label = is_default;
                if (member_node->has_attr("id")) {
                    md.id = static_cast<MemberId>(eval_int_expr(member_node->attr("id"), ctx));
                } else if (autoid_hash) {
                    md.id = Md5Hasher::compute_hash_member_id(md.name);
                }
                md.is_shared = parse_bool(member_node->attr("external", "false"));
                if (b->add_member(md) != ReturnCode_t::RETCODE_OK) {
                    err = "Failed to add union member: " + md.name;
                    return false;
                }
            }
            ctx.types[td.name] = b->build();
            return true;
        }
        return true;
    }
};

} // namespace smartdds::xtypes
