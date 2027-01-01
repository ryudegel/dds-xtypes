// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "AnnotationMemberInsertion.hpp"
#include "TypeGraphDraft.hpp"
#include "TypeView.hpp"

namespace dds::xtypes::detail {
namespace binding_candidate {class DynamicTypeBuilder;}
// Native live read handle; not a public DynamicTypeMember mapping. Like the
// draft, it is thread-confined. Destructive native edits invalidate handles.
class DraftMemberHandle final {
public:
    std::size_t index() const noexcept {return index_;}
    std::size_t local_index() const noexcept {return local_;}
    bool valid() const noexcept {return !epoch_.expired() && !graph_.expired();}
    MemberDefinition definition() const {
        const auto graph=graph_.lock();
        if (!graph || epoch_.expired()) throw std::logic_error("expired draft member");
        const auto spec=graph->descriptor(owner_);
        return std::visit([&](const auto& s)->MemberDefinition {
            using T=std::decay_t<decltype(s)>;
            if constexpr (std::is_same_v<T,StructSpec>) return s.members.at(local_);
            else if constexpr (std::is_same_v<T,UnionSpec>) return s.branches.at(local_);
            else if constexpr (std::is_same_v<T,EnumSpec>) return s.literals.at(local_);
            else if constexpr (std::is_same_v<T,BitmaskSpec>) return s.flags.at(local_);
            else if constexpr (std::is_same_v<T,BitsetSpec>) return s.fields.at(local_);
            else if constexpr (std::is_same_v<T,AnnotationSpec>) return s.parameters.at(local_);
            else throw std::logic_error("missing draft member");
        },*spec);
    }
    std::string name() const {
        return std::visit([](const auto& m)->std::string {
            using T=std::decay_t<decltype(m)>;
            if constexpr (std::is_same_v<T,DiscriminatorDescriptor>) return "discriminator";
            else return m.name;
        },definition());
    }
    std::optional<std::uint32_t> id() const {
        return std::visit([](const auto& m)->std::optional<std::uint32_t> {
            using T=std::decay_t<decltype(m)>;
            if constexpr (std::is_same_v<T,StructMember> || std::is_same_v<T,UnionBranch>) return m.id;
            else if constexpr (std::is_same_v<T,AnnotationParameter>) return m.member_id;
            else return {};
        },definition());
    }
    std::vector<AnnotationDescriptorCore> custom_annotations(std::size_t steps=1000000) const {
        auto graph=graph_.lock();
        if (!graph || epoch_.expired()) throw std::logic_error("expired draft member");
        const auto spec=graph->descriptor(owner_);
        const auto kind=std::visit([](const auto& s)->AnnotationSiteKind {
            using T=std::decay_t<decltype(s)>;
            if constexpr (std::is_same_v<T,StructSpec>) return AnnotationSiteKind::StructMember;
            else if constexpr (std::is_same_v<T,UnionSpec>) return AnnotationSiteKind::UnionBranch;
            else if constexpr (std::is_same_v<T,EnumSpec>) return AnnotationSiteKind::EnumLiteral;
            else if constexpr (std::is_same_v<T,BitmaskSpec>) return AnnotationSiteKind::BitFlag;
            else if constexpr (std::is_same_v<T,BitsetSpec>) return AnnotationSiteKind::Bitfield;
            else if constexpr (std::is_same_v<T,AnnotationSpec>) return AnnotationSiteKind::AnnotationParameter;
            else throw std::logic_error("missing draft member");
        },*spec);
        std::vector<AnnotationDescriptorCore> result;
        for (auto& item:graph->custom_annotation_handles(owner_,kind,local_,steps))
            result.push_back(AnnotationDescriptorCore::from_attachment(std::move(item.application),std::move(item.schema)));
        return result;
    }
    // Materialize only the declared field dependency. The effective index
    // may differ from the declaring slot after base-first insertion.
    TypeRef structure_field_type() const {
        const auto graph=graph_.lock();
        if (!graph || epoch_.expired()) throw std::logic_error("expired draft member");
        return graph->annotation_constant_type(owner_,AnnotationSiteKind::StructMember,local_);
    }
    // For non-optional fields, unknown imported defaults block alias inheritance.
    std::shared_ptr<const AnnotationValue> structure_default(const TypeRef& type,std::size_t& steps) const {
        const auto graph=graph_.lock();
        if (!graph || epoch_.expired()) throw std::logic_error("expired draft member");
        bool unknown=false;
        auto value=graph->explicit_member_default(owner_,local_,&unknown);
        if (value || unknown || !std::holds_alternative<AliasSpec>(type.spec())) return value;
        const auto metadata=type.metadata();
        if (!metadata || !metadata->parts().defaults) return {};
        const auto& defaults=metadata->parts().defaults;
        const auto selected=defaults->lookup_alias_with_budget(type.node(),steps);
        if (!selected.value) return {};
        return std::shared_ptr<const AnnotationValue>(defaults,selected.value);
    }
    std::shared_ptr<const AnnotationValue> explicit_default() const {
        auto graph=graph_.lock();
        if (!graph || epoch_.expired()) throw std::logic_error("expired draft member");
        const auto spec=graph->descriptor(owner_);
        if (const auto* a=std::get_if<AnnotationSpec>(spec.get())) {
            const auto& value=a->parameters.at(local_).default_value;
            return value?std::make_shared<const AnnotationValue>(clone_annotation_value(*value)):nullptr;
        }
        return graph->explicit_member_default(owner_,local_);
    }
    std::shared_ptr<const NumericRange> declared_range() const {
        auto graph=graph_.lock();
        if (!graph || epoch_.expired()) throw std::logic_error("expired draft member");
        return graph->member_range(owner_,local_);
    }
    bool same_location(const DraftMemberHandle& other) const {
        const auto graph=graph_.lock(),rhs=other.graph_.lock();
        const auto epoch=epoch_.lock(),other_epoch=other.epoch_.lock();
        return graph && graph==rhs && epoch && epoch==other_epoch && local_==other.local_ &&
            graph->local_id(owner_)==graph->local_id(other.owner_);
    }
private:
    friend class TypeBuilderCore;
    DraftMemberHandle(const std::shared_ptr<TypeGraphDraft>& graph,const std::shared_ptr<const int>& epoch,
            TypeGraphDraft::Id owner,std::size_t local,std::size_t index)
        :graph_(graph),epoch_(epoch),owner_(std::move(owner)),local_(local),index_(index) {}
    std::weak_ptr<TypeGraphDraft> graph_;
    std::weak_ptr<const int> epoch_;
    TypeGraphDraft::Id owner_;
    std::size_t local_,index_;
};
// Native single-root construction facade. Not the final Annex C PSM.
class TypeBuilderCore final {
public:
    explicit TypeBuilderCore(ArenaLimits limits):graph_(std::make_shared<TypeGraphDraft>(limits)),root_(graph_->reserve_type()) {}
    TypeBuilderCore(ArenaLimits limits,const TypeRef& source):graph_(std::make_shared<TypeGraphDraft>(limits)),root_(graph_->import_type(source)) {}
    TypeBuilderCore(ArenaLimits limits,const TypeRef& source,std::size_t& remaining)
        :graph_(std::make_shared<TypeGraphDraft>(limits)),root_(graph_->import_type_with_budget(source,remaining)) {}
    TypeBuilderCore(ArenaLimits limits,const TypeRef& source,std::size_t& remaining,OperationBudget& budget)
        :graph_(std::make_shared<TypeGraphDraft>(limits)),root_(graph_->import_type_with_budget(source,remaining,budget)) {}
    TypeBuilderCore(const TypeBuilderCore&)=delete;
    TypeBuilderCore& operator=(const TypeBuilderCore&)=delete;
    TypeGraphDraft::Id import_type(const TypeRef& type) {return graph_->import_type(type);}
    void define_type(TypeSpec spec,const std::vector<TypeGraphDraft::Id>& dependencies={}) {
        graph_->define_type(root_,std::move(spec),dependencies);
    }
    void replace_type(TypeSpec spec,const std::vector<TypeGraphDraft::Id>& dependencies={}) {
        auto next=std::make_shared<const int>(0);
        graph_->replace_type(root_,std::move(spec),dependencies);
        epoch_=std::move(next);
    }
    void remove_last_member() {
        auto next=std::make_shared<const int>(0);
        graph_->remove_last_member(root_);
        epoch_=std::move(next);
    }
    NodeId local_id(const TypeGraphDraft::Id& id) const {return graph_->local_id(id);}
    void add_member(StructMember member,const TypeGraphDraft::Id& type) {graph_->add_member(root_,std::move(member),type);}
    void add_member(UnionBranch member,const TypeGraphDraft::Id& type) {graph_->add_member(root_,std::move(member),type);}
    template<class Member> void insert_aggregate_member(std::size_t index,Member member,const TypeRef& type,
            const std::optional<AnnotationValue>& default_value={}) {
        auto next=index<member_edit_count()?std::make_shared<const int>(0):epoch_;
        graph_->insert_resolved_member(root_,index,std::move(member),type,default_value);
        epoch_=std::move(next);
    }
    // Add a native annotation parameter with the same ID/order rules as aggregates.
    void insert_annotation_member(std::size_t index,std::string name,std::optional<std::uint32_t> id,
            const TypeRef& type,const std::optional<AnnotationValue>& value={},std::size_t steps=1000000) {
        const auto spec=member_edit_descriptor(steps);const auto* a=std::get_if<AnnotationSpec>(spec.get());
        if (!a) throw std::invalid_argument("annotation member target");
        const auto plan=plan_annotation_member_insertion(*a,name,id,index,steps);
        if (!plan) throw std::logic_error("annotation member ID unavailable");
        auto next=plan->index<a->parameters.size()?std::make_shared<const int>(0):epoch_;
        graph_->insert_resolved_member(root_,plan->index,AnnotationParameter{std::move(name),0,value,plan->id},type);
        epoch_=std::move(next);
    }
    void set_annotation_member_default(std::size_t index,const std::optional<AnnotationValue>& value) {
        graph_->set_annotation_member_default(root_,index,value);
    }
    void assign_missing_annotation_member_ids() {graph_->assign_missing_annotation_member_ids(root_);}
    template<class Member> void insert_enumerated_member(std::size_t index,Member member,
            const TypeRef& expected_first_enum={}) {
        static_assert(std::is_same_v<Member,EnumLiteral> || std::is_same_v<Member,BitFlag>);
        const auto kind=member_edit_kind();
        if (kind!=(std::is_same_v<Member,EnumLiteral>?Kind::Enum:Kind::Bitmask))
            throw std::invalid_argument("enumerated insertion target");
        const auto count=member_edit_count();index=(std::min)(index,count);
        auto next=index<count?std::make_shared<const int>(0):epoch_;
        graph_->insert_resolved_member(root_,index,std::move(member),TypeRef{}, {},expected_first_enum);
        epoch_=std::move(next);
    }
    void add_member(EnumLiteral member) {graph_->add_member(root_,std::move(member));}
    void add_member(BitFlag member) {graph_->add_member(root_,std::move(member));}
    // 해소된 선언의 로컬 멤버 ID를 교체한다. ID 범위와 상속 충돌은 draft가 검사한다.
    void set_member_id(std::size_t local_index,std::uint32_t value) {
        graph_->set_member_id(graph_->member_edit_target(root_),local_index,value);
    }
    void set_enum_value(std::size_t index,std::int64_t value) {graph_->set_enum_value(graph_->annotation_owner(root_,AnnotationSiteKind::EnumLiteral),index,value);}
    void set_bit_position(std::size_t index,std::uint64_t value) {graph_->set_bit_position(graph_->annotation_owner(root_,AnnotationSiteKind::BitFlag),index,value);}
    void set_bound(std::uint32_t bound) {graph_->set_bound(root_,bound);}
    void set_enumerated_extensibility(Extensibility ext) {graph_->set_enumerated_extensibility(root_,ext);}
    // Local declaration values, not live standard DynamicTypeMember references.
    // No build/freeze needed; incomplete and invalid drafts remain inspectable.
    std::optional<MemberDefinition> declared_member_by_index(std::size_t index) const {
        return with_declared_members([&](const auto& members)->std::optional<MemberDefinition> {
            if (index>=members.size()) return {};
            return MemberDefinition{members[index]};
        });
    }
    std::optional<std::size_t> declared_member_index_by_name(std::string_view name,
            std::size_t steps=1000000) const {
        return with_declared_members([&](const auto& members)->std::optional<std::size_t> {
            for (std::size_t i=0;i<members.size();++i) {
                if (!steps) throw std::length_error("draft member query budget");
                --steps;
                if (members[i].name==name) return i;
            }
            return {};
        });
    }
    std::optional<std::size_t> declared_member_index_by_id(std::uint32_t id,
            std::size_t steps=1000000) const {
        return find_local_member_id(graph_->inspect(root_),id,steps);
    }
    std::optional<std::size_t> member_edit_index_by_id(std::uint32_t id,
            std::size_t steps=1000000) const {
        return find_local_member_id(*member_edit_descriptor(steps),id,steps);
    }
private:
    static std::optional<std::size_t> find_local_member_id(const TypeSpec& spec,std::uint32_t id,std::size_t steps) {
        return with_members(spec,[&](const auto& members)->std::optional<std::size_t> {
            using T=typename std::decay_t<decltype(members)>::value_type;
            if constexpr (std::is_same_v<T,StructMember> || std::is_same_v<T,UnionBranch>) {
                for (std::size_t i=0;i<members.size();++i) {
                    if (!steps) throw std::length_error("draft member query budget");
                    --steps;
                    if (members[i].id==id) return i;
                }
            }
            else if constexpr (std::is_same_v<T,AnnotationParameter>) {
                for (std::size_t i=0;i<members.size();++i) {
                    if (!steps) throw std::length_error("draft member query budget");
                    --steps;
                    if (members[i].member_id==id) return i;
                }
            }
            return {};
        });
    }
public:
    // Effective base-first member lookup without validating/finalizing the draft.
    // The visitor borrows each member only for the duration of the call.
    template<class Visitor> void visit_structure_members(std::size_t steps,Visitor&& visitor) const {
        if(get_kind()!=Kind::Structure)throw std::invalid_argument("expected structure draft");
        visit_effective(steps,[&](const auto&,const auto& m,std::size_t,std::size_t){
            if constexpr(std::is_same_v<std::decay_t<decltype(m)>,StructMember>)visitor(m);
            return true;
        });
    }
    std::size_t effective_member_count(std::size_t steps=1000000) const {
        std::size_t count=0;
        visit_effective(steps,[&](const auto&,const auto&,std::size_t,std::size_t){++count;return true;});
        return count;
    }
    std::optional<DraftMemberHandle> effective_member_by_index(std::size_t index,std::size_t steps=1000000) const {
        return find_effective(steps,[&](const auto&,std::size_t i){return i==index;});
    }
    std::optional<DraftMemberHandle> effective_member_by_name(std::string_view name,std::size_t steps=1000000) const {
        return find_effective(steps,[&](const auto& m,std::size_t){return m.name==name;});
    }
    std::optional<DraftMemberHandle> effective_member_by_id(std::uint32_t id,std::size_t steps=1000000) const {
        return find_effective(steps,[&](const auto& m,std::size_t){
            using T=std::decay_t<decltype(m)>;
            if constexpr (std::is_same_v<T,StructMember> || std::is_same_v<T,UnionBranch>) return m.id==id;
            else if constexpr (std::is_same_v<T,AnnotationParameter>) return m.member_id==id;
            else return false;
        });
    }
    // runtime descriptor 편집의 위치와 ID를 한 번의 base-first 순회로 구한다.
    // ID가 없으면 유효 최대 ID+1을 선택한다. IDL 선언 입력은 별도 allocator를 쓴다.
    std::pair<std::uint32_t,std::size_t> aggregate_insertion(std::string_view name,
            std::optional<std::uint32_t> id,std::size_t requested,std::size_t steps=1000000) const {
        const auto spec=member_edit_descriptor(steps);const auto* u=std::get_if<UnionSpec>(spec.get());
        if (!u && !std::holds_alternative<StructSpec>(*spec)) throw std::invalid_argument("aggregate insertion target");
        const bool reserve_zero=u && u->id_policy==UnionIdPolicy::ReserveZero;
        if (id && (!valid_member_id(*id,MemberIdRange::StrictV13) || (reserve_zero && *id==0)))
            throw std::invalid_argument("aggregate insertion ID");
        if (u && ascii_iequals(name,"discriminator")) throw std::invalid_argument("reserved discriminator name");
        std::optional<std::uint32_t> largest;std::size_t count=0;
        visit_effective(steps,[&](const auto&,const auto& m,std::size_t,std::size_t){
            using T=std::decay_t<decltype(m)>;
            if constexpr (std::is_same_v<T,StructMember> || std::is_same_v<T,UnionBranch>) {
                if (m.name==name || id==m.id) throw std::invalid_argument("duplicate member ID/name");
                if (!largest || m.id>*largest) largest=m.id;
                ++count;
            }
            return true;
        });
        const auto prefix=count-member_edit_count(),index=(std::min)(count,requested);
        if (index<prefix) throw std::logic_error("inherited-prefix insertion unsupported");
        if (!id) {
            if (largest && *largest>=max_application_member_id) throw std::invalid_argument("member ID exhaustion");
            id=largest?*largest+1u:(reserve_zero?1u:0u);
        }
        return {*id,index-prefix};
    }
    std::shared_ptr<const TypeSpec> member_edit_descriptor(std::size_t steps=1000000) const {
        return graph_->descriptor(graph_->member_edit_target(root_,steps));
    }
    Kind member_edit_kind(std::size_t steps=1000000) const {return binding_kind(*member_edit_descriptor(steps));}
    std::shared_ptr<const TypeSpec> annotation_descriptor(AnnotationSiteKind site) const {
        return graph_->descriptor(graph_->annotation_owner(root_,site));
    }
    std::size_t member_edit_count() const {
        return with_members(*member_edit_descriptor(),[](const auto& members){return members.size();});
    }
    TypeRef member_edit_type(std::size_t steps=1000000) const {
        return graph_->build(graph_->member_edit_target(root_,steps));
    }
    TypeRef descriptor_link(NodeId node) const {return graph_->build_descriptor_link(root_,node);}
    std::shared_ptr<const TypeSpec> descriptor() const {return graph_->descriptor(root_);}
    Kind get_kind() const {return binding_kind(graph_->inspect(root_));}
    std::string get_name() const {return std::string(binding_name(graph_->inspect(root_)));}
    // Local declaration order only, independent of inherited effective view.
    std::size_t declared_member_count() const {
        return std::visit([](const auto& s)->std::size_t {
            using T=std::decay_t<decltype(s)>;
            if constexpr (std::is_same_v<T,StructSpec>) return s.members.size();
            else if constexpr (std::is_same_v<T,UnionSpec>) return s.branches.size();
            else if constexpr (std::is_same_v<T,EnumSpec>) return s.literals.size();
            else if constexpr (std::is_same_v<T,BitmaskSpec>) return s.flags.size();
            else if constexpr (std::is_same_v<T,BitsetSpec>) return s.fields.size();
            else if constexpr (std::is_same_v<T,AnnotationSpec>) return s.parameters.size();
            else return 0;
        },graph_->inspect(root_));
    }
private:
    friend class binding_candidate::DynamicTypeBuilder;
    // Resolve a standard MemberId to its declaring node, not to an effective
    // index in the derived type. Preserve the local/alias fast path. The
    // callback is limited to annotation operations and returns success only
    // when the requested application was accepted.
    template<class Apply> bool with_member_annotation_target(std::uint32_t id,std::size_t steps,Apply&& apply) {
        const auto kind=member_edit_kind(steps);
        if (kind!=Kind::Structure && kind!=Kind::Union && kind!=Kind::Annotation) return false;
        const auto site=kind==Kind::Structure?AnnotationSiteKind::StructMember:
            kind==Kind::Union?AnnotationSiteKind::UnionBranch:AnnotationSiteKind::AnnotationParameter;
        if (const auto local=member_edit_index_by_id(id,steps)) return apply(*this,site,*local);
        const auto member=effective_member_by_id(id,steps);
        if (!member) return false;
        // Only an owner obtained from this graph's effective lookup may be
        // edited. The temporary core shares the graph, not a copied arena.
        TypeBuilderCore target(graph_,member->owner_,epoch_);
        return graph_->validate_inherited_annotation(root_,[&]{return apply(target,site,member->local_);});
    }
public:
    void apply_annotation(std::shared_ptr<const AnnotationDeclaration> declaration,const std::vector<AnnotationArgument>& args={}) {
        graph_->apply_custom(root_,AnnotationSiteKind::Type,0,std::move(declaration),args);
    }
    void apply_annotation_to_member(AnnotationSiteKind kind,std::size_t local_index,
            std::shared_ptr<const AnnotationDeclaration> declaration,const std::vector<AnnotationArgument>& args={}) {
        if (kind==AnnotationSiteKind::Type) throw std::invalid_argument("not a member site");
        graph_->apply_custom(root_,kind,local_index,std::move(declaration),args);
    }
    std::vector<AnnotationDescriptorCore> custom_annotations(std::size_t steps=1000000) const {
        std::vector<AnnotationDescriptorCore> result;
        for (auto& item:graph_->custom_annotation_handles(root_,AnnotationSiteKind::Type,0,steps))
            result.push_back(AnnotationDescriptorCore::from_attachment(std::move(item.application),std::move(item.schema)));
        return result;
    }
    void apply_annotation(const ResolvedLexicalAnnotation& resolved,const TypeRef& schema={}) {
        graph_->apply_custom_lexical(root_,AnnotationSiteKind::Type,0,resolved,schema);
    }
    void apply_annotation_to_member(AnnotationSiteKind kind,std::size_t local_index,const ResolvedLexicalAnnotation& resolved,
            const TypeRef& schema={}) {
        if (kind==AnnotationSiteKind::Type) throw std::invalid_argument("not a member site");
        graph_->apply_custom_lexical(root_,kind,local_index,resolved,schema);
    }
    void apply_annotation(const AnnotationDescriptorCore& descriptor) {
        if (descriptor.lexical_values()) apply_annotation(ResolvedLexicalAnnotation(descriptor.application_),descriptor.type_ref());
        else graph_->apply_custom(root_,AnnotationSiteKind::Type,0,descriptor.declaration(),descriptor.arguments(),descriptor.type_ref());
    }
    void apply_annotation_to_member(AnnotationSiteKind kind,std::size_t local_index,
            const AnnotationDescriptorCore& descriptor) {
        if (kind==AnnotationSiteKind::Type) throw std::invalid_argument("not a member site");
        if (descriptor.lexical_values()) apply_annotation_to_member(kind,local_index,ResolvedLexicalAnnotation(descriptor.application_),descriptor.type_ref());
        else graph_->apply_custom(root_,kind,local_index,descriptor.declaration(),descriptor.arguments(),descriptor.type_ref());
    }
    template<class Apply> void apply_builtin_occurrence(AnnotationSiteKind kind,std::size_t index,
            BuiltinOccurrenceRef occurrence,Apply&& apply) {
        graph_->apply_builtin_occurrence(root_,kind,index,std::move(occurrence),std::forward<Apply>(apply));
    }
    BuiltinOccurrences builtin_occurrences(AnnotationSiteKind kind=AnnotationSiteKind::Type,std::size_t index=0,
            std::size_t steps=1000000) const {return graph_->builtin_occurrences(graph_->annotation_owner(root_,kind),kind,index,steps);}
    void set_builtin_text(AnnotationSiteKind kind,std::size_t index,const BuiltinTextDetails& value) {
        graph_->set_builtin_text(graph_->annotation_owner(root_,kind),kind,index,value);
    }
    std::shared_ptr<const BuiltinTextDetails> builtin_text(AnnotationSiteKind kind=AnnotationSiteKind::Type,std::size_t index=0) const {
        return graph_->builtin_text(graph_->annotation_owner(root_,kind),kind,index);
    }
    void set_enum_setting(AnnotationSetting<bool> setting) {graph_->set_enum_setting(root_,setting);}
    AnnotationSetting<bool> enum_setting() const {return graph_->enum_setting(root_);}
    void set_default_literal(std::optional<std::size_t> index) {graph_->set_default_literal(graph_->annotation_owner(root_,AnnotationSiteKind::EnumLiteral),index);}
    TypeRef annotation_constant_type(AnnotationSiteKind site,std::size_t index) const {
        return graph_->annotation_constant_type(root_,site,index);
    }
    void set_alias_default(const std::optional<AnnotationValue>& value) {graph_->set_alias_default(root_,value);}
    std::shared_ptr<const AnnotationValue> alias_default() const {return graph_->alias_default(root_);}
    void set_alias_range(const NumericRange& value) {graph_->set_alias_range(root_,value);}
    std::shared_ptr<const NumericRange> alias_range() const {return graph_->alias_range(root_);}
    // 멤버 범위는 실제 선언의 로컬 위치에 붙인다. alias 자체 범위는 set_alias_range를 사용한다.
    void set_member_range(std::size_t local_index,const NumericRange& value) {
        graph_->set_member_range(graph_->member_edit_target(root_),local_index,value);
    }
    void set_usage(const TypeUsageMetadata& value) {graph_->set_usage(root_,value);}
    TypeUsageMetadata usage() const {return graph_->usage(root_);}
    // 멤버 기본값은 해소된 로컬 선언에 준비한다. 최종 타입·범위에 맞지 않으면 발행이 실패한다.
    void set_member_default(std::size_t local_index,const AnnotationValue& value) {
        graph_->set_member_default(graph_->member_edit_target(root_),local_index,value);
    }
    void apply_aggregate_annotations(const AggregateAnnotations& a) {graph_->apply_aggregate_annotations(root_,a);}
    void apply_struct_member_annotations(std::size_t index,const StructMemberAnnotations& a) {graph_->apply_struct_member_annotations(graph_->annotation_owner(root_,AnnotationSiteKind::StructMember),index,a);}
    void apply_collection_annotations(AnnotationSiteKind kind,const AnnotationSetting<TryConstruct>& action,
            const AnnotationSetting<bool>& external={}) {graph_->apply_collection_annotations(graph_->annotation_owner(root_,kind),kind,action,external);}
    void apply_union_branch_annotations(std::size_t index,const AnnotationSetting<TryConstruct>& action,
            const AnnotationSetting<bool>& external={}) {graph_->apply_union_branch_annotations(graph_->annotation_owner(root_,AnnotationSiteKind::UnionBranch),index,action,external);}
    void apply_union_discriminator_annotations(const AnnotationSetting<bool>& key,
            const AnnotationSetting<TryConstruct>& action={}) {graph_->apply_union_discriminator_annotations(graph_->annotation_owner(root_,AnnotationSiteKind::Discriminator),key,action);}
    TypeView build() const {return TypeView(graph_->build(root_));}
    bool same_resolved_type(const TypeView& other,std::size_t steps=1000000) const {
        return build().same_resolved_type(other,steps);
    }
private:
    TypeBuilderCore(std::shared_ptr<TypeGraphDraft> graph,TypeGraphDraft::Id root,std::shared_ptr<const int> epoch)
        :graph_(std::move(graph)),epoch_(std::move(epoch)),root_(std::move(root)) {}
    template<class F> auto with_declared_members(F f) const
        -> decltype(f(std::declval<const std::vector<StructMember>&>())) {
        return with_members(graph_->inspect(root_),std::move(f));
    }
    template<class F> static auto with_members(const TypeSpec& spec,F f)
        -> decltype(f(std::declval<const std::vector<StructMember>&>())) {
        using R=decltype(f(std::declval<const std::vector<StructMember>&>()));
        return std::visit([&](const auto& s)->R {
            using T=std::decay_t<decltype(s)>;
            if constexpr (std::is_same_v<T,StructSpec>) return f(s.members);
            else if constexpr (std::is_same_v<T,UnionSpec>) return f(s.branches);
            else if constexpr (std::is_same_v<T,EnumSpec>) return f(s.literals);
            else if constexpr (std::is_same_v<T,BitmaskSpec>) return f(s.flags);
            else if constexpr (std::is_same_v<T,BitsetSpec>) return f(s.fields);
            else if constexpr (std::is_same_v<T,AnnotationSpec>) return f(s.parameters);
            else return {};
        },spec);
    }
    template<class V> void visit_effective(std::size_t steps,V visit) const {
        const auto owners=graph_->member_owners(root_,steps);
        std::size_t index=0;
        for (const auto& owner:owners) {
            const bool stopped=with_members(graph_->inspect(owner),[&](const auto& members){
                for (std::size_t local=0;local<members.size();++local) {
                    if (!steps) throw std::length_error("effective draft member budget");
                    --steps;
                    if (!visit(owner,members[local],local,index++)) return true;
                }
                return false;
            });
            if (stopped) return;
        }
    }
    template<class P> std::optional<DraftMemberHandle> find_effective(std::size_t steps,P predicate) const {
        std::optional<DraftMemberHandle> result;
        visit_effective(steps,[&](const auto& owner,const auto& member,std::size_t local,std::size_t index){
            if (!predicate(member,index)) return true;
            result=DraftMemberHandle(graph_,epoch_,owner,local,index);
            return false;
        });
        return result;
    }
    std::shared_ptr<TypeGraphDraft> graph_;
    std::shared_ptr<const int> epoch_=std::make_shared<const int>(0);
    TypeGraphDraft::Id root_;
};
// Factory operations over the same native builder, no global singleton.
class TypeBuilderFactoryCore final {
public:
    static TypeRef get_primitive_type(Kind kind,ArenaLimits limits) {
        TypeBuilderCore b(limits);b.define_type(PrimitiveSpec{kind});return b.build().model_type();
    }
    // Native builder-returning paths for the future Annex C facade. Existing
    // TypeRef helpers below remain convenience operations, not public PSM.
    static std::unique_ptr<TypeBuilderCore> create_string_builder(Kind kind,std::uint32_t bound,ArenaLimits limits) {
        if (kind!=Kind::String8 && kind!=Kind::String16) throw std::invalid_argument("string kind");
        auto b=create_type(limits);b->define_type(StringSpec{kind,bound});return b;
    }
    static std::unique_ptr<TypeBuilderCore> create_sequence_builder(const TypeRef& element,std::uint32_t bound,ArenaLimits limits) {
        auto b=create_type(limits);auto e=b->import_type(element);
        b->define_type(SequenceSpec{b->local_id(e),bound},{e});return b;
    }
    static std::unique_ptr<TypeBuilderCore> create_array_builder(const TypeRef& element,std::vector<std::uint32_t> dimensions,ArenaLimits limits) {
        if (dimensions.empty() || std::find(dimensions.begin(),dimensions.end(),0u)!=dimensions.end())
            throw std::invalid_argument("array dimensions");
        auto b=create_type(limits);auto e=b->import_type(element);
        b->define_type(ArraySpec{b->local_id(e),std::move(dimensions)},{e});return b;
    }
    static std::unique_ptr<TypeBuilderCore> create_map_builder(const TypeRef& key,const TypeRef& element,std::uint32_t bound,ArenaLimits limits) {
        auto b=create_type(limits);auto k=b->import_type(key),e=b->import_type(element);
        b->define_type(MapSpec{b->local_id(k),b->local_id(e),bound},{k,e});return b;
    }
    static std::unique_ptr<TypeBuilderCore> create_bitmask_builder(std::string name,std::uint32_t bound,Extensibility ext,ArenaLimits limits) {
        validate_bitmask(name,bound,ext,{});
        auto b=create_type(limits);b->define_type(BitmaskSpec{std::move(name),bound,ext,{}});return b;
    }
    static TypeRef create_string_type(Kind kind,std::uint32_t bound,ArenaLimits limits) {
        return create_string_builder(kind,bound,limits)->build().model_type();
    }
    static TypeRef create_wstring_type(std::uint32_t bound,ArenaLimits limits) {
        return create_string_type(Kind::String16,bound,limits);
    }
    static TypeRef create_bitmask_type(std::string name,std::uint32_t bound,Extensibility ext,
                                       std::vector<BitFlag> flags,ArenaLimits limits) {
        TypeBuilderCore b(limits);b.define_type(BitmaskSpec{std::move(name),bound,ext,std::move(flags)});return b.build().model_type();
    }
    static TypeRef create_sequence_type(const TypeRef& element,std::uint32_t bound,ArenaLimits limits) {
        return create_sequence_builder(element,bound,limits)->build().model_type();
    }
    static TypeRef create_array_type(const TypeRef& element,std::vector<std::uint32_t> dimensions,ArenaLimits limits) {
        return create_array_builder(element,std::move(dimensions),limits)->build().model_type();
    }
    static TypeRef create_map_type(const TypeRef& key,const TypeRef& element,std::uint32_t bound,ArenaLimits limits) {
        return create_map_builder(key,element,bound,limits)->build().model_type();
    }
    static std::unique_ptr<TypeBuilderCore> create_type(ArenaLimits limits) {
        return std::make_unique<TypeBuilderCore>(limits);
    }
    static std::unique_ptr<TypeBuilderCore> create_type_copy(const TypeRef& type,ArenaLimits limits) {
        return std::make_unique<TypeBuilderCore>(limits,type);
    }
    static std::unique_ptr<TypeBuilderCore> create_type_copy(const TypeRef& type,ArenaLimits limits,std::size_t& remaining) {
        return std::make_unique<TypeBuilderCore>(limits,type,remaining);
    }
    static std::unique_ptr<TypeBuilderCore> create_type_copy(const TypeRef& type,ArenaLimits limits,std::size_t& remaining,OperationBudget& budget) {
        return std::make_unique<TypeBuilderCore>(limits,type,remaining,budget);
    }
};
} // namespace dds::xtypes::detail
