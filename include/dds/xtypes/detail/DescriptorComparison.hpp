#pragma once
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
    DescriptorComparisonResult types(const TypeRef& a,const TypeRef& b) {
        reset();return enqueue(a,b)?finish():DescriptorComparisonResult::NotEqual;
    }
    DescriptorComparisonResult descriptors(const TypeDescriptorProperties& a,const TypeDescriptorProperties& b) {
        reset();return properties(a,b)?finish():DescriptorComparisonResult::NotEqual;
    }
    DescriptorComparisonResult members(const MemberDescriptorProperties& a,const MemberDescriptorProperties& b) {
        reset();return properties(a,b)?finish():DescriptorComparisonResult::NotEqual;
    }
    DescriptorComparisonResult annotations(const AnnotationStringDescriptor& a,const AnnotationStringDescriptor& b) {
        reset();return annotation_properties(a,b)?finish():DescriptorComparisonResult::NotEqual;
    }
    DescriptorComparisonResult member_views(const MemberView& a,const MemberView& b) {
        reset();debit();if (a.same_declaration(b) && a.index()==b.index()) return DescriptorComparisonResult::EqualSubset;
        if (a.site().kind==AnnotationSiteKind::Discriminator || b.site().kind==AnnotationSiteKind::Discriminator ||
            a.site().kind==AnnotationSiteKind::Bitfield || b.site().kind==AnnotationSiteKind::Bitfield)
            return DescriptorComparisonResult::Unavailable;
        try {return member_properties(a,b)?finish():DescriptorComparisonResult::NotEqual;}
        catch (const UnsupportedAnnotationLiteral&) {return DescriptorComparisonResult::Unavailable;}
        catch (const std::overflow_error&) {return DescriptorComparisonResult::Unavailable;}
        catch (const std::invalid_argument&) {return DescriptorComparisonResult::Unavailable;}
    }
    EqualityDecision type_equality(const TypeRef& a,const TypeRef& b) {
        reset(true);return decision(enqueue(a,b)?finish():DescriptorComparisonResult::NotEqual);
    }
    EqualityDecision type_descriptor_equality(const TypeDescriptorProperties& a,const TypeDescriptorProperties& b) {
        reset(true);return decision(properties(a,b)?finish():DescriptorComparisonResult::NotEqual);
    }
    EqualityDecision member_descriptor_equality(const MemberDescriptorProperties& a,const MemberDescriptorProperties& b) {
        reset(true);return decision(properties(a,b)?finish():DescriptorComparisonResult::NotEqual);
    }
    EqualityDecision annotation_equality(const AnnotationStringDescriptor& a,const AnnotationStringDescriptor& b) {
        reset(true);return decision(annotation_properties(a,b)?finish():DescriptorComparisonResult::NotEqual);
    }
    // §7.5.2.6.3: member-local properties alone are insufficient. Compare
    // the declaring type too, with the same cycle and work-budget state.
    EqualityDecision member_equality(const MemberView& a,const MemberView& b) {
        reset(true);debit();
        if (a.same_declaration(b) && a.index()==b.index()) return EqualityDecision::Equal;
        if (a.site().kind!=b.site().kind || a.index()!=b.index()) return EqualityDecision::NotEqual;
        if (!enqueue(a.declaring_type(),b.declaring_type())) return EqualityDecision::NotEqual;
        if (a.site().kind==AnnotationSiteKind::Discriminator || a.site().kind==AnnotationSiteKind::Bitfield) unavailable_=true;
        else try {if (!member_properties(a,b)) return EqualityDecision::NotEqual;}
        catch (const UnsupportedAnnotationLiteral&) {unavailable_=true;}
        catch (const std::overflow_error&) {unavailable_=true;}
        catch (const std::invalid_argument&) {unavailable_=true;}
        return decision(finish());
    }
    std::size_t remaining_steps() const noexcept {return remaining_;}
