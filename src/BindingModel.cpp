#include <dds/xtypes/detail/BindingFacade.hpp>
#include <dds/xtypes/detail/BindingMapping.hpp>
#include <dds/xtypes/detail/DescriptorComparison.hpp>
#include <dds/xtypes/detail/BuiltinApplication.hpp>

namespace dds::xtypes::detail {

// Descriptor 비교: 같은 immutable TypeRef, cycle 탐색 및 누적 비교 budget을 사용한다.
DescriptorComparisonResult DescriptorComparison::types(const TypeRef& a,const TypeRef& b) {
        reset();return enqueue(a,b)?finish():DescriptorComparisonResult::NotEqual;
    }

DescriptorComparisonResult DescriptorComparison::descriptors(const TypeDescriptorProperties& a,const TypeDescriptorProperties& b) {
        reset();return properties(a,b)?finish():DescriptorComparisonResult::NotEqual;
    }

DescriptorComparisonResult DescriptorComparison::members(const MemberDescriptorProperties& a,const MemberDescriptorProperties& b) {
        reset();return properties(a,b)?finish():DescriptorComparisonResult::NotEqual;
    }

DescriptorComparisonResult DescriptorComparison::annotations(const AnnotationStringDescriptor& a,const AnnotationStringDescriptor& b) {
        reset();return annotation_properties(a,b)?finish():DescriptorComparisonResult::NotEqual;
    }

DescriptorComparisonResult DescriptorComparison::member_views(const MemberView& a,const MemberView& b) {
        reset();debit();if (a.same_declaration(b) && a.index()==b.index()) return DescriptorComparisonResult::EqualSubset;
        if (a.site().kind==AnnotationSiteKind::Discriminator || b.site().kind==AnnotationSiteKind::Discriminator ||
            a.site().kind==AnnotationSiteKind::Bitfield || b.site().kind==AnnotationSiteKind::Bitfield)
            return DescriptorComparisonResult::Unavailable;
        try {return member_properties(a,b)?finish():DescriptorComparisonResult::NotEqual;}
        catch (const UnsupportedAnnotationLiteral&) {return DescriptorComparisonResult::Unavailable;}
        catch (const std::overflow_error&) {return DescriptorComparisonResult::Unavailable;}
        catch (const std::invalid_argument&) {return DescriptorComparisonResult::Unavailable;}
    }

EqualityDecision DescriptorComparison::type_equality(const TypeRef& a,const TypeRef& b) {
        reset(true);return decision(enqueue(a,b)?finish():DescriptorComparisonResult::NotEqual);
    }

EqualityDecision DescriptorComparison::type_descriptor_equality(const TypeDescriptorProperties& a,const TypeDescriptorProperties& b) {
        reset(true);return decision(properties(a,b)?finish():DescriptorComparisonResult::NotEqual);
    }

EqualityDecision DescriptorComparison::member_descriptor_equality(const MemberDescriptorProperties& a,const MemberDescriptorProperties& b) {
        reset(true);return decision(properties(a,b)?finish():DescriptorComparisonResult::NotEqual);
    }

EqualityDecision DescriptorComparison::annotation_equality(const AnnotationStringDescriptor& a,const AnnotationStringDescriptor& b) {
        reset(true);return decision(annotation_properties(a,b)?finish():DescriptorComparisonResult::NotEqual);
    }

EqualityDecision DescriptorComparison::member_equality(const MemberView& a,const MemberView& b) {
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

bool DescriptorComparison::annotation_properties(const AnnotationStringDescriptor& a,const AnnotationStringDescriptor& b) {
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

bool DescriptorComparison::enqueue(const TypeRef& a,const TypeRef& b) {
        debit();if (!a || !b) return bool(a)==bool(b);
        if (a.same_snapshot(b)) return true;
        if (seen_.emplace(key(a),key(b)).second) work_.emplace_back(a,b);
        return true;
    }

bool DescriptorComparison::link(const DescriptorTypeLink& a,const DescriptorTypeLink& b) {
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

bool DescriptorComparison::properties(const TypeDescriptorProperties& a,const TypeDescriptorProperties& b) {
        return a.kind==b.kind && sequence(a.name,b.name) && sequence(a.bound,b.bound) &&
            link(a.base_type,b.base_type) && link(a.discriminator_type,b.discriminator_type) &&
            link(a.element_type,b.element_type) && link(a.key_element_type,b.key_element_type);
    }

bool DescriptorComparison::properties(const MemberDescriptorProperties& a,const MemberDescriptorProperties& b) {
        if (!sequence(a.name,b.name) || a.id!=b.id || a.index!=b.index || a.default_label!=b.default_label ||
                !sequence(a.label,b.label) || bool(a.default_value)!=bool(b.default_value)) return false;
        if (a.default_value && !sequence(*a.default_value,*b.default_value)) return false;
        return link(a.type,b.type);
    }

void DescriptorComparison::flags(const CollectionFlags& a,const CollectionFlags& b) {
        if (a.try_construct!=b.try_construct || a.external!=b.external) unavailable_=true;
        // Nondefault element/key policies without a complete annotation
        // projection are not proven equal by resolved flags alone.
        if (complete_ && (a.try_construct!=TryConstruct::Discard || b.try_construct!=TryConstruct::Discard ||
                a.external || b.external)) unavailable_=true;
    }

bool DescriptorComparison::annotation_maps(const AnnotationAttachments::List& a,const AnnotationAttachments::List& b,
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

bool DescriptorComparison::canonical_enum_builtin(const TypeRef& a,const TypeRef& b) {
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

bool DescriptorComparison::builtin_maps(const BuiltinOccurrences& a,const BuiltinOccurrences& b,
            bool enumerated_projection,bool enum_value,bool contextual) {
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

bool DescriptorComparison::mixed_order(const AnnotationAttachments::List& ac,const BuiltinOccurrences& ab,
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

bool DescriptorComparison::contextual_site_projection(const TypeRef& owner,AnnotationSiteKind kind,std::size_t index) {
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

bool DescriptorComparison::text_projection(const TypeRef& owner,AnnotationSiteKind kind,std::size_t index) {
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

bool DescriptorComparison::usage_projection(const TypeRef& owner) {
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

bool DescriptorComparison::site_sidecars(const TypeRef& owner,AnnotationSiteKind kind,std::size_t index,
            bool annotations_compared) {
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

bool DescriptorComparison::type_sidecars(const TypeRef& owner,bool annotations_compared,bool enumerated_verified,bool contextual) {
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

bool DescriptorComparison::member_sidecars(const MemberView& member,bool contextual) {
        const auto owner=member.declaring_type();const auto site=member.site();
        if (site_sidecars(owner,site.kind,site.index,true)) return true;
        const auto metadata=owner.metadata();if (!metadata) return false;
        if (site.kind!=AnnotationSiteKind::StructMember && site.kind!=AnnotationSiteKind::UnionBranch) return false;
        debit();const auto& p=metadata->parts();const MemberDefaultSite member_site{site.node,site.index};
        return !contextual && ((p.defaults && p.defaults->explicit_at(member_site)) || (p.ranges && p.ranges->declared_member(member_site)));
    }

bool DescriptorComparison::enumerated_integer(const BuiltinOccurrence& occurrence,std::int64_t expected,bool signed_value) {
        if (!occurrence.lexical || occurrence.lexical->size()!=1) return false;
        const auto it=occurrence.lexical->find("value");
        if (it==occurrence.lexical->end() || it->second.size()>256) return false;
        try {
            const auto v=AnnotationLiteral::parse_integer(it->second,signed_value,remaining_);
            return signed_value?std::get<std::int64_t>(v)==expected:
                expected>=0 && std::get<std::uint64_t>(v)==static_cast<std::uint64_t>(expected);
        } catch (const std::invalid_argument&) {return false;}
    }

bool DescriptorComparison::enumerated_root_projection(const TypeRef& owner,std::uint32_t bound,Extensibility ext,bool mask) {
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

bool DescriptorComparison::enumerated_projection(const TypeRef& owner) {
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

bool DescriptorComparison::member_properties(const MemberView& a,const MemberView& b) {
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

bool DescriptorComparison::node(const TypeRef& a,const TypeRef& b) {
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

DescriptorComparisonResult DescriptorComparison::finish() {
        for (std::size_t i=0;i<work_.size();++i) {const auto current=work_[i];if (!node(current.first,current.second)) return DescriptorComparisonResult::NotEqual;}
        return unavailable_?DescriptorComparisonResult::Unavailable:DescriptorComparisonResult::EqualSubset;
    }

// builtin annotation의 형식 검증/하향 변환/발행은 기존 TypeBuilderCore를 재사용한다.
std::shared_ptr<const AnnotationDeclaration> make_contextual_builtin_declaration(
        std::string_view name,const TypeRef& target,ArenaLimits limits) {
    const auto* entry=find_builtin_annotation(name);
    if (!entry || !builtin_contextual_form(entry->form) || !target)
        throw std::invalid_argument("contextual builtin signature");
    auto resolved=target.resolve_alias(limits.validation_steps);
    const auto kind=binding_kind(resolved.spec());
    if (!is_primitive(kind) && kind!=Kind::String8 && kind!=Kind::String16 && kind!=Kind::Enum)
        throw std::invalid_argument("contextual builtin constant domain");
    if (name=="value" && kind!=Kind::Int32)
        throw std::invalid_argument("contextual enum value domain");
    if (name=="min" || name=="max" || name=="range") {
        auto steps=limits.validation_steps;
        const auto sample=AnnotationDeclaration::scalar_type_default(*resolved.arena(),resolved.node(),steps);
        (void)compare_range_value(sample,sample);
        // NumericRanges additionally checks the resolved kind (e.g. chars
        // and enum values must not become numeric merely by variant storage).
        validate_numeric_range(*resolved.arena(),resolved.node(),NumericRange{sample,{}},steps);
    }
    TypeBuilderCore schema(limits);
    const auto imported=schema.import_type(TypeRef(resolved.arena(),resolved.node()));
    const auto count=builtin_special_parameter_count(entry->form);
    std::vector<AnnotationParameter> parameters;
    std::vector<TypeGraphDraft::Id> dependencies;
    for (std::size_t i=0;i<count;++i) {
        parameters.emplace_back(std::string(builtin_special_parameter_name(entry->form,i)),
            schema.local_id(imported),std::nullopt,static_cast<std::uint32_t>(i));
        dependencies.push_back(imported);
    }
    schema.define_type(AnnotationSpec{std::string(name),std::move(parameters)},dependencies);
    const auto frozen=schema.build().model_type();
    return std::make_shared<const AnnotationDeclaration>(frozen.arena(),frozen.node());
}

TypeRef contextual_builtin_target(const TypeBuilderCore& builder,AnnotationSiteKind site,
        std::size_t index,std::string_view name,ArenaLimits limits) {
    if (name=="value") {
        if (site!=AnnotationSiteKind::EnumLiteral) throw std::invalid_argument("enum value target");
        validate_annotation_site(*builder.annotation_descriptor(site),{0,site,index});
        return TypeBuilderFactoryCore::get_primitive_type(Kind::Int32,limits);
    }
    return builder.annotation_constant_type(site,index);
}

TypeRef contextual_builtin_target(const TypeView& view,std::string_view name,ArenaLimits) {
    const auto type=view.model_type();
    const auto* alias=std::get_if<AliasSpec>(&type.spec());
    if (!alias || name=="value") throw std::invalid_argument("contextual builtin type target");
    return type.related(alias->base);
}

TypeRef contextual_builtin_target(const MemberView& view,std::string_view name,ArenaLimits limits) {
    const auto site=view.site().kind;
    if (name=="value") {
        if (site!=AnnotationSiteKind::EnumLiteral) throw std::invalid_argument("enum value target");
        return TypeBuilderFactoryCore::get_primitive_type(Kind::Int32,limits);
    }
    if (site!=AnnotationSiteKind::StructMember && site!=AnnotationSiteKind::UnionBranch)
        throw std::invalid_argument("contextual builtin member target");
    return view.get_type();
}

void lower_builtin_annotation(TypeBuilderCore& builder,AnnotationSiteKind site,std::size_t index,
        std::string_view name,const std::vector<AnnotationArgument>& args,ArenaLimits limits) {
    const auto* entry=find_builtin_annotation(name);
    if (!entry) throw std::invalid_argument("unknown builtin annotation");
    const auto spec=builder.annotation_descriptor(site);
    validate_annotation_site(*spec,{0,site,index});
    const bool type=site==AnnotationSiteKind::Type;
    const bool structure=site==AnnotationSiteKind::StructMember;
    const bool branch=site==AnnotationSiteKind::UnionBranch;
    const bool discriminator=site==AnnotationSiteKind::Discriminator;
    const bool collection=site==AnnotationSiteKind::CollectionElement || site==AnnotationSiteKind::MapKey;
    const bool alias=type && std::holds_alternative<AliasSpec>(*spec);
    const auto require=[](bool ok){if (!ok) throw std::invalid_argument("builtin annotation target");};
    // Target-dependent forms use resolved values, not synthetic any types.
    if (name=="default" || name=="min" || name=="max" || name=="range" || name=="data_representation") {
        const std::size_t count=name=="range"?2:1;
        if (args.size()!=count) throw std::invalid_argument("builtin required arguments");
        const AnnotationValue* values[2]={};
        for (const auto& arg:args) {
            if (arg.index>=count || values[arg.index]) throw std::invalid_argument("builtin argument index");
            values[arg.index]=&arg.value;
        }
        if (name=="data_representation") {
            require(type);
            const auto* mask=std::get_if<std::uint64_t>(values[0]);
            if (!mask || *mask>all_representations) throw std::invalid_argument("representation mask");
            auto usage=builder.usage();usage.representations.declared=static_cast<RepresentationMask>(*mask);
            builder.set_usage(usage);return;
        }
        require(alias || structure || branch);
        const auto target=builder.annotation_constant_type(site,index);
        auto steps=limits.validation_steps;
        std::size_t bytes=limits.name_bytes;
        // Reject incompatible constant types before publishing a staged edit.
        for (std::size_t i=0;i<count;++i)
            AnnotationDeclaration::validate_constant(*target.arena(),target.node(),*values[i],bytes,steps);
        if (name=="default") {
            if (alias) builder.set_alias_default(clone_annotation_value(*values[0]));
            else builder.set_member_default(index,*values[0]);
            return;
        }
        for (std::size_t i=0;i<count;++i) (void)compare_range_value(*values[i],*values[i]);
        const auto prior=alias?builder.alias_range():builder.effective_member_by_index(
            builder.effective_member_count()-builder.member_edit_count()+index).value().declared_range();
        NumericRange range=prior?*prior:NumericRange{};
        if (name=="range") {range.min=clone_annotation_value(*values[0]);range.max=clone_annotation_value(*values[1]);}
        else if (name=="min") range.min=clone_annotation_value(*values[0]);
        else range.max=clone_annotation_value(*values[0]);
        validate_numeric_range(*target.arena(),target.node(),range,steps);
        if (alias) builder.set_alias_range(range);else builder.set_member_range(index,range);
        return;
    }
    if (name=="default_nested") throw std::logic_error("module scope builtin not supported in root draft");
    if (name=="value") {
        require(site==AnnotationSiteKind::EnumLiteral);
        if (args.size()!=1 || args[0].index!=0) throw std::invalid_argument("enum value argument");
        if (const auto* v=std::get_if<std::int64_t>(&args[0].value)) builder.set_enum_value(index,*v);
        else if (const auto* u=std::get_if<std::uint64_t>(&args[0].value)) {
            if (*u>static_cast<std::uint64_t>((std::numeric_limits<std::int32_t>::max)()))
                throw std::invalid_argument("enum value range");
            builder.set_enum_value(index,static_cast<std::int64_t>(*u));
        } else throw std::invalid_argument("enum value argument type");
        return;
    }
    // Validate catalog argument types, indices and required values before edits.
    const auto declaration=make_builtin_declaration(name,limits);
    if (!declaration) throw std::logic_error("builtin signature not supported");
    const auto values=declaration->apply(args,AnnotationOmissionPolicy::Idl42);
    const auto boolean=[&]{return AnnotationSetting<bool>::explicit_value(std::get<bool>(values.at(0)));};
    const auto action=[&]{return AnnotationSetting<TryConstruct>::explicit_value(static_cast<TryConstruct>(std::get<std::int64_t>(values.at(0))));};
    if (name=="id" || name=="hashid") {
        require(structure || branch);
        if (name=="id") builder.set_member_id(index,static_cast<std::uint32_t>(std::get<std::uint64_t>(values.at(0))));
        else {
            const auto& hash=std::get<std::string>(values.at(0));
            const auto& member_name=structure?std::get<StructSpec>(*spec).members.at(index).name:
                std::get<UnionSpec>(*spec).branches.at(index).name;
            if (hash.size()>limits.name_bytes) throw std::length_error("hashid byte budget");
            builder.set_member_id(index,hash_member_id(hash.empty()?member_name:hash));
        }
        return;
    }
    if (name=="position") {
        require(site==AnnotationSiteKind::BitFlag);
        builder.set_bit_position(index,std::get<std::uint64_t>(values.at(0)));return;
    }
    // IDL 4.2 8.3.1.6-9 and XTypes 1.3 Table 12: enumerated types
    // permit FINAL or APPENDABLE, not MUTABLE.
    if (type && (std::holds_alternative<EnumSpec>(*spec) || std::holds_alternative<BitmaskSpec>(*spec)) &&
            (name=="extensibility" || name=="final" || name=="appendable" || name=="mutable")) {
        const auto ext=name=="extensibility"?static_cast<AggregateExt>(std::get<std::int64_t>(values.at(0))):
            name=="final"?AggregateExt::Final:name=="appendable"?AggregateExt::Appendable:AggregateExt::Mutable;
        require(ext==AggregateExt::Final || ext==AggregateExt::Appendable);
        for (const auto& prior:builder.builtin_occurrences(AnnotationSiteKind::Type,0,limits.validation_steps))
            require(prior->name!="extensibility" && prior->name!="final" && prior->name!="appendable" && prior->name!="mutable");
        builder.set_enumerated_extensibility(ext==AggregateExt::Final?Extensibility::Final:Extensibility::Appendable);
        return;
    }
    if (name=="nested" || name=="autoid" || name=="extensibility" || name=="final" || name=="appendable" || name=="mutable") {
        require(type && (std::holds_alternative<StructSpec>(*spec) || std::holds_alternative<UnionSpec>(*spec)));
        AggregateAnnotations a;
        if (name=="nested") a.nested=boolean();
        else if (name=="autoid") a.autoid=AnnotationSetting<AutoId>::explicit_value(static_cast<AutoId>(std::get<std::int64_t>(values.at(0))));
        else if (name=="extensibility") a.extensibility=static_cast<AggregateExt>(std::get<std::int64_t>(values.at(0)));
        else a.extensibility=name=="final"?AggregateExt::Final:name=="appendable"?AggregateExt::Appendable:AggregateExt::Mutable;
        builder.apply_aggregate_annotations(a);return;
    }
    if (name=="bit_bound") {
        require(type && (std::holds_alternative<EnumSpec>(*spec) || std::holds_alternative<BitmaskSpec>(*spec)));
        const auto bound=static_cast<std::uint32_t>(std::get<std::uint64_t>(values.at(0)));
        if (const auto* e=std::get_if<EnumSpec>(spec.get())) {
            // An unfinished enum may receive its bound before its literals.
            if (bound==0 || bound>32) throw std::invalid_argument("invalid enum bit_bound");
            if (!e->literals.empty()) validate_enum(e->name,bound,e->ext,e->literals);
        }
        else {const auto& b=std::get<BitmaskSpec>(*spec);validate_bitmask(b.name,bound,b.ext,b.flags);}
        builder.set_bound(bound);return;
    }
    if (name=="default_literal") {require(site==AnnotationSiteKind::EnumLiteral);builder.set_default_literal(index);return;}
    if (name=="ignore_literal_names") {
        require(type && std::holds_alternative<EnumSpec>(*spec));
        builder.set_enum_setting(args.empty()?AnnotationSetting<bool>::bare():boolean());return;
    }
    if (name=="topic") {
        require(type);auto usage=builder.usage();usage.topic=TopicAnnotation{std::get<std::string>(values[0]),std::get<std::string>(values[1])};
        builder.set_usage(usage);return;
    }
    if (name=="unit" || name=="verbatim") {
        if (name=="unit") require(alias || structure || branch);
        const auto old=builder.builtin_text(site,index);BuiltinTextBuilder text;
        if (name=="unit") text.set_unit(std::get<std::string>(values[0]));
        else if (old && old->unit()) text.set_unit(*old->unit());
        if (old && old->decoded_hash_id()) text.set_decoded_hash_id(*old->decoded_hash_id());
        if (old) for (const auto& v:old->verbatim()) text.add_verbatim(v.text,v.language,v.placement);
        if (name=="verbatim") text.add_verbatim(std::get<std::string>(values[2]),std::get<std::string>(values[0]),
            static_cast<VerbatimPlacement>(std::get<std::int64_t>(values[1])));
        builder.set_builtin_text(site,index,text.freeze());return;
    }
    if (structure) {
        StructMemberAnnotations a;
        if (name=="key") a.key=boolean();else if (name=="optional") a.optional=boolean();
        else if (name=="must_understand") a.must_understand=boolean();else if (name=="external") a.external=boolean();
        else if (name=="non_serialized") a.non_serialized=boolean();else if (name=="try_construct") a.try_construct=action();
        else throw std::invalid_argument("builtin annotation target");
        builder.apply_struct_member_annotations(index,a);return;
    }
    if (branch || collection) {
        require(name=="try_construct" || name=="external");
        // Keep the absent setting distinct from the populated setting.
        // GCC Release inlining can misdiagnose conditional optional temporaries.
        if (name=="try_construct") {
            const auto a=action();
            if (branch) builder.apply_union_branch_annotations(index,a,{});
            else builder.apply_collection_annotations(site,a,{});
        } else {
            const auto e=boolean();
            if (branch) builder.apply_union_branch_annotations(index,{},e);
            else builder.apply_collection_annotations(site,{},e);
        }
        return;
    }
    if (discriminator) {
        require(name=="key" || name=="try_construct");
        builder.apply_union_discriminator_annotations(name=="key"?boolean():AnnotationSetting<bool>{},
            name=="try_construct"?action():AnnotationSetting<TryConstruct>{});return;
    }
    throw std::invalid_argument("builtin annotation target");
}

std::optional<AnnotationLexicalValues> format_builtin_arguments(const TypeBuilderCore& builder,
        AnnotationSiteKind site,std::size_t index,std::string_view name,const std::vector<AnnotationArgument>& args,ArenaLimits limits) {
    const auto* entry=find_builtin_annotation(name);
    if (!entry) throw std::invalid_argument("unknown builtin annotation");
    const auto special=builtin_special_parameter_count(entry->form);
    auto steps=limits.validation_steps;
    AnnotationLexicalValues result;
    try {
        auto declaration=special?nullptr:make_builtin_declaration(name,limits);
        TypeRef target;
        if (special && name!="value" && name!="data_representation") target=builder.annotation_constant_type(site,index);
        for (const auto& arg:args) {
            std::string key, literal;
            if (special) {
                key=builtin_special_parameter_name(entry->form,arg.index);
                if (name=="value" || name=="data_representation") {
                    if (const auto* v=std::get_if<std::int64_t>(&arg.value)) literal=std::to_string(*v);
                    else literal=std::to_string(std::get<std::uint64_t>(arg.value));
                } else literal=AnnotationLiteral::format(*target.arena(),target.node(),arg.value,steps);
            } else {
                const auto& p=declaration->parameters().at(arg.index);key=p.name;
                literal=AnnotationLiteral::format(*declaration->arena(),p.type,arg.value,steps);
            }
            result.emplace(std::move(key),std::move(literal));
        }
    } catch (const UnsupportedAnnotationLiteral&) {return std::nullopt;}
      catch (const std::invalid_argument&) {return std::nullopt;} // e.g. typed NaN
      catch (const std::length_error&) {return std::nullopt;} // optional lexical rendering budget
    return result;
}

void apply_builtin_annotation(TypeBuilderCore& builder,AnnotationSiteKind site,std::size_t index,
        std::string_view name,const std::vector<AnnotationArgument>& args,ArenaLimits limits) {
    // Format explicit inputs only. Invalid arguments are still rejected by
    // the lowerer; unsupported typed literals retain unknown lexical provenance.
    std::optional<AnnotationLexicalValues> lexical;
    try {lexical=format_builtin_arguments(builder,site,index,name,args,limits);}
    catch (const std::invalid_argument&) {} catch (const std::out_of_range&) {} catch (const std::bad_variant_access&) {}
    auto occurrence=std::make_shared<const BuiltinOccurrence>(std::string(name),std::move(lexical));
    builder.apply_builtin_occurrence(site,index,std::move(occurrence),[&]{lower_builtin_annotation(builder,site,index,name,args,limits);});
}

std::vector<AnnotationArgument> resolve_builtin_arguments(const TypeBuilderCore& builder,
        AnnotationSiteKind site,std::size_t index,std::string_view name,const AnnotationLexicalValues& values,
        ArenaLimits limits,std::size_t steps) {
    const auto* entry=find_builtin_annotation(name);
    if (!entry) throw std::invalid_argument("unknown builtin annotation");
    steps=(std::min)(steps,limits.validation_steps);
    const auto spec=builder.annotation_descriptor(site);validate_annotation_site(*spec,{0,site,index});
    const auto debit=[&](std::size_t n) {
        if (n>steps) throw std::length_error("builtin literal work budget");
        steps-=n;
    };
    const auto count=builtin_special_parameter_count(entry->form);
    std::vector<AnnotationArgument> args;
    if (count) {
        if (values.size()!=count) throw std::invalid_argument("builtin required arguments");
        TypeRef target;
        if (name=="value") {
            if (site!=AnnotationSiteKind::EnumLiteral) throw std::invalid_argument("enum value target");
        } else if (entry->form==BuiltinParameterForm::RepresentationBits) {
            if (site!=AnnotationSiteKind::Type) throw std::invalid_argument("representation target");
        } else target=builder.annotation_constant_type(site,index);
        for (std::size_t i=0;i<count;++i) {
            const auto key=builtin_special_parameter_name(entry->form,i);debit(key.size());
            const auto found=values.find(key);
            if (found==values.end()) throw std::invalid_argument("unknown builtin attribute");
            const auto& text=found->second;
            AnnotationValue value;
            if (entry->form==BuiltinParameterForm::RepresentationBits) {
                // Native evaluated mask: named single flag or unsigned numeric
                // literal (including unknown future bits). IDL | expressions
                // belong to the source evaluator, not this adapter.
                value=AnnotationLiteral::parse_representation_mask(text,steps);
            } else if (name=="value") {
                value=AnnotationLiteral::parse_integer(text,true,steps);
                const auto number=std::get<std::int64_t>(value);
                if (number<(std::numeric_limits<std::int32_t>::min)() || number>(std::numeric_limits<std::int32_t>::max)())
                    throw std::invalid_argument("enum value range");
            } else {
                value=AnnotationLiteral::parse(*target.arena(),target.node(),text,steps);
                std::size_t bytes=limits.name_bytes;
                AnnotationDeclaration::validate_constant(*target.arena(),target.node(),value,bytes,steps);
            }
            args.push_back({i,std::move(value)});
        }
        if (target && name!="default") {
            NumericRange range;
            if (name!="max") range.min=clone_annotation_value(args[0].value);
            if (name!="min") range.max=clone_annotation_value(args[name=="range"?1:0].value);
            validate_numeric_range(*target.arena(),target.node(),range,steps);
        }
        return args;
    }
    const auto declaration=make_builtin_declaration(name,limits);
    if (!declaration) throw std::logic_error("builtin signature not supported");
    const auto& parameters=declaration->parameters();
    if (values.size()>parameters.size()) throw std::invalid_argument("builtin argument count");
    for (const auto& item:values) {
        debit(item.first.size());std::size_t i=0;
        for (;i<parameters.size();++i) {debit(1);if (parameters[i].name==item.first) break;}
        if (i==parameters.size()) throw std::invalid_argument("unknown builtin attribute");
        auto value=AnnotationLiteral::parse(*declaration->arena(),parameters[i].type,item.second,steps);
        args.push_back({i,std::move(value)});
    }
    (void)declaration->apply(args,AnnotationOmissionPolicy::Idl42);
    return args;
}

void apply_builtin_lexical_annotation(TypeBuilderCore& builder,AnnotationSiteKind site,std::size_t index,
        std::string_view name,const AnnotationLexicalValues& values,ArenaLimits limits,std::size_t steps) {
    const auto args=resolve_builtin_arguments(builder,site,index,name,values,limits,steps);
    builder.apply_builtin_occurrence(site,index,std::make_shared<const BuiltinOccurrence>(std::string(name),values),[&]{
        lower_builtin_annotation(builder,site,index,name,args,limits);
    });
}

} // namespace dds::xtypes::detail

namespace dds::xtypes::detail::binding_candidate {

// 기존 두 바인딩의 공통 descriptor/member 경계. 오류/출력/수명 정책을 보존한다.
Status equal_annotation_descriptors(const AnnotationStringDescriptor& a,const AnnotationStringDescriptor* b,
        bool& out,std::size_t steps) noexcept {
    return boundary([&]{return publish_equality(b?DescriptorComparison(steps).annotation_equality(a,*b):EqualityDecision::NotEqual,out);});
}

Status get_annotation_value(const AnnotationStringDescriptor* d,std::string* out,std::string_view key) noexcept {
    if (!d || !out) return Status::BadParameter;
    return boundary([&]{
        if (key.size()>256 || !valid_utf8_no_nul(key)) return Status::BadParameter;
        const auto it=d->values().find(key);
        if (it==d->values().end()) return Status::NoData;
        std::string next=it->second;out->swap(next);return Status::Ok;
    });
}

Status get_all_annotation_values(const AnnotationStringDescriptor* d,AnnotationStringDescriptor::Values* out) noexcept {
    if (!d || !out) return Status::BadParameter;
    return boundary([&]{auto next=d->values();out->swap(next);return Status::Ok;});
}

Status set_annotation_value(AnnotationStringDescriptor* d,std::string_view key,std::string_view value) noexcept {
    if (!d) return Status::BadParameter;
    return boundary([&]{d->set_value(key,value);return Status::Ok;});
}

Status copy_annotation_descriptor(AnnotationStringDescriptor* out,const AnnotationStringDescriptor* other) noexcept {
    if (!out || !other) return Status::BadParameter;
    return boundary([&]{out->copy_from(*other);return Status::Ok;});
}

Status compare_annotation_descriptors(const AnnotationStringDescriptor& a,const AnnotationStringDescriptor& b,
        DescriptorComparisonResult& out,std::size_t steps) noexcept {
    return boundary([&]{out=DescriptorComparison(steps).annotations(a,b);return Status::Ok;});
}

Status check_annotation_descriptor(const AnnotationStringDescriptor& a,bool& out,std::size_t steps) noexcept {
    return boundary([&]{const auto result=a.check(steps);
        if (result==AnnotationStringCheck::UnsupportedLiteral || (result==AnnotationStringCheck::Consistent && a.type() && !a.type_ref())) return Status::Unsupported;
        out=result==AnnotationStringCheck::Consistent;return Status::Ok;});
}

Status check_type_descriptor(const TypeDescriptorProperties& d,bool& out,std::size_t steps) noexcept {
    return boundary([&]{const auto result=check_type_descriptor_context(d,steps);
        if (result==DescriptorPropertyCheck::Unsupported) return Status::Unsupported;
        out=result==DescriptorPropertyCheck::ValidSubset;return Status::Ok;});
}

Status check_member_descriptor(const MemberDescriptorProperties& d,Kind owner,bool adding,bool& out,
        std::size_t steps) noexcept {
    return boundary([&]{const auto result=d.check_properties(owner,adding,steps);
        if (result==DescriptorPropertyCheck::Unsupported) return Status::Unsupported;
        out=result==DescriptorPropertyCheck::ValidSubset;return Status::Ok;});
}

Status equal_type_descriptors(const TypeDescriptorProperties& a,DescriptorConstructionOptions ao,
        const TypeDescriptorProperties* b,const DescriptorConstructionOptions* bo,bool& out,std::size_t steps) noexcept {
    if (!b) {out=false;return Status::Ok;}
    if (!bo) return Status::BadParameter;
    if (ao.extensibility!=bo->extensibility || ao.nested!=bo->nested) {out=false;return Status::Ok;}
    return boundary([&]{return publish_equality(DescriptorComparison(steps).type_descriptor_equality(a,*b),out);});
}

Status equal_member_descriptors(const MemberDescriptorProperties& a,MemberConstructionOptions ao,
        const MemberDescriptorProperties* b,const MemberConstructionOptions* bo,bool& out,std::size_t steps) noexcept {
    if (!b) {out=false;return Status::Ok;}
    if (!bo) return Status::BadParameter;
    if (ao.key!=bo->key || ao.optional!=bo->optional || ao.must_understand!=bo->must_understand ||
            ao.shared!=bo->shared || ao.try_construct!=bo->try_construct) {out=false;return Status::Ok;}
    return boundary([&]{return publish_equality(DescriptorComparison(steps).member_descriptor_equality(a,*b),out);});
}

Status check_type_descriptor(const TypeDescriptorProperties& d,DescriptorConstructionOptions options,bool& out,
        std::size_t steps) noexcept {
    return boundary([&]{const auto result=check_type_descriptor_context(d,options,steps);
        if (result==DescriptorPropertyCheck::Unsupported) return Status::Unsupported;
        out=result==DescriptorPropertyCheck::ValidSubset;return Status::Ok;});
}

Status check_member_descriptor(const MemberDescriptorProperties& d,MemberConstructionOptions options,Kind owner,bool adding,
        bool& out,std::size_t steps) noexcept {
    return boundary([&]{const auto result=check_member_descriptor_properties(d,options,owner,adding,steps);
        if (result==DescriptorPropertyCheck::Unsupported) return Status::Unsupported;
        out=result==DescriptorPropertyCheck::ValidSubset;return Status::Ok;});
}

Status check_verbatim_descriptor(const VerbatimDescriptorValue& d,bool& out,
        std::size_t steps) noexcept {
    if (d.placement.size()>steps || d.text.size()>steps-d.placement.size()) return Status::OutOfResources;
    if (!valid_utf8_no_nul(d.placement) || !valid_utf8_no_nul(d.text)) {out=false;return Status::Ok;}
    for (const auto p:{VerbatimPlacement::BeginFile,VerbatimPlacement::BeforeDeclaration,
            VerbatimPlacement::BeginDeclaration,VerbatimPlacement::EndDeclaration,
            VerbatimPlacement::AfterDeclaration,VerbatimPlacement::EndFile}) {
        if (ascii_iequals(d.placement,placement_name(p))) {out=true;return Status::Ok;}
    }
    return Status::Unsupported;
}

Status copy_verbatim_descriptor(VerbatimDescriptorValue* out,const VerbatimDescriptorValue* other) noexcept {
    if (!out || !other) return Status::BadParameter;
    return boundary([&]{out->copy_from(*other);return Status::Ok;});
}

Status retained_verbatim(const TypeRef& owner,AnnotationSite site,VerbatimDescriptorValue& out,std::size_t index) {
    const auto* text=retained_text(owner,site);
    if (!text || index>=text->verbatim().size()) return Status::BadParameter;
    const auto& v=text->verbatim()[index];VerbatimDescriptorValue next{std::string(placement_name(v.placement)),v.text};
    out=std::move(next);return Status::Ok;
}

Status restore_custom(const std::optional<AnnotationDescriptorCore>& a,AnnotationStringDescriptor& out) {
    if (!a) return Status::BadParameter;
    auto map=a->lexical_values();if (!map) return Status::Unsupported;
    auto next=AnnotationStringDescriptor::restore(a->declaration(),*map,a->type_ref());out=std::move(next);return Status::Ok;
}

Status apply_descriptor_annotation(TypeBuilderCore& core,AnnotationSiteKind site,std::size_t index,
        const AnnotationStringDescriptor& annotation,ArenaLimits limits) {
    if (!annotation.type()) return Status::BadParameter;
    const auto name=annotation.type()->name();
    if (const auto* entry=find_builtin_annotation(name)) {
        auto declaration=make_builtin_declaration(name,limits);
        if (builtin_contextual_form(entry->form))
            declaration=make_contextual_builtin_declaration(name,contextual_builtin_target(core,site,index,name,limits),limits);
        if (!declaration) return Status::Unsupported;
        const auto schema=annotation.type_ref();
        if (!schema || !same_resolved_declaration(schema,annotation_type_ref(*declaration),limits.validation_steps))
            return Status::BadParameter; // reject forged or altered builtin schema
        auto args=annotation.resolve_arguments(limits.validation_steps);
        // XTypes 1.3 §7.3.1.2.5 supplies a type default when the declaration
        // has no explicit default. IDL 4.2 source syntax is stricter. Fill
        // only missing required values for the typed lowerer, not the
        // retained explicit map (or bare/explicit flags with a default).
        auto effective=declaration->apply(args,AnnotationOmissionPolicy::XTypes13);
        std::vector<bool> present(effective.size(),false);
        for (const auto& arg:args) present.at(arg.index)=true;
        for (std::size_t i=0;i<effective.size();++i)
            if (!present[i] && !declaration->parameters()[i].default_value)
                args.push_back({i,std::move(effective[i])});
        auto occurrence=std::make_shared<const BuiltinOccurrence>(name,annotation.values());
        core.apply_builtin_occurrence(site,index,std::move(occurrence),[&]{lower_builtin_annotation(core,site,index,name,args,limits);});
        return Status::Ok;
    }
    auto resolved=annotation.resolve_with_schema(limits.validation_steps);
    if (site==AnnotationSiteKind::Type) core.apply_annotation(resolved.first,resolved.second);
    else core.apply_annotation_to_member(site,index,resolved.first,resolved.second);
    return Status::Ok;
}

DescriptorConstructionOptions projected_options(const TypeSpec& spec) {
    if (const auto* s=std::get_if<StructSpec>(&spec)) return {s->ext,s->nested};
    if (const auto* u=std::get_if<UnionSpec>(&spec)) return {u->ext,u->nested};
    const auto ext=[](Extensibility value){return value==Extensibility::Final?AggregateExt::Final:AggregateExt::Appendable;};
    if (const auto* e=std::get_if<EnumSpec>(&spec)) return {ext(e->ext),false};
    if (const auto* b=std::get_if<BitmaskSpec>(&spec)) return {ext(b->ext),false};
    return {};
}

DescriptorConstructionOptions projected_options(const TypeView& view) {
    const auto type=view.model_type();return projected_options(type.spec());
}

MemberView DynamicTypeMember::current() const {
    if (frozen_) return *frozen_;
    const auto owner=builder_.lock();if (!owner) throw std::logic_error("expired builder member");
    const auto view=owner->core_->build();const auto member=view.get_member_by_name(name_,owner->limits_.validation_steps);
    if (!member) throw std::logic_error("missing builder member");
    return *member;
}

Status DynamicTypeMember::get_descriptor(MemberDescriptorProperties& out,MemberConstructionOptions& flags) const noexcept {
    return boundary([&]{const auto member=current();const auto d=member.get_descriptor();
        if (d.site.kind!=AnnotationSiteKind::StructMember && d.site.kind!=AnnotationSiteKind::UnionBranch &&
            d.site.kind!=AnnotationSiteKind::EnumLiteral && d.site.kind!=AnnotationSiteKind::BitFlag &&
            d.site.kind!=AnnotationSiteKind::AnnotationParameter) return Status::Unsupported;
        auto next=MemberDescriptorProperties::from(member);MemberConstructionOptions options;
        if (const auto* s=std::get_if<StructMember>(&d.definition)) options={s->key,s->optional,s->must_understand,s->external,s->try_construct};
        else if (const auto* u=std::get_if<UnionBranch>(&d.definition)) options={false,false,u->must_understand,u->external,u->try_construct};
        out=std::move(next);flags=options;return Status::Ok;});
}

Status DynamicTypeMember::get_custom_annotation(std::size_t index,AnnotationStringDescriptor& out) const noexcept {
    return boundary([&]{return restore_custom(current().custom_annotation(index),out);});
}

Status DynamicTypeMember::get_annotation_count(std::size_t& out) const noexcept {
    return boundary([&]{const auto member=current();out=member.custom_annotations().size()+member.builtin_occurrences().size();return Status::Ok;});
}

Status DynamicTypeMember::get_annotation(AnnotationStringDescriptor& out,std::size_t index) const noexcept {
    return boundary([&]{const auto member=current();return get_retained_annotation(member,out,index);});
}

Status DynamicTypeMember::get_verbatim_text_count(std::size_t& out) const noexcept {
    return boundary([&]{const auto member=current();out=retained_verbatim_count(member.declaring_type(),member.site());return Status::Ok;});
}

Status DynamicTypeMember::get_verbatim_text(VerbatimDescriptorValue& out,std::size_t index) const noexcept {
    return boundary([&]{const auto member=current();return retained_verbatim(member.declaring_type(),member.site(),out,index);});
}

Status DynamicTypeMember::compare_properties(const DynamicTypeMember& other,DescriptorComparisonResult& out,std::size_t steps) const noexcept {
    return boundary([&]{out=DescriptorComparison(steps).member_views(current(),other.current());return Status::Ok;});
}

Status DynamicTypeMember::equal_to(const DynamicTypeMember* other,bool& out,std::size_t steps) const noexcept {
    return boundary([&]{
        const auto a=current(); // validate even a nil-other comparison on a live handle
        if (!other) {out=false;return Status::Ok;}
        const auto b=other->current();
        if (!frozen_ && !other->frozen_ && !builder_.owner_before(other->builder_) &&
            !other->builder_.owner_before(builder_) && name_==other->name_) {
            if (!steps) return Status::OutOfResources;
            out=true;return Status::Ok;
        }
        return publish_equality(DescriptorComparison(steps).member_equality(a,b),out);
    });
}

} // namespace dds::xtypes::detail::binding_candidate

namespace dds::xtypes::detail::binding_candidate::modern {
[[noreturn]] void throw_binding_error(Status status) {
    switch (status) {
    case Status::Ok:break;
    case Status::BadParameter:throw InvalidArgumentError("invalid XTypes argument");
    case Status::Unsupported:throw UnsupportedError("XTypes projection not supported");
    case Status::Precondition:throw PreconditionNotMetError("XTypes precondition");
    case Status::OutOfResources:throw OutOfResourcesError("XTypes resource limit");
    case Status::NoData:throw Error("XTypes no data");
    case Status::Error:break;
    }
    throw Error("XTypes operation failed");
}
} // namespace dds::xtypes::detail::binding_candidate::modern
