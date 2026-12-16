#pragma once
#include "TypeRef.hpp"
#include "TypeEquality.hpp"
#include <algorithm>
#include <map>
#include <optional>
#include <memory>
#include <memory_resource>
#include <vector>

namespace dds::xtypes::detail {
// Native typed annotation descriptor. The public string-valued Annex C
// mapping is separate. Copies share immutable values until a successful edit.
class AnnotationDescriptorCore final {
public:
    AnnotationDescriptorCore(const AnnotationDescriptorCore&)=default;
    AnnotationDescriptorCore& operator=(const AnnotationDescriptorCore&)=default;
    explicit AnnotationDescriptorCore(std::shared_ptr<const AnnotationDeclaration> declaration,
            const std::vector<AnnotationArgument>& args={}) {
        if (!declaration) throw std::invalid_argument("null annotation declaration");
        auto values=declaration->apply(args);
        application_=std::make_shared<const AppliedAnnotation>(AppliedAnnotation{std::move(declaration),std::move(values)});
    }
private:
    friend class TypeView;
    friend class MemberView;
    friend class DraftMemberHandle;
    friend class TypeBuilderCore;
    // Construct from an already validated immutable attachment; no value copies.
    static AnnotationDescriptorCore from_attachment(std::shared_ptr<const AppliedAnnotation> application,TypeRef schema={}) {
        if (!application || !application->declaration ||
            application->values.size()!=application->declaration->parameters().size())
            throw std::invalid_argument("invalid annotation attachment");
        if (schema && !annotation_type_ref(*application->declaration).same_node(schema))
            throw std::invalid_argument("annotation attachment schema identity");
        return AnnotationDescriptorCore(std::move(application),std::move(schema),Validated{});
    }
public:
    std::shared_ptr<const AnnotationDeclaration> declaration() const {return application_->declaration;}
    TypeRef type_ref() const {return schema_?schema_:annotation_type_ref(*declaration());}
    std::shared_ptr<const AnnotationLexicalValues> lexical_values() const noexcept {return application_->lexical;}
    AnnotationOrder application_order() const noexcept {return application_->order;}
    std::size_t parameter_count() const noexcept {return application_->values.size();}
    std::optional<std::size_t> parameter_index(std::string_view name) const {
        const auto& parameters=application_->declaration->parameters();
        for (std::size_t i=0;i<parameters.size();++i) if (parameters[i].name==name) return i;
        return {};
    }
    AnnotationValue parameter_value(std::size_t index) const {
        return clone_annotation_value(application_->values.at(index));
    }
    std::vector<AnnotationArgument> arguments() const {
        std::vector<AnnotationArgument> args;args.reserve(parameter_count());
        for (std::size_t i=0;i<parameter_count();++i) args.push_back({i,parameter_value(i)});
        return args;
    }
    void set_parameter(std::size_t index,const AnnotationValue& value) {
        if (index>=parameter_count()) throw std::out_of_range("annotation parameter");
        auto values=declaration()->replace_parameter_value(application_->values,index,value);
        auto next=std::make_shared<const AppliedAnnotation>(AppliedAnnotation{declaration(),std::move(values)});
        application_.swap(next);
    }
    void set_parameter(std::string_view name,const AnnotationValue& value) {
        const auto index=parameter_index(name);
        if (!index) throw std::invalid_argument("unknown annotation parameter");
        set_parameter(*index,value);
    }
private:
    struct Validated {};
    AnnotationDescriptorCore(std::shared_ptr<const AppliedAnnotation> application,TypeRef schema,Validated)
        :application_(std::move(application)),schema_(std::move(schema)) {}
    std::shared_ptr<const AppliedAnnotation> application_;
    TypeRef schema_;
};
// Own the existing immutable sidecar through an aliasing shared pointer.
inline std::shared_ptr<const AppliedAnnotation> annotation_attachment(const TypeRef& owner,
        AnnotationSite site,std::size_t index) {
    const auto& list=owner.custom_annotations(site);
    if (index>=list.size()) return {};
    return std::shared_ptr<const AppliedAnnotation>(owner.metadata()->parts().custom,&list[index]);
}
inline std::shared_ptr<const BuiltinTextDetails> builtin_text_attachment(const TypeRef& owner,AnnotationSite site) {
    const auto meta=owner.metadata();
    if (!meta || !meta->parts().builtin) return {};
    const auto& sidecar=meta->parts().builtin;
    const auto* value=sidecar->text_at(site);
    return value?std::shared_ptr<const BuiltinTextDetails>(sidecar,value):nullptr;
}
// Descriptor views keep ownership; the raw spec remains the only authority.
class TypeDescriptorView final {
public:
    explicit TypeDescriptorView(TypeRef type):type_(std::move(type)) { (void)type_.node(); }
    TypeRef type() const { return type_; }
    const TypeSpec& spec() const & { return type_.spec(); }
    const TypeSpec& spec() const && = delete;
    Kind kind() const { return binding_kind(type_.spec()); }
    std::string name() const {
        const auto collection=type_.collection_name();
        return std::string(collection.empty()?binding_name(type_.spec()):collection);
    }
    // Native bounds: empty for kinds without bounds; array dimensions retained.
    std::vector<std::uint32_t> bounds() const {
        return std::visit([](const auto& s)->std::vector<std::uint32_t> {
            using T=std::decay_t<decltype(s)>;
            if constexpr (std::is_same_v<T,StringSpec> || std::is_same_v<T,SequenceSpec> ||
                          std::is_same_v<T,MapSpec> || std::is_same_v<T,EnumSpec> ||
                          std::is_same_v<T,BitmaskSpec>) return {s.bound};
            else if constexpr (std::is_same_v<T,ArraySpec>) return s.dimensions;
            else return {};
        },type_.spec());
    }
    TypeRef base_type() const {
        const auto& value=type_.spec();
        if (const auto* a=std::get_if<AliasSpec>(&value)) return type_.related(a->base);
        std::optional<NodeId> base;
        if (const auto* s=std::get_if<StructSpec>(&value)) base=s->base;
        else if (const auto* u=std::get_if<UnionSpec>(&value)) base=u->base;
        else if (const auto* b=std::get_if<BitsetSpec>(&value)) base=b->base;
        return base ? type_.related(*base) : TypeRef{};
    }
    TypeRef element_type() const {
        const auto& value=type_.spec();
        if (const auto* s=std::get_if<SequenceSpec>(&value)) return type_.related(s->element);
        if (const auto* a=std::get_if<ArraySpec>(&value)) return type_.related(a->element);
        if (const auto* m=std::get_if<MapSpec>(&value)) return type_.related(m->element);
        return {};
    }
    // String and bitmask element kinds are implicit in the semantic model.
    // The later public descriptor mapping may materialize a primitive handle.
    std::optional<Kind> implicit_element_kind() const {
        if (const auto* s=std::get_if<StringSpec>(&type_.spec())) return s->element_kind();
        if (std::holds_alternative<BitmaskSpec>(type_.spec())) return Kind::Boolean;
        return {};
    }
    TypeRef key_element_type() const {
        if (const auto* m=std::get_if<MapSpec>(&type_.spec())) return type_.related(m->key);
        return {};
    }
    TypeRef discriminator_type() const {
        if (const auto* u=std::get_if<UnionSpec>(&type_.spec())) return type_.related(u->discriminator);
        return {};
    }
    // Exact collection descriptor; no synthetic member or alias traversal here.
    NumericRange collection_numeric_range(AnnotationSiteKind role,std::size_t steps=1000000) const {
        const AnnotationSite site{type_.node(),role,0};
        const auto metadata=type_.metadata();
        if (metadata && metadata->parts().ranges)
            return metadata->parts().ranges->effective_collection(site,steps);
        range_step(steps);
        (void)collection_range_target(*type_.arena(),site);
        return {};
    }
    TypeUsageMetadata usage() const {
        auto metadata=type_.metadata();
        return metadata && metadata->parts().usage ? metadata->parts().usage->at(type_.node()) : TypeUsageMetadata{};
    }
private:
    TypeRef type_;
};

struct DiscriminatorDescriptor {
    bool declared_key, effective_key;
    TryConstruct try_construct;
    UnionIdPolicy id_policy;
};
using MemberDefinition=std::variant<StructMember,UnionBranch,EnumLiteral,BitFlag,BitfieldSpec,DiscriminatorDescriptor,AnnotationParameter>;
struct MemberViewDescriptor {
    TypeRef owner, type;
    AnnotationSite site;
    std::size_t index;
    std::optional<std::uint32_t> id;
    std::optional<Kind> implicit_kind;
    MemberDefinition definition;
};
class TypeView;
class MemberView final {
public:
    TypeRef declaring_type() const { return owner_; }
    AnnotationSite site() const noexcept { return site_; }
    std::size_t index() const noexcept { return index_; }
    // Local view identity, not normative deep equality.
    bool same_declaration(const MemberView& other) const noexcept {
        return owner_.same_snapshot(other.owner_) && site_.kind==other.site_.kind && site_.index==other.site_.index;
    }
    bool same_resolved_member(const MemberView& other,std::size_t steps=1000000) const {
        return site_.kind==other.site_.kind && site_.index==other.site_.index && index_==other.index_ &&
            same_resolved_declaration(owner_,other.owner_,steps);
    }
    std::string get_name() const { return std::string(name_view()); }
    MemberViewDescriptor get_descriptor() const {
        return {owner_,get_type(),site_,index_,get_id(),implicit_type_kind(),definition()};
    }
private:
    std::string_view name_view() const {
        switch (site_.kind) {
        case AnnotationSiteKind::StructMember: return std::get<StructSpec>(owner_.spec()).members.at(site_.index).name;
        case AnnotationSiteKind::UnionBranch: return std::get<UnionSpec>(owner_.spec()).branches.at(site_.index).name;
        case AnnotationSiteKind::EnumLiteral: return std::get<EnumSpec>(owner_.spec()).literals.at(site_.index).name;
        case AnnotationSiteKind::BitFlag: return std::get<BitmaskSpec>(owner_.spec()).flags.at(site_.index).name;
        case AnnotationSiteKind::Bitfield: return std::get<BitsetSpec>(owner_.spec()).fields.at(site_.index).name;
        case AnnotationSiteKind::AnnotationParameter: return std::get<AnnotationSpec>(owner_.spec()).parameters.at(site_.index).name;
        case AnnotationSiteKind::Discriminator: return "discriminator";
        default: throw std::logic_error("unsupported member site");
        }
    }
    MemberDefinition definition() const {
        switch (site_.kind) {
        case AnnotationSiteKind::StructMember: return std::get<StructSpec>(owner_.spec()).members.at(site_.index);
        case AnnotationSiteKind::UnionBranch: return std::get<UnionSpec>(owner_.spec()).branches.at(site_.index);
        case AnnotationSiteKind::EnumLiteral: return std::get<EnumSpec>(owner_.spec()).literals.at(site_.index);
        case AnnotationSiteKind::BitFlag: return std::get<BitmaskSpec>(owner_.spec()).flags.at(site_.index);
        case AnnotationSiteKind::Bitfield: return std::get<BitsetSpec>(owner_.spec()).fields.at(site_.index);
        case AnnotationSiteKind::AnnotationParameter: return std::get<AnnotationSpec>(owner_.spec()).parameters.at(site_.index);
        case AnnotationSiteKind::Discriminator: {
            const auto& u=std::get<UnionSpec>(owner_.spec());
            return DiscriminatorDescriptor{u.discriminator_key,owner_.arena()->union_discriminator_is_key(owner_.node()),
                u.discriminator_try_construct,u.id_policy};
        }
        default: throw std::logic_error("unsupported member site");
        }
    }
public:
    std::optional<std::uint32_t> get_id() const {
        if (site_.kind==AnnotationSiteKind::AnnotationParameter) return std::get<AnnotationSpec>(owner_.spec()).parameters.at(site_.index).member_id;
        if (site_.kind==AnnotationSiteKind::StructMember) return std::get<StructSpec>(owner_.spec()).members.at(site_.index).id;
        if (site_.kind==AnnotationSiteKind::UnionBranch) return std::get<UnionSpec>(owner_.spec()).branches.at(site_.index).id;
        if (site_.kind==AnnotationSiteKind::Discriminator &&
            std::get<UnionSpec>(owner_.spec()).id_policy==UnionIdPolicy::ReserveZero) return 0u;
        return {};
    }
    TypeRef get_type() const {
        switch (site_.kind) {
        case AnnotationSiteKind::StructMember: return owner_.related(std::get<StructSpec>(owner_.spec()).members.at(site_.index).type);
        case AnnotationSiteKind::UnionBranch: return owner_.related(std::get<UnionSpec>(owner_.spec()).branches.at(site_.index).type);
        case AnnotationSiteKind::Discriminator: return owner_.related(std::get<UnionSpec>(owner_.spec()).discriminator);
        case AnnotationSiteKind::EnumLiteral: return owner_;
        case AnnotationSiteKind::AnnotationParameter: return owner_.related(std::get<AnnotationSpec>(owner_.spec()).parameters.at(site_.index).type);
        default: return {};
        }
    }
    std::optional<Kind> implicit_type_kind() const {
        if (site_.kind==AnnotationSiteKind::BitFlag) return Kind::Boolean;
        if (site_.kind==AnnotationSiteKind::Bitfield) return std::get<BitsetSpec>(owner_.spec()).fields.at(site_.index).holder;
        return {};
    }
    const AnnotationAttachments::List& custom_annotations() const & { return owner_.custom_annotations(site_); }
    const AnnotationAttachments::List& custom_annotations() const && = delete;
    std::optional<AnnotationDescriptorCore> custom_annotation(std::size_t index) const {
        auto item=annotation_attachment(owner_,site_,index);
        if (!item) return {};
        auto schema=annotation_type_ref(*item->declaration,owner_);
        return AnnotationDescriptorCore::from_attachment(std::move(item),std::move(schema));
    }
    const BuiltinOccurrences& builtin_occurrences() const & {return owner_.builtin_occurrences(site_);}
    const BuiltinOccurrences& builtin_occurrences() const && = delete;
    std::shared_ptr<const BuiltinTextDetails> builtin_text() const {return builtin_text_attachment(owner_,site_);}
    // Borrowed default pointer is valid while this member's snapshot is retained.
    MemberDefaultSelection default_selection(std::size_t steps=1000000) const & {
        return default_selection_with_budget(steps);
    }
    MemberDefaultSelection default_selection(std::size_t=1000000) const && = delete;
    MemberDefaultSelection default_selection_with_budget(std::size_t& steps) const & {
        if (site_.kind==AnnotationSiteKind::AnnotationParameter) {
            const auto& p=std::get<AnnotationSpec>(owner_.spec()).parameters.at(site_.index);
            return {p.default_value?MemberDefaultKind::Explicit:MemberDefaultKind::TypeDefault,p.type,p.default_value?&*p.default_value:nullptr};
        }
        if (site_.kind!=AnnotationSiteKind::StructMember && site_.kind!=AnnotationSiteKind::UnionBranch)
            throw std::invalid_argument("default requires aggregate member");
        const auto metadata=owner_.metadata();
        if (metadata && metadata->parts().defaults) return metadata->parts().defaults->lookup_with_budget({site_.node,site_.index},steps);
        const auto target=member_default_target(*owner_.arena(),{site_.node,site_.index});
        return {target.optional ? MemberDefaultKind::Absent : MemberDefaultKind::TypeDefault,target.type,nullptr};
    }
    MemberDefaultSelection default_selection_with_budget(std::size_t&) const && = delete;
    // Use the declaring site, not the flattened member index.
    NumericRange effective_numeric_range(std::size_t steps=1000000) const {
        const auto site=aggregate_default_site();
        const auto metadata=owner_.metadata();
        if (metadata && metadata->parts().ranges)
            return metadata->parts().ranges->effective(site,steps);
        range_step(steps);
        return {};
    }
    // Diagnostic only: Unknown is not an implicit initialization policy.
    DefaultRangeAssessment assess_default_range(std::size_t steps=1000000) const {
        const auto site=aggregate_default_site();
        const auto metadata=owner_.metadata();
        if (metadata && metadata->parts().ranges)
            return metadata->parts().ranges->assess_default(site,metadata->parts().defaults.get(),steps);
        range_step(steps);
        const auto selected=default_selection(steps);
        if (selected.kind==MemberDefaultKind::Absent) return {selected.kind,DefaultRangeStatus::Absent};
        if (selected.kind==MemberDefaultKind::Unknown) return {selected.kind,DefaultRangeStatus::Unknown};
        return {selected.kind,DefaultRangeStatus::Unconstrained};
    }
private:
    MemberDefaultSite aggregate_default_site() const {
        if (site_.kind!=AnnotationSiteKind::StructMember && site_.kind!=AnnotationSiteKind::UnionBranch)
            throw std::invalid_argument("range requires aggregate member");
        return {site_.node,site_.index};
    }
    friend class TypeView;
    friend class BindingDataReference;
    MemberView(TypeRef owner, AnnotationSiteKind role, std::size_t local, std::size_t index)
        :owner_(std::move(owner)),site_{owner_.node(),role,local},index_(index) {}
    TypeRef owner_;
    AnnotationSite site_;
    std::size_t index_;
};

class TypeView final {
public:
    explicit TypeView(TypeRef type):type_(std::move(type)) { (void)type_.node(); }
    TypeRef model_type() const { return type_; }
    bool same_resolved_type(const TypeView& other,std::size_t steps=1000000) const {
        return same_resolved_declaration(type_,other.type_,steps);
    }
    TypeDescriptorView get_descriptor() const { return TypeDescriptorView(type_); }
    // Top-level key projection, not nested KeyHolder promotion or KeyHash.
    KeyProjectionStatus key_projection_status(std::size_t steps=1000000) const {
        return type_.arena()->key_projection_status(type_.node(),steps);
    }
    Kind get_kind() const { return binding_kind(type_.spec()); }
    std::string get_name() const {
        const auto collection=type_.collection_name();
        return std::string(collection.empty()?binding_name(type_.spec()):collection);
    }
    const BuiltinOccurrences& builtin_occurrences() const & {return type_.builtin_occurrences({type_.node(),AnnotationSiteKind::Type,0});}
    const BuiltinOccurrences& builtin_occurrences() const && = delete;
    const AnnotationAttachments::List& custom_annotations() const & {
        return type_.custom_annotations({type_.node(),AnnotationSiteKind::Type,0});
    }
    const AnnotationAttachments::List& custom_annotations() const && = delete;
    std::optional<AnnotationDescriptorCore> custom_annotation(std::size_t index) const {
        auto item=annotation_attachment(type_,{type_.node(),AnnotationSiteKind::Type,0},index);
        if (!item) return {};
        auto schema=annotation_type_ref(*item->declaration,type_);
        return AnnotationDescriptorCore::from_attachment(std::move(item),std::move(schema));
    }
    std::shared_ptr<const BuiltinTextDetails> builtin_text() const {
        return builtin_text_attachment(type_,{type_.node(),AnnotationSiteKind::Type,0});
    }
    // The discriminator is separate from branch enumeration; its ID is a
    // profile-dependent logical value, not an invented wire MemberId.
    std::optional<MemberView> get_discriminator(std::size_t steps=1000000) const {
        auto root=type_.resolve_alias(steps);
        if (!std::holds_alternative<UnionSpec>(root.spec())) return {};
        return MemberView(std::move(root),AnnotationSiteKind::Discriminator,0,0);
    }
    // Declaration selection, not a live value or sample index.
    std::optional<MemberView> select_union_member(DiscriminatorValue value,
            std::size_t steps=1000000) const {
        const auto arena=type_.arena();
        const auto root=arena->resolve_alias_with_budget(type_.node(),steps);
        if (!std::holds_alternative<UnionSpec>(arena->at(root)))
            throw std::invalid_argument("union selection requires union");
        debit(steps);
        const auto index=arena->select_union_branch(root,value);
        if (!index) return {};
        std::optional<MemberView> result;
        TypeView(type_.related(root)).visit_members(steps,[&](MemberView member) {
            if (member.index()!=*index) return true;
            result=std::move(member);
            return false;
        });
        if (!result) throw std::logic_error("union branch identity mismatch");
        return result;
    }
    std::vector<MemberView> get_all_members(std::size_t steps=1000000) const {
        std::vector<MemberView> result;
        visit_members(steps,[&](MemberView member){result.push_back(std::move(member));return true;});
        return result;
    }
    std::size_t get_member_count(std::size_t steps=1000000) const {
        std::size_t count=0;
        visit_members(steps,[&](const MemberView&){++count;return true;});
        return count;
    }
    std::optional<MemberView> get_member_by_index(std::size_t index,std::size_t steps=1000000) const {
        return find_member(steps,[&](const MemberView& m){return m.index()==index;});
    }
    std::optional<MemberView> get_member_by_name(std::string_view name,std::size_t steps=1000000) const {
        return find_member(steps,[&](const MemberView& m){return m.name_view()==name;});
    }
    std::optional<MemberView> get_member(std::uint32_t id,std::size_t steps=1000000) const {
        return find_member(steps,[&](const MemberView& m){return m.get_id()==id;});
    }
private:
    friend class StructureSlotLayout;
    friend class ValueLayout; // 동일 선언 순회를 공통 layout에서도 재사용한다.
    static void debit(std::size_t& steps) { if (!steps) throw std::length_error("dynamic member work budget"); --steps; }
    template<class Predicate> std::optional<MemberView> find_member(std::size_t steps,Predicate predicate) const {
        std::optional<MemberView> result;
        visit_members(steps,[&](MemberView member){
            if (!predicate(member)) return true;
            result=std::move(member); return false;
        });
        return result;
    }
    // Layout 생성에서만 별도 allocator를 전달한다. 일반 TypeView 순회는 기존 allocator를 유지한다.
    template<class Visitor,class Allocator=std::allocator<NodeId>>
    void visit_members(std::size_t& steps,Visitor visit,const Allocator& allocator=Allocator{}) const {
        const auto arena=type_.arena();
        const auto resolve=[&](NodeId id){return arena->resolve_alias_with_budget(id,steps);};
        visit_members_impl(resolve,[&]{debit(steps);},visit,allocator);
    }

