// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "Representation.hpp"
#include <optional>
#include <stdexcept>
#include <utility>

namespace dds::xtypes::detail {
enum class AutoId { Sequential, Hash };
// Frontends must preserve omission, bare application and explicit argument.
// A schema validator's injected default is not an explicit source argument.
template<class T> class AnnotationSetting {
public:
    AnnotationSetting() = default;
    static AnnotationSetting bare() { return AnnotationSetting(true, {}); }
    static AnnotationSetting explicit_value(T value) { return AnnotationSetting(true, std::move(value)); }
    bool present() const noexcept { return present_; }
    const std::optional<T>& argument() const noexcept { return argument_; }
    T resolve(T absent, T bare_value) const {
        return !present_ ? absent : argument_.value_or(std::move(bare_value));
    }
private:
    AnnotationSetting(bool present, std::optional<T> argument)
        : present_(present), argument_(std::move(argument)) {}
    bool present_ = false;
    std::optional<T> argument_;
};
// Keep all four Boolean forms in one initialized byte. In optimized GCC 14
// builds, value_or(true) could fold an empty optional<bool>'s inactive payload
// into the result when copying a bare member annotation.
template<> class AnnotationSetting<bool> {
public:
    AnnotationSetting() = default;
    static AnnotationSetting bare() { return AnnotationSetting(Form::Bare); }
    static AnnotationSetting explicit_value(bool value) {
        return AnnotationSetting(value ? Form::True : Form::False);
    }
    bool present() const noexcept { return form_ != Form::Absent; }
    const std::optional<bool>& argument() const noexcept {
        static constexpr std::optional<bool> none{}, yes{true}, no{false};
        return form_ == Form::True ? yes : form_ == Form::False ? no : none;
    }
    bool resolve(bool absent, bool bare_value) const {
        if (form_ == Form::Absent) return absent;
        if (form_ == Form::Bare) return bare_value;
        return form_ == Form::True;
    }
private:
    enum class Form : unsigned char { Absent, Bare, False, True };
    explicit AnnotationSetting(Form form) : form_(form) {}
    Form form_ = Form::Absent;
};
struct ScopeDefaults {
    AutoId autoid = AutoId::Sequential;
    bool nested = false;
    RepresentationMask representations = all_representations;
};
inline AutoId resolve_autoid(const AnnotationSetting<AutoId>& setting, AutoId inherited) {
    const auto result = setting.resolve(inherited, AutoId::Hash);
    if (result != AutoId::Sequential && result != AutoId::Hash)
        throw std::invalid_argument("invalid autoid");
    return result;
}
inline ScopeDefaults resolve_module_defaults(ScopeDefaults enclosing,
    const AnnotationSetting<AutoId>& autoid = {}, const AnnotationSetting<bool>& default_nested = {},
    std::optional<RepresentationMask> representations = {}) {
    return {resolve_autoid(autoid, enclosing.autoid), default_nested.resolve(enclosing.nested, true),
        restrict_representation_scope(enclosing.representations, representations)};
}
struct ModuleDefaultSettings {
    AnnotationSetting<AutoId> autoid;
    AnnotationSetting<bool> default_nested;
    // A required annotation argument: nullopt denotes omission, not bare use.
    std::optional<RepresentationMask> representations = {};
};
struct ModuleDefaultsRecord {
    ModuleDefaultSettings declared;
    ScopeDefaults effective;
    RepresentationMask enclosing_representations = all_representations;
};
// Reopening a module is an IDL scope operation. XTypes 1.3 does not define
// a conflict-resolution algorithm for repeated module default annotations.
// Local conservative policy: keep the first effective values; an omitted
// setting on reopening keeps them, an explicit conflicting value fails.
inline void validate_module_reopen(const ModuleDefaultsRecord& original,
                                   const ModuleDefaultSettings& incoming) {
    const auto resolved = resolve_module_defaults(original.effective, incoming.autoid, incoming.default_nested);
    const auto representations = incoming.representations
        ? restrict_representation_scope(original.enclosing_representations, incoming.representations)
        : original.effective.representations;
    if (resolved.autoid != original.effective.autoid || resolved.nested != original.effective.nested ||
        representations != original.effective.representations)
        throw std::invalid_argument("conflicting reopened module defaults");
}
} // namespace dds::xtypes::detail
