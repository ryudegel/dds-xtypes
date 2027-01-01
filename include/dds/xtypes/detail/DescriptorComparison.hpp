// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "NameValidation.hpp"
#include "DescriptorProperties.hpp"
#include "AnnotationStringDescriptor.hpp"
#include "BuiltinCatalog.hpp"

namespace dds::xtypes::detail {
// Table 50/53 property projection comparison. Unknown annotation provenance,
// unprojected native fields and unsupported kinds prevent a claim of normative
// equality; a definite projected mismatch can still be reported.
enum class DescriptorComparisonResult { EqualSubset, NotEqual, Unavailable };
// A decision on a fully supported projection, not a conversion of every
// EqualSubset result into true. Unsupported provenance remains explicit.
enum class EqualityDecision { Equal, NotEqual, Unavailable };
class DescriptorComparison final {
public:
    explicit DescriptorComparison(std::size_t steps=1000000):remaining_(steps) {}
    DescriptorComparisonResult types(const TypeRef& a,const TypeRef& b);
    DescriptorComparisonResult descriptors(const TypeDescriptorProperties& a,const TypeDescriptorProperties& b);
    DescriptorComparisonResult members(const MemberDescriptorProperties& a,const MemberDescriptorProperties& b);
    DescriptorComparisonResult annotations(const AnnotationStringDescriptor& a,const AnnotationStringDescriptor& b);
    DescriptorComparisonResult member_views(const MemberView& a,const MemberView& b);
    EqualityDecision type_equality(const TypeRef& a,const TypeRef& b);
    EqualityDecision type_descriptor_equality(const TypeDescriptorProperties& a,const TypeDescriptorProperties& b);
    EqualityDecision member_descriptor_equality(const MemberDescriptorProperties& a,const MemberDescriptorProperties& b);
    EqualityDecision annotation_equality(const AnnotationStringDescriptor& a,const AnnotationStringDescriptor& b);
    // §7.5.2.6.3: member-local properties alone are insufficient. Compare
    // the declaring type too, with the same cycle and work-budget state.
    EqualityDecision member_equality(const MemberView& a,const MemberView& b);
    std::size_t remaining_steps() const noexcept {return remaining_;}
private:
    using Key=std::tuple<TypeArena::Ref,DeclarationMetadata::Ref,NodeId>;
    static Key key(const TypeRef& t) {return {t.arena(),t.metadata(),t.node()};}
    void reset(bool complete=false) {seen_.clear();work_.clear();unavailable_=false;complete_=complete;}
    static EqualityDecision decision(DescriptorComparisonResult result) noexcept {
        if (result==DescriptorComparisonResult::NotEqual) return EqualityDecision::NotEqual;
        return result==DescriptorComparisonResult::Unavailable?EqualityDecision::Unavailable:EqualityDecision::Equal;
    }
    bool annotation_properties(const AnnotationStringDescriptor& a,const AnnotationStringDescriptor& b);
    void debit(std::size_t count=1) {
        if (count>remaining_) throw std::length_error("descriptor comparison budget");
        remaining_-=count;
    }
    template<class T> bool sequence(const T& a,const T& b) {
        debit();if (a.size()!=b.size()) return false;debit(a.size());return a==b;
    }
    bool enqueue(const TypeRef& a,const TypeRef& b);
    bool link(const DescriptorTypeLink& a,const DescriptorTypeLink& b);
    bool properties(const TypeDescriptorProperties& a,const TypeDescriptorProperties& b);
    bool properties(const MemberDescriptorProperties& a,const MemberDescriptorProperties& b);
    // Exact native flags are not a complete source-annotation projection.
    void flags(const CollectionFlags& a,const CollectionFlags& b);
    bool annotation_maps(const AnnotationAttachments::List& a,const AnnotationAttachments::List& b,
            const TypeRef& owner_a,const TypeRef& owner_b);
    static bool enum_backed_builtin_projection(BuiltinParameterForm form) noexcept {
        switch (form) {
        case BuiltinParameterForm::AutoId:case BuiltinParameterForm::Extensibility:
        case BuiltinParameterForm::TryConstruct:case BuiltinParameterForm::Verbatim:return true;
        default:return false;
        }
    }
    // Restrict the exception to the exact, fully materialized catalog
    // annotation schema. Ordinary enums, aliases and modified builtin
    // signatures still use the conservative general comparison. Reuse the
    // same catalog and exact comparator as builtin application validation.
    bool canonical_enum_builtin(const TypeRef& a,const TypeRef& b);
    static bool fixed_builtin_projection(BuiltinParameterForm form) noexcept {
        switch (form) {
        case BuiltinParameterForm::Empty:case BuiltinParameterForm::Boolean:
        case BuiltinParameterForm::String:case BuiltinParameterForm::UInt16:
        case BuiltinParameterForm::UInt32:case BuiltinParameterForm::Topic:
        case BuiltinParameterForm::RepresentationBits:return true;
        default:return enum_backed_builtin_projection(form);
        }
    }
    bool builtin_maps(const BuiltinOccurrences& a,const BuiltinOccurrences& b,
            bool enumerated_projection=false,bool enum_value=false,bool contextual=false);
    // Compare the observable indexed annotation sequence, not the native
    // absolute ordinal. Both categories have increasing, disjoint ordinals.
    // Unknown historical mixed order is not evidence of equality. Scan
    // once, sharing the comparison budget, rather than repeatedly selecting
    // a merged index (which would be quadratic).
    bool mixed_order(const AnnotationAttachments::List& ac,const BuiltinOccurrences& ab,
            const AnnotationAttachments::List& bc,const BuiltinOccurrences& bb);
    template<class View> bool retained_annotations(const View& a,const View& b,const TypeRef& owner_a,const TypeRef& owner_b,
            bool enumerated_projection=false,bool enum_value=false,bool contextual=false) {
        const auto& ac=a.custom_annotations();const auto& bc=b.custom_annotations();
        const auto& ab=a.builtin_occurrences();const auto& bb=b.builtin_occurrences();
        return annotation_maps(ac,bc,owner_a,owner_b) && builtin_maps(ab,bb,enumerated_projection,enum_value,contextual) && mixed_order(ac,ab,bc,bb);
    }
    static bool contextual_value_name(std::string_view name) noexcept {
        return name=="default" || name=="min" || name=="max" || name=="range";
    }
    // Prove that the retained lexical sequence explains every direct default
    // and range sidecar at this site. This is a checked projection, not a
    // claim to reconstruct source annotations from evaluated native values.
    bool contextual_site_projection(const TypeRef& owner,AnnotationSiteKind kind,std::size_t index=0);
    // Resolve only retained, bounded lexical arguments against the canonical
    // builtin declaration. This does not reconstruct source expressions.
    std::optional<std::vector<AnnotationValue>> retained_builtin_values(const BuiltinOccurrence& occurrence,
            std::size_t max_arguments) {
        if (!occurrence.lexical || occurrence.lexical->size()>max_arguments) return {};
        debit(512);
        const auto schema=make_builtin_declaration(occurrence.name,{{8,8},128,32,512},{4,1024,128});
        std::vector<AnnotationArgument> args;
        for (const auto& entry:*occurrence.lexical) {
            if (entry.first.size()>max_name_bytes || entry.second.size()>max_annotation_literal_bytes) return {};
            debit(entry.first.size());
            const auto& params=schema->parameters();
            std::size_t param=0;
            for (;param<params.size();++param) {debit();if (params[param].name==entry.first) break;}
            if (param==params.size()) return {};
            auto value=AnnotationLiteral::parse_parameter(*schema,param,entry.second,remaining_);
            args.push_back({param,std::move(value)});
        }
        return schema->apply(args,AnnotationOmissionPolicy::Idl42);
    }
    // XTypes 1.3 Table 21 and IDL 4.2 8.3.3.5: prove that retained
    // text annotations explain the actual ordered verbatim and unit sidecar.
    // Native-only, ambiguous, inapplicable and stale occurrences stay unknown.
    bool text_projection(const TypeRef& owner,AnnotationSiteKind kind,std::size_t index=0);
    // XTypes 1.3 7.3.1.2.1.15/16: direct topic and representation
    // declarations can explain usage metadata. Enclosing module constraints
    // are not reconstructible from this owner; do not infer their origin.
    bool usage_projection(const TypeRef& owner);
    // Metadata ownership is arena-wide, but equality is scoped to the
    // compared declaration closure. Keep the existing conservative decision
    // for relevant retained facts; never let an unrelated node poison it.
    bool site_sidecars(const TypeRef& owner,AnnotationSiteKind kind,std::size_t index=0,
            bool annotations_compared=false);
    bool type_sidecars(const TypeRef& owner,bool annotations_compared=false,bool enumerated_verified=false,bool contextual=false);
    bool member_sidecars(const MemberView& member,bool contextual=false);
    // An independent enum/bitmask can be compared when every relevant
    // resolved fact is either a descriptor property, a standard implicit
    // value or is explained by a retained builtin occurrence. Do not guess
    // lost source annotations from arbitrary native values/positions.
    bool enumerated_integer(const BuiltinOccurrence& occurrence,std::int64_t expected,bool signed_value);
    bool enumerated_root_projection(const TypeRef& owner,std::uint32_t bound,Extensibility ext,bool mask);
    bool enumerated_projection(const TypeRef& owner);
    // Member comparison does not compare unrelated siblings/containing types.
    bool member_properties(const MemberView& a,const MemberView& b);
    bool node(const TypeRef& a,const TypeRef& b);
    DescriptorComparisonResult finish();
    std::size_t remaining_;
    bool unavailable_=false,complete_=false;
    std::set<std::pair<Key,Key>> seen_;
    std::vector<std::pair<TypeRef,TypeRef>> work_;
};
} // namespace dds::xtypes::detail