    // 기존 순회 순서와 MemberView 생성은 한 곳에서 유지한다.
    // 공통 layout은 별도의 누적 debit 및 임시 allocator를 연결할 수 있다.
    template<class Resolve,class Charge,class Visitor,class Allocator>
    void visit_members_impl(Resolve resolve,Charge charge_visit,Visitor& visit,const Allocator& allocator) const {
        const auto arena=type_.arena();
        std::vector<NodeId,Allocator> chain(allocator);
        auto current=std::optional<NodeId>{type_.node()};
        while (current) {
            const auto node=resolve(*current);
            chain.push_back(node);
            const auto& value=arena->at(node);
            if (const auto* s=std::get_if<StructSpec>(&value)) current=s->base;
            else if (const auto* u=std::get_if<UnionSpec>(&value)) current=u->base;
            else if (const auto* b=std::get_if<BitsetSpec>(&value)) current=b->base;
            else current.reset();
        }
        std::size_t index=0;
        for (auto it=chain.rbegin();it!=chain.rend();++it) {
            const auto& value=arena->at(*it);
            std::size_t count=0; auto role=AnnotationSiteKind::Type;
            if (const auto* s=std::get_if<StructSpec>(&value)) {count=s->members.size();role=AnnotationSiteKind::StructMember;}
            else if (const auto* u=std::get_if<UnionSpec>(&value)) {count=u->branches.size();role=AnnotationSiteKind::UnionBranch;}
            else if (const auto* e=std::get_if<EnumSpec>(&value)) {count=e->literals.size();role=AnnotationSiteKind::EnumLiteral;}
            else if (const auto* b=std::get_if<BitmaskSpec>(&value)) {count=b->flags.size();role=AnnotationSiteKind::BitFlag;}
            else if (const auto* bs=std::get_if<BitsetSpec>(&value)) {count=bs->fields.size();role=AnnotationSiteKind::Bitfield;}
            else if (const auto* a=std::get_if<AnnotationSpec>(&value)) {count=a->parameters.size();role=AnnotationSiteKind::AnnotationParameter;}
            for (std::size_t i=0;i<count;++i) {
                charge_visit();
                if (!visit(MemberView(type_.related(*it),role,i,index++))) return;
            }
        }
    }
    TypeRef type_;
};
// T0 내부 구조체 레이아웃 계약. 공개 PSM의 MemberId 타입은 변경하지 않는다.
// 슬롯은 동일 snapshot/layout 내에서만 유효하며 wire ID가 아니다.
class StructureSlotLayout final {
public:
    struct MemberId { std::uint32_t value; };
    struct MemberIndex { std::size_t value; };
    struct SlotIndex { std::size_t value; };

