#pragma once
#include "DescriptorConstruction.hpp"
#include "AnnotationStringDescriptor.hpp"
#include "DescriptorComparison.hpp"
#include "BuiltinCatalog.hpp"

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
inline DescriptorConstructionOptions projected_options(const TypeView& view) {
    const auto type=view.model_type();const auto& spec=type.spec();
    if (const auto* s=std::get_if<StructSpec>(&spec)) return {s->ext,s->nested};
    if (const auto* u=std::get_if<UnionSpec>(&spec)) return {u->ext,u->nested};
    const auto ext=[](Extensibility value){return value==Extensibility::Final?AggregateExt::Final:AggregateExt::Appendable;};
    if (const auto* e=std::get_if<EnumSpec>(&spec)) return {ext(e->ext),false};
    if (const auto* b=std::get_if<BitmaskSpec>(&spec)) return {ext(b->ext),false};
    return {};
}
class DynamicType final {
public:
    explicit DynamicType(TypeRef type):view_(std::move(type)) {}
    TypeRef model_type() const {return view_.model_type();}
    Kind get_kind() const {return view_.get_kind();}
    std::string get_name() const {return TypeDescriptorProperties::from(view_.get_descriptor()).name;}
    std::size_t get_member_count() const {return view_.get_member_count();}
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
    Status get_custom_annotation(std::size_t index,AnnotationStringDescriptor& out) const noexcept {
        return boundary([&]{return restore_custom(view_.custom_annotation(index),out);});
    }
    Status get_custom_annotation(std::size_t index,AnnotationStringDescriptor* out) const noexcept {
        return out?get_custom_annotation(index,*out):Status::BadParameter;
    }
    Status get_all_members(MembersById& out) const noexcept {
        return boundary([&]{MembersById next;for (auto member:view_.get_all_members()) {
            const auto id=member.get_id();if (id) next.emplace(*id,std::make_shared<const DynamicTypeMember>(std::move(member)));
        }out.swap(next);return Status::Ok;});
    }
    Status get_all_members(MembersById* out) const noexcept {return out?get_all_members(*out):Status::BadParameter;}
    Status get_all_members_by_name(MembersByName& out) const noexcept {
        return boundary([&]{MembersByName next;for (auto member:view_.get_all_members()) {
            auto name=member.get_name();next.emplace(std::move(name),std::make_shared<const DynamicTypeMember>(std::move(member)));
        }out.swap(next);return Status::Ok;});
    }
    Status get_all_members_by_name(MembersByName* out) const noexcept {return out?get_all_members_by_name(*out):Status::BadParameter;}
    DescriptorComparisonResult compare_properties(const DynamicType& other,std::size_t steps=1000000) const {
        return DescriptorComparison(steps).types(model_type(),other.model_type());
    }
    Status get_member_by_index(MemberRef& out,std::size_t index) const noexcept {
        const auto status=query(out,[&]{return view_.get_member_by_index(index);});return status==Status::NoData?Status::BadParameter:status;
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
    // Internal exact-retained comparison only, not normative equals.
    bool same_resolved_type(const DynamicType& other,std::size_t steps=1000000) const {
        return view_.same_resolved_type(other.view_,steps);
    }
private:
    template<class Q> Status query(MemberRef& out,Q&& q) const noexcept {
        return boundary([&]{auto member=q();if (!member) return Status::NoData;
            auto next=std::make_shared<const DynamicTypeMember>(std::move(*member));out=std::move(next);return Status::Ok;});
    }
    TypeView view_;
};
using TypeHandle=std::shared_ptr<const DynamicType>;
class DynamicTypeBuilder final : public std::enable_shared_from_this<DynamicTypeBuilder> {
public:
    DynamicTypeBuilder(std::unique_ptr<TypeBuilderCore> core,ArenaLimits limits):core_(std::move(core)),limits_(limits) {
        if (!core_) throw std::invalid_argument("nil builder core");
    }
    Kind get_kind() const {return core_->get_kind();}
    std::string get_name() const {const auto fixed=predefined_descriptor_name(get_kind());return fixed.empty()?core_->get_name():std::string(fixed);}
    Status get_descriptor(TypeDescriptorProperties& out,DescriptorConstructionOptions& options) const noexcept {
        return boundary([&]{const auto view=core_->build();auto next=TypeDescriptorProperties::from(view.get_descriptor());
            auto flags=projected_options(view);out=std::move(next);options=flags;return Status::Ok;});
    }
    Status get_descriptor(TypeDescriptorProperties* out,DescriptorConstructionOptions* options) const noexcept {
        return out && options?get_descriptor(*out,*options):Status::BadParameter;
    }
    Status get_custom_annotation_count(std::size_t& out) const noexcept {
        return boundary([&]{out=core_->custom_annotations(limits_.validation_steps).size();return Status::Ok;});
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
            const auto view=core_->build();for (const auto& member:view.get_all_members(limits_.validation_steps)) {
                const auto id=member.get_id();if (id) next.emplace(*id,MemberRef(new DynamicTypeMember(owner,member.get_name())));
            }out.swap(next);return Status::Ok;});
    }
    Status get_all_members(MembersById* out) const noexcept {return out?get_all_members(*out):Status::BadParameter;}
    Status get_all_members_by_name(MembersByName& out) const noexcept {
        return boundary([&]{MembersByName next;const auto owner=weak_from_this();if (owner.expired()) return Status::Precondition;
            const auto view=core_->build();for (const auto& member:view.get_all_members(limits_.validation_steps)) {
                const auto name=member.get_name();next.emplace(name,MemberRef(new DynamicTypeMember(owner,name)));
            }out.swap(next);return Status::Ok;});
    }
    Status get_all_members_by_name(MembersByName* out) const noexcept {return out?get_all_members_by_name(*out):Status::BadParameter;}
    Status compare_properties(const DynamicType& other,DescriptorComparisonResult& out) const noexcept {
        return boundary([&]{const auto view=core_->build();out=DescriptorComparison(limits_.validation_steps).types(view.model_type(),other.model_type());return Status::Ok;});
    }
    std::size_t get_member_count() const {return core_->effective_member_count(limits_.validation_steps);}
    Status add_member(const MemberDescriptorProperties& member,MemberConstructionOptions flags={}) noexcept {
        return boundary([&]{add_descriptor_member(*core_,member,limits_,flags);return Status::Ok;});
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
            const auto index=core_->declared_member_index_by_id(id,limits_.validation_steps);
            if (!index) return core_->effective_member_by_id(id,limits_.validation_steps)?Status::Unsupported:Status::BadParameter;
            const auto kind=core_->get_kind();if (kind!=Kind::Structure && kind!=Kind::Union && kind!=Kind::Annotation) return Status::Unsupported;
            auto resolved=annotation.resolve_with_schema(limits_.validation_steps);
            core_->apply_annotation_to_member(kind==Kind::Structure?AnnotationSiteKind::StructMember:
                kind==Kind::Annotation?AnnotationSiteKind::AnnotationParameter:AnnotationSiteKind::UnionBranch,
                *index,resolved.first,resolved.second);return Status::Ok;});
    }
    Status apply_custom_annotation_to_member(std::uint32_t id,const AnnotationStringDescriptor* annotation) noexcept {
        return annotation?apply_custom_annotation_to_member(id,*annotation):Status::BadParameter;
    }
    Status build(TypeHandle& out) const noexcept {
        return boundary([&]{auto next=std::make_shared<const DynamicType>(core_->build().model_type());out=std::move(next);return Status::Ok;});
    }
    Status build(TypeHandle* out) const noexcept {return out?build(*out):Status::BadParameter;}
    Status get_member_by_index(MemberRef& out,std::size_t index) const noexcept {
        const auto status=query(out,[&]{return core_->effective_member_by_index(index,limits_.validation_steps);});return status==Status::NoData?Status::BadParameter:status;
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
    template<class Q> Status query(MemberRef& out,Q&& q) const noexcept {
        return boundary([&]{auto member=q();if (!member) return Status::NoData;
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
class FactoryCore final {
    template<class F> static Status make(BuilderHandle& out,ArenaLimits limits,F&& factory) noexcept {
        return boundary([&]{auto next=std::make_shared<DynamicTypeBuilder>(factory(),limits);out=std::move(next);return Status::Ok;});
    }
public:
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
        if (!source) return Status::BadParameter;
        return boundary([&]{auto next=std::make_shared<DynamicTypeBuilder>(TypeBuilderFactoryCore::create_type_copy(source->model_type(),limits),limits);
            out=std::move(next);return Status::Ok;});
    }
    static Status get_primitive_type(Kind kind,TypeHandle& out,ArenaLimits limits) noexcept {
        return boundary([&]{auto next=std::make_shared<const DynamicType>(TypeBuilderFactoryCore::get_primitive_type(kind,limits));
            out=std::move(next);return Status::Ok;});
    }
};
namespace traditional {
// Pointer argument style. Shared handles are provisional, not DDS _var ABI.
struct DynamicTypeBuilderFactory {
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
