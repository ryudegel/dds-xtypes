#pragma once
#include "DescriptorConstruction.hpp"
#include "AnnotationStringDescriptor.hpp"
#include "DescriptorComparison.hpp"
#include "BuiltinApplication.hpp"

namespace dds::xtypes::detail::binding_candidate {
// Integration candidate only. No installed DDS/IDL PSM ABI, no invented
// normative equals/is_consistent. Both call styles share these same objects.
enum class Status { Ok, BadParameter, Precondition, Unsupported, OutOfResources, Error, NoData };
template<class F> Status boundary(F&& f) noexcept {
    try {return f();}
    catch (const UnsupportedDescriptorConstruction&) {return Status::Unsupported;}
    catch (const UnsupportedAnnotationLiteral&) {return Status::Unsupported;}
    catch (const std::bad_alloc&) {return Status::OutOfResources;}
    catch (const std::length_error&) {return Status::OutOfResources;}
    catch (const std::invalid_argument&) {return Status::BadParameter;}
    catch (const std::out_of_range&) {return Status::BadParameter;}
    catch (const std::logic_error&) {return Status::Precondition;}
    catch (...) {return Status::Error;}
}
// Convert only a supported equality decision. On unsupported projection,
// the caller's output remains unchanged, rather than reporting false or true.
inline Status publish_equality(EqualityDecision decision,bool& out) noexcept {
    if (decision==EqualityDecision::Unavailable) return Status::Unsupported;
    out=decision==EqualityDecision::Equal;return Status::Ok;
}
inline Status equal_annotation_descriptors(const AnnotationStringDescriptor& a,const AnnotationStringDescriptor* b,
        bool& out,std::size_t steps=1000000) noexcept {
    return boundary([&]{return publish_equality(b?DescriptorComparison(steps).annotation_equality(a,*b):EqualityDecision::NotEqual,out);});
}
// Annex C explicit map operations. Missing key returns NoData in this
// candidate (the IDL leaves the error code unspecified). Copy before swap
// so caller-owned output remains unchanged on failure.
inline Status get_annotation_value(const AnnotationStringDescriptor* d,std::string* out,std::string_view key) noexcept {
    if (!d || !out) return Status::BadParameter;
    return boundary([&]{
        if (key.size()>256 || !valid_utf8_no_nul(key)) return Status::BadParameter;
        const auto it=d->values().find(key);
        if (it==d->values().end()) return Status::NoData;
        std::string next=it->second;out->swap(next);return Status::Ok;
    });
}
inline Status get_all_annotation_values(const AnnotationStringDescriptor* d,AnnotationStringDescriptor::Values* out) noexcept {
    if (!d || !out) return Status::BadParameter;
    return boundary([&]{auto next=d->values();out->swap(next);return Status::Ok;});
}
inline Status set_annotation_value(AnnotationStringDescriptor* d,std::string_view key,std::string_view value) noexcept {
    if (!d) return Status::BadParameter;
    return boundary([&]{d->set_value(key,value);return Status::Ok;});
}
inline Status copy_annotation_descriptor(AnnotationStringDescriptor* out,const AnnotationStringDescriptor* other) noexcept {
    if (!out || !other) return Status::BadParameter;
    return boundary([&]{out->copy_from(*other);return Status::Ok;});
}
// Candidate status-preserving descriptor operations. Unsupported projection
// is distinguishable from a known false result. The standard Boolean return
// cannot yet be exposed for every native kind.
inline Status compare_annotation_descriptors(const AnnotationStringDescriptor& a,const AnnotationStringDescriptor& b,
        DescriptorComparisonResult& out,std::size_t steps=1000000) noexcept {
    return boundary([&]{out=DescriptorComparison(steps).annotations(a,b);return Status::Ok;});
}
inline Status check_annotation_descriptor(const AnnotationStringDescriptor& a,bool& out,std::size_t steps=1000000) noexcept {
    return boundary([&]{const auto result=a.check(steps);
        if (result==AnnotationStringCheck::UnsupportedLiteral || (result==AnnotationStringCheck::Consistent && a.type() && !a.type_ref())) return Status::Unsupported;
        out=result==AnnotationStringCheck::Consistent;return Status::Ok;});
}
inline Status check_type_descriptor(const TypeDescriptorProperties& d,bool& out,std::size_t steps=1000000) noexcept {
    return boundary([&]{const auto result=check_type_descriptor_context(d,steps);
        if (result==DescriptorPropertyCheck::Unsupported) return Status::Unsupported;
        out=result==DescriptorPropertyCheck::ValidSubset;return Status::Ok;});
}
inline Status check_member_descriptor(const MemberDescriptorProperties& d,Kind owner,bool adding,bool& out,
        std::size_t steps=1000000) noexcept {
    return boundary([&]{const auto result=d.check_properties(owner,adding,steps);
        if (result==DescriptorPropertyCheck::Unsupported) return Status::Unsupported;
        out=result==DescriptorPropertyCheck::ValidSubset;return Status::Ok;});
}
// Shared Traditional pointer/value and Modern exception adapter operations.
// These are internal candidate contracts, not installed PSM signatures.
template<class Properties,class Options> Status copy_descriptor_value(Properties* out,Options* out_options,
        const Properties* other,const Options* other_options) noexcept {
    if (!out || !out_options || !other || !other_options) return Status::BadParameter;
    return boundary([&]{auto next=*other;auto flags=*other_options;using std::swap;
        swap(*out,next);swap(*out_options,flags);return Status::Ok;});
}
inline Status equal_type_descriptors(const TypeDescriptorProperties& a,DescriptorConstructionOptions ao,
        const TypeDescriptorProperties* b,const DescriptorConstructionOptions* bo,bool& out,std::size_t steps=1000000) noexcept {
    if (!b) {out=false;return Status::Ok;}
    if (!bo) return Status::BadParameter;
    if (ao.extensibility!=bo->extensibility || ao.nested!=bo->nested) {out=false;return Status::Ok;}
    return boundary([&]{return publish_equality(DescriptorComparison(steps).type_descriptor_equality(a,*b),out);});
}
inline Status equal_member_descriptors(const MemberDescriptorProperties& a,MemberConstructionOptions ao,
        const MemberDescriptorProperties* b,const MemberConstructionOptions* bo,bool& out,std::size_t steps=1000000) noexcept {
    if (!b) {out=false;return Status::Ok;}
    if (!bo) return Status::BadParameter;
    if (ao.key!=bo->key || ao.optional!=bo->optional || ao.must_understand!=bo->must_understand ||
            ao.shared!=bo->shared || ao.try_construct!=bo->try_construct) {out=false;return Status::Ok;}
    return boundary([&]{return publish_equality(DescriptorComparison(steps).member_descriptor_equality(a,*b),out);});
}
inline Status check_type_descriptor(const TypeDescriptorProperties& d,DescriptorConstructionOptions options,bool& out,
        std::size_t steps=1000000) noexcept {
    return boundary([&]{const auto result=check_type_descriptor_context(d,options,steps);
        if (result==DescriptorPropertyCheck::Unsupported) return Status::Unsupported;
        out=result==DescriptorPropertyCheck::ValidSubset;return Status::Ok;});
}
inline Status check_member_descriptor(const MemberDescriptorProperties& d,MemberConstructionOptions options,Kind owner,bool adding,
        bool& out,std::size_t steps=1000000) noexcept {
    return boundary([&]{const auto result=check_member_descriptor_properties(d,options,owner,adding,steps);
        if (result==DescriptorPropertyCheck::Unsupported) return Status::Unsupported;
        out=result==DescriptorPropertyCheck::ValidSubset;return Status::Ok;});
}
// Annex C projection of retained VerbatimText. Source language metadata
// stays in the underlying snapshot; the two-field descriptor omits it.
struct VerbatimDescriptorValue {
    std::string placement,text;
    void copy_from(const VerbatimDescriptorValue& other) {auto next=other;placement.swap(next.placement);text.swap(next.text);}
    bool equals(const VerbatimDescriptorValue& other) const noexcept {return placement==other.placement && text==other.text;}
};
inline std::string_view placement_name(VerbatimPlacement p) {
    switch (p) {
    case VerbatimPlacement::BeginFile:return "begin-declaration-file";
    case VerbatimPlacement::BeforeDeclaration:return "before-declaration";
    case VerbatimPlacement::BeginDeclaration:return "begin-declaration";
    case VerbatimPlacement::EndDeclaration:return "end-declaration";
    case VerbatimPlacement::AfterDeclaration:return "after-declaration";
    case VerbatimPlacement::EndFile:return "end-declaration-file";
    }
    throw std::invalid_argument("verbatim placement");
}
// Annex C declares is_consistent but does not define a separate operation
// contract for VerbatimTextDescriptor. Check the supported native subset
// against §7.2.2.4.8.2. Extensions are not necessarily invalid. Keep the
// original placement spelling and literal text, and never execute the text.
inline Status check_verbatim_descriptor(const VerbatimDescriptorValue& d,bool& out,
        std::size_t steps=1000000) noexcept {
    if (d.placement.size()>steps || d.text.size()>steps-d.placement.size()) return Status::OutOfResources;
    if (!valid_utf8_no_nul(d.placement) || !valid_utf8_no_nul(d.text)) {out=false;return Status::Ok;}
    for (const auto p:{VerbatimPlacement::BeginFile,VerbatimPlacement::BeforeDeclaration,
            VerbatimPlacement::BeginDeclaration,VerbatimPlacement::EndDeclaration,
            VerbatimPlacement::AfterDeclaration,VerbatimPlacement::EndFile}) {
        if (ascii_iequals(d.placement,placement_name(p))) {out=true;return Status::Ok;}
    }
    return Status::Unsupported;
}
inline Status copy_verbatim_descriptor(VerbatimDescriptorValue* out,const VerbatimDescriptorValue* other) noexcept {
    if (!out || !other) return Status::BadParameter;
    return boundary([&]{out->copy_from(*other);return Status::Ok;});
}
inline const BuiltinTextDetails* retained_text(const TypeRef& owner,AnnotationSite site) {
    // Caller holds the owning TypeRef for the duration of the borrowed view.
    const auto metadata=owner.metadata();return metadata && metadata->parts().builtin?metadata->parts().builtin->text_at(site):nullptr;
}
inline std::size_t retained_verbatim_count(const TypeRef& owner,AnnotationSite site) {
    const auto* text=retained_text(owner,site);return text?text->verbatim().size():0;
}
inline Status retained_verbatim(const TypeRef& owner,AnnotationSite site,VerbatimDescriptorValue& out,std::size_t index) {
    const auto* text=retained_text(owner,site);
    if (!text || index>=text->verbatim().size()) return Status::BadParameter;
    const auto& v=text->verbatim()[index];VerbatimDescriptorValue next{std::string(placement_name(v.placement)),v.text};
    out=std::move(next);return Status::Ok;
}
class DynamicTypeBuilder;
class DynamicTypeMember final {
public:
    explicit DynamicTypeMember(MemberView view):frozen_(std::move(view)) {}
    Status get_descriptor(MemberDescriptorProperties& out,MemberConstructionOptions& flags) const noexcept;
    Status get_descriptor(MemberDescriptorProperties* out,MemberConstructionOptions* flags) const noexcept {
        return out && flags?get_descriptor(*out,*flags):Status::BadParameter;
    }
    // Native resolved value/position access, independent of MemberDescriptor.
    Status get_enum_literal(EnumLiteral& out) const noexcept {
        return boundary([&]{const auto d=current().get_descriptor();const auto* e=std::get_if<EnumLiteral>(&d.definition);
            if (!e) return Status::Precondition;
            auto next=*e;out=std::move(next);return Status::Ok;});
    }
    Status get_enum_literal(EnumLiteral* out) const noexcept {return out?get_enum_literal(*out):Status::BadParameter;}
    Status get_bit_flag(BitFlag& out) const noexcept {
        return boundary([&]{const auto d=current().get_descriptor();const auto* b=std::get_if<BitFlag>(&d.definition);
            if (!b) return Status::Precondition;
            auto next=*b;out=std::move(next);return Status::Ok;});
    }
    Status get_bit_flag(BitFlag* out) const noexcept {return out?get_bit_flag(*out):Status::BadParameter;}
    Status check_descriptor_consistency(bool& out,std::size_t steps=3000000) const noexcept {
        return boundary([&]{const auto check=check_existing_member_descriptor(current(),steps);
            if (check==DescriptorPropertyCheck::Unsupported) return Status::Unsupported;
            out=check==DescriptorPropertyCheck::ValidSubset;return Status::Ok;});
    }
    Status check_descriptor_consistency(bool* out,std::size_t steps=3000000) const noexcept {
        return out?check_descriptor_consistency(*out,steps):Status::BadParameter;
    }
    Status get_name(std::string& out) const noexcept {
        return boundary([&]{auto next=current().get_name();out=std::move(next);return Status::Ok;});
    }
    Status get_name(std::string* out) const noexcept {return out?get_name(*out):Status::BadParameter;}
    Status get_id(std::optional<std::uint32_t>& out) const noexcept {
        return boundary([&]{out=current().get_id();return Status::Ok;});
    }
    Status get_id(std::optional<std::uint32_t>* out) const noexcept {return out?get_id(*out):Status::BadParameter;}
    Status get_custom_annotation_count(std::size_t& out) const noexcept {
        return boundary([&]{const auto member=current();out=member.custom_annotations().size();return Status::Ok;});
    }
    Status get_custom_annotation(std::size_t index,AnnotationStringDescriptor& out) const noexcept;
    // Counts retained records. Contextual builtin occurrences are projected
    // with the actual constant domain and an explicit native projection marker.
    Status get_annotation_count(std::size_t& out) const noexcept;
    Status get_annotation_count(std::size_t* out) const noexcept {return out?get_annotation_count(*out):Status::BadParameter;}
    Status get_annotation(AnnotationStringDescriptor& out,std::size_t index) const noexcept;
    Status get_annotation(AnnotationStringDescriptor* out,std::size_t index) const noexcept {
        return out?get_annotation(*out,index):Status::BadParameter;
    }
    Status get_verbatim_text_count(std::size_t& out) const noexcept;
    Status get_verbatim_text_count(std::size_t* out) const noexcept {return out?get_verbatim_text_count(*out):Status::BadParameter;}
    Status get_verbatim_text(VerbatimDescriptorValue& out,std::size_t index) const noexcept;
    Status get_verbatim_text(VerbatimDescriptorValue* out,std::size_t index) const noexcept {return out?get_verbatim_text(*out,index):Status::BadParameter;}
    Status compare_properties(const DynamicTypeMember& other,DescriptorComparisonResult& out,
            std::size_t steps=1000000) const noexcept;
    Status equal_to(const DynamicTypeMember* other,bool& out,std::size_t steps=1000000) const noexcept;
    Status equal_to(const DynamicTypeMember* other,bool* out,std::size_t steps=1000000) const noexcept {
        return out?equal_to(other,*out,steps):Status::BadParameter;
    }
    Status get_custom_annotation(std::size_t index,AnnotationStringDescriptor* out) const noexcept {
        return out?get_custom_annotation(index,*out):Status::BadParameter;
    }
private:
    friend class DynamicTypeBuilder;
    DynamicTypeMember(std::weak_ptr<const DynamicTypeBuilder> builder,std::string name)
        :builder_(std::move(builder)),name_(std::move(name)) {}
    MemberView current() const;
    std::optional<MemberView> frozen_;
    std::weak_ptr<const DynamicTypeBuilder> builder_;
    std::string name_;
};
using MemberRef=std::shared_ptr<const DynamicTypeMember>;
using MembersById=std::map<std::uint32_t,MemberRef>;
using MembersByName=std::map<std::string,MemberRef,std::less<>>;
inline Status restore_custom(const std::optional<AnnotationDescriptorCore>& a,AnnotationStringDescriptor& out) {
    if (!a) return Status::BadParameter;
    auto map=a->lexical_values();if (!map) return Status::Unsupported;
    auto next=AnnotationStringDescriptor::restore(a->declaration(),*map,a->type_ref());out=std::move(next);return Status::Ok;
}
// Oversize native literals are retained but cannot be returned as ObjectName values.
// The five contextual forms may be projected only with their occurrence domain;
// the catalog's globally declared concrete signature count remains 23/28.
inline Status restore_builtin(const BuiltinOccurrenceRef& a,AnnotationStringDescriptor& out,ArenaLimits limits={{32,128},1000000},
        const TypeRef& contextual_target={}) {
    if (!a || !a->lexical) return Status::Unsupported;
    auto declaration=make_builtin_declaration(a->name,limits);
    if (!declaration && contextual_target)
        declaration=make_contextual_builtin_declaration(a->name,contextual_target,limits);
    if (!declaration) return Status::Unsupported;
    for (const auto& e:*a->lexical) if (e.first.size()>256 || e.second.size()>256) return Status::Unsupported;
    const auto* entry=find_builtin_annotation(a->name);
    const bool contextual=entry && builtin_contextual_form(entry->form) && bool(contextual_target);
    auto next=AnnotationStringDescriptor::restore(declaration,*a->lexical,annotation_type_ref(*declaration),contextual);
    // Only this canonical factory path may attest the original IDL signature.
    // A caller-supplied contextual flag cannot establish builtin identity.
    next.retained_builtin_=contextual;
    out=std::move(next);return Status::Ok;
}
template<class View> Status get_retained_annotation(const View& view,AnnotationStringDescriptor& out,std::size_t index,
        ArenaLimits limits={{32,128},1000000}) {
    const auto& custom=view.custom_annotations();const auto& list=view.builtin_occurrences();
    const auto selected=select_annotation_occurrence(custom.size(),list.size(),index,
        [&](std::size_t i){return custom[i].order;},[&](std::size_t i){return list[i]->order;},limits.validation_steps);
    if (!selected) return Status::BadParameter;
    if (!selected->builtin) return restore_custom(view.custom_annotation(selected->index),out);
    const auto& occurrence=list[selected->index];
    const auto* entry=find_builtin_annotation(occurrence->name);
    if (entry && builtin_contextual_form(entry->form) && occurrence->lexical)
        return restore_builtin(occurrence,out,limits,contextual_builtin_target(view,occurrence->name,limits));
    return restore_builtin(occurrence,out,limits);
}
inline Status apply_descriptor_annotation(TypeBuilderCore& core,AnnotationSiteKind site,std::size_t index,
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
inline DescriptorConstructionOptions projected_options(const TypeSpec& spec) {
    if (const auto* s=std::get_if<StructSpec>(&spec)) return {s->ext,s->nested};
    if (const auto* u=std::get_if<UnionSpec>(&spec)) return {u->ext,u->nested};
    const auto ext=[](Extensibility value){return value==Extensibility::Final?AggregateExt::Final:AggregateExt::Appendable;};
    if (const auto* e=std::get_if<EnumSpec>(&spec)) return {ext(e->ext),false};
    if (const auto* b=std::get_if<BitmaskSpec>(&spec)) return {ext(b->ext),false};
    return {};
}
inline DescriptorConstructionOptions projected_options(const TypeView& view) {
    const auto type=view.model_type();return projected_options(type.spec());
}
class DynamicType final {
    friend class FactoryCore;
    struct FactoryPrimitiveTag {};
public:
    explicit DynamicType(TypeRef type):view_(std::move(type)) {}
    DynamicType(TypeRef type,FactoryPrimitiveTag):view_(std::move(type)),factory_primitive_(true) {}
    TypeRef model_type() const {return view_.model_type();}
    Kind get_kind() const {return view_.get_kind();}
    std::string get_name() const {return TypeDescriptorProperties::from(view_.get_descriptor()).name;}
    std::size_t get_member_count() const {
        const auto resolved=view_.model_type().resolve_alias();
        return binding_kind(resolved.spec())==Kind::Bitset?0:view_.get_member_count();
    }
    Status get_descriptor(TypeDescriptorProperties& out) const noexcept {
        return boundary([&]{auto next=TypeDescriptorProperties::from(view_.get_descriptor());out=std::move(next);return Status::Ok;});
    }
    Status get_descriptor(TypeDescriptorProperties* out) const noexcept {return out?get_descriptor(*out):Status::BadParameter;}
    Status get_descriptor(TypeDescriptorProperties& out,DescriptorConstructionOptions& options) const noexcept {
        return boundary([&]{auto next=TypeDescriptorProperties::from(view_.get_descriptor());
            auto flags=projected_options(view_);out=std::move(next);options=flags;return Status::Ok;});
    }
    Status get_descriptor(TypeDescriptorProperties* out,DescriptorConstructionOptions* options) const noexcept {
        return out && options?get_descriptor(*out,*options):Status::BadParameter;
    }
    std::size_t get_custom_annotation_count() const {return view_.custom_annotations().size();}
    std::size_t get_annotation_count() const {return view_.custom_annotations().size()+view_.builtin_occurrences().size();}
    Status get_annotation(AnnotationStringDescriptor& out,std::size_t index) const noexcept {
        return boundary([&]{return get_retained_annotation(view_,out,index);});
    }
    Status get_annotation(AnnotationStringDescriptor* out,std::size_t index) const noexcept {
        return out?get_annotation(*out,index):Status::BadParameter;
    }
    Status get_custom_annotation(std::size_t index,AnnotationStringDescriptor& out) const noexcept {
        return boundary([&]{return restore_custom(view_.custom_annotation(index),out);});
    }
    Status get_custom_annotation(std::size_t index,AnnotationStringDescriptor* out) const noexcept {
        return out?get_custom_annotation(index,*out):Status::BadParameter;
    }
    std::size_t get_verbatim_text_count() const {const auto owner=model_type();return retained_verbatim_count(owner,{owner.node(),AnnotationSiteKind::Type,0});}
    Status get_verbatim_text(VerbatimDescriptorValue& out,std::size_t index) const noexcept {
        return boundary([&]{const auto owner=model_type();return retained_verbatim(owner,{owner.node(),AnnotationSiteKind::Type,0},out,index);});
    }
    Status get_verbatim_text(VerbatimDescriptorValue* out,std::size_t index) const noexcept {return out?get_verbatim_text(*out,index):Status::BadParameter;}
    Status get_all_members(MembersById& out) const noexcept {
        return boundary([&]{MembersById next;for (auto member:view_.get_all_members()) {
            const auto id=member.get_id();
            if (!id && member.site().kind==AnnotationSiteKind::AnnotationParameter) return Status::Unsupported;
            if (id) next.emplace(*id,std::make_shared<const DynamicTypeMember>(std::move(member)));
        }out.swap(next);return Status::Ok;});
    }
    Status get_all_members(MembersById* out) const noexcept {return out?get_all_members(*out):Status::BadParameter;}
    Status get_all_members_by_name(MembersByName& out) const noexcept {
        return boundary([&]{MembersByName next;for (auto member:view_.get_all_members()) {
            if (member.site().kind==AnnotationSiteKind::Bitfield) continue; // native extension, not Table 51
            auto name=member.get_name();next.emplace(std::move(name),std::make_shared<const DynamicTypeMember>(std::move(member)));
        }out.swap(next);return Status::Ok;});
    }
    Status get_all_members_by_name(MembersByName* out) const noexcept {return out?get_all_members_by_name(*out):Status::BadParameter;}
    DescriptorComparisonResult compare_properties(const DynamicType& other,std::size_t steps=1000000) const {
        return DescriptorComparison(steps).types(model_type(),other.model_type());
    }
    Status get_member_by_index(MemberRef& out,std::size_t index) const noexcept {
        return query(out,[&]{return view_.get_member_by_index(index);});
    }
    Status get_member_by_name(MemberRef& out,std::string_view name) const noexcept {
        return query(out,[&]{return view_.get_member_by_name(name);});
    }
    Status get_member(MemberRef& out,std::uint32_t id) const noexcept {
        return query(out,[&]{return view_.get_member(id);});
    }
    Status get_member_by_index(MemberRef* out,std::size_t index) const noexcept {
        return out?get_member_by_index(*out,index):Status::BadParameter;
    }
    Status get_member_by_name(MemberRef* out,const char* name) const noexcept {
        return out && name?get_member_by_name(*out,name):Status::BadParameter;
    }
    Status get_member(MemberRef* out,std::uint32_t id) const noexcept {return out?get_member(*out,id):Status::BadParameter;}
    Status equal_to(const DynamicType* other,bool& out,std::size_t steps=1000000) const noexcept {
        return boundary([&]{return publish_equality(other?DescriptorComparison(steps).type_equality(model_type(),other->model_type()):EqualityDecision::NotEqual,out);});
    }
    Status equal_to(const DynamicType* other,bool* out,std::size_t steps=1000000) const noexcept {
        return out?equal_to(other,*out,steps):Status::BadParameter;
    }
    // Internal exact-retained comparison only, not normative equals.
    bool same_resolved_type(const DynamicType& other,std::size_t steps=1000000) const {
        return view_.same_resolved_type(other.view_,steps);
    }
private:
    template<class Q> Status query(MemberRef& out,Q&& q) const noexcept {
        return boundary([&]{auto member=q();if (!member || member->site().kind==AnnotationSiteKind::Bitfield) return Status::BadParameter;
            auto next=std::make_shared<const DynamicTypeMember>(std::move(*member));out=std::move(next);return Status::Ok;});
    }
    TypeView view_;
    bool factory_primitive_=false;
};
using TypeHandle=std::shared_ptr<const DynamicType>;
class DynamicTypeBuilder final : public std::enable_shared_from_this<DynamicTypeBuilder> {
public:
    DynamicTypeBuilder(std::unique_ptr<TypeBuilderCore> core,ArenaLimits limits):core_(std::move(core)),limits_(limits) {
        if (!core_) throw std::invalid_argument("nil builder core");
    }
    Kind get_kind() const {return core_->get_kind();}
    std::string get_name() const {
        const auto kind=get_kind();
        if (descriptor_collection(kind)) return TypeDescriptorProperties::from(core_->build().get_descriptor()).name;
        const auto fixed=predefined_descriptor_name(kind);return fixed.empty()?core_->get_name():std::string(fixed);
    }
    Status get_descriptor(TypeDescriptorProperties& out,DescriptorConstructionOptions& options) const noexcept {
        return boundary([&]{const auto spec=core_->descriptor();
            const auto* enumeration=std::get_if<EnumSpec>(spec.get());
            const auto* union_type=std::get_if<UnionSpec>(spec.get());
            // Only the known incomplete root forms bypass full publication.
            // For valid roots keep all links in one shared arena snapshot;
            // do not hide arbitrary build failures behind a local projection.
            const bool incomplete=(enumeration && enumeration->literals.empty()) ||
                (union_type && union_type->branches.empty());
            auto next=incomplete?TypeDescriptorProperties::from_spec(*spec,[&](NodeId node){return core_->descriptor_link(node);})
                :TypeDescriptorProperties::from(core_->build().get_descriptor());
            auto flags=projected_options(*spec);out=std::move(next);options=flags;return Status::Ok;});
    }
    Status get_descriptor(TypeDescriptorProperties* out,DescriptorConstructionOptions* options) const noexcept {
        return out && options?get_descriptor(*out,*options):Status::BadParameter;
    }
    Status get_custom_annotation_count(std::size_t& out) const noexcept {
        return boundary([&]{out=core_->custom_annotations(limits_.validation_steps).size();return Status::Ok;});
    }
    Status get_annotation_count(std::size_t& out) const noexcept {
        return boundary([&]{const auto count=core_->custom_annotations(limits_.validation_steps).size();
            out=count+core_->builtin_occurrences(AnnotationSiteKind::Type,0,limits_.validation_steps).size();return Status::Ok;});
    }
    Status get_annotation_count(std::size_t* out) const noexcept {return out?get_annotation_count(*out):Status::BadParameter;}
    Status get_annotation(AnnotationStringDescriptor& out,std::size_t index) const noexcept {
        return boundary([&]{const auto custom=core_->custom_annotations(limits_.validation_steps);
            const auto list=core_->builtin_occurrences(AnnotationSiteKind::Type,0,limits_.validation_steps);
            const auto selected=select_annotation_occurrence(custom.size(),list.size(),index,
                [&](std::size_t i){return custom[i].application_order();},[&](std::size_t i){return list[i]->order;},limits_.validation_steps);
            if (!selected) return Status::BadParameter;
            if (!selected->builtin) return restore_custom(custom[selected->index],out);
            const auto& occurrence=list[selected->index];const auto* entry=find_builtin_annotation(occurrence->name);
            if (entry && builtin_contextual_form(entry->form) && occurrence->lexical)
                return restore_builtin(occurrence,out,limits_,contextual_builtin_target(*core_,AnnotationSiteKind::Type,0,occurrence->name,limits_));
            return restore_builtin(occurrence,out,limits_);});
    }
    Status get_annotation(AnnotationStringDescriptor* out,std::size_t index) const noexcept {
        return out?get_annotation(*out,index):Status::BadParameter;
    }
    Status apply_annotation(const AnnotationStringDescriptor& annotation) noexcept {
        return boundary([&]{return apply_descriptor_annotation(*core_,AnnotationSiteKind::Type,0,annotation,limits_);});
    }
    Status apply_annotation(const AnnotationStringDescriptor* annotation) noexcept {
        return annotation?apply_annotation(*annotation):Status::BadParameter;
    }
    Status apply_annotation_to_member(std::uint32_t id,const AnnotationStringDescriptor& annotation) noexcept {
        return boundary([&]{Status status=Status::BadParameter;
            core_->with_member_annotation_target(id,limits_.validation_steps,[&](TypeBuilderCore& target,AnnotationSiteKind site,std::size_t index){
                status=apply_descriptor_annotation(target,site,index,annotation,limits_);return status==Status::Ok;
            });return status;});
    }
    Status apply_annotation_to_member(std::uint32_t id,const AnnotationStringDescriptor* annotation) noexcept {
        return annotation?apply_annotation_to_member(id,*annotation):Status::BadParameter;
    }
    // Native index-addressed extension for enumerated members (no MemberId).
    // It deliberately does not reinterpret an index as a standard MemberId.
    Status apply_annotation_to_enumerated_member(std::size_t index,const AnnotationStringDescriptor& annotation) noexcept {
        return boundary([&]{const auto kind=core_->member_edit_kind(limits_.validation_steps);
            if (kind!=Kind::Enum && kind!=Kind::Bitmask) return Status::Precondition;
            if (index>=core_->member_edit_count()) return Status::BadParameter;
            return apply_descriptor_annotation(*core_,kind==Kind::Enum?AnnotationSiteKind::EnumLiteral:AnnotationSiteKind::BitFlag,index,annotation,limits_);});
    }
    Status apply_annotation_to_enumerated_member(std::size_t index,const AnnotationStringDescriptor* annotation) noexcept {
        return annotation?apply_annotation_to_enumerated_member(index,*annotation):Status::BadParameter;
    }
    Status get_custom_annotation(std::size_t index,AnnotationStringDescriptor& out) const noexcept {
        return boundary([&]{const auto list=core_->custom_annotations(limits_.validation_steps);
            if (index>=list.size()) return Status::BadParameter;
            return restore_custom(list[index],out);});
    }
    Status get_custom_annotation(std::size_t index,AnnotationStringDescriptor* out) const noexcept {
        return out?get_custom_annotation(index,*out):Status::BadParameter;
    }
    Status get_all_members(MembersById& out) const noexcept {
        return boundary([&]{MembersById next;const auto owner=weak_from_this();if (owner.expired()) return Status::Precondition;
            if (empty_transitional_members()) {out.swap(next);return Status::Ok;}
            const auto view=core_->build();for (const auto& member:view.get_all_members(limits_.validation_steps)) {
                const auto id=member.get_id();
                if (!id && member.site().kind==AnnotationSiteKind::AnnotationParameter) return Status::Unsupported;
                if (id) next.emplace(*id,MemberRef(new DynamicTypeMember(owner,member.get_name())));
            }out.swap(next);return Status::Ok;});
    }
    Status get_all_members(MembersById* out) const noexcept {return out?get_all_members(*out):Status::BadParameter;}
    Status get_all_members_by_name(MembersByName& out) const noexcept {
        return boundary([&]{MembersByName next;const auto owner=weak_from_this();if (owner.expired()) return Status::Precondition;
            if (empty_transitional_members()) {out.swap(next);return Status::Ok;}
            const auto view=core_->build();for (const auto& member:view.get_all_members(limits_.validation_steps)) {
                if (member.site().kind==AnnotationSiteKind::Bitfield) continue;
                const auto name=member.get_name();next.emplace(name,MemberRef(new DynamicTypeMember(owner,name)));
            }out.swap(next);return Status::Ok;});
    }
    Status get_all_members_by_name(MembersByName* out) const noexcept {return out?get_all_members_by_name(*out):Status::BadParameter;}
    Status compare_properties(const DynamicType& other,DescriptorComparisonResult& out) const noexcept {
        return boundary([&]{const auto view=core_->build();out=DescriptorComparison(limits_.validation_steps).types(view.model_type(),other.model_type());return Status::Ok;});
    }
    Status equal_to(const DynamicType* other,bool& out,std::size_t steps=1000000) const noexcept {
        return boundary([&]{if (!other) {out=false;return Status::Ok;}
            const auto budget=(std::min)(steps,limits_.validation_steps);
            if (!budget) return Status::OutOfResources;
            // A frozen enum or union always has members (arena invariant).
            // A known empty transitional root cannot equal any frozen type:
            // either its kind or its member properties differ. Do not attempt
            // to publish the incomplete root merely to answer equals.
            if (empty_transitional_members()) {out=false;return Status::Ok;}
            const auto view=core_->build();return publish_equality(DescriptorComparison(budget).type_equality(view.model_type(),other->model_type()),out);});
    }
    Status equal_to(const DynamicType* other,bool* out,std::size_t steps=1000000) const noexcept {
        return out?equal_to(other,*out,steps):Status::BadParameter;
    }
    Status equal_builder(const DynamicTypeBuilder* other,bool& out,std::size_t steps=1000000) const noexcept {
        return boundary([&]{if (!other) {out=false;return Status::Ok;}
            if (!steps) return Status::OutOfResources;
            if (other==this) {out=true;return Status::Ok;}
            const auto budget=(std::min)({steps,limits_.validation_steps,other->limits_.validation_steps});
            if (!budget) return Status::OutOfResources;
            if (empty_transitional_members() || other->empty_transitional_members()) {
                if (get_kind()!=other->get_kind() || get_member_count()!=other->get_member_count()) {out=false;return Status::Ok;}
                // The builder-to-builder operation is a native extension.
                // Different names are conclusive, but an equal partial draft
                // requires a complete draft property/provenance projection.
                if (get_name()!=other->get_name()) {out=false;return Status::Ok;}
                return Status::Unsupported;
            }
            const auto a=core_->build(),b=other->core_->build();
            return publish_equality(DescriptorComparison(budget).type_equality(a.model_type(),b.model_type()),out);});
    }
    std::size_t get_member_count() const {
        const auto kind=core_->get_kind();
        if (kind==Kind::Bitset) return 0;
        if (kind==Kind::Alias) {
            const auto first=core_->effective_member_by_index(0,limits_.validation_steps);
            if (first && std::holds_alternative<BitfieldSpec>(first->definition())) return 0;
        }
        return core_->effective_member_count(limits_.validation_steps);
    }
    Status add_member(const MemberDescriptorProperties& member,MemberConstructionOptions flags={}) noexcept {
        return boundary([&]{const auto kind=core_->member_edit_kind(limits_.validation_steps);
            // XTypes 1.3 §7.5.2.9.4 / Table 55: resolve aliases before
            // checking whether the underlying kind permits member addition.
            if (kind!=Kind::Structure && kind!=Kind::Union && kind!=Kind::Annotation &&
                kind!=Kind::Enum && kind!=Kind::Bitmask) return Status::Precondition;
            add_descriptor_member(*core_,member,limits_,flags);return Status::Ok;});
    }
    Status add_member(const MemberDescriptorProperties* member,MemberConstructionOptions flags={}) noexcept {
        return member?add_member(*member,flags):Status::BadParameter;
    }
    // Native resolved-value extensions; not an OMG add_member mapping.
    Status add_enum_literal(const EnumLiteral& literal,std::size_t index) noexcept {
        return boundary([&]{if (!descriptor_identifier(literal.name,false)) return Status::BadParameter;
            core_->insert_enumerated_member(index,literal);return Status::Ok;});
    }
    Status add_enum_literal(const EnumLiteral* literal,std::size_t index) noexcept {
        return literal?add_enum_literal(*literal,index):Status::BadParameter;
    }
    Status add_bit_flag(const BitFlag& flag,std::size_t index) noexcept {
        return boundary([&]{if (!descriptor_identifier(flag.name,false)) return Status::BadParameter;
            core_->insert_enumerated_member(index,flag);return Status::Ok;});
    }
    Status add_bit_flag(const BitFlag* flag,std::size_t index) noexcept {
        return flag?add_bit_flag(*flag,index):Status::BadParameter;
    }
    Status apply_custom_annotation(const AnnotationStringDescriptor& annotation) noexcept {
        return boundary([&]{if (annotation.type() && find_builtin_annotation(annotation.type()->name())) return Status::Unsupported;
            auto resolved=annotation.resolve_with_schema(limits_.validation_steps);
            core_->apply_annotation(resolved.first,resolved.second);return Status::Ok;});
    }
    Status apply_custom_annotation(const AnnotationStringDescriptor* annotation) noexcept {
        return annotation?apply_custom_annotation(*annotation):Status::BadParameter;
    }
    Status apply_custom_annotation_to_member(std::uint32_t id,const AnnotationStringDescriptor& annotation) noexcept {
        return boundary([&]{if (annotation.type() && find_builtin_annotation(annotation.type()->name())) return Status::Unsupported;
            return core_->with_member_annotation_target(id,limits_.validation_steps,[&](TypeBuilderCore& target,AnnotationSiteKind site,std::size_t index){
                auto resolved=annotation.resolve_with_schema(limits_.validation_steps);
                target.apply_annotation_to_member(site,index,resolved.first,resolved.second);return true;
            })?Status::Ok:Status::BadParameter;});
    }
    Status apply_custom_annotation_to_member(std::uint32_t id,const AnnotationStringDescriptor* annotation) noexcept {
        return annotation?apply_custom_annotation_to_member(id,*annotation):Status::BadParameter;
    }
    Status build(TypeHandle& out) const noexcept {
        return boundary([&]{auto next=std::make_shared<const DynamicType>(core_->build().model_type());out=std::move(next);return Status::Ok;});
    }
    Status build(TypeHandle* out) const noexcept {return out?build(*out):Status::BadParameter;}
    Status get_member_by_index(MemberRef& out,std::size_t index) const noexcept {
        return query(out,[&]{return core_->effective_member_by_index(index,limits_.validation_steps);});
    }
    Status get_member_by_name(MemberRef& out,std::string_view name) const noexcept {
        return query(out,[&]{return core_->effective_member_by_name(name,limits_.validation_steps);});
    }
    Status get_member(MemberRef& out,std::uint32_t id) const noexcept {
        return query(out,[&]{return core_->effective_member_by_id(id,limits_.validation_steps);});
    }
    Status get_member_by_index(MemberRef* out,std::size_t index) const noexcept {return out?get_member_by_index(*out,index):Status::BadParameter;}
    Status get_member_by_name(MemberRef* out,const char* name) const noexcept {return out && name?get_member_by_name(*out,name):Status::BadParameter;}
    Status get_member(MemberRef* out,std::uint32_t id) const noexcept {return out?get_member(*out,id):Status::BadParameter;}
private:
    friend class DynamicTypeMember;
    // An empty enum or union without a base is a legitimate transitional
    // builder, but cannot yet publish a DynamicType. Its current member
    // maps are empty. Never suppress other publication failures, including
    // a union with inherited branches or an invalid nonempty declaration.
    bool empty_transitional_members() const {
        const auto spec=core_->descriptor();
        if (const auto* e=std::get_if<EnumSpec>(spec.get())) return e->literals.empty();
        if (const auto* u=std::get_if<UnionSpec>(spec.get())) return u->branches.empty() && !u->base;
        return false;
    }
    template<class Q> Status query(MemberRef& out,Q&& q) const noexcept {
        return boundary([&]{auto member=q();if (!member) return Status::BadParameter;
            const auto kind=core_->get_kind();
            if (kind==Kind::Bitset || (kind==Kind::Alias && std::holds_alternative<BitfieldSpec>(member->definition()))) return Status::BadParameter;
            const auto owner=weak_from_this();if (owner.expired()) return Status::Precondition;
            MemberRef next(new DynamicTypeMember(owner,member->name()));out=std::move(next);return Status::Ok;});
    }
    std::unique_ptr<TypeBuilderCore> core_;
    ArenaLimits limits_;
};
using BuilderHandle=std::shared_ptr<DynamicTypeBuilder>;
inline MemberView DynamicTypeMember::current() const {
    if (frozen_) return *frozen_;
    const auto owner=builder_.lock();if (!owner) throw std::logic_error("expired builder member");
    const auto view=owner->core_->build();const auto member=view.get_member_by_name(name_,owner->limits_.validation_steps);
    if (!member) throw std::logic_error("missing builder member");
    return *member;
}
inline Status DynamicTypeMember::get_descriptor(MemberDescriptorProperties& out,MemberConstructionOptions& flags) const noexcept {
    return boundary([&]{const auto member=current();const auto d=member.get_descriptor();
        if (d.site.kind!=AnnotationSiteKind::StructMember && d.site.kind!=AnnotationSiteKind::UnionBranch &&
            d.site.kind!=AnnotationSiteKind::EnumLiteral && d.site.kind!=AnnotationSiteKind::BitFlag &&
            d.site.kind!=AnnotationSiteKind::AnnotationParameter) return Status::Unsupported;
        auto next=MemberDescriptorProperties::from(member);MemberConstructionOptions options;
        if (const auto* s=std::get_if<StructMember>(&d.definition)) options={s->key,s->optional,s->must_understand,s->external,s->try_construct};
        else if (const auto* u=std::get_if<UnionBranch>(&d.definition)) options={false,false,u->must_understand,u->external,u->try_construct};
        out=std::move(next);flags=options;return Status::Ok;});
}
inline Status DynamicTypeMember::get_custom_annotation(std::size_t index,AnnotationStringDescriptor& out) const noexcept {
    return boundary([&]{return restore_custom(current().custom_annotation(index),out);});
}
inline Status DynamicTypeMember::get_annotation_count(std::size_t& out) const noexcept {
    return boundary([&]{const auto member=current();out=member.custom_annotations().size()+member.builtin_occurrences().size();return Status::Ok;});
}
inline Status DynamicTypeMember::get_annotation(AnnotationStringDescriptor& out,std::size_t index) const noexcept {
    return boundary([&]{const auto member=current();return get_retained_annotation(member,out,index);});
}
inline Status DynamicTypeMember::get_verbatim_text_count(std::size_t& out) const noexcept {
    return boundary([&]{const auto member=current();out=retained_verbatim_count(member.declaring_type(),member.site());return Status::Ok;});
}
inline Status DynamicTypeMember::get_verbatim_text(VerbatimDescriptorValue& out,std::size_t index) const noexcept {
    return boundary([&]{const auto member=current();return retained_verbatim(member.declaring_type(),member.site(),out,index);});
}
inline Status DynamicTypeMember::compare_properties(const DynamicTypeMember& other,DescriptorComparisonResult& out,std::size_t steps) const noexcept {
    return boundary([&]{out=DescriptorComparison(steps).member_views(current(),other.current());return Status::Ok;});
}
inline Status DynamicTypeMember::equal_to(const DynamicTypeMember* other,bool& out,std::size_t steps) const noexcept {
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
class FactoryCore final {
    template<class F> static Status make(BuilderHandle& out,ArenaLimits limits,F&& factory) noexcept {
        return boundary([&]{auto next=std::make_shared<DynamicTypeBuilder>(factory(),limits);out=std::move(next);return Status::Ok;});
    }
public:
    // Stateless factory: all ownership belongs to returned handles. There
    // is no registry/cache to clear and no mutable singleton lifetime race.
    static const FactoryCore* get_instance() noexcept {
        static const FactoryCore instance{};return &instance;
    }
    static Status delete_instance() noexcept {return Status::Ok;}
    // Candidate shared-reference deletion: release the supplied owning
    // reference, not other references or dependent immutable snapshots.
    // Nil and primitive deletion are required no-ops (XTypes 1.3 §7.5.2.2.10).
    static Status delete_type(TypeHandle& type) noexcept {
        if (type && !type->factory_primitive_) type.reset();
        return Status::Ok;
    }
    static Status create_bitmask_type(std::uint32_t bound,BuilderHandle& out,ArenaLimits limits) noexcept {
        if (!bound || bound>64) return Status::BadParameter;
        // The bound-only operation has no name/extensibility arguments.
        // Use a deterministic valid native name and the existing default
        // descriptor extensibility. This is a candidate policy, not a
        // standardized spelling or a globally registered type name.
        return make(out,limits,[&]{return TypeBuilderFactoryCore::create_bitmask_builder(
            std::string("Bitmask")+std::to_string(bound),bound,Extensibility::Appendable,limits);});
    }
    static Status create_string_type(std::uint32_t bound,BuilderHandle& out,ArenaLimits limits) noexcept {
        return make(out,limits,[&]{return TypeBuilderFactoryCore::create_string_builder(Kind::String8,bound,limits);});
    }
    static Status create_wstring_type(std::uint32_t bound,BuilderHandle& out,ArenaLimits limits) noexcept {
        return make(out,limits,[&]{return TypeBuilderFactoryCore::create_string_builder(Kind::String16,bound,limits);});
    }
    static Status create_sequence_type(const TypeHandle& element,std::uint32_t bound,BuilderHandle& out,ArenaLimits limits) noexcept {
        if (!element) return Status::BadParameter;
        return make(out,limits,[&]{return TypeBuilderFactoryCore::create_sequence_builder(element->model_type(),bound,limits);});
    }
    static Status create_array_type(const TypeHandle& element,const std::vector<std::uint32_t>& bound,BuilderHandle& out,ArenaLimits limits) noexcept {
        if (!element) return Status::BadParameter;
        return make(out,limits,[&]{return TypeBuilderFactoryCore::create_array_builder(element->model_type(),bound,limits);});
    }
    static Status create_map_type(const TypeHandle& key,const TypeHandle& element,std::uint32_t bound,BuilderHandle& out,ArenaLimits limits) noexcept {
        if (!key || !element) return Status::BadParameter;
        return make(out,limits,[&]{auto next=TypeBuilderFactoryCore::create_map_builder(key->model_type(),element->model_type(),bound,limits);
            (void)next->build();return next;});
    }
    static Status create_type(const TypeDescriptorProperties& d,BuilderHandle& out,ArenaLimits limits,
            DescriptorConstructionOptions options={}) noexcept {
        return boundary([&]{auto next=std::make_shared<DynamicTypeBuilder>(create_descriptor_builder(d,limits,options),limits);
            out=std::move(next);return Status::Ok;});
    }
    static Status create_type_copy(const TypeHandle& source,BuilderHandle& out,ArenaLimits limits) noexcept {
        if(!source)return Status::BadParameter;
        return boundary([&]{return create_type_copy(source->model_type(),out,limits);});
    }
    // import/provider가 이미 보유한 native snapshot에는 임시 PSM 객체를
    // 만들 필요가 없다. 기존 builder copy와 성공 후 output 발행을 재사용한다.
    static Status create_type_copy(const TypeRef& source,BuilderHandle& out,ArenaLimits limits) noexcept {
        if(!source)return Status::BadParameter;
        return make(out,limits,[&]{return TypeBuilderFactoryCore::create_type_copy(source,limits);});
    }
    static Status get_primitive_type(Kind kind,TypeHandle& out,ArenaLimits limits) noexcept {
        return boundary([&]{auto next=std::make_shared<const DynamicType>(TypeBuilderFactoryCore::get_primitive_type(kind,limits),DynamicType::FactoryPrimitiveTag{});
            out=std::move(next);return Status::Ok;});
    }
};
namespace traditional {
// Pointer argument style. Shared handles are provisional, not DDS _var ABI.
struct DynamicTypeBuilderFactory {
    static const DynamicTypeBuilderFactory* get_instance() noexcept {
        static const DynamicTypeBuilderFactory instance{};return &instance;
    }
    static Status delete_instance() noexcept {return FactoryCore::delete_instance();}
    static Status delete_type(TypeHandle* type) noexcept {return type?FactoryCore::delete_type(*type):Status::Ok;}
    static Status create_bitmask_type(std::uint32_t bound,BuilderHandle* out,ArenaLimits limits) noexcept {
        return out?FactoryCore::create_bitmask_type(bound,*out,limits):Status::BadParameter;
    }
    static Status create_string_type(std::uint32_t bound,BuilderHandle* out,ArenaLimits limits) noexcept {
        return out?FactoryCore::create_string_type(bound,*out,limits):Status::BadParameter;
    }
    static Status create_wstring_type(std::uint32_t bound,BuilderHandle* out,ArenaLimits limits) noexcept {
        return out?FactoryCore::create_wstring_type(bound,*out,limits):Status::BadParameter;
    }
    static Status create_sequence_type(const TypeHandle& element,std::uint32_t bound,BuilderHandle* out,ArenaLimits limits) noexcept {
        return out?FactoryCore::create_sequence_type(element,bound,*out,limits):Status::BadParameter;
    }
    static Status create_array_type(const TypeHandle& element,const std::vector<std::uint32_t>* bound,BuilderHandle* out,ArenaLimits limits) noexcept {
        return out && bound?FactoryCore::create_array_type(element,*bound,*out,limits):Status::BadParameter;
    }
    static Status create_map_type(const TypeHandle& key,const TypeHandle& element,std::uint32_t bound,BuilderHandle* out,ArenaLimits limits) noexcept {
        return out?FactoryCore::create_map_type(key,element,bound,*out,limits):Status::BadParameter;
    }
    static Status create_type(const TypeDescriptorProperties* d,BuilderHandle* out,ArenaLimits limits,DescriptorConstructionOptions options={}) noexcept {
        return d && out?FactoryCore::create_type(*d,*out,limits,options):Status::BadParameter;
    }
    static Status create_type_copy(const TypeHandle& source,BuilderHandle* out,ArenaLimits limits) noexcept {
        return out?FactoryCore::create_type_copy(source,*out,limits):Status::BadParameter;
    }
    static Status get_primitive_type(Kind kind,TypeHandle* out,ArenaLimits limits) noexcept {
        return out?FactoryCore::get_primitive_type(kind,*out,limits):Status::BadParameter;
    }
};
}
namespace modern {
// Reference argument style; delegates all work to exactly the same core.
using DynamicTypeBuilderFactory=FactoryCore;
}
} // namespace dds::xtypes::detail::binding_candidate