    // base-first 평탄화. optional도 슬롯을 예약하며 존재 여부는 값 저장소 책임.
    // 선택적 resource는 slot/ID 테이블과 생성 중 상속 chain의 할당에 사용한다.
    // Layout이 resource를 소유하므로 공유 Layout의 마지막 해제까지 allocator가 유효하다.
    // 미지정 시 표준 new/delete resource를 사용하며 DynamicData 전용 의존성이 없다.
    explicit StructureSlotLayout(TypeRef type, std::size_t max_slots=100000,
                                 std::size_t steps=1000000,
                                 std::shared_ptr<std::pmr::memory_resource> resource={})
        : type_(std::move(type)),resource_(std::move(resource)),
          members_(memory_resource()),by_id_(memory_resource()) {
        const auto arena=type_.arena();
        const auto root=arena->resolve_alias_with_budget(type_.node(),steps);
        if (!std::holds_alternative<StructSpec>(arena->at(root)))
            throw std::invalid_argument("structure slot layout requires structure");
        // 한 번의 member walk. slot cap은 push 전에 적용하며 실패 시 미발행.
        TypeView(type_.related(root)).visit_members(steps,[&](MemberView member) {
            if (members_.size()>=max_slots) throw std::length_error("structure slot limit");
            const auto id=member.get_id();
            if (!id || member.index()!=members_.size()) throw std::logic_error("structure member identity");
            const auto slot=members_.size();
            if (!by_id_.emplace(*id,slot).second) throw std::logic_error("duplicate structure member ID");
            members_.push_back(std::move(member));
            return true;
        },std::pmr::polymorphic_allocator<NodeId>(memory_resource()));
    }
    StructureSlotLayout(const StructureSlotLayout&)=delete;
    StructureSlotLayout& operator=(const StructureSlotLayout&)=delete;
    TypeRef model_type() const { return type_; }
    bool belongs_to(const TypeRef& type) const noexcept { return type_.same_snapshot(type); }
    std::size_t slot_count() const noexcept { return members_.size(); }
    std::optional<SlotIndex> find_slot(MemberId id) const {
        const auto it=by_id_.find(id.value);
        return it==by_id_.end()?std::nullopt:std::optional<SlotIndex>{SlotIndex{it->second}};
    }
    std::optional<SlotIndex> find_slot(MemberIndex index) const noexcept {
        return index.value<members_.size()?std::optional<SlotIndex>{SlotIndex{index.value}}:std::nullopt;
    }
    // 반환된 MemberView가 snapshot을 보유한다. 참조를 빌려주지 않는다.
    MemberView member_at(SlotIndex slot) const { return members_.at(slot.value); }
private:
    std::pmr::memory_resource* memory_resource() const noexcept {
        return resource_?resource_.get():std::pmr::new_delete_resource();
    }
    TypeRef type_;
    // 컨테이너보다 먼저 선언하여 역순 소멸 때 resource가 마지막까지 살아 있도록 한다.
    std::shared_ptr<std::pmr::memory_resource> resource_;
    std::pmr::vector<MemberView> members_;
    std::pmr::map<std::uint32_t,std::size_t> by_id_;
};
// 표본 안의 현재 노출 순서. 선언 순서 및 저장 슬롯 주소와 독립적이다.
struct SampleIndex { std::uint64_t value; };

class StructureSampleIndexView final {
public:
    using SlotIndex=StructureSlotLayout::SlotIndex;

