// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "Annotation.hpp"

namespace dds::xtypes::detail {
// Native catalog of XTypes 1.3 §7.3.1.2.1/Table 21 and the IDL 4.2
// units/ranges group. Recognition is separate from applicability/lowering.
// Any-valued parameters require contextual resolution; representation mask has a concrete builtin type.
enum class BuiltinParameterForm { Empty, Boolean, String, UInt16, UInt32,
    AutoId, Extensibility, TryConstruct, Topic, Verbatim, Any, Range, RepresentationBits };
struct BuiltinCatalogEntry { std::string_view name; BuiltinParameterForm form; };
inline constexpr BuiltinCatalogEntry builtin_catalog[] = {
    {"id",BuiltinParameterForm::UInt32},{"hashid",BuiltinParameterForm::String},
    {"autoid",BuiltinParameterForm::AutoId},{"optional",BuiltinParameterForm::Boolean},
    {"key",BuiltinParameterForm::Boolean},{"external",BuiltinParameterForm::Boolean},
    {"bit_bound",BuiltinParameterForm::UInt16},{"value",BuiltinParameterForm::Any},
    {"position",BuiltinParameterForm::UInt16},{"nested",BuiltinParameterForm::Boolean},
    {"default_nested",BuiltinParameterForm::Boolean},{"extensibility",BuiltinParameterForm::Extensibility},
    {"final",BuiltinParameterForm::Empty},{"appendable",BuiltinParameterForm::Empty},
    {"mutable",BuiltinParameterForm::Empty},{"must_understand",BuiltinParameterForm::Boolean},
    {"default_literal",BuiltinParameterForm::Empty},{"ignore_literal_names",BuiltinParameterForm::Boolean},
    {"try_construct",BuiltinParameterForm::TryConstruct},{"verbatim",BuiltinParameterForm::Verbatim},
    {"non_serialized",BuiltinParameterForm::Boolean},{"data_representation",BuiltinParameterForm::RepresentationBits},
    {"topic",BuiltinParameterForm::Topic},{"default",BuiltinParameterForm::Any},
    {"min",BuiltinParameterForm::Any},{"max",BuiltinParameterForm::Any},
    {"range",BuiltinParameterForm::Range},{"unit",BuiltinParameterForm::String}
};
// Already resolved exact names, not IDL lexical/scope lookup. Unknown names
// and recognized but unmaterialized forms are intentionally distinct.
inline const BuiltinCatalogEntry* find_builtin_annotation(std::string_view name) noexcept {
    for (const auto& e:builtin_catalog) if (e.name==name) return &e;
    return nullptr;
}
inline bool builtin_contextual_form(BuiltinParameterForm form) noexcept {
    return form==BuiltinParameterForm::Any || form==BuiltinParameterForm::Range;
}
inline bool builtin_declaration_supported(BuiltinParameterForm form) noexcept {
    return !builtin_contextual_form(form);
}
// Signature names for the special forms, not a generic ANY TypeSpec.
// Context determines the actual constant domain; the mask has its own bitmask domain.
inline std::size_t builtin_special_parameter_count(BuiltinParameterForm form) noexcept {
    switch (form) {
    case BuiltinParameterForm::Any:case BuiltinParameterForm::RepresentationBits:return 1;
    case BuiltinParameterForm::Range:return 2;
    default:return 0;
    }
}
inline std::string_view builtin_special_parameter_name(BuiltinParameterForm form,std::size_t index) {
    if (index>=builtin_special_parameter_count(form)) throw std::out_of_range("special builtin parameter");
    if (form==BuiltinParameterForm::Range) return index==0?"min":"max";
    return form==BuiltinParameterForm::RepresentationBits?"allowed_kinds":"value";
}
// Materialize a native typed signature through the existing arena/declaration
// model. This is not an Annex C factory operation or a custom attachment.
inline std::shared_ptr<const AnnotationDeclaration> make_builtin_declaration(std::string_view name,
        ArenaLimits limits,AnnotationLimits annotation_limits={}) {
    const auto* entry=find_builtin_annotation(name);
    if (!entry || !builtin_declaration_supported(entry->form)) return {};
    TypeArenaBuilder arena(limits);
    std::vector<AnnotationParameter> params;
    const auto node=[&](TypeSpec spec) {auto id=arena.reserve_node();arena.define_node(id,std::move(spec));return id;};
    const auto param=[&](std::string key,NodeId type,std::optional<AnnotationValue> value={}) {
        params.push_back({std::move(key),type,std::move(value),static_cast<std::uint32_t>(params.size())});
    };
    const auto enumeration=[&](std::string type,std::vector<EnumLiteral> values) {
        return node(EnumSpec{std::move(type),32,Extensibility::Appendable,std::move(values)});
    };
    switch (entry->form) {
    case BuiltinParameterForm::RepresentationBits:
        param("allowed_kinds",node(BitmaskSpec{"DataRepresentationMask",32,Extensibility::Appendable,
            {{"XCDR1",0},{"XML",1},{"XCDR2",2}}}));break;
    case BuiltinParameterForm::Empty: break;
    case BuiltinParameterForm::Boolean:
        param("value",node(PrimitiveSpec{Kind::Boolean}),AnnotationValue{true});break;
    case BuiltinParameterForm::UInt16:
        param("value",node(PrimitiveSpec{Kind::UInt16}));break;
    case BuiltinParameterForm::UInt32:
        param("value",node(PrimitiveSpec{Kind::UInt32}));break;
    case BuiltinParameterForm::String:
        param("value",node(StringSpec{Kind::String8,0}),name=="hashid"?
            std::optional<AnnotationValue>{std::string{}}:std::nullopt);break;
    case BuiltinParameterForm::AutoId:
        param("value",enumeration("autoid::AutoidKind",{{"SEQUENTIAL",0},{"HASH",1}}),AnnotationValue{std::int64_t{1}});break;
    case BuiltinParameterForm::Extensibility:
        param("value",enumeration("extensibility::ExtensibilityKind",{{"FINAL",0},{"APPENDABLE",1},{"MUTABLE",2}}));break;
    case BuiltinParameterForm::TryConstruct:
        param("value",enumeration("TryConstructFailAction",{{"DISCARD",0},{"USE_DEFAULT",1},{"TRIM",2}}),AnnotationValue{std::int64_t{1}});break;
    case BuiltinParameterForm::Topic: {
        const auto string=node(StringSpec{Kind::String8,0});
        param("name",string,AnnotationValue{std::string{}});param("platform",string,AnnotationValue{std::string{"*"}});break;
    }
    case BuiltinParameterForm::Verbatim: {
        const auto string=node(StringSpec{Kind::String8,0});
        param("language",string,AnnotationValue{std::string{"*"}});
        param("placement",enumeration("verbatim::PlacementKind",{{"BEGIN_FILE",0},{"BEFORE_DECLARATION",1},
            {"BEGIN_DECLARATION",2},{"END_DECLARATION",3},{"AFTER_DECLARATION",4},{"END_FILE",5}}),AnnotationValue{std::int64_t{1}});
        param("text",string);break;
    }
    default: throw std::logic_error("unmaterialized builtin signature");
    }
    const auto annotation=node(AnnotationSpec{std::string(name),std::move(params)});
    return std::make_shared<const AnnotationDeclaration>(arena.freeze(),annotation,annotation_limits);
}
} // namespace dds::xtypes::detail
