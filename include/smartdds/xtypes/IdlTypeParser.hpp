#pragma once

#include "DynamicType.hpp"
#include "Md5Hash.hpp"
#include <cctype>
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace smartdds::xtypes {

// -----------------------------------------------------------------------------
// Clause 7.3.1: Zero-Dependency OMG IDL 4.2 + XTypes Annotation Parser
// Supports: module, struct (+inheritance), union, enum, bitmask, typedef, const,
//           sequence, map, array, string/wstring, @final/@appendable/@mutable,
//           @extensibility, @key, @optional, @must_understand, @external,
//           @id, @hashid, @autoid, @nested, @topic, @bit_bound, @position
// -----------------------------------------------------------------------------
class IdlTypeParser {
public:
    struct ParseResult {
        bool ok = false;
        std::string error;
        std::unordered_map<std::string, DynamicTypePtr> types;

        DynamicTypePtr find(const std::string& type_name) const {
            auto it = types.find(type_name);
            return it == types.end() ? nullptr : it->second;
        }
    };

    static ParseResult parse(const std::string& idl_source,
                             const IncludePathSeq& include_paths = {}) {
        ParseResult res;
        Context ctx;
        ctx.include_paths = include_paths;

        std::vector<Token> tokens;
        if (!tokenize(idl_source, tokens, res.error)) {
            res.ok = false;
            return res;
        }

        size_t pos = 0;
        if (!parse_definitions(tokens, pos, "", ctx, res.error)) {
            res.ok = false;
            return res;
        }

        res.types = std::move(ctx.types);
        res.ok = true;
        return res;
    }

private:
    enum class TokKind { Ident, Number, StringLit, Symbol, Eof };
    struct Token {
        TokKind kind = TokKind::Eof;
        std::string text;
    };

    struct PendingAnnotations {
        bool has_extensibility = false;
        ExtensibilityKind extensibility = ExtensibilityKind::APPENDABLE;
        bool is_nested = false;
        bool is_topic = false;
        bool autoid_hash = false;
        bool has_id = false;
        MemberId id = MEMBER_ID_INVALID;
        bool has_hashid = false;
        std::string hashid_str;
        bool is_key = false;
        bool is_optional = false;
        bool is_must_understand = false;
        bool is_external = false;
        bool has_bit_bound = false;
        uint32_t bit_bound = 32;
        bool has_position = false;
        uint32_t position = 0;
        bool has_try_construct = false;
        TryConstructKind try_construct = TryConstructKind::DISCARD;
    };

    struct Context {
        IncludePathSeq include_paths;
        std::unordered_map<std::string, DynamicTypePtr> types;
        std::unordered_map<std::string, int64_t> constants;
    };

    static bool tokenize(const std::string& src, std::vector<Token>& out, std::string& err) {
        size_t i = 0;
        while (i < src.size()) {
            if (std::isspace(static_cast<unsigned char>(src[i]))) { ++i; continue; }

            // Line comment //
            if (i + 1 < src.size() && src[i] == '/' && src[i + 1] == '/') {
                while (i < src.size() && src[i] != '\n') ++i;
                continue;
            }
            // Block comment /* ... */
            if (i + 1 < src.size() && src[i] == '/' && src[i + 1] == '*') {
                const size_t end = src.find("*/", i + 2);
                if (end == std::string::npos) { err = "Unterminated block comment"; return false; }
                i = end + 2;
                continue;
            }
            // Preprocessor directive (#pragma, #include)
            if (src[i] == '#') {
                const size_t eol = src.find('\n', i);
                const std::string line = src.substr(i, eol == std::string::npos ? src.size() - i : eol - i);
                i = (eol == std::string::npos) ? src.size() : eol + 1;
                if (line.find("#include") == 0) {
                    const size_t q1 = line.find('"');
                    const size_t q2 = (q1 == std::string::npos) ? std::string::npos : line.find('"', q1 + 1);
                    if (q1 != std::string::npos && q2 != std::string::npos) {
                        out.push_back({TokKind::Symbol, "#include"});
                        out.push_back({TokKind::StringLit, line.substr(q1 + 1, q2 - q1 - 1)});
                    }
                }
                continue;
            }
            // String literal
            if (src[i] == '"') {
                ++i;
                std::string s;
                while (i < src.size() && src[i] != '"') {
                    if (src[i] == '\\' && i + 1 < src.size()) ++i;
                    s.push_back(src[i++]);
                }
                if (i >= src.size()) { err = "Unterminated string literal"; return false; }
                ++i;
                out.push_back({TokKind::StringLit, std::move(s)});
                continue;
            }
            // Double colon ::
            if (i + 1 < src.size() && src[i] == ':' && src[i + 1] == ':') {
                out.push_back({TokKind::Symbol, "::"});
                i += 2;
                continue;
            }
            // Number (supports negative, hex 0x...)
            if (std::isdigit(static_cast<unsigned char>(src[i])) ||
                (src[i] == '-' && i + 1 < src.size() && std::isdigit(static_cast<unsigned char>(src[i + 1])))) {
                const size_t start = i++;
                while (i < src.size() && (std::isalnum(static_cast<unsigned char>(src[i])) || src[i] == '_')) ++i;
                out.push_back({TokKind::Number, src.substr(start, i - start)});
                continue;
            }
            // Identifier
            if (std::isalpha(static_cast<unsigned char>(src[i])) || src[i] == '_') {
                const size_t start = i++;
                while (i < src.size() && (std::isalnum(static_cast<unsigned char>(src[i])) || src[i] == '_')) ++i;
                out.push_back({TokKind::Ident, src.substr(start, i - start)});
                continue;
            }
            // Single-char symbol
            out.push_back({TokKind::Symbol, std::string(1, src[i++])});
        }
        out.push_back({TokKind::Eof, ""});
        return true;
    }

    static const Token& peek(const std::vector<Token>& toks, size_t pos) {
        return pos < toks.size() ? toks[pos] : toks.back();
    }

    static bool match(const std::vector<Token>& toks, size_t& pos, const std::string& text) {
        if (peek(toks, pos).text == text) { ++pos; return true; }
        return false;
    }

    static bool expect(const std::vector<Token>& toks, size_t& pos, const std::string& text, std::string& err) {
        if (match(toks, pos, text)) return true;
        err = "Expected '" + text + "', got '" + peek(toks, pos).text + "'";
        return false;
    }

    static std::string qualify(const std::string& scope, const std::string& name) {
        if (name.find("::") != std::string::npos || scope.empty()) return name;
        return scope + "::" + name;
    }

    static int64_t parse_const_int(const std::vector<Token>& toks, size_t& pos, const Context& ctx) {
        const Token& t = peek(toks, pos);
        if (t.kind == TokKind::Number) {
            ++pos;
            return std::stoll(t.text, nullptr, 0);
        }
        if (t.kind == TokKind::Ident) {
            ++pos;
            auto it = ctx.constants.find(t.text);
            return it == ctx.constants.end() ? 0 : it->second;
        }
        return 0;
    }

    static std::string parse_scoped_name(const std::vector<Token>& toks, size_t& pos) {
        std::string out;
        if (match(toks, pos, "::")) out += "::";
        if (peek(toks, pos).kind == TokKind::Ident) {
            out += toks[pos++].text;
            while (match(toks, pos, "::")) {
                out += "::";
                if (peek(toks, pos).kind == TokKind::Ident) out += toks[pos++].text;
            }
        }
        return out;
    }

    static bool parse_annotations(const std::vector<Token>& toks, size_t& pos,
                                  PendingAnnotations& ann, const Context& ctx, std::string& err) {
        while (match(toks, pos, "@")) {
            if (peek(toks, pos).kind != TokKind::Ident) {
                err = "Expected annotation name after '@'";
                return false;
            }
            const std::string name = toks[pos++].text;
            std::string arg_ident, arg_str;
            int64_t arg_num = 0;
            bool has_arg = false;

            if (match(toks, pos, "(")) {
                has_arg = true;
                while (peek(toks, pos).kind != TokKind::Eof && peek(toks, pos).text != ")") {
                    const Token& t = peek(toks, pos);
                    if (t.kind == TokKind::StringLit) { arg_str = t.text; ++pos; }
                    else if (t.kind == TokKind::Number) { arg_num = parse_const_int(toks, pos, ctx); }
                    else if (t.kind == TokKind::Ident) {
                        if (arg_ident.empty()) arg_ident = t.text;
                        else arg_ident = t.text; // handle key=value by taking last ident
                        ++pos;
                    } else {
                        ++pos;
                    }
                }
                if (!expect(toks, pos, ")", err)) return false;
            }

            if (name == "final")      { ann.has_extensibility = true; ann.extensibility = ExtensibilityKind::FINAL; }
            else if (name == "appendable") { ann.has_extensibility = true; ann.extensibility = ExtensibilityKind::APPENDABLE; }
            else if (name == "mutable")    { ann.has_extensibility = true; ann.extensibility = ExtensibilityKind::MUTABLE; }
            else if (name == "extensibility") {
                ann.has_extensibility = true;
                if (arg_ident == "FINAL") ann.extensibility = ExtensibilityKind::FINAL;
                else if (arg_ident == "MUTABLE") ann.extensibility = ExtensibilityKind::MUTABLE;
                else ann.extensibility = ExtensibilityKind::APPENDABLE;
            }
            else if (name == "nested")  { ann.is_nested = (!has_arg || arg_ident != "FALSE"); }
            else if (name == "topic")   { ann.is_topic = true; ann.is_nested = false; }
            else if (name == "key")     { ann.is_key = (!has_arg || arg_ident != "FALSE"); }
            else if (name == "optional"){ ann.is_optional = (!has_arg || arg_ident != "FALSE"); }
            else if (name == "must_understand") { ann.is_must_understand = (!has_arg || arg_ident != "FALSE"); }
            else if (name == "external"){ ann.is_external = (!has_arg || arg_ident != "FALSE"); }
            else if (name == "id")      { ann.has_id = true; ann.id = static_cast<MemberId>(arg_num); }
            else if (name == "hashid")  { ann.has_hashid = true; ann.hashid_str = arg_str; }
            else if (name == "autoid")  { ann.autoid_hash = (arg_ident == "HASH"); }
            else if (name == "bit_bound"){ ann.has_bit_bound = true; ann.bit_bound = static_cast<uint32_t>(arg_num); }
            else if (name == "position") { ann.has_position = true; ann.position = static_cast<uint32_t>(arg_num); }
            else if (name == "try_construct") {
                ann.has_try_construct = true;
                if (arg_ident == "USE_DEFAULT") ann.try_construct = TryConstructKind::USE_DEFAULT;
                else if (arg_ident == "TRIM") ann.try_construct = TryConstructKind::TRIM;
                else ann.try_construct = TryConstructKind::DISCARD;
            }
        }
        return true;
    }

    static DynamicTypePtr lookup_named_type(const std::string& name, const std::string& scope,
                                            const Context& ctx) {
        std::string lookup = name;
        if (lookup.size() >= 2 && lookup.compare(0, 2, "::") == 0) {
            lookup = lookup.substr(2);
            auto it = ctx.types.find(lookup);
            return it == ctx.types.end() ? nullptr : it->second;
        }
        std::string cur = scope;
        while (!cur.empty()) {
            auto it = ctx.types.find(cur + "::" + lookup);
            if (it != ctx.types.end()) return it->second;
            const size_t sep = cur.rfind("::");
            cur = (sep == std::string::npos) ? "" : cur.substr(0, sep);
        }
        auto it = ctx.types.find(lookup);
        return it == ctx.types.end() ? nullptr : it->second;
    }

    static DynamicTypePtr parse_type_spec(const std::vector<Token>& toks, size_t& pos,
                                          const std::string& scope, const Context& ctx, std::string& err) {
        auto& f = DynamicTypeBuilderFactory::get_instance();
        const std::string w = peek(toks, pos).text;

        if (w == "boolean") { ++pos; return f.get_primitive_type(TK_BOOLEAN); }
        if (w == "octet" || w == "byte") { ++pos; return f.get_primitive_type(TK_BYTE); }
        if (w == "char")  { ++pos; return f.get_primitive_type(TK_CHAR8); }
        if (w == "wchar") { ++pos; return f.get_primitive_type(TK_CHAR16); }
        if (w == "int8")  { ++pos; return f.get_primitive_type(TK_INT8); }
        if (w == "uint8") { ++pos; return f.get_primitive_type(TK_UINT8); }
        if (w == "int16" || w == "short")  { ++pos; return f.get_primitive_type(TK_INT16); }
        if (w == "uint16") { ++pos; return f.get_primitive_type(TK_UINT16); }
        if (w == "int32")  { ++pos; return f.get_primitive_type(TK_INT32); }
        if (w == "uint32") { ++pos; return f.get_primitive_type(TK_UINT32); }
        if (w == "int64")  { ++pos; return f.get_primitive_type(TK_INT64); }
        if (w == "uint64") { ++pos; return f.get_primitive_type(TK_UINT64); }
        if (w == "float")  { ++pos; return f.get_primitive_type(TK_FLOAT32); }
        if (w == "double") { ++pos; return f.get_primitive_type(TK_FLOAT64); }

        if (w == "unsigned") {
            ++pos;
            if (match(toks, pos, "short")) return f.get_primitive_type(TK_UINT16);
            if (match(toks, pos, "long")) {
                if (match(toks, pos, "long")) return f.get_primitive_type(TK_UINT64);
                return f.get_primitive_type(TK_UINT32);
            }
            err = "Invalid 'unsigned' type";
            return nullptr;
        }
        if (w == "long") {
            ++pos;
            if (match(toks, pos, "long"))   return f.get_primitive_type(TK_INT64);
            if (match(toks, pos, "double")) return f.get_primitive_type(TK_FLOAT128);
            return f.get_primitive_type(TK_INT32);
        }
        if (w == "string" || w == "wstring") {
            const bool wide = (w == "wstring");
            ++pos;
            uint32_t bound = BOUND_UNLIMITED;
            if (match(toks, pos, "<")) {
                bound = static_cast<uint32_t>(parse_const_int(toks, pos, ctx));
                if (!expect(toks, pos, ">", err)) return nullptr;
            }
            return wide ? f.create_wstring_type(bound)->build()
                        : f.create_string_type(bound)->build();
        }
        if (w == "sequence") {
            ++pos;
            if (!expect(toks, pos, "<", err)) return nullptr;
            auto elem = parse_type_spec(toks, pos, scope, ctx, err);
            if (!elem) return nullptr;
            uint32_t bound = BOUND_UNLIMITED;
            if (match(toks, pos, ",")) {
                bound = static_cast<uint32_t>(parse_const_int(toks, pos, ctx));
            }
            if (!expect(toks, pos, ">", err)) return nullptr;
            return f.create_sequence_type(elem, bound)->build();
        }
        if (w == "map") {
            ++pos;
            if (!expect(toks, pos, "<", err)) return nullptr;
            auto kt = parse_type_spec(toks, pos, scope, ctx, err);
            if (!kt || !expect(toks, pos, ",", err)) return nullptr;
            auto vt = parse_type_spec(toks, pos, scope, ctx, err);
            if (!vt) return nullptr;
            uint32_t bound = BOUND_UNLIMITED;
            if (match(toks, pos, ",")) {
                bound = static_cast<uint32_t>(parse_const_int(toks, pos, ctx));
            }
            if (!expect(toks, pos, ">", err)) return nullptr;
            return f.create_map_type(kt, vt, bound)->build();
        }

        const std::string name = parse_scoped_name(toks, pos);
        auto found = lookup_named_type(name, scope, ctx);
        if (!found) err = "Unknown IDL type: " + name;
        return found;
    }

    static DynamicTypePtr apply_array_dims(const std::vector<Token>& toks, size_t& pos,
                                           DynamicTypePtr base, const Context& ctx, std::string& err) {
        BoundSeq dims;
        while (match(toks, pos, "[")) {
            const int64_t d = parse_const_int(toks, pos, ctx);
            if (!expect(toks, pos, "]", err)) return nullptr;
            if (d > 0) dims.push_back(static_cast<uint32_t>(d));
        }
        if (dims.empty()) return base;
        return DynamicTypeBuilderFactory::get_instance().create_array_type(base, dims)->build();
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
                std::vector<Token> inc_toks;
                if (!tokenize(oss.str(), inc_toks, err)) return false;
                size_t p = 0;
                return parse_definitions(inc_toks, p, scope, ctx, err);
            }
        }
        err = "IDL include file not found: " + file;
        return false;
    }

    static bool parse_definitions(const std::vector<Token>& toks, size_t& pos,
                                  const std::string& scope, Context& ctx, std::string& err) {
        auto& f = DynamicTypeBuilderFactory::get_instance();
        while (peek(toks, pos).kind != TokKind::Eof && peek(toks, pos).text != "}") {
            if (match(toks, pos, ";")) continue;
            if (match(toks, pos, "#include")) {
                const std::string file = toks[pos++].text;
                if (!process_include(file, scope, ctx, err)) return false;
                continue;
            }

            PendingAnnotations ann;
            if (!parse_annotations(toks, pos, ann, ctx, err)) return false;

            const std::string kw = peek(toks, pos).text;
            if (kw == "module") {
                ++pos;
                const std::string mname = toks[pos++].text;
                if (!expect(toks, pos, "{", err)) return false;
                if (!parse_definitions(toks, pos, qualify(scope, mname), ctx, err)) return false;
                if (!expect(toks, pos, "}", err)) return false;
                match(toks, pos, ";");
            } else if (kw == "const") {
                ++pos;
                if (!parse_type_spec(toks, pos, scope, ctx, err)) return false;
                const std::string cname = toks[pos++].text;
                if (!expect(toks, pos, "=", err)) return false;
                const int64_t val = parse_const_int(toks, pos, ctx);
                if (!expect(toks, pos, ";", err)) return false;
                ctx.constants[cname] = val;
                ctx.constants[qualify(scope, cname)] = val;
            } else if (kw == "typedef") {
                ++pos;
                auto base = parse_type_spec(toks, pos, scope, ctx, err);
                if (!base) return false;
                const std::string alias_name = toks[pos++].text;
                base = apply_array_dims(toks, pos, base, ctx, err);
                if (!base || !expect(toks, pos, ";", err)) return false;
                TypeDescriptor td;
                td.kind = TK_ALIAS;
                td.name = qualify(scope, alias_name);
                td.base_type = base;
                ctx.types[td.name] = f.create_type(td)->build();
            } else if (kw == "enum") {
                ++pos;
                const std::string ename = toks[pos++].text;
                if (!expect(toks, pos, "{", err)) return false;
                TypeDescriptor td;
                td.kind = TK_ENUM;
                td.name = qualify(scope, ename);
                td.extensibility_kind = ann.extensibility;
                if (ann.has_bit_bound) td.bound = {ann.bit_bound};
                auto b = f.create_type(td);
                auto i32_t = f.get_primitive_type(TK_INT32);
                int32_t next_v = 0;
                while (peek(toks, pos).kind != TokKind::Eof && peek(toks, pos).text != "}") {
                    PendingAnnotations mann;
                    if (!parse_annotations(toks, pos, mann, ctx, err)) return false;
                    const std::string lit = toks[pos++].text;
                    if (match(toks, pos, "=")) {
                        next_v = static_cast<int32_t>(parse_const_int(toks, pos, ctx));
                    }
                    MemberDescriptor md;
                    md.name = lit;
                    md.type = i32_t;
                    md.id = static_cast<MemberId>(next_v);
                    ctx.constants[lit] = next_v;
                    ++next_v;
                    if (b->add_member(md) != ReturnCode_t::RETCODE_OK) {
                        err = "Failed to add enum literal: " + lit;
                        return false;
                    }
                    match(toks, pos, ",");
                }
                if (!expect(toks, pos, "}", err) || !expect(toks, pos, ";", err)) return false;
                ctx.types[td.name] = b->build();
            } else if (kw == "bitmask") {
                ++pos;
                const std::string bname = toks[pos++].text;
                if (!expect(toks, pos, "{", err)) return false;
                TypeDescriptor td;
                td.kind = TK_BITMASK;
                td.name = qualify(scope, bname);
                td.extensibility_kind = ann.extensibility;
                td.bound = {ann.has_bit_bound ? ann.bit_bound : 32u};
                auto b = f.create_type(td);
                auto bool_t = f.get_primitive_type(TK_BOOLEAN);
                uint32_t next_pos = 0;
                while (peek(toks, pos).kind != TokKind::Eof && peek(toks, pos).text != "}") {
                    PendingAnnotations mann;
                    if (!parse_annotations(toks, pos, mann, ctx, err)) return false;
                    const std::string flag = toks[pos++].text;
                    if (mann.has_position) next_pos = mann.position;
                    MemberDescriptor md;
                    md.name = flag;
                    md.type = bool_t;
                    md.id = next_pos++;
                    if (b->add_member(md) != ReturnCode_t::RETCODE_OK) {
                        err = "Failed to add bitmask flag: " + flag;
                        return false;
                    }
                    match(toks, pos, ",");
                }
                if (!expect(toks, pos, "}", err) || !expect(toks, pos, ";", err)) return false;
                ctx.types[td.name] = b->build();
            } else if (kw == "struct") {
                ++pos;
                const std::string sname = toks[pos++].text;
                if (match(toks, pos, ";")) continue; // forward declaration

                TypeDescriptor td;
                td.kind = TK_STRUCTURE;
                td.name = qualify(scope, sname);
                td.extensibility_kind = ann.extensibility;
                td.is_nested = ann.is_nested;

                if (match(toks, pos, ":")) {
                    const std::string base_name = parse_scoped_name(toks, pos);
                    td.base_type = lookup_named_type(base_name, scope, ctx);
                    if (!td.base_type) { err = "Unknown base struct: " + base_name; return false; }
                    if (!ann.has_extensibility) {
                        td.extensibility_kind = td.base_type->descriptor().extensibility_kind;
                    }
                }
                if (!expect(toks, pos, "{", err)) return false;
                auto b = f.create_type(td);
                if (!b) { err = "Invalid struct: " + td.name; return false; }

                while (peek(toks, pos).kind != TokKind::Eof && peek(toks, pos).text != "}") {
                    PendingAnnotations mann;
                    if (!parse_annotations(toks, pos, mann, ctx, err)) return false;
                    auto mt = parse_type_spec(toks, pos, scope, ctx, err);
                    if (!mt) return false;
                    const std::string mname = toks[pos++].text;
                    mt = apply_array_dims(toks, pos, mt, ctx, err);
                    if (!mt || !expect(toks, pos, ";", err)) return false;

                    MemberDescriptor md;
                    md.name = mname;
                    md.type = mt;
                    if (mann.has_id) {
                        md.id = mann.id;
                    } else if (mann.has_hashid) {
                        md.id = Md5Hasher::compute_hash_member_id(
                            mann.hashid_str.empty() ? mname : mann.hashid_str);
                    } else if (ann.autoid_hash) {
                        md.id = Md5Hasher::compute_hash_member_id(mname);
                    }
                    md.is_key = mann.is_key;
                    md.is_optional = mann.is_optional;
                    md.is_must_understand = mann.is_must_understand;
                    md.is_shared = mann.is_external;
                    if (mann.has_try_construct) md.try_construct_kind = mann.try_construct;

                    if (b->add_member(md) != ReturnCode_t::RETCODE_OK) {
                        err = "Failed to add struct member: " + mname;
                        return false;
                    }
                }
                if (!expect(toks, pos, "}", err) || !expect(toks, pos, ";", err)) return false;
                ctx.types[td.name] = b->build();
            } else if (kw == "union") {
                ++pos;
                const std::string uname = toks[pos++].text;
                if (match(toks, pos, ";")) continue;
                if (!expect(toks, pos, "switch", err) || !expect(toks, pos, "(", err)) return false;
                PendingAnnotations disc_ann;
                if (!parse_annotations(toks, pos, disc_ann, ctx, err)) return false;
                auto disc_t = parse_type_spec(toks, pos, scope, ctx, err);
                if (!disc_t || !expect(toks, pos, ")", err) || !expect(toks, pos, "{", err)) return false;

                TypeDescriptor td;
                td.kind = TK_UNION;
                td.name = qualify(scope, uname);
                td.discriminator_type = disc_t;
                td.is_discriminator_key = disc_ann.is_key;
                td.extensibility_kind = ann.extensibility;
                td.is_nested = ann.is_nested;
                auto b = f.create_type(td);
                if (!b) { err = "Invalid union: " + td.name; return false; }

                while (peek(toks, pos).kind != TokKind::Eof && peek(toks, pos).text != "}") {
                    UnionCaseLabelSeq labels;
                    bool is_default = false;
                    while (peek(toks, pos).text == "case" || peek(toks, pos).text == "default") {
                        if (match(toks, pos, "case")) {
                            labels.push_back(static_cast<int32_t>(parse_const_int(toks, pos, ctx)));
                            if (!expect(toks, pos, ":", err)) return false;
                        } else if (match(toks, pos, "default")) {
                            is_default = true;
                            if (!expect(toks, pos, ":", err)) return false;
                        }
                    }
                    PendingAnnotations mann;
                    if (!parse_annotations(toks, pos, mann, ctx, err)) return false;
                    auto mt = parse_type_spec(toks, pos, scope, ctx, err);
                    if (!mt) return false;
                    const std::string mname = toks[pos++].text;
                    mt = apply_array_dims(toks, pos, mt, ctx, err);
                    if (!mt || !expect(toks, pos, ";", err)) return false;

                    MemberDescriptor md;
                    md.name = mname;
                    md.type = mt;
                    md.label = labels;
                    md.is_default_label = is_default;
                    if (mann.has_id) md.id = mann.id;
                    else if (mann.has_hashid) md.id = Md5Hasher::compute_hash_member_id(
                        mann.hashid_str.empty() ? mname : mann.hashid_str);
                    else if (ann.autoid_hash) md.id = Md5Hasher::compute_hash_member_id(mname);
                    md.is_shared = mann.is_external;

                    if (b->add_member(md) != ReturnCode_t::RETCODE_OK) {
                        err = "Failed to add union member: " + mname;
                        return false;
                    }
                }
                if (!expect(toks, pos, "}", err) || !expect(toks, pos, ";", err)) return false;
                ctx.types[td.name] = b->build();
            } else {
                err = "Unexpected IDL token: " + kw;
                return false;
            }
        }
        return true;
    }
};

} // namespace smartdds::xtypes