    // 현재 표본의 노출 여부와 정렬 순서를 저장소가 제공한다. 뷰는 원본
    // 표본에서 값을 읽거나 존재 여부를 추론하지 않으며 schema snapshot만 보유한다.
    StructureSampleIndexView(const StructureSlotLayout& schema,
            const std::vector<SlotIndex>& visible,std::size_t max_items=100000,std::size_t steps=1000000)
        : type_(schema.model_type()) {
        if (visible.size()>max_items || visible.size()>steps)
            throw std::length_error("structure sample index budget");
        if (visible.size()>schema.slot_count())
            throw std::invalid_argument("structure sample item count");
        // 임의 순서 스냅샷만 역방향 map을 생성한다.
        by_slot_.emplace();
        for (std::size_t i=0;i<visible.size();++i) {
            const auto slot=visible[i].value;
            if (slot>=schema.slot_count()) throw std::out_of_range("structure sample slot");
            if (!by_slot_->emplace(slot,i).second)
                throw std::invalid_argument("duplicate structure sample slot");
        }
        slots_=visible;
    }

    // 선언 슬롯 순서로 정렬된 목록은 단일 vector의 소유권만 인수한다.
    // 범위·중복·순서 검사 후에만 스냅샷을 발행하며 역방향 map을 생성하지 않는다.
    static StructureSampleIndexView from_ordered_slots(const StructureSlotLayout& schema,
            std::vector<SlotIndex>&& visible,std::size_t max_items=100000,std::size_t steps=1000000) {
        if (visible.size()>max_items || visible.size()>steps)
            throw std::length_error("structure sample index budget");
        if (visible.size()>schema.slot_count())
            throw std::invalid_argument("structure sample item count");
        for (std::size_t i=0;i<visible.size();++i) {
            if (visible[i].value>=schema.slot_count()) throw std::out_of_range("structure sample slot");
            if (i && visible[i-1].value>=visible[i].value)
                throw std::invalid_argument("structure sample slot order");
        }
        return StructureSampleIndexView(schema.model_type(),std::move(visible),OrderedSlots{});
    }

