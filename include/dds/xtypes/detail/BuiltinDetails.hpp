// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "TypeMetadata.hpp"
#include <optional>
#include <unordered_map>
#include <utility>

namespace dds::xtypes::detail {
// Source-level resolved annotation values, before attachment to a type site.
// No generated code is executed or emitted by these helpers.
enum class VerbatimPlacement {
    BeginFile, BeforeDeclaration, BeginDeclaration,
    EndDeclaration, AfterDeclaration, EndFile
};
inline void validate_verbatim_placement(VerbatimPlacement p) {
    switch (p) {
    case VerbatimPlacement::BeginFile: case VerbatimPlacement::BeforeDeclaration:
    case VerbatimPlacement::BeginDeclaration: case VerbatimPlacement::EndDeclaration:
    case VerbatimPlacement::AfterDeclaration: case VerbatimPlacement::EndFile: return;
    }
    throw std::invalid_argument("invalid verbatim placement");
}
struct VerbatimText {
    std::string text;
    std::string language;
    VerbatimPlacement placement;
    bool applies_to(std::string_view target_language) const noexcept {
        return language == "*" || ascii_iequals(language, target_language);
    }
};
struct TextAnnotationLimits {
    std::size_t entries = 1024;
    std::size_t bytes = 1024u*1024u;
};
class BuiltinTextDetails final {
public:
    const std::optional<std::string>& unit() const noexcept { return unit_; }
    // Decoded Annex B value only; not a recovered source occurrence.
    const std::optional<std::string>& decoded_hash_id() const noexcept { return decoded_hash_id_; }
    const std::vector<VerbatimText>& verbatim() const noexcept { return verbatim_; }
private:
    friend class BuiltinTextBuilder;
    BuiltinTextDetails(std::optional<std::string> unit,std::vector<VerbatimText> verbatim,
                       std::optional<std::string> hash_id)
        :unit_(std::move(unit)),verbatim_(std::move(verbatim)),decoded_hash_id_(std::move(hash_id)) {}
    std::optional<std::string> unit_;
    std::vector<VerbatimText> verbatim_;
    std::optional<std::string> decoded_hash_id_;
};
// Logical per-declaration count/UTF-8 byte budgets, not exact RSS bounds.
// Unit text is metadata, not an automatic conversion or unit vocabulary.
class BuiltinTextBuilder final {
public:
    explicit BuiltinTextBuilder(TextAnnotationLimits limits={}) : remaining_(limits) {}
    void set_unit(std::string_view value) {
        if (unit_) throw std::invalid_argument("duplicate unit annotation");
        auto budget=remaining_;
        debit_entry(budget);
        debit_text(budget,value);
        unit_.emplace(value);
        remaining_=budget;
    }
    void add_verbatim(std::string_view text,std::string_view language="*",
                      VerbatimPlacement placement=VerbatimPlacement::BeforeDeclaration) {
        validate_verbatim_placement(placement);
        auto budget=remaining_;
        debit_entry(budget);
        debit_text(budget,text);
        debit_text(budget,language);
        // Retain application order; language tokens may be vendor extensions.
        verbatim_.push_back({std::string(text),std::string(language),placement});
        remaining_=budget;
    }
    void set_decoded_hash_id(std::string_view value) {
        if (decoded_hash_id_) throw std::invalid_argument("duplicate decoded hash_id");
        auto budget=remaining_;
        debit_entry(budget);debit_text(budget,value);
        decoded_hash_id_.emplace(value);remaining_=budget;
    }
    BuiltinTextDetails freeze() const { return BuiltinTextDetails(unit_,verbatim_,decoded_hash_id_); }
private:
    static void debit_entry(TextAnnotationLimits& limits) {
        if (!limits.entries) throw std::length_error("text annotation entry budget");
        --limits.entries;
    }
    static void debit_text(TextAnnotationLimits& limits,std::string_view value) {
        if (value.size()>limits.bytes) throw std::length_error("text annotation byte budget");
        if (!valid_utf8_no_nul(value)) throw std::invalid_argument("invalid annotation text");
        limits.bytes-=value.size();
    }
    TextAnnotationLimits remaining_;
    std::optional<std::string> unit_;
    std::vector<VerbatimText> verbatim_;
    std::optional<std::string> decoded_hash_id_;
};
// Source resolver supplies nullopt for omission, true for bare application,
// or the explicit boolean. Both sides must opt in to suppress name checks.
struct EnumLiteralNamePolicy {
    std::optional<bool> declared;
    bool ignore() const noexcept { return declared.value_or(false); }
};
inline bool ignore_enum_literal_names(EnumLiteralNamePolicy a,EnumLiteralNamePolicy b) noexcept {
    return a.ignore() && b.ignore();
}
// Table 18 name/value correspondence rule only, on previously validated
// EnumLiteral sequences. This is NOT a complete enum assignability check:
// extensibility, literal-set equality, defaults and wire equivalence are separate.
inline bool enum_literal_names_compatible(const std::vector<EnumLiteral>& a,
    const std::vector<EnumLiteral>& b,EnumLiteralNamePolicy pa={},EnumLiteralNamePolicy pb={},
    std::size_t max_literals=1000000) {
    if (a.size()>max_literals || b.size()>max_literals-a.size())
        throw std::length_error("enum name comparison budget");
    if (ignore_enum_literal_names(pa,pb)) return true;
    std::unordered_map<std::string_view,std::int32_t> by_name;
    std::unordered_map<std::int32_t,std::string_view> by_value;
    by_name.reserve(a.size());
    by_value.reserve(a.size());
    for (const auto& l:a) {
        by_name.emplace(l.name,l.value);
        by_value.emplace(l.value,l.name);
    }
    for (const auto& l:b) {
        const auto n=by_name.find(l.name);
        if (n!=by_name.end() && n->second!=l.value) return false;
        const auto v=by_value.find(l.value);
        if (v!=by_value.end() && v->second!=l.name) return false;
    }
    return true;
}
} // namespace dds::xtypes::detail
