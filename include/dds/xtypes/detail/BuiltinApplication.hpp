// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "BuiltinCatalog.hpp"
#include "TypeBuilderCore.hpp"
#include "AnnotationLiteral.hpp"

namespace dds::xtypes::detail {
// IDL's any-valued builtins have no corresponding generic XTypes data kind.
// Materialize a *contextual candidate* signature using the resolved constant
// domain of this occurrence. This is not a globally declared builtin type,
// nor a claim of normative ANY reflection. Strip usage sidecars: they do not
// change the constant domain and must not recursively capture the occurrence.
std::shared_ptr<const AnnotationDeclaration> make_contextual_builtin_declaration(
        std::string_view name,const TypeRef& target,ArenaLimits limits);
TypeRef contextual_builtin_target(const TypeBuilderCore& builder,AnnotationSiteKind site,
        std::size_t index,std::string_view name,ArenaLimits limits);
TypeRef contextual_builtin_target(const TypeView& view,std::string_view name,ArenaLimits);
TypeRef contextual_builtin_target(const MemberView& view,std::string_view name,ArenaLimits limits);
// Native application of an already resolved builtin name and indexed typed
// arguments. Not lexical lookup, a public PSM descriptor, or source duplicate
// annotation checking. Unsupported names never fall back to custom metadata.
void lower_builtin_annotation(TypeBuilderCore& builder,AnnotationSiteKind site,std::size_t index,
        std::string_view name,const std::vector<AnnotationArgument>& args,ArenaLimits limits);
// Capture explicit typed arguments without pretending to recover original
// lexical spelling. Unrepresentable values retain an explicit unknown map.
std::optional<AnnotationLexicalValues> format_builtin_arguments(const TypeBuilderCore& builder,
        AnnotationSiteKind site,std::size_t index,std::string_view name,const std::vector<AnnotationArgument>& args,ArenaLimits limits);
void apply_builtin_annotation(TypeBuilderCore& builder,AnnotationSiteKind site,std::size_t index,
        std::string_view name,const std::vector<AnnotationArgument>& args,ArenaLimits limits);
// Native adapter for fully evaluated, unquoted literal strings. No source
// expression evaluation, public AnnotationDescriptor mapping or synthetic ANY.
// Resolve every argument before invoking the common typed application path.
std::vector<AnnotationArgument> resolve_builtin_arguments(const TypeBuilderCore& builder,
        AnnotationSiteKind site,std::size_t index,std::string_view name,const AnnotationLexicalValues& values,
        ArenaLimits limits,std::size_t steps=1000000);
void apply_builtin_lexical_annotation(TypeBuilderCore& builder,AnnotationSiteKind site,std::size_t index,
        std::string_view name,const AnnotationLexicalValues& values,ArenaLimits limits,std::size_t steps=1000000);
} // namespace dds::xtypes::detail