    bool matches_schema(const TypeRef& type) const noexcept { return type_.same_snapshot(type); }
    std::size_t size() const noexcept { return slots_.size(); }
    SlotIndex slot_at(SampleIndex index) const {
        if (index.value>=slots_.size()) throw std::out_of_range("structure sample index");
        return slots_[static_cast<std::size_t>(index.value)];
    }
    std::optional<SampleIndex> find_index(SlotIndex slot) const {
        // 정렬 스냅샷은 이진 탐색하고 임의 순서 스냅샷은 기존 map을 사용한다.
        if (!by_slot_) {
            const auto found=std::lower_bound(slots_.begin(),slots_.end(),slot,
                [](SlotIndex left,SlotIndex right) { return left.value<right.value; });
            if (found==slots_.end() || found->value!=slot.value) return {};
            return SampleIndex{static_cast<std::uint64_t>(found-slots_.begin())};
        }
        const auto found=by_slot_->find(slot.value);
        if (found==by_slot_->end()) return {};
        return SampleIndex{static_cast<std::uint64_t>(found->second)};
    }
private:
    struct OrderedSlots {};
    StructureSampleIndexView(TypeRef type,std::vector<SlotIndex>&& slots,OrderedSlots)
        : type_(std::move(type)),slots_(std::move(slots)) {}
    TypeRef type_;
    std::vector<SlotIndex> slots_;
    // MSVC의 빈 map 제어 노드 할당도 피하도록 정렬 경로에서는 생성 자체를 생략한다.
    std::optional<std::map<std::size_t,std::size_t>> by_slot_;
};

// Fixed-array schema addressing; not a DynamicData MemberId or sample index.
class ArrayIndexLayout final {
public:
    struct FlatIndex { std::uint64_t value; };
    explicit ArrayIndexLayout(TypeRef type,
            std::uint64_t max_elements=(std::numeric_limits<std::uint64_t>::max)(),
            std::size_t steps=1000000)
        : type_(std::move(type)) {
        const auto arena=type_.arena();
        const auto root=arena->resolve_alias_with_budget(type_.node(),steps);
        resolved_=type_.related(root);
        const auto* spec=std::get_if<ArraySpec>(&resolved_.spec());
        if (!spec) throw std::invalid_argument("array index layout requires array");
        debit(spec->dimensions.size(),steps);
        extent_=spec->array_extent();
        if (extent_>max_elements) throw std::length_error("array element limit");
    }
    TypeRef model_type() const { return type_; }
    TypeRef element_type() const { return resolved_.related(array().element); }
    bool belongs_to(const TypeRef& type) const noexcept { return type_.same_snapshot(type); }
    std::size_t rank() const { return array().dimensions.size(); }
    std::uint64_t extent() const noexcept { return extent_; }
    bool contains(FlatIndex index) const noexcept { return index.value<extent_; }
    // IDL order: first dimension slowest, last fastest. The checked full
    // extent guarantees that every valid prefix product/add fits uint64_t.
    FlatIndex flatten(const std::vector<std::uint32_t>& indices,
                      std::size_t steps=1000000) const {
        const auto& dims=array().dimensions;
        if (indices.size()!=dims.size()) throw std::invalid_argument("array index rank");
        debit(dims.size(),steps);
        std::uint64_t flat=0;
        for (std::size_t i=0;i<dims.size();++i) {
            if (indices[i]>=dims[i]) throw std::out_of_range("array coordinate");
            flat=flat*dims[i]+indices[i];
        }
        return {flat};
    }
    std::vector<std::uint32_t> coordinates(FlatIndex index,
                                          std::size_t steps=1000000) const {
        if (!contains(index)) throw std::out_of_range("array flat index");
        const auto& dims=array().dimensions;
        debit(dims.size(),steps);
        std::vector<std::uint32_t> result(dims.size());
        for (auto i=dims.size();i>0;--i) {
            result[i-1]=static_cast<std::uint32_t>(index.value%dims[i-1]);
            index.value/=dims[i-1];
        }
        return result;
    }
private:
    const ArraySpec& array() const { return std::get<ArraySpec>(resolved_.spec()); }
    static void debit(std::size_t work,std::size_t& steps) {
        if (work>steps) throw std::length_error("array index work budget");
        steps-=work;
    }
    TypeRef type_,resolved_;
    std::uint64_t extent_=0;
};
// Schema-only bound calculation: GEN does not construct a sample index.
inline std::uint64_t variable_collection_element_limit(const TypeSpec& resolved,std::uint64_t max_elements) {
    const auto declared_bound=std::visit([](const auto& def)->std::uint32_t {
        using T=std::decay_t<decltype(def)>;
        if constexpr (std::is_same_v<T,StringSpec> || std::is_same_v<T,SequenceSpec> ||
                      std::is_same_v<T,MapSpec>) return def.bound;
        else throw std::invalid_argument("variable collection index layout requires string, sequence or map");
    },resolved);
    return bounded_collection_limit(declared_bound,max_elements);
}
inline std::uint64_t variable_collection_element_limit(const TypeRef& type,std::uint64_t max_elements,
                                                        std::size_t steps=1000000) {
    const auto resolved=type.resolve_alias(steps);
    return variable_collection_element_limit(resolved.spec(),max_elements);
}

// 가변 컬렉션에서 현재 표본의 순서 위치와 성장 한계를 계산한다.
// 값 저장소가 현재 크기 및 순서를 제공하며, 이 뷰는 표본 수명이나 epoch를 소유하지 않는다.
class VariableCollectionIndexLayout final {
public:
    using SampleIndex=dds::xtypes::detail::SampleIndex;

