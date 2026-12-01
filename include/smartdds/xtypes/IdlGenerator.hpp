#pragma once

#include "DynamicType.hpp"
#include <sstream>
#include <string>
#include <unordered_set>
#include <vector>

namespace smartdds::xtypes {

// -----------------------------------------------------------------------------
// OMG IDL 4.2 + XTypes Annotation Reverse Generator
// Converts a DynamicType (and all its reachable named dependencies) back to IDL
// -----------------------------------------------------------------------------
class IdlGenerator {
public:
    static std::string generate(const DynamicTypePtr& root_type) {
        if (!root_type) return "";

        std::vector<DynamicTypePtr> ordered;
        std::unordered_set<const DynamicType*> visited;
        collect_postorder(root_type, ordered, visited);

        std::ostringstream oss;
        for (size_t i = 0; i < ordered.size(); ++i) {
            if (i > 0) oss << "\n";
            emit_named_type(ordered[i], oss);
        }
        return oss.str();
    }

private:
    static bool is_named_constructed(TypeKind k) {
        return k == TK_STRUCTURE || k == TK_UNION || k == TK_ENUM ||
               k == TK_BITMASK || k == TK_ALIAS;
    }

    static void collect_postorder(const DynamicTypePtr& t,
                                  std::vector<DynamicTypePtr>& out,
                                  std::unordered_set<const DynamicType*>& visited) {
        if (!t) return;
        const TypeKind k = t->get_kind();
        if (is_primitive_kind(k) || is_string_kind(k)) return;

        if (k == TK_SEQUENCE || k == TK_ARRAY) {
            collect_postorder(t->descriptor().element_type, out, visited);
            return;
        }
        if (k == TK_MAP) {
            collect_postorder(t->descriptor().key_element_type, out, visited);
            collect_postorder(t->descriptor().element_type, out, visited);
            return;
        }

        if (!visited.insert(t.get()).second) return;

        if (k == TK_ALIAS) {
            collect_postorder(t->descriptor().base_type, out, visited);
        } else if (k == TK_STRUCTURE) {
            if (t->descriptor().base_type) {
                collect_postorder(t->descriptor().base_type, out, visited);
            }
            for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                DynamicTypeMemberPtr m;
                t->get_member_by_index(m, i);
                collect_postorder(m->descriptor().type, out, visited);
            }
        } else if (k == TK_UNION) {
            collect_postorder(t->descriptor().discriminator_type, out, visited);
            for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                DynamicTypeMemberPtr m;
                t->get_member_by_index(m, i);
                collect_postorder(m->descriptor().type, out, visited);
            }
        }

