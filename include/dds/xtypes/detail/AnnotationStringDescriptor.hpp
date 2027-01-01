// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "NameValidation.hpp"
#include "AnnotationLiteral.hpp"
#include "AnnotationAttachments.hpp"
#include "TypeRef.hpp"
#include <map>

namespace dds::xtypes::detail {
class AnnotationStringDescriptor;
namespace binding_candidate {
enum class Status;
Status restore_builtin(const BuiltinOccurrenceRef&,AnnotationStringDescriptor&,ArenaLimits,const TypeRef&);
}
// Native lexical staging; not the public PSM.
enum class AnnotationStringCheck { Consistent, Inconsistent, UnsupportedLiteral };
enum class AnnotationStringComparison { Equal, NotEqual, TypeComparisonRequired };
class AnnotationStringDescriptor final {
public:
    using Declaration=std::shared_ptr<const AnnotationDeclaration>;
    using Values=AnnotationLexicalValues;
    AnnotationStringDescriptor()=default;
    explicit AnnotationStringDescriptor(Declaration type):type_(std::move(type)) {}
    Declaration type() const noexcept {return type_;}
    void set_type(Declaration type) noexcept {type_=std::move(type);schema_=TypeRef{};contextual_projection_=false;retained_builtin_=false;}
    // Native occurrence-domain projection, never a generic IDL any schema.
    bool is_contextual_builtin_projection() const noexcept {return contextual_projection_;}
    // Only canonical builtin reflection establishes declaration provenance.
    // The public-in-detail restore flag alone is not evidence of that origin.
    bool has_retained_builtin_signature() const noexcept {return retained_builtin_ && bool(type_);}
    TypeRef type_ref() const {return schema_?schema_:type_?annotation_type_ref(*type_):TypeRef{};}
    // Own the complete schema snapshot here; the lower-layer declaration
    // adapter intentionally has no metadata back-reference (no ownership cycle).
    void set_type_ref(const TypeRef& type) {
        if (!type) {set_type({});return;}
        auto next=std::make_shared<const AnnotationDeclaration>(type.arena(),type.node());
        type_.swap(next);schema_=type;contextual_projection_=false;retained_builtin_=false;
    }
    const Values& values() const & noexcept {return values_;}
    const Values& values() const && = delete;
    void set_value(std::string_view name,std::string_view literal) {
        if (name.size()>max_name_bytes || literal.size()>max_annotation_literal_bytes) throw std::length_error("annotation descriptor string bound");
        if (!valid_utf8_no_nul(name) || !valid_utf8_no_nul(literal)) throw std::invalid_argument("annotation descriptor UTF-8");
        const auto found=values_.find(name);
        if (found==values_.end()) {
            if (values_.size()>=max_annotation_descriptor_entries) throw std::length_error("annotation descriptor entry budget");
            values_.emplace(std::string(name),std::string(literal));
        } else {std::string next(literal);found->second.swap(next);}
    }
    bool erase_value(std::string_view name) {
        const auto found=values_.find(name);if (found==values_.end()) return false;
        values_.erase(found);return true;
    }
    void copy_from(const AnnotationStringDescriptor& other) {
        AnnotationStringDescriptor next(other);type_.swap(next.type_);std::swap(schema_,next.schema_);values_.swap(next.values_);
        std::swap(contextual_projection_,next.contextual_projection_);std::swap(retained_builtin_,next.retained_builtin_);
    }
    // Independent declarations require the future normative type comparator.
    AnnotationStringComparison compare(const AnnotationStringDescriptor* other) const {
        if (!other || values_!=other->values_ || bool(type_)!=bool(other->type_)) return AnnotationStringComparison::NotEqual;
        const auto a=type_ref(),b=other->type_ref();
        if (a || b) return a.same_snapshot(b)?AnnotationStringComparison::Equal:AnnotationStringComparison::TypeComparisonRequired;
        return type_==other->type_?AnnotationStringComparison::Equal:AnnotationStringComparison::TypeComparisonRequired;
    }
    AnnotationStringCheck check(std::size_t steps=1000000) const {
        try {(void)resolve_arguments(steps);return AnnotationStringCheck::Consistent;}
        catch (const UnsupportedAnnotationLiteral&) {return AnnotationStringCheck::UnsupportedLiteral;}
        catch (const std::invalid_argument&) {return AnnotationStringCheck::Inconsistent;}
        catch (const std::out_of_range&) {return AnnotationStringCheck::Inconsistent;}
    }
    // Restore only known lexical provenance, never invent omitted attributes.
    static AnnotationStringDescriptor restore(Declaration type,const Values& values,const TypeRef& schema={},
            bool contextual_projection=false) {
        AnnotationStringDescriptor result(std::move(type));
        if (schema) {
            if (!result.type_ || !annotation_type_ref(*result.type_).same_node(schema))
                throw std::invalid_argument("annotation descriptor schema identity");
            result.schema_=schema;
        }
        for (const auto& entry:values) result.set_value(entry.first,entry.second);
        result.contextual_projection_=contextual_projection;
        return result;
    }
    // Legacy lower-layer tokens carry only the declaration and lexical map.
    // They must not silently discard metadata from a full schema reference.
    ResolvedLexicalAnnotation resolve_application(std::size_t steps=1000000) const {
        if (schema_ && schema_.metadata()) throw std::logic_error("schema-aware annotation application required");
        return resolve_token(steps);
    }
    std::pair<ResolvedLexicalAnnotation,TypeRef> resolve_with_schema(std::size_t steps=1000000) const {
        auto token=resolve_token(steps);
        return {std::move(token),type_ref()};
    }
private:
    friend binding_candidate::Status binding_candidate::restore_builtin(const BuiltinOccurrenceRef&,AnnotationStringDescriptor&,ArenaLimits,const TypeRef&);
    ResolvedLexicalAnnotation resolve_token(std::size_t steps) const {
        auto args=parse_explicit(steps);
        auto resolved=type_->apply(args,AnnotationOmissionPolicy::XTypes13);
        auto lexical=std::make_shared<const Values>(values_);
        return ResolvedLexicalAnnotation(std::make_shared<const AppliedAnnotation>(
            AppliedAnnotation{type_,std::move(resolved),std::move(lexical)}));
    }
public:
    // Only explicit arguments are returned; the declaration supplies defaults.
    std::vector<AnnotationArgument> resolve_arguments(std::size_t steps=1000000) const {
        auto result=parse_explicit(steps);
        (void)type_->apply(result,AnnotationOmissionPolicy::XTypes13);return result;
    }
private:
    std::vector<AnnotationArgument> parse_explicit(std::size_t steps) const {
        if (!type_) throw std::invalid_argument("nil annotation type");
        std::vector<AnnotationArgument> result;result.reserve(values_.size());
        const auto& params=type_->parameters();bool unsupported=false;
        for (const auto& entry:values_) {
            std::size_t index=0;
            for (;index<params.size();++index) {debit(steps);if (params[index].name==entry.first) break;}
            if (index==params.size()) throw std::invalid_argument("unknown annotation attribute");
            try {
                auto value=AnnotationLiteral::parse_parameter(*type_,index,entry.second,steps);
                std::size_t bytes=1024*1024;
                type_->validate_argument(index,value,bytes,steps);
                result.push_back({index,std::move(value)});
            } catch (const UnsupportedAnnotationLiteral&) {unsupported=true;}
        }
        if (unsupported) throw UnsupportedAnnotationLiteral();
        return result;
    }
    static void debit(std::size_t& steps) {
        if (!steps) throw std::length_error("annotation descriptor work budget");
        --steps;
    }
    Declaration type_;
    TypeRef schema_;
    Values values_;
    bool contextual_projection_=false;
    bool retained_builtin_=false;
};
} // namespace dds::xtypes::detail