private:
    using Key=std::tuple<TypeArena::Ref,DeclarationMetadata::Ref,NodeId>;
    static Key key(const TypeRef& t) {return {t.arena(),t.metadata(),t.node()};}
    void reset(bool complete=false) {seen_.clear();work_.clear();unavailable_=false;complete_=complete;}
    static EqualityDecision decision(DescriptorComparisonResult result) noexcept {
        if (result==DescriptorComparisonResult::NotEqual) return EqualityDecision::NotEqual;
        return result==DescriptorComparisonResult::Unavailable?EqualityDecision::Unavailable:EqualityDecision::Equal;
    }
    bool annotation_properties(const AnnotationStringDescriptor& a,const AnnotationStringDescriptor& b) {
        debit();if (bool(a.type())!=bool(b.type()) || a.values().size()!=b.values().size()) return false;
        auto it=b.values().begin();for (const auto& entry:a.values()) {
            if (!sequence(entry.first,it->first) || !sequence(entry.second,it->second)) return false;
            ++it;
        }
        // IDL 4.2 §§8.3.1.5, 8.3.3.1–4 define one declaration per
        // contextual builtin, independently of the constant domain at its
        // application site. The retained canonical signature and exact map
        // prove descriptor equality, not equality of native domain schemas.
        if (complete_ && (a.is_contextual_builtin_projection() || b.is_contextual_builtin_projection())) {
            if (a.type() && b.type() && !sequence(a.type()->name(),b.type()->name())) return false;
            if (a.has_retained_builtin_signature() && b.has_retained_builtin_signature()) return true;
            unavailable_=true;return true;
        }
        const auto l=a.type_ref(),r=b.type_ref();
        if (l && r) {if (!enqueue(l,r)) return false;}
        else if (a.type()!=b.type() || (complete_ && a.type())) unavailable_=true;
        return true;
    }
    void debit(std::size_t count=1) {
        if (count>remaining_) throw std::length_error("descriptor comparison budget");
        remaining_-=count;
    }
    template<class T> bool sequence(const T& a,const T& b) {
        debit();if (a.size()!=b.size()) return false;debit(a.size());return a==b;
    }
    bool enqueue(const TypeRef& a,const TypeRef& b) {
        debit();if (!a || !b) return bool(a)==bool(b);
        if (a.same_snapshot(b)) return true;
        if (seen_.emplace(key(a),key(b)).second) work_.emplace_back(a,b);
        return true;
    }
    bool link(const DescriptorTypeLink& a,const DescriptorTypeLink& b) {
        debit();if (!a.valid() || !b.valid()) {unavailable_=true;return true;}
        if (a.present()!=b.present()) return false;
        if (!a.present()) return true;
        if (a.type && b.type) return enqueue(a.type,b.type);
        if (a.implicit && b.implicit) return a.implicit==b.implicit;
        const auto& explicit_type=a.type?a.type:b.type;
        const auto implicit=a.implicit?a.implicit:b.implicit;
        if (binding_kind(explicit_type.spec())!=*implicit) return false;
        // An implicit link denotes an unannotated primitive, not every
        // declaration of that kind. Unrelated arena sidecars are immaterial.
        if (!explicit_type.custom_annotations({explicit_type.node(),AnnotationSiteKind::Type,0}).empty()) return false;
        if (type_sidecars(explicit_type)) unavailable_=true;
        return true;
    }
    bool properties(const TypeDescriptorProperties& a,const TypeDescriptorProperties& b) {
        return a.kind==b.kind && sequence(a.name,b.name) && sequence(a.bound,b.bound) &&
            link(a.base_type,b.base_type) && link(a.discriminator_type,b.discriminator_type) &&
            link(a.element_type,b.element_type) && link(a.key_element_type,b.key_element_type);
    }
    bool properties(const MemberDescriptorProperties& a,const MemberDescriptorProperties& b) {
        if (!sequence(a.name,b.name) || a.id!=b.id || a.index!=b.index || a.default_label!=b.default_label ||
                !sequence(a.label,b.label) || bool(a.default_value)!=bool(b.default_value)) return false;
        if (a.default_value && !sequence(*a.default_value,*b.default_value)) return false;
        return link(a.type,b.type);
    }
    // Exact native flags are not a complete source-annotation projection.
    void flags(const CollectionFlags& a,const CollectionFlags& b) {
        if (a.try_construct!=b.try_construct || a.external!=b.external) unavailable_=true;
        // Nondefault element/key policies without a complete annotation
        // projection are not proven equal by resolved flags alone.
        if (complete_ && (a.try_construct!=TryConstruct::Discard || b.try_construct!=TryConstruct::Discard ||
                a.external || b.external)) unavailable_=true;
    }
    bool annotation_maps(const AnnotationAttachments::List& a,const AnnotationAttachments::List& b,
            const TypeRef& owner_a,const TypeRef& owner_b) {
        debit();if (a.size()!=b.size()) return false;
        for (std::size_t i=0;i<a.size();++i) {
            debit();const auto& x=a[i];const auto& y=b[i];
            if (!sequence(x.declaration->name(),y.declaration->name())) return false;
            const auto lt=annotation_type_ref(*x.declaration,owner_a),rt=annotation_type_ref(*y.declaration,owner_b);
            if (lt && rt) {if (!enqueue(lt,rt)) return false;}
            else unavailable_=true; // a legacy adapter is not a standard type reference
            if (!x.lexical || !y.lexical) {unavailable_=true;continue;}
            if (x.lexical->size()!=y.lexical->size()) return false;
            auto other=y.lexical->begin();for (const auto& entry:*x.lexical) {
                if (!sequence(entry.first,other->first) || !sequence(entry.second,other->second)) return false;
                ++other;
            }
            // Legacy schema references cannot be declared normatively equal by name alone.
        }
        return true;
    }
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
    bool canonical_enum_builtin(const TypeRef& a,const TypeRef& b) {
        const auto& l=std::get<AnnotationSpec>(a.spec());
        const auto& r=std::get<AnnotationSpec>(b.spec());
        if (l.name!=r.name) return false;
        const auto* entry=find_builtin_annotation(l.name);
        if (!entry || !enum_backed_builtin_projection(entry->form)) return false;
        const std::size_t count=entry->form==BuiltinParameterForm::Verbatim?3u:1u;
        if (l.parameters.size()!=count || r.parameters.size()!=count) return false;
        // Fixed small schema construction has an explicit independent limit
        // and conservative shared work charge; no global cache or retained
        // duplicate schema. Exact comparison consumes the remaining budget.
        debit(512);
        const auto schema=make_builtin_declaration(entry->name,{{8,8},128,32,512},{4,512,128});
        const auto canonical=annotation_type_ref(*schema);
        ResolvedTypeComparison left(remaining_);
        const bool left_equal=left.compare(a,canonical);remaining_=left.remaining_steps();
        if (!left_equal) return false;
        ResolvedTypeComparison right(remaining_);
        const bool right_equal=right.compare(b,canonical);remaining_=right.remaining_steps();
        return right_equal;
    }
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
            bool enumerated_projection=false,bool enum_value=false,bool contextual=false) {
        debit();
        if (a.size()!=b.size()) {if (enumerated_projection) return false;unavailable_=true;return true;}
        for (std::size_t i=0;i<a.size();++i) {
            debit();const auto& l=*a[i];const auto& r=*b[i];
            if (!sequence(l.name,r.name)) return false;
            // These fixed catalog forms have complete supported canonical
            // type projections. A catalog name identifies the same schema
            // used by get_annotation; no per-occurrence arena is needed.
            // Contextual any/range signatures remain unknown.
            const auto* entry=find_builtin_annotation(l.name);
            // For a verified enum literal, @value names the same standard
            // builtin on both sides. Its retained map has already been checked
            // against the Int32 literal value. This does not expose a generic
            // ANY DynamicType or prove arbitrary contextual descriptor equality.
            if (!entry || (!fixed_builtin_projection(entry->form) && !(enum_value && l.name=="value") &&
                    !(contextual && contextual_value_name(l.name)))) unavailable_=true;
            if (!l.lexical || !r.lexical) {unavailable_=true;continue;}
            if (l.lexical->size()!=r.lexical->size()) return false;
            if (l.lexical->size()>1024) unavailable_=true;
            auto other=r.lexical->begin();for (const auto& e:*l.lexical) {
                if (!sequence(e.first,other->first) || !sequence(e.second,other->second)) return false;
                if (e.first.size()>256 || e.second.size()>256) unavailable_=true;
                ++other;
            }
        }
        return true;
    }
    // Compare the observable indexed annotation sequence, not the native
    // absolute ordinal. Both categories have increasing, disjoint ordinals.
    // Unknown historical mixed order is not evidence of equality. Scan
    // once, sharing the comparison budget, rather than repeatedly selecting
    // a merged index (which would be quadratic).
    bool mixed_order(const AnnotationAttachments::List& ac,const BuiltinOccurrences& ab,
            const AnnotationAttachments::List& bc,const BuiltinOccurrences& bb) {
        debit();
        if (ac.size()!=bc.size() || ab.size()!=bb.size() || ac.empty() || ab.empty()) return true;
        if (!ac.front().order || !ab.front()->order || !bc.front().order || !bb.front()->order) {
            unavailable_=true;return true;
        }
        std::size_t ci=0,bi=0,cj=0,bj=0;
        while (ci<ac.size() || bi<ab.size()) {
            debit();
            const bool left=ci==ac.size() || (bi<ab.size() && *ab[bi]->order<*ac[ci].order);
            const bool right=cj==bc.size() || (bj<bb.size() && *bb[bj]->order<*bc[cj].order);
            if (left!=right) {
                const auto& ln=left?ab[bi]->name:ac[ci].declaration->name();
                const auto& rn=right?bb[bj]->name:bc[cj].declaration->name();
                if (!sequence(ln,rn)) return false;
                // Native-only attachments can use a reserved builtin name;
                // category identity alone cannot disprove standard equality.
                unavailable_=true;
            }
            if (left) ++bi;else ++ci;
            if (right) ++bj;else ++cj;
        }
        return true;
    }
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
    bool contextual_site_projection(const TypeRef& owner,AnnotationSiteKind kind,std::size_t index=0) {
        if (!complete_) return false;
        const bool alias=kind==AnnotationSiteKind::Type && std::holds_alternative<AliasSpec>(owner.spec());
        if (!alias && kind!=AnnotationSiteKind::StructMember && kind!=AnnotationSiteKind::UnionBranch) return false;
        debit();const auto metadata=owner.metadata();
        const MemberDefaultSite site{owner.node(),index};
        const auto target=alias?std::get<AliasSpec>(owner.spec()).base:member_default_target(owner.spec(),site).type;
        const AnnotationValue* actual_default=nullptr;const NumericRange* actual_range=nullptr;
        if (metadata) {
            const auto& p=metadata->parts();
            if (p.defaults) actual_default=alias?p.defaults->explicit_alias(owner.node()):p.defaults->explicit_at(site);
            if (p.ranges) actual_range=alias?p.ranges->declared_alias(owner.node()):p.ranges->declared_member(site);
        }
        std::optional<AnnotationValue> expected_default;NumericRange expected_range;
        try {
            for (const auto& occurrence:owner.builtin_occurrences({owner.node(),kind,index})) {
                debit();const auto& o=*occurrence;
                if (!contextual_value_name(o.name)) continue;
                if (!o.lexical || o.lexical->size()!=(o.name=="range"?2u:1u)) return false;
                const auto parse=[&](const char* key)->AnnotationValue {
                    const auto it=o.lexical->find(key);
                    if (it==o.lexical->end() || it->second.size()>256) throw std::invalid_argument("contextual lexical projection");
                    auto value=AnnotationLiteral::parse(*owner.arena(),target,it->second,remaining_);
                    std::size_t bytes=1024;
                    AnnotationDeclaration::validate_constant(*owner.arena(),target,value,bytes,remaining_);
                    return value;
                };
                if (o.name=="default") expected_default=parse("value");
                else {
                    if (o.name=="range") {expected_range.min=parse("min");expected_range.max=parse("max");}
                    else if (o.name=="min") expected_range.min=parse("value");
                    else expected_range.max=parse("value");
                    validate_numeric_range(*owner.arena(),target,expected_range,remaining_);
                }
            }
            if (bool(expected_default)!=bool(actual_default) ||
                    (actual_default && *expected_default!=*actual_default)) return false;
            const bool has_range=bool(expected_range.min) || bool(expected_range.max);
            return has_range==bool(actual_range) && (!actual_range ||
                (expected_range.min==actual_range->min && expected_range.max==actual_range->max));
        } catch (const UnsupportedAnnotationLiteral&) {return false;}
        catch (const std::invalid_argument&) {return false;}
        catch (const std::overflow_error&) {return false;}
    }
    // Resolve only retained, bounded lexical arguments against the canonical
    // builtin declaration. This does not reconstruct source expressions.
    std::optional<std::vector<AnnotationValue>> retained_builtin_values(const BuiltinOccurrence& occurrence,
            std::size_t max_arguments) {
        if (!occurrence.lexical || occurrence.lexical->size()>max_arguments) return {};
        debit(512);
        const auto schema=make_builtin_declaration(occurrence.name,{{8,8},128,32,512},{4,1024,128});
        std::vector<AnnotationArgument> args;
        for (const auto& entry:*occurrence.lexical) {
            if (entry.first.size()>256 || entry.second.size()>256) return {};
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
    bool text_projection(const TypeRef& owner,AnnotationSiteKind kind,std::size_t index=0) {
        const AnnotationSite site{owner.node(),kind,index};
        const auto metadata=owner.metadata();
        const auto* actual=metadata && metadata->parts().builtin?metadata->parts().builtin->text_at(site):nullptr;
        // Decoded hash_id is not evidence of an equivalent source occurrence.
        if (actual && actual->decoded_hash_id()) return false;
        std::size_t count=0;bool unit_seen=false;
        try {
            for (const auto& occurrence:owner.builtin_occurrences(site)) {
                debit();const auto& o=*occurrence;
                if (o.name=="unit") {
                    const bool supported_site=(kind==AnnotationSiteKind::Type && std::holds_alternative<AliasSpec>(owner.spec())) ||
                        kind==AnnotationSiteKind::StructMember || kind==AnnotationSiteKind::UnionBranch;
                    if (!supported_site || unit_seen || !actual || !actual->unit()) return false;
                    const auto target=kind==AnnotationSiteKind::Type?std::get<AliasSpec>(owner.spec()).base:
                        member_default_target(owner.spec(),{owner.node(),index}).type;
                    const auto resolved=resolve_alias_node(target,[&](NodeId node)->const TypeSpec& {return owner.arena()->at(node);},remaining_);
                    const auto target_kind=binding_kind(owner.arena()->at(resolved));
                    if (!is_primitive(target_kind) && target_kind!=Kind::String8 && target_kind!=Kind::String16 && target_kind!=Kind::Enum) return false;
                    const auto values=retained_builtin_values(o,1);
                    if (!values || !sequence(*actual->unit(),std::get<std::string>((*values)[0]))) return false;
                    unit_seen=true;
                } else if (o.name=="verbatim") {
                    if (!actual || count>=actual->verbatim().size()) return false;
                    const auto values=retained_builtin_values(o,3);
                    if (!values) return false;
                    const auto& item=actual->verbatim()[count++];
                    if (!sequence(item.language,std::get<std::string>((*values)[0])) ||
                        item.placement!=static_cast<VerbatimPlacement>(std::get<std::int64_t>((*values)[1])) ||
                        !sequence(item.text,std::get<std::string>((*values)[2]))) return false;
                }
            }
            return actual?unit_seen==bool(actual->unit()) && count==actual->verbatim().size() && (unit_seen || count!=0):!unit_seen && count==0;
        } catch (const UnsupportedAnnotationLiteral&) {return false;}
        catch (const std::invalid_argument&) {return false;}
        catch (const std::overflow_error&) {return false;}
    }
    // XTypes 1.3 7.3.1.2.1.15/16: direct topic and representation
    // declarations can explain usage metadata. Enclosing module constraints
    // are not reconstructible from this owner; do not infer their origin.
    bool usage_projection(const TypeRef& owner) {
        const auto metadata=owner.metadata();
        const TypeUsageMetadata empty{};
        const auto& actual=metadata && metadata->parts().usage?metadata->parts().usage->at(owner.node()):empty;
        if (actual.representations.enclosing!=all_representations) return false;
        bool topic_seen=false,representation_seen=false;
        try {
            for (const auto& occurrence:owner.builtin_occurrences({owner.node(),AnnotationSiteKind::Type,0})) {
                debit();const auto& o=*occurrence;
                if (o.name=="topic") {
                    if (topic_seen || !actual.topic || !topic_eligible(owner.spec())) return false;
                    const auto values=retained_builtin_values(o,2);
                    if (!values) return false;
                    const TopicAnnotation expected{std::get<std::string>((*values)[0]),std::get<std::string>((*values)[1])};
                    validate_topic_annotation(expected);
                    if (!sequence(expected.name,actual.topic->name) || !sequence(expected.platform,actual.topic->platform)) return false;
                    topic_seen=true;
                } else if (o.name=="data_representation") {
                    if (representation_seen || !actual.representations.declared || !o.lexical || o.lexical->size()!=1) return false;
                    const auto found=o.lexical->find("allowed_kinds");
                    if (found==o.lexical->end() || found->second.size()>256) return false;
                    debit(found->first.size());
                    const auto mask=AnnotationLiteral::parse_representation_mask(found->second,remaining_);
                    if (std::get<std::uint64_t>(mask)!=*actual.representations.declared) return false;
                    representation_seen=true;
                }
            }
            return topic_seen==bool(actual.topic) && representation_seen==bool(actual.representations.declared);
        } catch (const UnsupportedAnnotationLiteral&) {return false;}
        catch (const std::invalid_argument&) {return false;}
        catch (const std::overflow_error&) {return false;}
    }
    // Metadata ownership is arena-wide, but equality is scoped to the
    // compared declaration closure. Keep the existing conservative decision
    // for relevant retained facts; never let an unrelated node poison it.
    bool site_sidecars(const TypeRef& owner,AnnotationSiteKind kind,std::size_t index=0,
            bool annotations_compared=false) {
        const auto metadata=owner.metadata();if (!metadata) return false;
        debit();const AnnotationSite site{owner.node(),kind,index};
        const auto& p=metadata->parts();
        // At projected sites retained_annotations checks both categories.
        // Other sites and source-only details remain conservative.
        if ((kind==AnnotationSiteKind::CollectionElement || kind==AnnotationSiteKind::MapKey) &&
            p.ranges && p.ranges->declared_collection(site)) return true;
        if (annotations_compared && complete_) return !text_projection(owner,kind,index);
        return (!annotations_compared && (!owner.custom_annotations(site).empty() || !owner.builtin_occurrences(site).empty())) ||
            (p.builtin && p.builtin->text_at(site));
    }
    bool type_sidecars(const TypeRef& owner,bool annotations_compared=false,bool enumerated_verified=false,bool contextual=false) {
        const auto metadata=owner.metadata();if (!metadata) return false;
        if (site_sidecars(owner,AnnotationSiteKind::Type,0,annotations_compared)) return true;
        const auto& p=metadata->parts();const auto id=owner.node();
        if (complete_ && annotations_compared) {
            if (!usage_projection(owner)) return true;
        } else if (p.usage) {
            debit();const auto& u=p.usage->at(id);
            if (u.topic || u.representations.declared || u.representations.enclosing!=all_representations) return true;
        }
        switch (binding_kind(owner.spec())) {
        case Kind::Alias:
            debit();return site_sidecars(owner,AnnotationSiteKind::AliasBase) ||
                (!contextual && ((p.defaults && p.defaults->explicit_alias(id)) || (p.ranges && p.ranges->declared_alias(id))));
        case Kind::Map:
            if (site_sidecars(owner,AnnotationSiteKind::MapKey)) return true;
            [[fallthrough]];
        case Kind::Array:case Kind::Sequence:
            return site_sidecars(owner,AnnotationSiteKind::CollectionElement);
        case Kind::Union:return site_sidecars(owner,AnnotationSiteKind::Discriminator);
        case Kind::Enum:
            debit();return !enumerated_verified && p.builtin && p.builtin->enum_setting(id).present();
        default:return false; // member sites are checked separately below
        }
    }
    bool member_sidecars(const MemberView& member,bool contextual=false) {
        const auto owner=member.declaring_type();const auto site=member.site();
        if (site_sidecars(owner,site.kind,site.index,true)) return true;
        const auto metadata=owner.metadata();if (!metadata) return false;
        if (site.kind!=AnnotationSiteKind::StructMember && site.kind!=AnnotationSiteKind::UnionBranch) return false;
        debit();const auto& p=metadata->parts();const MemberDefaultSite member_site{site.node,site.index};
        return !contextual && ((p.defaults && p.defaults->explicit_at(member_site)) || (p.ranges && p.ranges->declared_member(member_site)));
    }
    // An independent enum/bitmask can be compared when every relevant
    // resolved fact is either a descriptor property, a standard implicit
    // value or is explained by a retained builtin occurrence. Do not guess
    // lost source annotations from arbitrary native values/positions.
    bool enumerated_integer(const BuiltinOccurrence& occurrence,std::int64_t expected,bool signed_value) {
        if (!occurrence.lexical || occurrence.lexical->size()!=1) return false;
        const auto it=occurrence.lexical->find("value");
        if (it==occurrence.lexical->end() || it->second.size()>256) return false;
        try {
            const auto v=AnnotationLiteral::parse_integer(it->second,signed_value,remaining_);
            return signed_value?std::get<std::int64_t>(v)==expected:
                expected>=0 && std::get<std::uint64_t>(v)==static_cast<std::uint64_t>(expected);
        } catch (const std::invalid_argument&) {return false;}
    }
    bool enumerated_root_projection(const TypeRef& owner,std::uint32_t bound,Extensibility ext,bool mask) {
        if (!text_projection(owner,AnnotationSiteKind::Type)) return false;
        bool bound_seen=false,ext_seen=false,ignore_seen=false;
        const auto metadata=owner.metadata();
        const auto ignore=!mask && metadata && metadata->parts().builtin?
            metadata->parts().builtin->enum_setting(owner.node()):AnnotationSetting<bool>{};
        for (const auto& occurrence:owner.builtin_occurrences({owner.node(),AnnotationSiteKind::Type,0})) {
            debit();const auto& o=*occurrence;
            if (o.name=="bit_bound") {
                if (bound_seen || !enumerated_integer(o,bound,false)) return false;
                bound_seen=true;
            } else if (o.name=="final" || o.name=="appendable" || o.name=="extensibility") {
                if (ext_seen || !o.lexical) return false;
                if (o.name=="extensibility") {
                    if (o.lexical->size()!=1) return false;
                    const auto it=o.lexical->find("value");
                    if (it==o.lexical->end()) return false;
                    debit(it->second.size());
                    // Same evaluated enum-literal scope accepted by AnnotationLiteral.
                    // Preserve lexical spelling for the later annotation-map comparison.
                    auto literal=std::string_view(it->second);
                    constexpr std::string_view absolute="::extensibility::", relative="extensibility::";
                    if (literal.substr(0,absolute.size())==absolute) literal.remove_prefix(absolute.size());
                    else if (literal.substr(0,relative.size())==relative) literal.remove_prefix(relative.size());
                    if (literal!=(ext==Extensibility::Final?"FINAL":"APPENDABLE")) return false;
                } else if (!o.lexical->empty() || (o.name=="final")!=(ext==Extensibility::Final)) return false;
                ext_seen=true;
            } else if (o.name=="ignore_literal_names" && !mask) {
                if (ignore_seen || !ignore.present() || !o.lexical) return false;
                if (o.lexical->empty()) {
                    if (ignore.argument()) return false;
                } else {
                    if (o.lexical->size()!=1 || !ignore.argument()) return false;
                    const auto it=o.lexical->find("value");if (it==o.lexical->end()) return false;
                    debit(it->second.size());
                    if (it->second!=(*ignore.argument()?"TRUE":"FALSE")) return false;
                }
                ignore_seen=true;
            } else if (o.name!="verbatim") return false; // other source metadata is not yet proven
        }
        // Bitmask bound is a Table 50 property; enum bound is not.
        return (mask || bound==32 || bound_seen) && (ext==Extensibility::Appendable || ext_seen) && ignore_seen==ignore.present();
    }
    bool enumerated_projection(const TypeRef& owner) {
        debit();
        if (const auto* e=std::get_if<EnumSpec>(&owner.spec())) {
            if (!enumerated_root_projection(owner,e->bound,e->ext,false)) return false;
            std::int64_t next=0;
            for (std::size_t i=0;i<e->literals.size();++i) {
                debit();const auto& literal=e->literals[i];bool value_seen=false,default_seen=false;
                if (!text_projection(owner,AnnotationSiteKind::EnumLiteral,i)) return false;
                for (const auto& occurrence:owner.builtin_occurrences({owner.node(),AnnotationSiteKind::EnumLiteral,i})) {
                    debit();const auto& o=*occurrence;
                    if (o.name=="value") {
                        if (value_seen || !enumerated_integer(o,literal.value,true)) return false;
                        value_seen=true;
                    } else if (o.name=="default_literal") {
                        if (default_seen || !o.lexical || !o.lexical->empty()) return false;
                        default_seen=true;
                    } else if (o.name!="verbatim") return false;
                }
                if ((!value_seen && literal.value!=next) || literal.is_default!=default_seen) return false;
                next=static_cast<std::int64_t>(literal.value)+1;
            }
            return true;
        }
        if (const auto* b=std::get_if<BitmaskSpec>(&owner.spec())) {
            if (!enumerated_root_projection(owner,b->bound,b->ext,true)) return false;
            std::uint64_t next=0;
            for (std::size_t i=0;i<b->flags.size();++i) {
                debit();const auto& flag=b->flags[i];bool position_seen=false;
                if (!text_projection(owner,AnnotationSiteKind::BitFlag,i)) return false;
                for (const auto& occurrence:owner.builtin_occurrences({owner.node(),AnnotationSiteKind::BitFlag,i})) {
                    debit();const auto& o=*occurrence;
                    if (o.name=="verbatim") continue;
                    if (o.name!="position" || position_seen || !enumerated_integer(o,flag.position,false)) return false;
                    position_seen=true;
                }
                if (!position_seen && flag.position!=next) return false;
                next=static_cast<std::uint64_t>(flag.position)+1;
            }
            return true;
        }
        return false;
    }
    // Member comparison does not compare unrelated siblings/containing types.
    bool member_properties(const MemberView& a,const MemberView& b) {
        if (!properties(MemberDescriptorProperties::from(a,remaining_),MemberDescriptorProperties::from(b,remaining_))) return false;
        const bool enumerated=complete_ && (a.site().kind==AnnotationSiteKind::EnumLiteral || a.site().kind==AnnotationSiteKind::BitFlag) &&
            a.site().kind==b.site().kind && enumerated_projection(a.declaring_type()) && enumerated_projection(b.declaring_type());
        const bool contextual_a=contextual_site_projection(a.declaring_type(),a.site().kind,a.site().index);
        const bool contextual_b=contextual_site_projection(b.declaring_type(),b.site().kind,b.site().index);
        if (!retained_annotations(a,b,a.declaring_type(),b.declaring_type(),enumerated,
                enumerated && a.site().kind==AnnotationSiteKind::EnumLiteral,contextual_a && contextual_b)) return false;
        if (member_sidecars(a,contextual_a) || member_sidecars(b,contextual_b)) unavailable_=true;
        const auto l=a.get_descriptor(),r=b.get_descriptor();
        if (l.site.kind!=r.site.kind) {unavailable_=true;return true;}
        if (const auto* s=std::get_if<StructMember>(&l.definition)) {
            const auto& t=std::get<StructMember>(r.definition);
            if (s->key!=t.key || s->optional!=t.optional || s->must_understand!=t.must_understand ||
                s->external!=t.external || s->try_construct!=t.try_construct) {if (complete_) return false;unavailable_=true;}
            if (s->non_serialized!=t.non_serialized) unavailable_=true;
        } else if (const auto* u=std::get_if<UnionBranch>(&l.definition)) {
            const auto& v=std::get<UnionBranch>(r.definition);
            if (u->external!=v.external || u->must_understand!=v.must_understand || u->try_construct!=v.try_construct) {if (complete_) return false;unavailable_=true;}
        } else if (const auto* e=std::get_if<EnumLiteral>(&l.definition)) {
            const auto& f=std::get<EnumLiteral>(r.definition);
            if (e->value!=f.value && complete_) return false;
            if (e->value!=f.value || e->is_default!=f.is_default) unavailable_=true;
        } else if (const auto* f=std::get_if<BitFlag>(&l.definition)) {
            if (f->position!=std::get<BitFlag>(r.definition).position) {
                if (complete_) return false;
                unavailable_=true;
            }
        }
        return true;
    }
    bool node(const TypeRef& a,const TypeRef& b) {
        debit();const TypeView x(a),y(b);const auto kind=x.get_kind();
        if (kind!=y.get_kind()) return false;
        if (complete_ && kind==Kind::Annotation && canonical_enum_builtin(a,b)) return true;
        if (!properties(TypeDescriptorProperties::from(x.get_descriptor()),TypeDescriptorProperties::from(y.get_descriptor()))) return false;
        const bool enumerated=complete_ && (kind==Kind::Enum || kind==Kind::Bitmask) &&
            enumerated_projection(a) && enumerated_projection(b);
        const bool contextual_a=contextual_site_projection(a,AnnotationSiteKind::Type);
        const bool contextual_b=contextual_site_projection(b,AnnotationSiteKind::Type);
        if (!retained_annotations(x,y,a,b,enumerated,false,contextual_a && contextual_b)) return false;
        // Sparse sidecars can include source-only properties that are not yet
        // reconstructable as standard annotations; keep the result conservative.
        if (type_sidecars(a,true,enumerated,contextual_a) || type_sidecars(b,true,enumerated,contextual_b)) unavailable_=true;
        // §7.5.2.2.1/.3/.4 defines ordinary collection equality by element/key
        // type and bounds. Absence of a native anonymous name alone must not
        // defeat equality. Unprojected metadata and flags remain conservative.
        if (kind==Kind::Bitset) {
            unavailable_=true;return true;
        }
        if (kind==Kind::Enum || kind==Kind::Bitmask || kind==Kind::Annotation) {
            // Different resolved enum domains/values or bit positions cannot
            // represent the same valid declaration and annotation sequence.
            // Equal resolved facts alone cannot establish equal provenance.
            if (kind==Kind::Enum) {
                const auto& l=std::get<EnumSpec>(a.spec());const auto& r=std::get<EnumSpec>(b.spec());
                if (l.bound!=r.bound || l.ext!=r.ext) {if (complete_) return false;unavailable_=true;}
                if (l.literals.size()!=r.literals.size()) return false;
                for (std::size_t i=0;i<l.literals.size();++i) {
                    debit();if (l.literals[i].value!=r.literals[i].value) {if (complete_) return false;unavailable_=true;}
                }
                if (default_literal_index(l.literals)!=default_literal_index(r.literals)) {if (complete_) return false;unavailable_=true;}
            } else if (kind==Kind::Bitmask) {
                const auto& l=std::get<BitmaskSpec>(a.spec());const auto& r=std::get<BitmaskSpec>(b.spec());
                if (l.ext!=r.ext) {if (complete_) return false;unavailable_=true;}
                if (l.flags.size()!=r.flags.size()) return false;
                for (std::size_t i=0;i<l.flags.size();++i) {
                    debit();if (l.flags[i].position!=r.flags[i].position) {if (complete_) return false;unavailable_=true;}
                }
            }
            // Compare observable member properties. A verified enumerated
            // projection permits a positive decision; unexplained provenance
            // remains unavailable.
            const auto left=x.get_all_members(remaining_),right=y.get_all_members(remaining_);
            debit(left.size());debit(right.size());if (left.size()!=right.size()) return false;
            for (std::size_t i=0;i<left.size();++i) {
                if (!properties(MemberDescriptorProperties::from(left[i],remaining_),MemberDescriptorProperties::from(right[i],remaining_)) ||
                    !retained_annotations(left[i],right[i],left[i].declaring_type(),right[i].declaring_type(),enumerated,
                        enumerated && kind==Kind::Enum)) return false;
                if (member_sidecars(left[i]) || member_sidecars(right[i])) unavailable_=true;
                if (kind==Kind::Annotation && (!left[i].get_id() || !right[i].get_id())) unavailable_=true;
            }
            if (kind!=Kind::Annotation) {
                if (!enumerated) unavailable_=true;
            }
            return true;
        }
        if (kind==Kind::Sequence) flags(std::get<SequenceSpec>(a.spec()).element_flags,std::get<SequenceSpec>(b.spec()).element_flags);
        if (kind==Kind::Array) flags(std::get<ArraySpec>(a.spec()).element_flags,std::get<ArraySpec>(b.spec()).element_flags);
        if (kind==Kind::Map) {
            const auto& l=std::get<MapSpec>(a.spec());const auto& r=std::get<MapSpec>(b.spec());flags(l.key_flags,r.key_flags);flags(l.element_flags,r.element_flags);
        }
        if (kind!=Kind::Structure && kind!=Kind::Union) return true;
        if (kind==Kind::Structure) {
            const auto& l=std::get<StructSpec>(a.spec());const auto& r=std::get<StructSpec>(b.spec());
            if (l.ext!=r.ext || l.nested!=r.nested) {if (complete_) return false;unavailable_=true;}
            if (l.autoid!=r.autoid) unavailable_=true;
        } else {
            const auto& l=std::get<UnionSpec>(a.spec());const auto& r=std::get<UnionSpec>(b.spec());
            if (l.ext!=r.ext || l.nested!=r.nested) {if (complete_) return false;unavailable_=true;}
            if (l.base || r.base || l.autoid!=r.autoid ||
                l.id_policy!=r.id_policy || l.discriminator_key!=r.discriminator_key ||
                l.discriminator_try_construct!=r.discriminator_try_construct) unavailable_=true;
        }
        const auto left=x.get_all_members(remaining_),right=y.get_all_members(remaining_);
        debit(left.size());debit(right.size());if (left.size()!=right.size()) return false;
        for (std::size_t i=0;i<left.size();++i) {
            const auto l=left[i].get_descriptor(),r=right[i].get_descriptor();
            if (l.site.kind!=r.site.kind) return false;
            const auto& lm=left[i];const auto& rm=right[i];
            const bool lc=contextual_site_projection(lm.declaring_type(),lm.site().kind,lm.site().index);
            const bool rc=contextual_site_projection(rm.declaring_type(),rm.site().kind,rm.site().index);
            if (!retained_annotations(lm,rm,lm.declaring_type(),rm.declaring_type(),false,false,lc && rc)) return false;
            if (member_sidecars(lm,lc) || member_sidecars(rm,rc)) unavailable_=true;
            try {
                if (!properties(MemberDescriptorProperties::from(left[i],remaining_),MemberDescriptorProperties::from(right[i],remaining_))) return false;
            } catch (const UnsupportedAnnotationLiteral&) {unavailable_=true;}
            catch (const std::overflow_error&) {unavailable_=true;}
            catch (const std::invalid_argument&) {unavailable_=true;}
            if (const auto* s=std::get_if<StructMember>(&l.definition)) {
                const auto& t=std::get<StructMember>(r.definition);
                if (s->key!=t.key || s->optional!=t.optional || s->must_understand!=t.must_understand ||
                    s->external!=t.external || s->try_construct!=t.try_construct) {if (complete_) return false;unavailable_=true;}
                if (s->non_serialized!=t.non_serialized) unavailable_=true;
            } else {
                const auto& u=std::get<UnionBranch>(l.definition);const auto& v=std::get<UnionBranch>(r.definition);
                if (u.external!=v.external || u.must_understand!=v.must_understand || u.try_construct!=v.try_construct) {if (complete_) return false;unavailable_=true;}
            }
        }
        return true;
    }
    DescriptorComparisonResult finish() {
        for (std::size_t i=0;i<work_.size();++i) {const auto current=work_[i];if (!node(current.first,current.second)) return DescriptorComparisonResult::NotEqual;}
        return unavailable_?DescriptorComparisonResult::Unavailable:DescriptorComparisonResult::EqualSubset;
    }
    std::size_t remaining_;
    bool unavailable_=false,complete_=false;
    std::set<std::pair<Key,Key>> seen_;
    std::vector<std::pair<TypeRef,TypeRef>> work_;
};
} // namespace dds::xtypes::detail