    explicit VariableCollectionIndexLayout(TypeRef type,std::uint64_t sample_size,
            std::uint64_t max_elements=(std::numeric_limits<std::uint64_t>::max)(),
            std::size_t steps=1000000)
        : type_(std::move(type)),resolved_(type_.resolve_alias(steps)),size_(sample_size),
          limit_(variable_collection_element_limit(resolved_.spec(),max_elements)) {
        if (size_>limit_) throw std::length_error("variable collection item limit");
    }

    TypeRef model_type() const { return type_; }
    TypeDescriptorView descriptor() const { return TypeDescriptorView(resolved_); }
    bool belongs_to(const TypeRef& type) const noexcept { return type_.same_snapshot(type); }
    std::uint64_t size() const noexcept { return size_; }
    std::uint64_t element_limit() const noexcept { return limit_; }
    bool contains(SampleIndex index) const noexcept { return index.value<size_; }
    bool can_grow() const noexcept { return size_<limit_; }

    // 문자열과 시퀀스의 내부 0-based 자리만 계산한다. Map 삽입 위치는 키가 결정한다.
    std::optional<SampleIndex> append_index() const {
        if (!can_grow() || std::holds_alternative<MapSpec>(resolved_.spec())) return {};
        return SampleIndex{size_};
    }
private:
    TypeRef type_,resolved_;
    std::uint64_t size_,limit_;
};
} // namespace dds::xtypes::detail