        if (is_named_constructed(k)) {
            out.push_back(t);
        }
    }

    static std::vector<std::string> split_modules(const std::string& qname, std::string& local_name) {
        std::vector<std::string> mods;
        size_t pos = 0;
        while (true) {
            const size_t sep = qname.find("::", pos);
            if (sep == std::string::npos) {
                local_name = qname.substr(pos);
                break;
            }
            mods.push_back(qname.substr(pos, sep - pos));
            pos = sep + 2;
        }
        return mods;
    }

    static std::string idl_type_expr(const DynamicTypePtr& t, std::string& out_array_suffix) {
        out_array_suffix.clear();
        if (!t) return "void";

        switch (t->get_kind()) {
            case TK_BOOLEAN:  return "boolean";
            case TK_BYTE:     return "octet";
            case TK_INT8:     return "int8";
            case TK_UINT8:    return "uint8";
            case TK_INT16:    return "short";
            case TK_UINT16:   return "unsigned short";
            case TK_INT32:    return "long";
            case TK_UINT32:   return "unsigned long";
            case TK_INT64:    return "long long";
            case TK_UINT64:   return "unsigned long long";
            case TK_FLOAT32:  return "float";
            case TK_FLOAT64:  return "double";
            case TK_FLOAT128: return "long double";
            case TK_CHAR8:    return "char";
            case TK_CHAR16:   return "wchar";
            case TK_STRING8: {
                const auto& b = t->descriptor().bound;
                return (!b.empty() && b[0] != BOUND_UNLIMITED)
                    ? ("string<" + std::to_string(b[0]) + ">") : "string";
            }
            case TK_STRING16: {
                const auto& b = t->descriptor().bound;
                return (!b.empty() && b[0] != BOUND_UNLIMITED)
                    ? ("wstring<" + std::to_string(b[0]) + ">") : "wstring";
            }
            case TK_SEQUENCE: {
                std::string dummy;
                std::string elem = idl_type_expr(t->descriptor().element_type, dummy);
                const auto& b = t->descriptor().bound;
                if (!b.empty() && b[0] != BOUND_UNLIMITED) {
                    return "sequence<" + elem + ", " + std::to_string(b[0]) + ">";
                }
                return "sequence<" + elem + ">";
            }
            case TK_MAP: {
                std::string d1, d2;
                std::string kt = idl_type_expr(t->descriptor().key_element_type, d1);
                std::string vt = idl_type_expr(t->descriptor().element_type, d2);
                const auto& b = t->descriptor().bound;
                if (!b.empty() && b[0] != BOUND_UNLIMITED) {
                    return "map<" + kt + ", " + vt + ", " + std::to_string(b[0]) + ">";
                }
                return "map<" + kt + ", " + vt + ">";
            }
            case TK_ARRAY: {
                std::string inner_suffix;
                std::string elem = idl_type_expr(t->descriptor().element_type, inner_suffix);
                for (uint32_t dim : t->descriptor().bound) {
                    out_array_suffix += "[" + std::to_string(dim) + "]";
                }
                out_array_suffix += inner_suffix;
                return elem;
            }
            default:
                return "::" + t->get_name();
        }
    }

    static const char* extensibility_annotation(ExtensibilityKind ext) {
        switch (ext) {
            case ExtensibilityKind::FINAL:      return "@final";
            case ExtensibilityKind::APPENDABLE: return "@appendable";
            case ExtensibilityKind::MUTABLE:    return "@mutable";
        }
        return "@appendable";
    }

    static void emit_indent(std::ostringstream& oss, size_t level) {
        for (size_t i = 0; i < level * 4; ++i) oss << ' ';
    }

    static void emit_named_type(const DynamicTypePtr& t, std::ostringstream& oss) {
        std::string local_name;
        auto mods = split_modules(t->get_name(), local_name);

        for (size_t i = 0; i < mods.size(); ++i) {
            emit_indent(oss, i);
            oss << "module " << mods[i] << " {\n";
        }
        const size_t lvl = mods.size();

        switch (t->get_kind()) {
            case TK_ALIAS: {
                std::string arr_suf;
                std::string base = idl_type_expr(t->descriptor().base_type, arr_suf);
                emit_indent(oss, lvl);
                oss << "typedef " << base << " " << local_name << arr_suf << ";\n";
                break;
            }
            case TK_ENUM: {
                emit_indent(oss, lvl);
                oss << extensibility_annotation(t->descriptor().extensibility_kind);
                if (!t->descriptor().bound.empty()) {
                    oss << " @bit_bound(" << t->descriptor().bound[0] << ")";
                }
                oss << "\n";
                emit_indent(oss, lvl);
                oss << "enum " << local_name << " {\n";
                for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                    DynamicTypeMemberPtr m;
                    t->get_member_by_index(m, i);
                    emit_indent(oss, lvl + 1);
                    oss << m->get_name() << " = " << m->get_id();
                    if (i + 1 < t->get_member_count()) oss << ",";
                    oss << "\n";
                }
                emit_indent(oss, lvl);
                oss << "};\n";
                break;
            }
            case TK_BITMASK: {
                emit_indent(oss, lvl);
                oss << extensibility_annotation(t->descriptor().extensibility_kind);
                if (!t->descriptor().bound.empty()) {
                    oss << " @bit_bound(" << t->descriptor().bound[0] << ")";
                }
                oss << "\n";
                emit_indent(oss, lvl);
                oss << "bitmask " << local_name << " {\n";
                for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                    DynamicTypeMemberPtr m;
                    t->get_member_by_index(m, i);
                    emit_indent(oss, lvl + 1);
                    oss << "@position(" << m->get_id() << ") " << m->get_name();
                    if (i + 1 < t->get_member_count()) oss << ",";
                    oss << "\n";
                }
                emit_indent(oss, lvl);
                oss << "};\n";
                break;
            }
            case TK_STRUCTURE: {
                emit_indent(oss, lvl);
                oss << extensibility_annotation(t->descriptor().extensibility_kind);
                if (t->descriptor().is_nested) oss << " @nested";
                oss << "\n";
                emit_indent(oss, lvl);
                oss << "struct " << local_name;
                if (t->descriptor().base_type) {
                    oss << " : ::" << t->descriptor().base_type->get_name();
                }
                oss << " {\n";
                for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                    DynamicTypeMemberPtr m;
                    t->get_member_by_index(m, i);
                    const auto& d = m->descriptor();
                    emit_indent(oss, lvl + 1);
                    oss << "@id(" << d.id << ") ";
                    if (d.is_key)             oss << "@key ";
                    if (d.is_optional)        oss << "@optional ";
                    if (d.is_must_understand) oss << "@must_understand ";
                    if (d.is_shared)          oss << "@external ";
                    std::string arr_suf;
                    std::string type_str = idl_type_expr(d.type, arr_suf);
                    oss << type_str << " " << d.name << arr_suf << ";\n";
                }
                emit_indent(oss, lvl);
                oss << "};\n";
                break;
            }
            case TK_UNION: {
                emit_indent(oss, lvl);
                oss << extensibility_annotation(t->descriptor().extensibility_kind);
                if (t->descriptor().is_nested) oss << " @nested";
                oss << "\n";
                emit_indent(oss, lvl);
                std::string dummy;
                oss << "union " << local_name << " switch ("
                    << (t->descriptor().is_discriminator_key ? "@key " : "")
                    << idl_type_expr(t->descriptor().discriminator_type, dummy) << ") {\n";
                for (uint32_t i = 0; i < t->get_member_count(); ++i) {
                    DynamicTypeMemberPtr m;
                    t->get_member_by_index(m, i);
                    const auto& d = m->descriptor();
                    for (int32_t lbl : d.label) {
                        emit_indent(oss, lvl + 1);
                        oss << "case " << lbl << ":\n";
                    }
                    if (d.is_default_label) {
                        emit_indent(oss, lvl + 1);
                        oss << "default:\n";
                    }
                    emit_indent(oss, lvl + 2);
                    oss << "@id(" << d.id << ") ";
                    if (d.is_shared) oss << "@external ";
                    std::string arr_suf;
                    std::string type_str = idl_type_expr(d.type, arr_suf);
                    oss << type_str << " " << d.name << arr_suf << ";\n";
                }
                emit_indent(oss, lvl);
                oss << "};\n";
                break;
            }
            default:
                break;
        }

        for (size_t i = mods.size(); i > 0; --i) {
            emit_indent(oss, i - 1);
            oss << "};\n";
        }
    }
};

} // namespace smartdds::xtypes
