// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "LocalTypeImport.hpp"
#include <optional>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace dds::xtypes::frontend {

// Declaration locations only. No include expansion, semantic validation or TypeRef retention.
// Use an immutable snapshot for concurrent readers. Synchronize rebuilds externally.
class IdlTypeIndex final {
    using Path = std::filesystem::path;
    using Token = detail::IdlToken;
    using Kind = detail::IdlTokenKind;
    std::vector<Path> files_;
    std::unordered_map<std::string, std::size_t> names_;

    bool scan(const Path& root, const Path& file) {
        const auto relative = import_detail::under_root(root, file);
        const auto uri = relative.generic_u8string();
        // Each file is indexed independently, with the importer's guard and size rules.
        import_detail::Files source(root, true);
        detail::OperationBudget budget({50000000, 3000000, 128, 16u << 20});
        detail::ParserSourceText text;
        if (source.resolve({detail::SourceRequestKind::RootUri, {}, uri, {}, 8u << 20},
                           budget, text) != detail::Status::Ok) return false;
        detail::IdlLexer lexer(text.text, 1000000);
        std::string prefix;
        std::vector<std::size_t> scopes;
        const auto index = files_.size();
        auto add = [&](std::string_view name) {
            if (name.front() == '_') name.remove_prefix(1);
            if (name.empty() || prefix.size() + name.size() > detail::max_name_bytes ||
                !names_.emplace(prefix + std::string(name), index).second)
                return false;
            if (index == files_.size()) files_.push_back(file);
            return true;
        };

        // At module scope keep just the declaration head and current typedef declarator.
        std::string_view keyword, name;
        std::size_t braces = 0, angle = 0, parens = 0, brackets = 0, directive = 0;
        bool after_at = false;
        Token token;
        for (;;) {
            if (lexer.next(budget, token) != detail::Status::Ok) return false;
            if (token.kind == Kind::End)
                return scopes.empty() && !braces && !parens && !brackets && !angle && keyword.empty();
            const auto s = token.lexeme;
            if (directive == token.line) continue;
            if (token.first_on_line && s == "#") { directive = token.line; continue; }
            // Match the parser's two-token declaration head, including
            // whitespace/comments between tokens. Applications are not types.
            const bool annotation = after_at && s == "annotation";
            after_at = s == "@";
            if (braces) {
                if (s == "{") ++braces;
                if (s == "}") --braces;
                continue;
            }
            if (s == "(") { ++parens; continue; }
            if (s == ")") { if (!parens) return false; --parens; continue; }
            if (parens) continue;
            if (s == "[") { ++brackets; continue; }
            if (s == "]") { if (!brackets) return false; --brackets; continue; }
            if (brackets) continue;
            if (keyword == "typedef") {
                if (s == "<") ++angle;
                else if (s == ">") { if (!angle) return false; --angle; }
                else if (!angle && (s == "," || s == ";")) {
                    if (name.empty() || !add(name)) return false;
                    name = {};
                    if (s == ";") keyword = {};
                } else if (!angle && token.kind == Kind::Identifier) name = s;
                else if (s == "{" || s == "}") return false;
                continue;
            }
            if (s == "}") {
                if (scopes.empty() || !keyword.empty()) return false;
                prefix.resize(scopes.back());
                scopes.pop_back();
            } else if (s == ";") {
                keyword = name = {}; // Ignore forward declarations.
            } else if (s == "{") {
                if (keyword == "module") {
                    if (name.empty() || scopes.size() >= 64) return false;
                    scopes.push_back(prefix.size());
                    if (name.front() == '_') name.remove_prefix(1);
                    if (name.empty() || prefix.size() + name.size() > detail::max_name_bytes) return false;
                    prefix.append(name).append("::");
                } else {
                    if (!keyword.empty() && (name.empty() || !add(name))) return false;
                    braces = 1;
                }
                keyword = name = {};
            } else if (keyword.empty()) {
                if (annotation || s == "module" || s == "struct" || s == "union" || s == "enum" ||
                    s == "bitset" || s == "bitmask" || s == "typedef") keyword = s;
            } else if (name.empty() && token.kind == Kind::Identifier) name = s;
        }
    }

public:
    // Failure (including a duplicate qualified name) leaves the old snapshot intact.
    [[nodiscard]] bool set_root_directory(const Path& directory) {
        namespace fs = std::filesystem;
        try {
            const auto root = fs::canonical(directory);
            IdlTypeIndex next;
            for (const auto& entry : fs::recursive_directory_iterator(root)) {
                if (entry.path().extension() != ".idl" || entry.is_symlink() ||
                    !entry.is_regular_file()) continue;
                if (!next.scan(root, entry.path())) return false;
            }
            files_.swap(next.files_);
            names_.swap(next.names_);
            return true;
        } catch (const fs::filesystem_error&) { return false; }
          catch (const std::invalid_argument&) { return false; }
    }

    [[nodiscard]] std::optional<Path> find_file(std::string_view qualified_name) const {
        if (qualified_name.substr(0, 2) == "::") qualified_name.remove_prefix(2);
        const auto it = names_.find(std::string(qualified_name));
        if (it == names_.end()) return std::nullopt;
        return files_[it->second];
    }
};
} // namespace dds::xtypes::frontend
