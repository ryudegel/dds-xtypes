#pragma once
#include "TypeRef.hpp"
#include "TypeEquality.hpp"
#include "BuiltinResolver.hpp"
#include <map>
#include <tuple>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {
// Draft references are owner-bound. This is a staging engine, not an OMG
// DynamicTypeBuilder or a second published semantic model.
class TypeGraphDraft final {
    struct State;
public:
    class Id final {
    public:
        Id() noexcept = default;
    private:
        friend class TypeGraphDraft;
        Id(std::shared_ptr<const int> owner,NodeId slot):owner_(std::move(owner)),slot_(slot) {}
        std::shared_ptr<const int> owner_;
        NodeId slot_=0;
    };
    explicit TypeGraphDraft(ArenaLimits limits):limits_(limits) {
        TypeArenaBuilder validate_limits(limits);
    }
    TypeGraphDraft(const TypeGraphDraft&)=delete;
    TypeGraphDraft& operator=(const TypeGraphDraft&)=delete;
    std::size_t size() const noexcept { return state_.slots.size(); }
    NodeId local_id(const Id& id) const {
        if (id.owner_!=owner_ || id.slot_>=size()) throw std::invalid_argument("foreign draft reference");
        return id.slot_;
    }
    Id reserve_type() { return Id(owner_,reserve(state_)); }
    // Own a draft descriptor independently of subsequent edits. References
    // inside it remain local to this graph; it is not a published TypeRef.
    std::shared_ptr<const TypeSpec> descriptor(const Id& id) const {
        const auto slot=local_id(id); (void)defined(state_,slot);
        return state_.slots[slot].spec;
    }
    // Resolve only the constant-bearing dependency, not the containing draft.
    // The source site is a local declaration index, never an effective index.
    TypeRef annotation_constant_type(const Id& owner,AnnotationSiteKind kind,std::size_t index) const {
        const auto slot=local_id(annotation_owner(owner,kind));const auto& spec=defined(state_,slot);
        validate_annotation_site(spec,{slot,kind,index});
        NodeId target;
        if (kind==AnnotationSiteKind::Type) {
            const auto* alias=std::get_if<AliasSpec>(&spec);
            if (!alias) throw std::invalid_argument("builtin constant target");
            target=alias->base;
        } else if (kind==AnnotationSiteKind::StructMember || kind==AnnotationSiteKind::UnionBranch) {
            target=member_default_target(spec,{slot,index}).type;
        } else throw std::invalid_argument("builtin constant target");
        return build(Id(owner_,target));
    }
    // Resolve the actual editable declaration without traversing inheritance.
    // The result remains owner-bound to the same staging graph.
    Id member_edit_target(const Id& root,std::size_t steps) const {
        steps=(std::min)(steps,limits_.validation_steps);
        const auto node=resolve_alias_node(local_id(root),[&](NodeId n)->const TypeSpec& {
            return defined(state_,n);
        },steps);
        return Id(owner_,node);
    }
    // owner가 일치하는 root의 alias를 기존 draft 작업량 한도 안에서 해소한다.
    // 결과는 로컬 멤버 편집 대상이며 상속된 선언 위치를 선택하지 않는다.
    Id member_edit_target(const Id& root) const {
        return member_edit_target(root,limits_.validation_steps);
    }
    // Type/AliasBase 주석은 alias 선언 자체에 붙인다. 나머지는 편집
    // 대상을 해소한 뒤 해당 연산이 실제 AnnotationSiteKind를 검사한다.
    Id annotation_owner(const Id& root,AnnotationSiteKind kind) const {
        return kind==AnnotationSiteKind::Type || kind==AnnotationSiteKind::AliasBase?
            root:member_edit_target(root);
    }
    // Materialize only a descriptor-level direct link of the root. A
    // transitional root (e.g. an empty union) need not itself be publishable.
    TypeRef build_descriptor_link(const Id& owner,NodeId node) const {
        const auto& spec=defined(state_,local_id(owner));
        const bool linked=std::visit([&](const auto& s) {
            using T=std::decay_t<decltype(s)>;
            if constexpr (std::is_same_v<T,AliasSpec> || std::is_same_v<T,StructSpec>) return s.base==node;
            else if constexpr (std::is_same_v<T,UnionSpec>) return s.discriminator==node;
            else if constexpr (std::is_same_v<T,SequenceSpec> || std::is_same_v<T,ArraySpec>) return s.element==node;
            else if constexpr (std::is_same_v<T,MapSpec>) return s.key==node || s.element==node;
            else return false;
        },spec);
        if (!linked) throw std::invalid_argument("not a descriptor dependency");
        return build(Id(owner_,node));
    }
    // Base-first declaring owners, also for incomplete drafts.
    std::vector<Id> member_owners(const Id& root,std::size_t& steps) const {
        steps=(std::min)(steps,limits_.validation_steps);
        std::vector<Id> chain;
        std::optional<NodeId> current=local_id(root);
        std::optional<std::size_t> required_kind;
        while (current) {
            const auto node=resolve_alias_node(*current,[&](NodeId n)->const TypeSpec& {
                return defined(state_,n);
            },steps);
            const auto& spec=defined(state_,node);
            if (required_kind && spec.index()!=*required_kind)
                throw std::invalid_argument("draft base kind mismatch");
            if (chain.size()>=size()) throw std::invalid_argument("draft inheritance cycle");
            chain.push_back(Id(owner_,node));
            required_kind=spec.index();
            if (const auto* s=std::get_if<StructSpec>(&spec)) current=s->base;
            else if (const auto* u=std::get_if<UnionSpec>(&spec)) current=u->base;
            else if (const auto* b=std::get_if<BitsetSpec>(&spec)) current=b->base;
            else current.reset();
        }
        std::reverse(chain.begin(),chain.end());
        return chain;
    }
    // Imported applications precede newly staged ones, matching publication.
    // Returned handles own immutable metadata, independent of graph lifetime.
    struct AnnotationHandle { std::shared_ptr<const AppliedAnnotation> application; TypeRef schema; };
    std::vector<AnnotationHandle> custom_annotation_handles(const Id& id,
            AnnotationSiteKind kind,std::size_t index,std::size_t steps=1000000) const {
        const auto slot=local_id(id);const AnnotationSite site{slot,kind,index};
        validate_annotation_site(defined(state_,slot),site);
        steps=(std::min)(steps,limits_.validation_steps);
        std::vector<AnnotationHandle> result;
        const auto& source=state_.slots[slot].source;
        if (source && source.metadata() && source.metadata()->parts().custom) {
            const auto& sidecar=source.metadata()->parts().custom;
            const auto original=indexed_member_site(kind)?source_index(slot,index,steps):std::optional<std::size_t>{index};
            const AnnotationSite old{source.node(),kind,original.value_or(0)};
            bool existed=bool(original);
            try {validate_annotation_site(source.spec(),old);}
            catch (const std::invalid_argument&) {existed=false;} // newly appended member
            if (existed) for (const auto& item:sidecar->at(old)) {
                debit_validation_steps(steps,1);
                auto schema=annotation_type_ref(*item.declaration,source);
                auto application=std::shared_ptr<const AppliedAnnotation>(sidecar,&item);
                if (schema) result.push_back({std::move(application),std::move(schema)});
                else result.push_back(legacy_handle(*application,state_.legacy_schemas.at({source.metadata(),item.declaration}),steps));
            }
        }
        for (const auto& pending:state_.applications) {
            debit_validation_steps(steps,1);
            if (pending.site.node==slot && pending.site.kind==kind && pending.site.index==index) {
                const auto& schema=state_.slots.at(pending.annotation_type).source;
                if (schema) result.push_back({pending.application,schema});
                else result.push_back(legacy_handle(*pending.application,pending.annotation_type,steps));
            }
        }
        return result;
    }
    // Direct explicit default only; not an implicit/alias default resolver.
    std::shared_ptr<const AnnotationValue> explicit_member_default(const Id& id,std::size_t index) const {
        const auto slot=local_id(id);const MemberDefaultSite site{slot,index};
        (void)member_default_target(defined(state_,slot),site);
        const auto pending=state_.defaults.find(site);
        if (pending!=state_.defaults.end()) return pending->second;
        const auto& source=state_.slots[slot].source;
        if (!source || !source.metadata() || !source.metadata()->parts().defaults) return {};
        const auto& sidecar=source.metadata()->parts().defaults;
        auto steps=limits_.validation_steps;const auto original=source_index(slot,index,steps);
        const auto* value=original?sidecar->explicit_at({source.node(),*original}):nullptr;
        return value?std::shared_ptr<const AnnotationValue>(sidecar,value):nullptr;
    }
    // Atomic semantic lowering plus occurrence publication. A callback is
    // confined to builtin edits of this graph (no externally visible effects).
    template<class Apply> void apply_builtin_occurrence(const Id& id,AnnotationSiteKind kind,std::size_t index,
            BuiltinOccurrenceRef occurrence,Apply&& apply) {
        const AnnotationSite site{local_id(annotation_owner(id,kind)),kind,index};
        const bool delegated=site.node!=local_id(id);
        validate_annotation_site(defined(state_,site.node),site);
        if (!occurrence || !find_builtin_annotation(occurrence->name)) throw std::invalid_argument("builtin occurrence name");
        auto steps=limits_.validation_steps;debit_copy_work(steps);
        const auto order=next_annotation_order(site,steps);
        State previous=state_;
        try {
            apply();
            auto items=checked_add(state_.items,1,limits_.metadata_items);
            auto bytes=checked_add(state_.bytes,occurrence->name.size(),limits_.name_bytes);
            if (occurrence->lexical) for (const auto& arg:*occurrence->lexical) {
                debit_validation_steps(steps,1);items=checked_add(items,1,limits_.metadata_items);
                bytes=checked_add(bytes,arg.first.size(),limits_.name_bytes);
                bytes=checked_add(bytes,arg.second.size(),limits_.name_bytes);
            }
            auto ordered=std::make_shared<const BuiltinOccurrence>(occurrence->name,occurrence->lexical,order);
            state_.builtin_occurrences.emplace_back(site,std::move(ordered));
            state_.items=items;state_.bytes=bytes;
            // Validate the original alias root, not just the edited base.
            if (delegated) (void)build(id);
        } catch (...) {state_.swap(previous);throw;}
    }
    BuiltinOccurrences builtin_occurrences(const Id& id,AnnotationSiteKind kind,std::size_t index,
            std::size_t steps=1000000) const {
        const AnnotationSite site{local_id(id),kind,index};validate_annotation_site(defined(state_,site.node),site);
        steps=(std::min)(steps,limits_.validation_steps);
        BuiltinOccurrences result;const auto& source=state_.slots[site.node].source;
        if (source && source.metadata() && source.metadata()->parts().builtin) {
            const auto original=indexed_member_site(kind)?source_index(site.node,index,steps):std::optional<std::size_t>{index};
            if (original) {
                const AnnotationSite old{source.node(),kind,*original};
                bool exists=true;try {validate_annotation_site(source.spec(),old);} catch (const std::invalid_argument&) {exists=false;}
                if (exists) for (const auto& a:source.builtin_occurrences(old)) {debit_validation_steps(steps,1);result.push_back(a);}
            }
        }
        for (const auto& e:state_.builtin_occurrences) {debit_validation_steps(steps,1);
            if (e.first.node==site.node && e.first.kind==kind && e.first.index==index) result.push_back(e.second);
        }
        return result;
    }
    // Full native text snapshot replacement; an empty snapshot clears a site.
    // Imported metadata is never modified. Tombstones retain a bounded charge.
    void set_builtin_text(const Id& id,AnnotationSiteKind kind,std::size_t index,const BuiltinTextDetails& value) {
        const AnnotationSite site{local_id(id),kind,index};
        validate_annotation_site(defined(state_,site.node),site);
        const auto found=state_.text.find(site);
        const auto prior=found==state_.text.end()?std::pair<std::size_t,std::size_t>{}:text_charge(*found->second);
        const auto charge=text_charge(value);
        const auto items=checked_add(state_.items-prior.first,charge.first,limits_.metadata_items);
        const auto bytes=checked_add(state_.bytes-prior.second,charge.second,limits_.name_bytes);
        auto retained=std::make_shared<const BuiltinTextDetails>(value);
        state_.text.insert_or_assign(site,std::move(retained));state_.items=items;state_.bytes=bytes;
    }
    std::shared_ptr<const BuiltinTextDetails> builtin_text(const Id& id,AnnotationSiteKind kind,std::size_t index) const {
        const AnnotationSite site{local_id(id),kind,index};
        validate_annotation_site(defined(state_,site.node),site);
        const auto pending=state_.text.find(site);
        if (pending!=state_.text.end()) return empty_text(*pending->second)?nullptr:pending->second;
        const auto& source=state_.slots[site.node].source;
        if (!source || !source.metadata() || !source.metadata()->parts().builtin) return {};
        const auto& sidecar=source.metadata()->parts().builtin;
        auto steps=limits_.validation_steps;const auto original=indexed_member_site(kind)?source_index(site.node,index,steps):std::optional<std::size_t>{index};
        if (!original) return {};
        const AnnotationSite old{source.node(),kind,*original};
        try {validate_annotation_site(source.spec(),old);}
        catch (const std::invalid_argument&) {return {};}
        const auto* value=sidecar->text_at(old);
        return value?std::shared_ptr<const BuiltinTextDetails>(sidecar,value):nullptr;
    }
    void set_enum_setting(const Id& id,AnnotationSetting<bool> setting) {
        const auto slot=local_id(id);require_enum(slot);
        const auto items=checked_add(state_.items,state_.enums.count(slot)?0:1,limits_.metadata_items);
        state_.enums.insert_or_assign(slot,setting);state_.items=items;
    }
    AnnotationSetting<bool> enum_setting(const Id& id) const {
        const auto slot=local_id(id);require_enum(slot);
        const auto pending=state_.enums.find(slot);
        if (pending!=state_.enums.end()) return pending->second;
        const auto& source=state_.slots[slot].source;
        return source && source.metadata() && source.metadata()->parts().builtin?
            source.metadata()->parts().builtin->enum_setting(source.node()):AnnotationSetting<bool>{};
    }
    // Select a single explicit default, or clear the selection (first literal
    // becomes the implicit default). No value/position reassignment.
    void set_default_literal(const Id& id,std::optional<std::size_t> index) {
        const auto slot=local_id(id);require_enum(slot);auto spec=copy_spec(defined(state_,slot));
        auto& literals=std::get<EnumSpec>(spec).literals;
        if (index && *index>=literals.size()) throw std::out_of_range("default literal index");
        for (std::size_t i=0;i<literals.size();++i) literals[i].is_default=index && i==*index;
        replace(slot,std::move(spec));
    }
    // Draft-only form override: null handle clears a retained record, an
    // owned empty string forces anonymous TypeObject, nonempty forces named.
    // The legacy name API still clears both name and form on nullopt.
    void set_collection_name(const Id& id,const std::optional<std::string>& name) {
        const auto slot=local_id(id);
        CollectionDeclarationIdentity::require_form(defined(state_,slot),name,
            name?CollectionIdentityRequirement::RequireTypeObject:CollectionIdentityRequirement::InferFromSemantics);
        put_collection_form(slot,name?&*name:nullptr);
    }
    Status set_collection_identity(const Id& id,const std::optional<std::string>& name,
            CollectionIdentityRequirement requirement,OperationBudget& budget) noexcept {
        try {
            const auto slot=local_id(id);
            const auto size=name?name->size():0;
            auto status=budget.charge(1+binary_lookup_steps(state_.collection_names.size()),1,0);
            if (status!=Status::Ok) return status;
            status=budget.charge(size,0,size);
            if (status!=Status::Ok) return status;
            CollectionDeclarationIdentity::require_form(defined(state_,slot),name,requirement);
            const std::string anonymous;
            const auto* retained=requirement==CollectionIdentityRequirement::InferFromSemantics?
                nullptr:(name?&*name:&anonymous);
            // Account for the explicit retained string object (not allocator overhead).
            if (retained) {
                status=budget.charge(0,0,sizeof(std::string));
                if (status!=Status::Ok) return status;
            }
            put_collection_form(slot,retained);
            return Status::Ok;
        } catch (const std::invalid_argument&) { return Status::InvalidArgument; }
          catch (const std::out_of_range&) { return Status::InvalidArgument; }
          catch (const std::length_error&) { return Status::LimitExceeded; }
          catch (const std::logic_error&) { return Status::Precondition; }
          catch (const std::bad_alloc&) { return Status::NoMemory; }
          catch (...) { return Status::Error; }
    }
    std::string collection_name(const Id& id) const {
        const auto slot=local_id(id);
        CollectionDeclarationIdentity::require_collection(defined(state_,slot));
        const auto found=state_.collection_names.find(slot);
        if (found!=state_.collection_names.end())
            return found->second?*found->second:std::string{};
        const auto& source=state_.slots[slot].source;
        return source?std::string(source.collection_name()):std::string{};
    }

    // Native resolved metadata. Empty range / absent default / empty usage
    // are bounded tombstones; type compatibility is checked at publication.
    void set_alias_default(const Id& id,const std::optional<AnnotationValue>& value) {
        const auto slot=local_id(id);require_alias(slot);
        put_override(state_,state_.alias_defaults,slot,value?&*value:nullptr,
            value_bytes,clone_annotation_value);
    }
    std::shared_ptr<const AnnotationValue> alias_default(const Id& id) const {
        const auto slot=local_id(id);require_alias(slot);
        const auto found=state_.alias_defaults.find(slot);
        if (found!=state_.alias_defaults.end()) return found->second;
        const auto& source=state_.slots[slot].source;
        if (!source || !source.metadata() || !source.metadata()->parts().defaults) return {};
        const auto& sidecar=source.metadata()->parts().defaults;
        const auto* value=sidecar->explicit_alias(source.node());
        return value?std::shared_ptr<const AnnotationValue>(sidecar,value):nullptr;
    }
    void set_alias_range(const Id& id,const NumericRange& value) {
        const auto slot=local_id(id);require_alias(slot);
        put_range(state_.alias_ranges,slot,value);
    }
    // 해소된 구조체 멤버 또는 유니온 가지의 로컬 위치를 사용한다.
    // 위치·범위 모양은 변경 전에 검사하고 타입과의 합치는 발행 시 검증한다.
    void set_member_range(const Id& id,std::size_t index,const NumericRange& value) {
        const MemberDefaultSite site{local_id(id),index};
        (void)member_default_target(defined(state_,site.owner),site);
        put_range(state_.member_ranges,site,value);
    }
    std::shared_ptr<const NumericRange> alias_range(const Id& id) const {
        const auto slot=local_id(id);require_alias(slot);
        const auto found=state_.alias_ranges.find(slot);
        if (found!=state_.alias_ranges.end()) return found->second;
        const auto& source=state_.slots[slot].source;
        if (!source || !source.metadata() || !source.metadata()->parts().ranges) return {};
        const auto& sidecar=source.metadata()->parts().ranges;
        const auto* value=sidecar->declared_alias(source.node());
        return value?std::shared_ptr<const NumericRange>(sidecar,value):nullptr;
    }
    std::shared_ptr<const NumericRange> member_range(const Id& id,std::size_t index) const {
        const MemberDefaultSite site{local_id(id),index};
        (void)member_default_target(defined(state_,site.owner),site);
        const auto found=state_.member_ranges.find(site);
        if (found!=state_.member_ranges.end()) return found->second;
        const auto& source=state_.slots[site.owner].source;
        if (!source || !source.metadata() || !source.metadata()->parts().ranges) return {};
        const auto& sidecar=source.metadata()->parts().ranges;
        auto steps=limits_.validation_steps;const auto original=source_index(site.owner,index,steps);
        const auto* value=original?sidecar->declared_member({source.node(),*original}):nullptr;
        return value?std::shared_ptr<const NumericRange>(sidecar,value):nullptr;
    }
    // Topic lowering and metadata publication are one draft transaction.
    // Clearing a topic does not reconstruct a previously overridden nested flag.
    void set_usage(const Id& id,const TypeUsageMetadata& value) {
        const auto slot=local_id(id);const auto& current=defined(state_,slot);
        if (value.topic) {
            (void)usage_bytes(value);
            validate_topic_annotation(*value.topic);
            if (!std::holds_alternative<StructSpec>(current) && !std::holds_alternative<UnionSpec>(current))
                throw std::invalid_argument("topic requires aggregate declaration");
        }
        const auto* retained=empty_usage(value)?nullptr:&value;
        if (!value.topic || topic_eligible(current)) {
            put_override(state_,state_.usage,slot,retained,[&](const auto& v){return usage_bytes(v);},copy_usage);return;
        }
        auto steps=limits_.validation_steps;
        debit_validation_steps(steps,1);
        debit_validation_steps(steps,state_.slots[slot].annotation_deps.size());
        auto spec=copy_spec(current);apply_topic_annotation(spec,*value.topic);
        // put_override has a strong guarantee: all throwing preparation
        // precedes its map/counter commit. It is the last operation here.
        stage_slot_transaction(slot,std::move(spec),[&] {
            put_override(state_,state_.usage,slot,retained,[&](const auto& v){return usage_bytes(v);},copy_usage);
        });
    }
    TypeUsageMetadata usage(const Id& id) const {
        const auto slot=local_id(id);(void)defined(state_,slot);
        const auto* current=usage_ptr(slot);
        return current?*current:TypeUsageMetadata{};
    }
    // Local custom metadata only; built-in annotations use semantic lowering.
    void apply_custom(const Id& id,AnnotationSiteKind kind,std::size_t index,
                      std::shared_ptr<const AnnotationDeclaration> declaration,
                      const std::vector<AnnotationArgument>& args={},const TypeRef& schema={}) {
        if (!declaration) throw std::invalid_argument("null draft annotation");
        auto values=declaration->apply(args);
        apply_resolved_custom(id,kind,index,std::make_shared<const AppliedAnnotation>(
            AppliedAnnotation{std::move(declaration),std::move(values)}),schema);
    }
    void apply_custom_lexical(const Id& id,AnnotationSiteKind kind,std::size_t index,const ResolvedLexicalAnnotation& resolved,
            const TypeRef& schema={}) {
        apply_resolved_custom(id,kind,index,resolved.application_,schema);
    }
private:
    friend class TypeBuilderCore;
    // Inherited annotation lowering reuses the declaring node's native
    // operations. Commit only if the original most-derived root is valid.
    // Callback is private to the builder and may not publish external effects.
    template<class Apply> bool validate_inherited_annotation(const Id& root,Apply&& apply) {
        auto steps=limits_.validation_steps;debit_copy_work(steps);
        State previous=state_;
        try {
            if (!apply()) {state_.swap(previous);return false;}
            (void)build(root);
            return true;
        } catch (...) {state_.swap(previous);throw;}
    }
    void apply_resolved_custom(const Id& id,AnnotationSiteKind kind,std::size_t index,
            std::shared_ptr<const AppliedAnnotation> application,const TypeRef& schema) {
        const auto slot=local_id(annotation_owner(id,kind));
        const bool delegated=slot!=local_id(id);
        const AnnotationSite site{slot,kind,index};
        validate_annotation_site(defined(state_,slot),site);
        const auto& declaration=application->declaration;
        const auto bare=annotation_type_ref(*declaration);
        if (schema && !bare.same_node(schema)) throw std::invalid_argument("annotation application schema identity");
        const auto source_schema=schema?schema:bare;
        const auto& values=application->values;
        auto steps=limits_.validation_steps;
        debit_copy_work(steps);
        const auto order=next_annotation_order(site,steps);
        State candidate=state_;
        auto items=limits_.metadata_items-candidate.items;
        auto bytes=limits_.name_bytes-candidate.bytes;
        debit(items,1); debit(items,values.size()); debit(bytes,declaration->name().size());
        if (application->lexical) for (const auto& entry:*application->lexical) {
            debit_validation_steps(steps,1);debit(items,1);debit(bytes,entry.first.size());debit(bytes,entry.second.size());
        }
        std::vector<NodeId> parameters;
        std::optional<NodeId> annotation_type;
        if (source_schema) annotation_type=import_into(candidate,source_schema,steps);
        for (const auto& p:declaration->parameters()) {
            debit_validation_steps(steps,1); debit(items,1); debit(bytes,p.name.size());
            if (p.default_value) debit(bytes,value_bytes(*p.default_value));
            parameters.push_back(import_into(candidate,source_schema?source_schema.related(p.type):TypeRef(declaration->arena(),p.type),steps));
        }
        if (!annotation_type) annotation_type=canonical_legacy(candidate,{},declaration,parameters,steps);
        // Imports may consume storage budget too; use the final accounting.
        const auto item_charge=limits_.metadata_items-state_.items-items;
        const auto byte_charge=limits_.name_bytes-state_.bytes-bytes;
        candidate.items=checked_add(candidate.items,item_charge,limits_.metadata_items);
        candidate.bytes=checked_add(candidate.bytes,byte_charge,limits_.name_bytes);
        for (const auto& value:values)
            candidate.bytes=checked_add(candidate.bytes,value_bytes(value),limits_.name_bytes);
        auto& target=candidate.slots.at(slot);
        candidate.edges=checked_add(candidate.edges,parameters.size(),limits_.graph.edges);
        target.edges+=parameters.size();
        target.annotation_deps.insert(target.annotation_deps.end(),parameters.begin(),parameters.end());
        candidate.edges=checked_add(candidate.edges,1,limits_.graph.edges);
        ++target.edges;target.annotation_deps.push_back(*annotation_type);
        std::vector<AnnotationValue> ordered_values;ordered_values.reserve(values.size());
        for (const auto& value:values) {debit_validation_steps(steps,1);ordered_values.push_back(clone_annotation_value(value));}
        auto ordered=std::make_shared<const AppliedAnnotation>(
            AppliedAnnotation{declaration,std::move(ordered_values),application->lexical,order});
        candidate.applications.push_back({site,std::move(parameters),std::move(ordered),*annotation_type});
        state_.swap(candidate);
        if (delegated) {
            try {(void)build(id);} catch (...) {state_.swap(candidate);throw;}
        }
    }
public:
    // 해소된 구조체 멤버 또는 유니온 가지의 명시 기본값을 준비한다.
    // 옵션 구조체 멤버는 거부한다. 최종 타입과 범위는 발행 시 검증한다.
    void set_member_default(const Id& id,std::size_t index,const AnnotationValue& value) {
        const auto slot=local_id(id); const MemberDefaultSite site{slot,index};
        if (member_default_target(defined(state_,slot),site).optional)
            throw std::invalid_argument("optional member explicit default");
        const auto found=state_.defaults.find(site);
        const auto previous=found==state_.defaults.end()?0:value_bytes(*found->second);
        const auto bytes=checked_add(state_.bytes-previous,value_bytes(value),limits_.name_bytes);
        const auto items=checked_add(state_.items,found==state_.defaults.end()?1:0,limits_.metadata_items);
        auto retained=std::make_shared<const AnnotationValue>(clone_annotation_value(value));
        state_.defaults.insert_or_assign(site,std::move(retained));
        state_.bytes=bytes;state_.items=items;
    }
    // Semantic validation is deferred to build. Check reference provenance
    // and retained logical quotas before publishing each staged descriptor.
    void define_type(const Id& id,TypeSpec spec,const std::vector<Id>& witnesses={}) {
        const auto slot=local_id(id);
        if (state_.slots[slot].spec) throw std::logic_error("draft already defined");
        check_witnesses(spec,witnesses);
        stage(state_,slot,std::move(spec),{});
    }
    void replace_type(const Id& id,TypeSpec spec,const std::vector<Id>& witnesses={}) {
        const auto slot=local_id(id);
        if (!state_.slots[slot].spec || state_.slots[slot].source)
            throw std::logic_error("only native defined drafts can be replaced");
        for (const auto& a:state_.applications) if (a.site.node==slot)
            throw std::logic_error("replace would retarget draft annotation");
        for (const auto& d:state_.defaults) if (d.first.owner==slot)
            throw std::logic_error("replace would retarget draft default");
        for (const auto& t:state_.text) if (t.first.node==slot)
            throw std::logic_error("replace would retarget draft text");
        for (const auto& a:state_.builtin_occurrences) if (a.first.node==slot)
            throw std::logic_error("replace would retarget builtin occurrence");
        if (state_.enums.count(slot)) throw std::logic_error("replace would retarget enum setting");
        if (state_.alias_defaults.count(slot) || state_.alias_ranges.count(slot) || state_.usage.count(slot) ||
            state_.collection_names.count(slot))
            throw std::logic_error("replace would retarget draft metadata");
        for (const auto& r:state_.member_ranges) if (r.first.owner==slot)
            throw std::logic_error("replace would retarget draft range");
        check_witnesses(spec,witnesses);
        stage(state_,slot,std::move(spec),{});
    }
    // Builtin edits lower into existing descriptor fields. They do not create
    // custom applications or invalidate the identity of any declaring site.
    void apply_aggregate_annotations(const Id& id,const AggregateAnnotations& a) {
        const auto slot=local_id(id);auto spec=copy_spec(defined(state_,slot));
        const auto apply=[&](auto& aggregate,bool has_members) {
            const auto next=resolve_aggregate_annotations(a,{aggregate.autoid,aggregate.nested,all_representations},aggregate.ext);
            if (has_members && next.autoid!=aggregate.autoid)
                throw std::invalid_argument("cannot reassign resolved member IDs");
            const auto* current=usage_ptr(slot);
            aggregate.ext=next.ext;aggregate.autoid=next.autoid;aggregate.nested=next.nested && !(current && current->topic);
        };
        if (auto* st=std::get_if<StructSpec>(&spec)) apply(*st,bool(st->base)||!st->members.empty());
        else if (auto* u=std::get_if<UnionSpec>(&spec)) apply(*u,bool(u->base)||!u->branches.empty());
        else throw std::invalid_argument("aggregate annotation target");
        replace(slot,std::move(spec));
    }
    void apply_struct_member_annotations(const Id& id,std::size_t index,const StructMemberAnnotations& a) {
        const auto slot=local_id(id);auto spec=copy_spec(defined(state_,slot));
        auto* st=std::get_if<StructSpec>(&spec);
        if (!st) throw std::invalid_argument("struct member annotation target");
        apply_struct_member_flags(st->members.at(index),a,bool(st->base));
        replace(slot,std::move(spec));
    }
    void apply_collection_annotations(const Id& id,AnnotationSiteKind kind,
            const AnnotationSetting<TryConstruct>& action,const AnnotationSetting<bool>& external={}) {
        const auto slot=local_id(id);auto spec=copy_spec(defined(state_,slot));
        CollectionFlags* flags=nullptr;
        if (kind==AnnotationSiteKind::MapKey) {
            if (auto* m=std::get_if<MapSpec>(&spec)) flags=&m->key_flags;
        } else if (kind==AnnotationSiteKind::CollectionElement) {
            if (auto* s=std::get_if<SequenceSpec>(&spec)) flags=&s->element_flags;
            else if (auto* a=std::get_if<ArraySpec>(&spec)) flags=&a->element_flags;
            else if (auto* m=std::get_if<MapSpec>(&spec)) flags=&m->element_flags;
        }
        if (!flags) throw std::invalid_argument("collection annotation target");
        *flags=resolve_collection_flags(action,external,*flags);
        replace(slot,std::move(spec));
    }
    void apply_union_branch_annotations(const Id& id,std::size_t index,
            const AnnotationSetting<TryConstruct>& action,const AnnotationSetting<bool>& external={}) {
        const auto slot=local_id(id);auto spec=copy_spec(defined(state_,slot));
        auto* u=std::get_if<UnionSpec>(&spec);
        if (!u) throw std::invalid_argument("union branch annotation target");
        auto& branch=u->branches.at(index);
        const auto flags=resolve_collection_flags(action,external,{branch.try_construct,branch.external});
        branch.try_construct=flags.try_construct;branch.external=flags.external;
        replace(slot,std::move(spec));
    }
    void apply_union_discriminator_annotations(const Id& id,const AnnotationSetting<bool>& key,
            const AnnotationSetting<TryConstruct>& action={}) {
        const auto slot=local_id(id);auto spec=copy_spec(defined(state_,slot));
        auto* u=std::get_if<UnionSpec>(&spec);
        if (!u) throw std::invalid_argument("union discriminator annotation target");
        const auto next=action.resolve(u->discriminator_try_construct,TryConstruct::UseDefault);
        validate_try_construct(next);
        if (next==TryConstruct::Trim) throw std::invalid_argument("discriminator trim");
        u->discriminator_key=key.resolve(u->discriminator_key,true);u->discriminator_try_construct=next;
        replace(slot,std::move(spec));
    }
    // 해소된 구조체 멤버 또는 유니온 가지의 ID만 편집한다. 로컬 인덱스와
    // 연결된 metadata는 유지하며 현재 선언·상속 base의 충돌을 변경 전에
    // 검사한다. 전체 도달 그래프의 상속 일관성은 발행 시 다시 검사한다.
    void set_member_id(const Id& id,std::size_t index,std::uint32_t value) {
        const auto slot=local_id(id);
        const auto& current=defined(state_,slot);
        if (!valid_member_id(value,limits_.member_id_range)) throw std::invalid_argument("member ID range");
        if (const auto* st=std::get_if<StructSpec>(&current)) (void)st->members.at(index);
        else if (const auto* u=std::get_if<UnionSpec>(&current)) {
            (void)u->branches.at(index);
            if (u->id_policy==UnionIdPolicy::ReserveZero && value==0) throw std::invalid_argument("reserved union ID");
        } else throw std::invalid_argument("member ID target");
        auto steps=limits_.validation_steps;
        for (const auto& owner:member_owners(id,steps)) {
            const auto owner_slot=local_id(owner);
            const auto& spec=defined(state_,owner_slot);
            const auto check=[&](const auto& members) {
                for (std::size_t i=0;i<members.size();++i) {
                    debit_validation_steps(steps,1);
                    if ((owner_slot!=slot || i!=index) && members[i].id==value)
                        throw std::invalid_argument("duplicate member ID");
                }
            };
            if (const auto* st=std::get_if<StructSpec>(&spec)) check(st->members);
            else if (const auto* u=std::get_if<UnionSpec>(&spec)) check(u->branches);
        }
        auto spec=copy_spec(current);
        if (auto* st=std::get_if<StructSpec>(&spec)) st->members.at(index).id=value;
        else std::get<UnionSpec>(spec).branches.at(index).id=value;
        replace(slot,std::move(spec));
    }
    // Native annotation editor operations share the graph transaction and
    // publication checks; no independently retained declaration schema.
    void set_annotation_member_default(const Id& id,std::size_t index,
            const std::optional<AnnotationValue>& value) {
        const auto slot=local_id(id);
        const auto* current=std::get_if<AnnotationSpec>(&defined(state_,slot));
        if (!current) throw std::invalid_argument("annotation default target");
        const auto& old=current->parameters.at(index);
        auto steps=limits_.validation_steps;
        debit_validation_steps(steps,1);debit_validation_steps(steps,state_.slots[slot].annotation_deps.size());
        debit_validation_steps(steps,current->parameters.size());
        if (value) {
            // Validate the actual draft parameter type and logical bytes before
            // making any retained copy of the supplied constant.
            const auto& type=defined(state_,resolve_alias_node(old.type,[&](NodeId n)->const TypeSpec& {
                return defined(state_,n);
            },steps));
            auto bytes=limits_.name_bytes-state_.bytes;
            if (old.default_value) {
                auto old_bytes=limits_.name_bytes;
                AnnotationConstant::charge_value(*old.default_value,old_bytes);
                bytes=checked_add(bytes,limits_.name_bytes-old_bytes,limits_.name_bytes);
            }
            AnnotationConstant::charge_value(*value,bytes);
            // The special builtin signature has a fixed declared default
            // presence. Do not silently make a new builtin via this editor.
            if (representation_mask_parameter(current->name,current->parameters.size(),old.name,type))
                throw std::invalid_argument("fixed representation mask annotation default");
            AnnotationConstant::validate(type,*value,steps);
        }
        auto spec=copy_spec(defined(state_,slot));
        auto& parameter=std::get<AnnotationSpec>(spec).parameters.at(index);
        parameter.default_value.reset();
        if (value) parameter.default_value.emplace(clone_annotation_value(*value));
        stage_validated_annotation(id,slot,std::move(spec));
    }
    // Explicit native allocation of missing local IDs, never recovery of
    // unknown remote IDs. One transaction for the complete ordered assignment.
    void assign_missing_annotation_member_ids(const Id& id) {
        const auto slot=local_id(id);
        const auto* current=std::get_if<AnnotationSpec>(&defined(state_,slot));
        if (!current) throw std::invalid_argument("annotation member ID target");
        auto steps=limits_.validation_steps;
        std::optional<std::uint32_t> largest;std::size_t missing=0;
        for (const auto& p:current->parameters) {
            debit_validation_steps(steps,1);
            if (!p.member_id) ++missing;
            else if (!valid_member_id(*p.member_id,MemberIdRange::StrictV13))
                throw std::invalid_argument("annotation member ID range");
            else if (!largest || *largest<*p.member_id) largest=p.member_id;
        }
        if (!missing) return;
        const auto first=largest?std::uint64_t(*largest)+1u:0u;
        if (first>max_application_member_id || missing-1u>max_application_member_id-first)
            throw std::invalid_argument("annotation member ID exhaustion");
        debit_validation_steps(steps,1);debit_validation_steps(steps,state_.slots[slot].annotation_deps.size());
        debit_validation_steps(steps,current->parameters.size());
        auto spec=copy_spec(defined(state_,slot));
        auto next=first;
        for (auto& p:std::get<AnnotationSpec>(spec).parameters)
            if (!p.member_id) p.member_id=static_cast<std::uint32_t>(next++);
        stage_validated_annotation(id,slot,std::move(spec));
    }
    void set_enum_value(const Id& id,std::size_t index,std::int64_t value) {
        const auto slot=local_id(id);const auto& current=defined(state_,slot);
        const auto* e=std::get_if<EnumSpec>(&current);
        if (!e || value<(std::numeric_limits<std::int32_t>::min)() || value>(std::numeric_limits<std::int32_t>::max)())
            throw std::invalid_argument("enum value target/range");
        (void)e->literals.at(index);
        auto steps=limits_.validation_steps;debit_validation_steps(steps,e->literals.size());
        auto spec=copy_spec(current);auto& next=std::get<EnumSpec>(spec);
        next.literals.at(index).value=static_cast<std::int32_t>(value);
        validate_enum(next.name,next.bound,next.ext,next.literals);
        replace(slot,std::move(spec));
    }
    void set_bit_position(const Id& id,std::size_t index,std::uint64_t value) {
        const auto slot=local_id(id);const auto& current=defined(state_,slot);
        const auto* b=std::get_if<BitmaskSpec>(&current);
        if (!b || value>=b->bound || value>=64) throw std::invalid_argument("bit position target/range");
        (void)b->flags.at(index);
        auto steps=limits_.validation_steps;debit_validation_steps(steps,b->flags.size());
        auto spec=copy_spec(current);auto& next=std::get<BitmaskSpec>(spec);
        next.flags.at(index).position=static_cast<std::uint32_t>(value);
        validate_bitmask(next.name,next.bound,next.ext,next.flags);
        replace(slot,std::move(spec));
    }
    // Append enum/bitmask declarations without changing existing sidecar sites.
    void add_member(const Id& id,EnumLiteral member) {
        const auto slot=local_id(id);auto spec=copy_spec(defined(state_,slot));
        auto* e=std::get_if<EnumSpec>(&spec);
        if (!e) throw std::invalid_argument("draft enum literal");
        e->literals.push_back(std::move(member));
        replace(slot,std::move(spec));
    }
    void add_member(const Id& id,BitFlag member) {
        const auto slot=local_id(id);auto spec=copy_spec(defined(state_,slot));
        auto* b=std::get_if<BitmaskSpec>(&spec);
        if (!b) throw std::invalid_argument("draft bitmask flag");
        b->flags.push_back(std::move(member));
        replace(slot,std::move(spec));
    }
    // Edit enumerated extensibility without replacing member sites.
    void set_enumerated_extensibility(const Id& id,Extensibility ext) {
        if (!valid_ext(ext)) throw std::invalid_argument("enumerated extensibility");
        const auto slot=local_id(id);auto spec=copy_spec(defined(state_,slot));
        if (auto* e=std::get_if<EnumSpec>(&spec)) e->ext=ext;
        else if (auto* b=std::get_if<BitmaskSpec>(&spec)) b->ext=ext;
        else throw std::invalid_argument("enumerated extensibility target");
        replace(slot,std::move(spec));
    }
    // Edit only the bound, retaining the type kind and all declaring sites.
    // Validation of dependent declarations remains at immutable publication.
    void set_bound(const Id& id,std::uint32_t bound) {
        const auto slot=local_id(id);auto spec=copy_spec(defined(state_,slot));
        std::visit([&](auto& s) {
            using T=std::decay_t<decltype(s)>;
            if constexpr (std::is_same_v<T,StringSpec> || std::is_same_v<T,SequenceSpec> ||
                          std::is_same_v<T,MapSpec> || std::is_same_v<T,EnumSpec> ||
                          std::is_same_v<T,BitmaskSpec>) s.bound=bound;
            else throw std::invalid_argument("draft scalar bound target");
        },spec);
        replace(slot,std::move(spec));
    }
    // Undo an appended member, never erase an imported declaring site.
    void remove_last_member(const Id& id) {
        const auto slot=local_id(id);
        auto spec=copy_spec(defined(state_,slot));
        const auto& source=state_.slots[slot].source;
        if (state_.insertions.count(slot)) throw std::logic_error("undo after imported index remap unsupported");
        if (auto* st=std::get_if<StructSpec>(&spec)) {
            const auto original=source?std::get<StructSpec>(source.spec()).members.size():0;
            if (st->members.size()<=original) throw std::logic_error("no appended struct member");
            st->members.pop_back();
        } else if (auto* u=std::get_if<UnionSpec>(&spec)) {
            const auto original=source?std::get<UnionSpec>(source.spec()).branches.size():0;
            if (u->branches.size()<=original) throw std::logic_error("no appended union member");
            u->branches.pop_back();
        } else if (auto* e=std::get_if<EnumSpec>(&spec)) {
            const auto original=source?std::get<EnumSpec>(source.spec()).literals.size():0;
            if (e->literals.size()<=original) throw std::logic_error("no appended enum literal");
            e->literals.pop_back();
        } else if (auto* b=std::get_if<BitmaskSpec>(&spec)) {
            const auto original=source?std::get<BitmaskSpec>(source.spec()).flags.size():0;
            if (b->flags.size()<=original) throw std::logic_error("no appended bitmask flag");
            b->flags.pop_back();
        } else throw std::invalid_argument("not an editable member draft");
        for (const auto& a:state_.applications) if (a.site.node==slot)
            validate_annotation_site(spec,a.site);
        for (const auto& d:state_.defaults) if (d.first.owner==slot)
            (void)member_default_target(spec,d.first);
        for (const auto& t:state_.text) if (t.first.node==slot)
            validate_annotation_site(spec,t.first);
        for (const auto& a:state_.builtin_occurrences) if (a.first.node==slot)
            validate_annotation_site(spec,a.first);
        for (const auto& r:state_.member_ranges) if (r.first.owner==slot)
            (void)member_default_target(spec,r.first);
        replace(slot,std::move(spec));
    }
    // Descriptor-driven member insertion is atomic, including imported
    // member type, shifted sites, optional default and publication validation.
    template<class Member> void insert_resolved_member(const Id& id,std::size_t index,Member member,
            const TypeRef& type,const std::optional<AnnotationValue>& default_value={},
            const TypeRef& expected_first_enum={}) {
        auto steps=limits_.validation_steps;
        // The caller supplies one root. Editing and publication validation
        // cannot be directed at unrelated nodes via separate handles.
        const auto slot=local_id(member_edit_target(id,steps));
        debit_copy_work(steps);State candidate=state_;
        auto spec=copy_spec(defined(candidate,slot));
        auto& members=[&]() -> std::vector<Member>& {
            if constexpr (std::is_same_v<Member,StructMember>) return std::get<StructSpec>(spec).members;
            else if constexpr (std::is_same_v<Member,UnionBranch>) return std::get<UnionSpec>(spec).branches;
            else if constexpr (std::is_same_v<Member,EnumLiteral>) return std::get<EnumSpec>(spec).literals;
            else if constexpr (std::is_same_v<Member,AnnotationParameter>) return std::get<AnnotationSpec>(spec).parameters;
            else {static_assert(std::is_same_v<Member,BitFlag>);return std::get<BitmaskSpec>(spec).flags;}
        }();
        if (index>members.size()) throw std::out_of_range("member insertion index");
        if (expected_first_enum && (!std::is_same_v<Member,EnumLiteral> || !members.empty() ||
                binding_kind(expected_first_enum.spec())!=Kind::Enum))
            throw std::invalid_argument("first enumeration owner");
        const bool shifts=index<members.size();
        constexpr bool aggregate=std::is_same_v<Member,StructMember> || std::is_same_v<Member,UnionBranch>;
        constexpr bool annotation=std::is_same_v<Member,AnnotationParameter>;
        if constexpr (aggregate || annotation) member.type=import_into(candidate,type,steps);
        else if (type || default_value) throw std::invalid_argument("enumerated member type/default");
        if (shifts) {
            constexpr auto kind=std::is_same_v<Member,StructMember>?AnnotationSiteKind::StructMember:
                std::is_same_v<Member,UnionBranch>?AnnotationSiteKind::UnionBranch:
                std::is_same_v<Member,EnumLiteral>?AnnotationSiteKind::EnumLiteral:
                annotation?AnnotationSiteKind::AnnotationParameter:AnnotationSiteKind::BitFlag;
            for (auto& item:candidate.applications) {
                debit_validation_steps(steps,1);if (item.site.node==slot && item.site.kind==kind && item.site.index>=index) ++item.site.index;
            }
            const auto shift=[&](auto& map,auto adjust) {
                std::decay_t<decltype(map)> next;
                for (const auto& item:map) {debit_validation_steps(steps,1);auto key=item.first;adjust(key);next.emplace(key,item.second);}
                map.swap(next);
            };
            const auto member_site=[&](MemberDefaultSite& site){if (site.owner==slot && site.index>=index) ++site.index;};
            if constexpr (aggregate) {shift(candidate.defaults,member_site);shift(candidate.member_ranges,member_site);}
            shift(candidate.text,[&](AnnotationSite& site){if (site.node==slot && site.kind==kind && site.index>=index) ++site.index;});
            for (auto& item:candidate.builtin_occurrences) {debit_validation_steps(steps,1);
                auto& site=item.first;if (site.node==slot && site.kind==kind && site.index>=index) ++site.index;
            }
            if (candidate.slots[slot].source) {
                auto& history=candidate.insertions[slot];debit_validation_steps(steps,history.size());
                candidate.items=checked_add(candidate.items,1,limits_.metadata_items);history.push_back(index);
            }
        }
        members.insert(members.begin()+static_cast<typename std::vector<Member>::difference_type>(index),std::move(member));
        const auto& old=candidate.slots[slot];stage(candidate,slot,std::move(spec),old.source,old.annotation_deps);
        if constexpr (annotation) {
            if (default_value) throw std::invalid_argument("annotation default belongs to parameter");
        } else if (default_value) {
            const MemberDefaultSite site{slot,index};
            if (member_default_target(defined(candidate,slot),site).optional) throw std::invalid_argument("optional member explicit default");
            put_override(candidate,candidate.defaults,site,&*default_value,value_bytes,clone_annotation_value);
        }
        state_.swap(candidate);
        try {
            const auto result=build(id);
            // A complete prospective self reference is checked before commit.
            // Never publish an empty enum or import the supplied enum as a
            // second schema. Failed comparison (including budget/allocation)
            // restores the entire draft, including annotations and remaps.
            if (expected_first_enum && !same_resolved_declaration(result.resolve_alias(steps),expected_first_enum,steps))
                throw std::invalid_argument("first enumeration descriptor owner");
        } catch (...) {state_.swap(candidate);throw;}
    }
    // Imported declaration indices remain stable in the native append path. Existing
    // defaults/ranges/annotations therefore retain their declaring sites.
    void add_member(const Id& id,StructMember member,const Id& type) {
        const auto slot=local_id(id);
        auto spec=copy_spec(defined(state_,slot));
        auto* st=std::get_if<StructSpec>(&spec);
        if (!st || member.type!=local_id(type)) throw std::invalid_argument("draft struct member");
        st->members.push_back(std::move(member));
        replace(slot,std::move(spec));
    }
    void add_member(const Id& id,UnionBranch member,const Id& type) {
        const auto slot=local_id(id);
        auto spec=copy_spec(defined(state_,slot));
        auto* u=std::get_if<UnionSpec>(&spec);
        if (!u || member.type!=local_id(type)) throw std::invalid_argument("draft union member");
        u->branches.push_back(std::move(member));
        replace(slot,std::move(spec));
    }
    Id import_type(const TypeRef& source) {
        const auto first=key(source,source.node());
        const auto found=state_.imports.find(first);
        if (found!=state_.imports.end()) return Id(owner_,found->second);
        auto steps=limits_.validation_steps;
        // import_into only appends slots and two cache maps. Existing slots
        // are never restaged: ensure() only schedules newly reserved nodes.
        const auto first_slot=size();
        const auto items=state_.items,bytes=state_.bytes,edges=state_.edges;
        try {
            return Id(owner_,import_into(state_,source,steps));
        } catch (...) {
            // Values in both maps are the allocated local slot. Erase only
            // entries appended by this attempt (including legacy schemas).
            // Failure-only scan; rollback cannot allocate or require budget.
            erase_appended_imports(state_.imports,first_slot);
            erase_appended_imports(state_.legacy_schemas,first_slot);
            while (state_.slots.size()>first_slot) state_.slots.pop_back();
            state_.items=items;state_.bytes=bytes;state_.edges=edges;
            throw;
        }
    }
private:
    template<class Map>
    static void erase_appended_imports(Map& map,std::size_t first_slot) noexcept {
        for (auto it=map.begin();it!=map.end();) {
            if (it->second>=first_slot) it=map.erase(it);
            else ++it;
        }
    }
    // Import a closure with one optional local aggregate member omitted.
    // Only the fresh, functional edit entry point supplies the filter.
    NodeId import_into(State& candidate,const TypeRef& source,std::size_t& steps,
            const std::optional<AnnotationSite>& removed={}) const {
        const auto existing=candidate.imports.find(key(source,source.node()));
        if (existing!=candidate.imports.end()) return existing->second;
        std::map<NodeId,std::vector<const AppliedAnnotation*>> annotation_deps;
        const auto metadata=source.metadata();
        if (metadata && metadata->parts().custom)
            metadata->parts().custom->visit_applications([&](AnnotationSite site,const AppliedAnnotation& a){
                debit_validation_steps(steps,1);
                if (removed && site.node==removed->node && site.kind==removed->kind && site.index==removed->index) return;
                annotation_deps[site.node].push_back(&a);
            });
        std::vector<TypeRef> work;
        const auto ensure=[&](TypeRef type) {
            debit_validation_steps(steps,1);
            const auto k=key(type,type.node());
            const auto it=candidate.imports.find(k);
            if (it!=candidate.imports.end()) return it->second;
            const auto id=reserve(candidate);
            candidate.imports.emplace(k,id);work.push_back(std::move(type));
            return id;
        };
        const auto root=ensure(source);
        for (std::size_t i=0;i<work.size();++i) {
            const auto current=work[i]; // owns its snapshot even if ensure reallocates work
            const auto old=current.node(), slot=candidate.imports.at(key(current,old));
            auto spec=copy_spec(current.spec());
            if (removed && current.same_node(source) && current.metadata()==source.metadata()) {
                const auto erase=[&](auto& members) {
                    members.erase(members.begin()+static_cast<typename std::decay_t<decltype(members)>::difference_type>(removed->index));
                };
                if (auto* st=std::get_if<StructSpec>(&spec)) erase(st->members);
                else erase(std::get<UnionSpec>(spec).branches);
            }
            refs(spec,[&](NodeId& dep){dep=ensure(current.related(dep));});
            std::vector<NodeId> extra;
            if (current.arena()==source.arena() && current.metadata()==metadata) {
                const auto it=annotation_deps.find(old);
                if (it!=annotation_deps.end()) for (const auto* app:it->second) {
                    const auto& declaration=app->declaration;
                    const auto& decl_arena=declaration->arena();
                    const auto decl_metadata=decl_arena==source.arena()?metadata:DeclarationMetadata::Ref{};
                    std::vector<NodeId> parameters;
                    parameters.reserve(declaration->parameters().size());
                    for (const auto& p:declaration->parameters()) {
                        const auto dep=ensure(TypeRef(decl_arena,p.type,decl_metadata));
                        parameters.push_back(dep);extra.push_back(dep);
                    }
                    if (const auto node=declaration->annotation_node())
                        extra.push_back(ensure(TypeRef(decl_arena,*node,decl_metadata)));
                    else extra.push_back(canonical_legacy(candidate,metadata,declaration,parameters,steps));
                }
            }
            stage(candidate,slot,std::move(spec),current,std::move(extra));
        }
        return root;
    }
public:
    // Functional deletion on a complete immutable source. Preserve wire IDs,
    // recursive identity and every surviving declaring-site sidecar. No
    // mutation of the source or a live builder; failed validation publishes nothing.
    static TypeRef without_aggregate_member(const TypeRef& source,std::size_t index,ArenaLimits limits) {
        AnnotationSiteKind kind;
        std::size_t count;
        if (const auto* st=std::get_if<StructSpec>(&source.spec())) {
            kind=AnnotationSiteKind::StructMember;count=st->members.size();
        } else if (const auto* u=std::get_if<UnionSpec>(&source.spec())) {
            kind=AnnotationSiteKind::UnionBranch;count=u->branches.size();
        } else throw std::invalid_argument("aggregate member removal target");
        if (index>=count) throw std::out_of_range("local member removal index");
        TypeGraphDraft draft(limits);
        auto steps=limits.validation_steps;
        const auto root=draft.import_into(draft.state_,source,steps,AnnotationSite{source.node(),kind,index});
        return draft.build_filtered(Id(draft.owner_,root),AnnotationSite{root,kind,index});
    }
    // Preview policy for removing a direct, argument-free aggregate builtin.
    // Reset the corresponding semantic field; do not merely erase provenance.
    // Enclosing declaration defaults are not represented by TypeRef. This
    // operation is restricted to the plain Modern preview defaults.
    static TypeRef without_aggregate_annotation(const TypeRef& source,std::string_view name,ArenaLimits limits) {
        if (name!="nested" && name!="final" && name!="mutable")
            throw std::invalid_argument("unsupported aggregate annotation removal");
        const auto site=AnnotationSite{source.node(),AnnotationSiteKind::Type,0};
        BuiltinOccurrenceRef selected;
        const auto is_ext=[](std::string_view n) {return n=="final" || n=="mutable" || n=="appendable" || n=="extensibility";};
        auto steps=limits.validation_steps;
        for (const auto& occurrence:source.builtin_occurrences(site)) {
            debit_validation_steps(steps,1);
            if (occurrence->name==name) {
                if (selected || !occurrence->lexical || !occurrence->lexical->empty())
                    throw std::invalid_argument("ambiguous aggregate annotation removal");
                selected=occurrence;
            } else if (is_ext(name) && is_ext(occurrence->name))
                throw std::invalid_argument("conflicting extensibility provenance");
        }
        if (!selected) throw std::invalid_argument("annotation not found");
        auto spec=copy_spec(source.spec());
        const auto reset=[&](auto& aggregate) {
            using A=std::decay_t<decltype(aggregate)>;
            if (name=="nested") {
                if (!aggregate.nested) throw std::invalid_argument("stale nested provenance");
                aggregate.nested=false;
            } else {
                if (aggregate.ext!=(name=="final"?AggregateExt::Final:AggregateExt::Mutable))
                    throw std::invalid_argument("stale extensibility provenance");
                aggregate.ext=aggregate.base?std::get<A>(source.arena()->at(*aggregate.base)).ext:AggregateExt::Appendable;
            }
        };
        if (auto* st=std::get_if<StructSpec>(&spec)) reset(*st);
        else if (auto* u=std::get_if<UnionSpec>(&spec)) reset(*u);
        else throw std::invalid_argument("aggregate annotation removal target");
        // A fresh graph imports the original closure (including recursive
        // edges) and resets only the selected root. Validation is atomic.
        TypeGraphDraft draft(limits);
        const auto root=draft.import_into(draft.state_,source,steps);
        auto remapped=copy_spec(defined(draft.state_,root));
        if (const auto* st=std::get_if<StructSpec>(&spec)) {
            auto& dst=std::get<StructSpec>(remapped);dst.ext=st->ext;dst.nested=st->nested;
        } else {
            const auto& u=std::get<UnionSpec>(spec);auto& dst=std::get<UnionSpec>(remapped);dst.ext=u.ext;dst.nested=u.nested;
        }
        draft.replace(root,std::move(remapped));
        return draft.build_filtered(Id(draft.owner_,root),{},selected.get());
    }
    TypeRef build(const Id& root) const {return build_filtered(root,{});}

    // 같은 draft에서 정의된 root를 받는다. 입력 순서와 반복 위치를
    // 유지하며 같은 root의 결과는 한 node와 metadata snapshot을 공유한다.
    // 빈 입력, 다른 owner, 미정의 root 또는 검증/할당 실패는 예외다.
    // 성공할 때만 out을 교체하므로 이전 호출 결과와 draft를 보존한다.
    void build_many(const std::vector<Id>& roots,std::vector<TypeRef>& out) const {
        auto steps=limits_.validation_steps;
        build_many_impl(roots,out,steps,false);
    }
    // Opt-in cumulative legacy step counter. This is not the full COMMON
    // OperationBudget contract; graph caps and metadata consistency have
    // independent limits. The existing no-budget overload retains its policy.
    void build_many_with_budget(const std::vector<Id>& roots,std::vector<TypeRef>& out,
                                std::size_t& remaining) const {
        const auto allowed=(std::min)(remaining,limits_.validation_steps);
        auto steps=allowed;
        try {
            build_many_impl(roots,out,steps,true);
        } catch (...) {
            remaining-=allowed-steps;
            throw;
        }
        remaining-=allowed-steps;
    }
private:
    struct PublicationFailure { Status status; };
    // Synchronize legacy semantic steps before each explicit COMMON charge.
    // Only this operation owns the budget. A successful debit is not refunded.
    class PublicationWork {
    public:
        PublicationWork(OperationBudget& budget,std::size_t& steps) noexcept
            : budget_(budget),steps_(steps),checkpoint_(steps) {}
        Status settle() noexcept {
            const auto status=budget_.charge(checkpoint_-steps_,0,0);
            if (status==Status::Ok) checkpoint_=steps_;
            return status;
        }
        void charge(std::size_t steps,std::size_t items,std::size_t bytes) {
            require(settle());
            if (steps>budget_.remaining().steps) throw PublicationFailure{Status::BudgetExceeded};
            if (steps>steps_) throw PublicationFailure{Status::LimitExceeded};
            require(budget_.charge(steps,items,bytes));
            steps_-=steps;
            checkpoint_=steps_;
        }
        void records(std::size_t count,std::size_t width) {
            if (width && count>(std::numeric_limits<std::size_t>::max)()/width)
                throw PublicationFailure{Status::LimitExceeded};
            charge(count,count,count*width);
        }
    private:
        static void require(Status status) {
            if (status!=Status::Ok) throw PublicationFailure{status};
        }
        OperationBudget& budget_;
        std::size_t& steps_;
        std::size_t checkpoint_;
    };
public:
    // COMMON publication adapter: explicit root/closure/graph charges and
    // cumulative legacy semantic steps. Sidecar-internal accounting remains
    // separate; only shared-counter exhaustion maps to caller budget failure.
    Status publish(const std::vector<Id>& roots,OperationBudget& budget,
                   std::vector<TypeRef>& out) const noexcept {
        const bool caller_steps_limiting=budget.remaining().steps<=limits_.validation_steps;
        auto steps=(std::min)(limits_.validation_steps,budget.remaining().steps);
        PublicationWork work(budget,steps);
        Status status=Status::Ok;
        try {
            std::vector<TypeRef> candidate;
            build_many_impl(roots,candidate,steps,true,&work);
            status=work.settle();
            if (status==Status::Ok) {out.swap(candidate);return status;}
        } catch (const PublicationFailure& e) {status=e.status;}
          catch (const ValidationStepsExceeded&) {
              status=caller_steps_limiting?Status::BudgetExceeded:Status::LimitExceeded;
          }
          catch (const std::invalid_argument&) {status=Status::InvalidArgument;}
          catch (const std::out_of_range&) {status=Status::InvalidArgument;}
          catch (const std::length_error&) {status=Status::LimitExceeded;}
          catch (const std::logic_error&) {status=Status::Precondition;}
          catch (const std::bad_alloc&) {status=Status::NoMemory;}
          catch (...) {status=Status::Error;}
        const auto settled=work.settle();
        if (settled!=Status::Ok) status=settled;
        ErrorContext error{};
        error.code=status;error.stage=ErrorStage::Publication;
        budget.record_failure(error);
        return status;
    }
private:
    void build_many_impl(const std::vector<Id>& roots,std::vector<TypeRef>& out,
                         std::size_t& steps,bool cumulative,PublicationWork* work=nullptr) const {
        if (roots.empty()) throw std::invalid_argument("empty draft root set");
        if (work) work->records(roots.size(),sizeof(NodeId));
        else debit_validation_steps(steps,roots.size());
        std::vector<NodeId> local_roots;
        local_roots.reserve(roots.size());
        for (const auto& root:roots) {
            const auto local=local_id(root);
            (void)defined(state_,local);
            local_roots.push_back(local);
        }
        auto [arena,metadata]=build_snapshot(local_roots.data(),local_roots.size(),steps,{},nullptr,cumulative,work);
        if (work) work->records(local_roots.size(),sizeof(TypeRef));
        std::vector<TypeRef> result;
        result.reserve(local_roots.size());
        for (const auto root:local_roots) result.emplace_back(arena,root,metadata);
        out.swap(result);
    }

    TypeRef build_filtered(const Id& root,const std::optional<AnnotationSite>& removed,const BuiltinOccurrence* removed_annotation=nullptr) const {
        auto steps=limits_.validation_steps;
        auto local_root=local_id(root);
        auto [arena,metadata]=build_snapshot(&local_root,1,steps,removed,removed_annotation);
        return TypeRef(std::move(arena),local_root,std::move(metadata));
    }

    // 비어 있지 않은 호출자 소유 root 목록을 arena ID로 바꾼다. root 및
    // annotation 의존성의 합집합을 한 번 수집하고 기존 freeze/remap을 공유한다.
    // 단일 root 호출은 스택의 ID 하나를 사용하고 별도 목록을 할당하지 않는다.
    std::pair<TypeArena::Ref,DeclarationMetadata::Ref> build_snapshot(
            NodeId* roots,std::size_t root_count,std::size_t& steps,
            const std::optional<AnnotationSite>& removed,const BuiltinOccurrence* removed_annotation=nullptr,
            bool cumulative=false,PublicationWork* work=nullptr) const {
        const auto old_root=roots[0];
        std::map<NodeId,NodeId> mapping;
        std::vector<NodeId> order;
        TypeArenaBuilder arena(limits_);
        const auto ensure=[&](NodeId old) {
            if (work) work->charge(1,1,0);
            else debit_validation_steps(steps,1);
            const auto it=mapping.find(old);
            if (it!=mapping.end()) return it->second;
            (void)defined(state_,old);
            if (work) work->charge(1,1,sizeof(NodeId)*3);
            const auto id=arena.reserve_node();mapping.emplace(old,id);order.push_back(old);
            return id;
        };
        for (std::size_t i=0;i<root_count;++i) roots[i]=ensure(roots[i]);
        for (std::size_t i=0;i<order.size();++i) {
            const auto old=order[i];
            if (work) {
                const auto& slot=state_.slots[old];
                // Logical descriptor payload and record processing, not heap size.
                work->charge(1,1,sizeof(TypeSpec));
                work->charge(slot.items,slot.items,slot.bytes);
                // freeze copies the descriptor again; reserve before copying.
                work->charge(1,1,sizeof(TypeSpec));
                work->charge(slot.items,slot.items,slot.bytes);
                // Graph freeze copy and the two Kahn scans. Count annotation
                // dependencies conservatively as edges as well.
                work->records(slot.edges,sizeof(Dependency));
                work->records(slot.edges,0);
                work->records(slot.edges,0);
                work->records(slot.edges,0);
                work->records(slot.edges,0);
                work->records(5,sizeof(NodeId));
            }
            auto spec=copy_spec(defined(state_,old));
            refs(spec,[&](NodeId& dep){dep=ensure(dep);});
            for (auto dep:state_.slots[old].annotation_deps) (void)ensure(dep);
            arena.define_node(mapping.at(old),std::move(spec));
        }
        auto frozen=cumulative?arena.freeze_with_budget(steps):arena.freeze();
        auto metadata=copy_metadata(frozen,mapping,steps,removed,old_root,removed_annotation,cumulative,work);
        return {std::move(frozen),std::move(metadata)};
    }

    using Key=std::tuple<TypeArena::Ref,DeclarationMetadata::Ref,NodeId>;
    // Legacy input is not a published type. Keep a draft-local mapping from
    // its declaration identity and metadata context to a real schema node.
    using LegacyKey=std::pair<DeclarationMetadata::Ref,std::shared_ptr<const AnnotationDeclaration>>;
    struct Slot {
        std::shared_ptr<const TypeSpec> spec;
        TypeRef source;
        std::vector<NodeId> annotation_deps;
        std::size_t items=0,bytes=0,edges=0;
    };
    struct PendingApplication {
        AnnotationSite site;
        std::vector<NodeId> parameters;
        std::shared_ptr<const AppliedAnnotation> application;
        NodeId annotation_type;
    };
    struct State {
        std::vector<Slot> slots;
        std::map<Key,NodeId> imports;
        std::map<LegacyKey,NodeId> legacy_schemas;
        std::vector<PendingApplication> applications;
        std::vector<std::pair<AnnotationSite,BuiltinOccurrenceRef>> builtin_occurrences;
        std::map<MemberDefaultSite,std::shared_ptr<const AnnotationValue>> defaults;
        std::map<AnnotationSite,std::shared_ptr<const BuiltinTextDetails>> text;
        std::map<NodeId,AnnotationSetting<bool>> enums;
        std::map<NodeId,std::shared_ptr<const AnnotationValue>> alias_defaults;
        std::map<NodeId,std::shared_ptr<const NumericRange>> alias_ranges;
        std::map<MemberDefaultSite,std::shared_ptr<const NumericRange>> member_ranges;
        std::map<NodeId,std::shared_ptr<const TypeUsageMetadata>> usage;
        std::map<NodeId,std::shared_ptr<const std::string>> collection_names;
        std::map<NodeId,std::vector<std::size_t>> insertions;
        std::size_t items=0,bytes=0,edges=0;
        void swap(State& other) noexcept {
            slots.swap(other.slots);imports.swap(other.imports);legacy_schemas.swap(other.legacy_schemas);
            applications.swap(other.applications);builtin_occurrences.swap(other.builtin_occurrences);defaults.swap(other.defaults);
            text.swap(other.text);enums.swap(other.enums);
            alias_defaults.swap(other.alias_defaults);alias_ranges.swap(other.alias_ranges);
            member_ranges.swap(other.member_ranges);usage.swap(other.usage);collection_names.swap(other.collection_names);insertions.swap(other.insertions);
            std::swap(items,other.items);std::swap(bytes,other.bytes);std::swap(edges,other.edges);
        }
    };
    // History records local insertion indices in chronological order.
    std::optional<std::size_t> source_index(NodeId slot,std::size_t index,std::size_t& steps) const {
        const auto found=state_.insertions.find(slot);
        if (found!=state_.insertions.end()) for (auto it=found->second.rbegin();it!=found->second.rend();++it) {
            debit_validation_steps(steps,1);if (index==*it) return {};if (index>*it) --index;
        }
        return index;
    }
    std::size_t current_index(NodeId slot,std::size_t index,std::size_t& steps) const {
        const auto found=state_.insertions.find(slot);
        if (found!=state_.insertions.end()) for (auto inserted:found->second) {debit_validation_steps(steps,1);if (index>=inserted) ++index;}
        return index;
    }
    static bool indexed_member_site(AnnotationSiteKind kind) noexcept {
        return kind==AnnotationSiteKind::StructMember || kind==AnnotationSiteKind::UnionBranch ||
            kind==AnnotationSiteKind::EnumLiteral || kind==AnnotationSiteKind::BitFlag || kind==AnnotationSiteKind::AnnotationParameter;
    }
    // The ordinal belongs to the local declaration site, not its wire ID.
    // Imported unknown-order records are counted but never assigned ordinals.
    std::size_t next_annotation_order(AnnotationSite site,std::size_t& steps) const {
        AnnotationOrderCounter counter;
        const auto& source=state_.slots.at(site.node).source;
        if (source && source.metadata()) {
            const auto original=indexed_member_site(site.kind)?source_index(site.node,site.index,steps):std::optional<std::size_t>{site.index};
            if (original) {
                const AnnotationSite old{source.node(),site.kind,*original};
                bool exists=true;
                try {validate_annotation_site(source.spec(),old);}
                catch (const std::invalid_argument&) {exists=false;}
                if (exists) {
                    for (const auto& a:source.custom_annotations(old)) {debit_validation_steps(steps,1);counter.observe(a.order);}
                    for (const auto& a:source.builtin_occurrences(old)) {debit_validation_steps(steps,1);counter.observe(a->order);}
                }
            }
        }
        const auto matches=[&](AnnotationSite other) {
            return other.node==site.node && other.kind==site.kind && other.index==site.index;
        };
        for (const auto& a:state_.applications) {debit_validation_steps(steps,1);if (matches(a.site)) counter.observe(a.application->order);}
        for (const auto& a:state_.builtin_occurrences) {debit_validation_steps(steps,1);if (matches(a.first)) counter.observe(a.second->order);}
        return counter.next();
    }
    static Key key(const TypeRef& source,NodeId id) { return {source.arena(),source.metadata(),id}; }
    static void debit(std::size_t& remaining,std::size_t amount) {
        if (amount>remaining) throw std::length_error("draft work/storage budget");
        remaining-=amount;
    }
    static std::size_t checked_add(std::size_t current,std::size_t amount,std::size_t limit) {
        if (current>limit || amount>limit-current) throw std::length_error("draft metadata budget");
        return current+amount;
    }
    void debit_copy_work(std::size_t& steps) const {
        debit_validation_steps(steps,size());debit_validation_steps(steps,state_.edges);
        debit_validation_steps(steps,state_.imports.size());debit_validation_steps(steps,state_.legacy_schemas.size());
        debit_validation_steps(steps,state_.applications.size());debit_validation_steps(steps,state_.builtin_occurrences.size());debit_validation_steps(steps,state_.defaults.size());
        debit_validation_steps(steps,state_.text.size());debit_validation_steps(steps,state_.enums.size());
        debit_validation_steps(steps,state_.alias_defaults.size());debit_validation_steps(steps,state_.alias_ranges.size());
        debit_validation_steps(steps,state_.member_ranges.size());debit_validation_steps(steps,state_.usage.size());debit_validation_steps(steps,state_.collection_names.size());
        for (const auto& entry:state_.insertions) {debit_validation_steps(steps,1);debit_validation_steps(steps,entry.second.size());}
    }
    template<class Map,class KeyType,class T,class Size,class Clone>
    void put_override(State& state,Map& map,const KeyType& key_value,const T* value,Size bytes,Clone clone) const {
        const auto found=map.find(key_value);
        const auto prior=found!=map.end() && found->second?bytes(*found->second):0;
        const auto charge=value?bytes(*value):0;
        const auto next_bytes=checked_add(state.bytes-prior,charge,limits_.name_bytes);
        const auto next_items=checked_add(state.items,found==map.end()?1:0,limits_.metadata_items);
        auto retained=value?std::make_shared<const T>(clone(*value)):nullptr;
        map.insert_or_assign(key_value,std::move(retained));state.bytes=next_bytes;state.items=next_items;
    }
    void put_collection_form(NodeId slot,const std::string* value) {
        put_override(state_,state_.collection_names,slot,value,
            [](const std::string& name){return name.size();},
            [](const std::string& name){return name;});
    }
    void require_alias(NodeId slot) const {
        if (!std::holds_alternative<AliasSpec>(defined(state_,slot))) throw std::invalid_argument("alias metadata target");
    }
    template<class Map,class KeyType> void put_range(Map& map,const KeyType& key_value,const NumericRange& value) {
        if (value.min) (void)compare_range_value(*value.min,*value.min);
        if (value.max) (void)compare_range_value(*value.max,*value.max);
        if (value.min && value.max && compare_range_value(*value.min,*value.max)>0)
            throw std::invalid_argument("reversed numeric range");
        put_override(state_,map,key_value,value.min || value.max?&value:nullptr,
            [](const NumericRange& v){return std::size_t{16}*(std::size_t(bool(v.min))+std::size_t(bool(v.max)));},
            [](const NumericRange& v){return v;});
    }
    const TypeUsageMetadata* usage_ptr(NodeId slot) const {
        const auto found=state_.usage.find(slot);
        if (found!=state_.usage.end()) return found->second.get();
        const auto& source=state_.slots[slot].source;
        return source && source.metadata() && source.metadata()->parts().usage?
            &source.metadata()->parts().usage->at(source.node()):nullptr;
    }
    static bool empty_usage(const TypeUsageMetadata& value) noexcept {
        return !value.topic && !value.representations.declared && value.representations.enclosing==all_representations;
    }
    std::size_t usage_bytes(const TypeUsageMetadata& value) const {
        return value.topic?checked_add(value.topic->name.size(),value.topic->platform.size(),limits_.name_bytes):0;
    }
    static TypeUsageMetadata copy_usage(const TypeUsageMetadata& value) {return value;}
    static bool empty_text(const BuiltinTextDetails& value) noexcept {
        return !value.unit() && !value.decoded_hash_id() && value.verbatim().empty();
    }
    std::pair<std::size_t,std::size_t> text_charge(const BuiltinTextDetails& value) const {
        auto steps=limits_.validation_steps;
        auto items=checked_add(1,value.verbatim().size(),limits_.metadata_items);
        items=checked_add(items,value.unit()?1:0,limits_.metadata_items);
        std::size_t bytes=value.unit()?value.unit()->size():0;
        if (value.decoded_hash_id()) {
            items=checked_add(items,1,limits_.metadata_items);
            bytes=checked_add(bytes,value.decoded_hash_id()->size(),limits_.name_bytes);
        }
        for (const auto& v:value.verbatim()) {
            debit_validation_steps(steps,1);bytes=checked_add(bytes,v.text.size(),limits_.name_bytes);
            bytes=checked_add(bytes,v.language.size(),limits_.name_bytes);
        }
        return {items,bytes};
    }
    void require_enum(NodeId slot) const {
        if (!std::holds_alternative<EnumSpec>(defined(state_,slot))) throw std::invalid_argument("enum annotation target");
    }
    static std::size_t value_bytes(const AnnotationValue& value) {
        if (const auto* s=std::get_if<std::string>(&value)) return s->size();
        if (const auto* w=std::get_if<std::u16string>(&value)) {
            if (w->size()>(std::numeric_limits<std::size_t>::max)()/2) throw std::length_error("draft value size");
            return w->size()*2;
        }
        return 16;
    }
    NodeId reserve(State& state) const {
        if (state.slots.size()>=limits_.graph.nodes) throw std::length_error("draft node budget");
        const auto id=static_cast<NodeId>(state.slots.size());state.slots.emplace_back();return id;
    }
    static const TypeSpec& defined(const State& state,NodeId id) {
        const auto& slot=state.slots.at(id);
        if (!slot.spec) throw std::logic_error("unresolved draft type");
        return *slot.spec;
    }
    static TypeSpec copy_spec(const TypeSpec& spec) {
        return std::visit([](const auto& s)->TypeSpec {
            return TypeSpec(std::in_place_type<std::decay_t<decltype(s)>>,s);
        },spec);
    }
    template<class Visit> static void refs(TypeSpec& spec,Visit&& visit) {
        std::visit([&](auto& s) {
            using T=std::decay_t<decltype(s)>;
            if constexpr (std::is_same_v<T,AliasSpec>) visit(s.base);
            else if constexpr (std::is_same_v<T,SequenceSpec> || std::is_same_v<T,ArraySpec>) visit(s.element);
            else if constexpr (std::is_same_v<T,MapSpec>) {visit(s.key);visit(s.element);}
            else if constexpr (std::is_same_v<T,StructSpec>) {
                if (s.base) visit(*s.base);
                for (auto& m:s.members) visit(m.type);
            } else if constexpr (std::is_same_v<T,UnionSpec>) {
                visit(s.discriminator);if (s.base) visit(*s.base);
                for (auto& m:s.branches) visit(m.type);
            } else if constexpr (std::is_same_v<T,AnnotationSpec>) {
                for (auto& p:s.parameters) visit(p.type);
            } else if constexpr (std::is_same_v<T,BitsetSpec>) {if (s.base) visit(*s.base);}
        },spec);
    }
    void check_witnesses(TypeSpec& spec,const std::vector<Id>& witnesses) const {
        std::size_t index=0;
        refs(spec,[&](NodeId& dep) {
            if (index==witnesses.size() || local_id(witnesses[index++])!=dep)
                throw std::invalid_argument("draft dependency witness");
        });
        if (index!=witnesses.size()) throw std::invalid_argument("draft dependency count");
    }
    void stage(State& state,NodeId id,TypeSpec spec,TypeRef source,std::vector<NodeId> extra={},
               Slot* displaced=nullptr) const {
        auto& previous=state.slots.at(id);
        auto items=limits_.metadata_items-(state.items-previous.items);
        auto bytes=limits_.name_bytes-(state.bytes-previous.bytes);
        auto edges=limits_.graph.edges-(state.edges-previous.edges);
        const auto i0=items,b0=bytes,e0=edges;
        TypeArenaBuilder::charge_descriptor(spec,items,bytes);
        refs(spec,[&](NodeId& dep){(void)state.slots.at(dep);debit(edges,1);});
        debit(edges,extra.size());
        Slot next{std::make_shared<const TypeSpec>(std::move(spec)),std::move(source),std::move(extra),i0-items,b0-bytes,e0-edges};
        // No throwing work after retaining the displaced slot and counters.
        static_assert(std::is_nothrow_move_assignable_v<Slot>,"draft slot commit must not throw");
        if (displaced) *displaced=std::move(previous);
        state.items=limits_.metadata_items-items;state.bytes=limits_.name_bytes-bytes;state.edges=limits_.graph.edges-edges;
        previous=std::move(next);
    }
    // Only a single-slot edit followed by a const check or a final
    // strong-guarantee operation may use this transaction. Never expose a
    // callback that can mutate other draft state and then throw.
    template<class Finish>
    void stage_slot_transaction(NodeId slot,TypeSpec spec,Finish&& finish) {
        const auto items=state_.items,bytes=state_.bytes,edges=state_.edges;
        const auto& prior=state_.slots.at(slot);
        Slot displaced;
        stage(state_,slot,std::move(spec),prior.source,prior.annotation_deps,&displaced);
        try { std::forward<Finish>(finish)(); }
        catch (...) {
            state_.slots[slot]=std::move(displaced);
            state_.items=items;state_.bytes=bytes;state_.edges=edges;
            throw;
        }
    }
    void stage_validated_annotation(const Id& root,NodeId slot,TypeSpec spec) {
        stage_slot_transaction(slot,std::move(spec),[&]{(void)build(root);});
    }
    NodeId canonical_legacy(State& candidate,const DeclarationMetadata::Ref& context,
            const std::shared_ptr<const AnnotationDeclaration>& declaration,
            const std::vector<NodeId>& parameters,std::size_t& steps) const {
        const LegacyKey k{context,declaration};
        debit_validation_steps(steps,1);
        const auto found=candidate.legacy_schemas.find(k);
        if (found!=candidate.legacy_schemas.end()) return found->second;
        if (declaration->annotation_node() || parameters.size()!=declaration->parameters().size())
            throw std::logic_error("invalid legacy annotation schema");
        auto items=limits_.metadata_items-candidate.items;
        auto bytes=limits_.name_bytes-candidate.bytes;
        debit(items,parameters.size());debit(bytes,declaration->name().size());
        for (const auto& p:declaration->parameters()) {
            debit_validation_steps(steps,1);debit(bytes,p.name.size());
            if (p.default_value) AnnotationConstant::charge_value(*p.default_value,bytes);
        }
        AnnotationSpec spec{declaration->name(),{}};
        spec.parameters.reserve(parameters.size());
        for (std::size_t i=0;i<parameters.size();++i) {
            debit_validation_steps(steps,1);const auto& p=declaration->parameters()[i];
            spec.parameters.emplace_back(p.name,parameters[i],p.default_value,p.member_id);
        }
        const auto id=reserve(candidate);
        stage(candidate,id,std::move(spec),{});
        candidate.legacy_schemas.emplace(k,id);
        return id;
    }
    // A legacy input queried before publication still returns an owning
    // canonical schema. Only the schema closure is built, not the target.
    AnnotationHandle legacy_handle(const AppliedAnnotation& source,NodeId slot,std::size_t& steps) const {
        debit_validation_steps(steps,1);
        auto schema=build(Id(owner_,slot));
        auto declaration=std::make_shared<const AnnotationDeclaration>(schema.arena(),schema.node());
        check_lexical_remap(source,*declaration,steps);
        std::vector<AnnotationArgument> args;args.reserve(source.values.size());
        for (std::size_t i=0;i<source.values.size();++i) {
            debit_validation_steps(steps,1);args.push_back({i,clone_annotation_value(source.values[i])});
        }
        auto values=declaration->apply(args);
        return {std::make_shared<const AppliedAnnotation>(AppliedAnnotation{std::move(declaration),std::move(values),source.lexical,source.order,source.decoded_origin}),std::move(schema)};
    }
    void replace(NodeId id,TypeSpec spec) {
        const auto& old=state_.slots.at(id);
        stage(state_,id,std::move(spec),old.source,old.annotation_deps);
    }
    static void check_annotation_remap(const AnnotationDeclaration& source,const AnnotationDeclaration& dest,
            const std::vector<AnnotationParameter>& params,std::size_t& steps) {
        ResolvedTypeComparison comparison(steps);
        try {
        if (source.annotation_node()) {
            if (!comparison.compare(annotation_type_ref(source),annotation_type_ref(dest)))
                throw std::invalid_argument("annotation declaration schema changed");
        } else {
            if (source.parameters().size()!=dest.parameters().size())
                throw std::invalid_argument("annotation declaration shape changed");
            for (std::size_t i=0;i<source.parameters().size();++i)
                if (!comparison.compare(TypeRef(source.arena(),source.parameters()[i].type),
                        TypeRef(dest.arena(),dest.parameters()[i].type)))
                    throw std::invalid_argument("annotation declaration parameter type changed");
        }
        } catch (...) {steps=comparison.remaining_steps();throw;}
        steps=comparison.remaining_steps();
        if (source.name()!=dest.name() || params.size()!=dest.parameters().size())
            throw std::invalid_argument("annotation declaration shape changed");
        for (std::size_t i=0;i<params.size();++i) {
            debit_validation_steps(steps,1);const auto& a=params[i];const auto& b=dest.parameters()[i];
            if (a.name!=b.name || a.type!=b.type || a.member_id!=b.member_id)
                throw std::invalid_argument("annotation declaration member changed");
        }
    }
    // Lexical names (notably enum enumerators) must not resolve differently
    // after a draft edit to an annotation parameter type. Conservative exact
    // schema comparison, with the publication work budget shared across calls.
    static void check_lexical_remap(const AppliedAnnotation& source,const AnnotationDeclaration& target,std::size_t& steps) {
        if (!source.lexical && !source.decoded_origin) return;
        ResolvedTypeComparison comparison(steps);
        const auto& old=source.declaration->parameters();const auto& next=target.parameters();
        if (old.size()!=next.size()) throw std::logic_error("annotation remap parameter count");
        try {
        for (std::size_t i=0;i<old.size();++i) {
            if (!comparison.compare(TypeRef(source.declaration->arena(),old[i].type),TypeRef(target.arena(),next[i].type)))
                throw std::invalid_argument("lexical annotation parameter schema changed");
        }
        } catch (...) {steps=comparison.remaining_steps();throw;}
        steps=comparison.remaining_steps();
        if (source.lexical) for (const auto& entry:*source.lexical) {
            debit_validation_steps(steps,1);debit_validation_steps(steps,entry.first.size());debit_validation_steps(steps,entry.second.size());
        }
    }
    // Sidecar builders still have independent validation caps. Do not
    // classify their exhaustion as exhaustion of the caller's shared counter.
    template<class Fn> static decltype(auto) independent_sidecar(Fn&& fn) {
        try { return std::forward<Fn>(fn)(); }
        catch (const ValidationStepsExceeded& e) {throw std::length_error(e.what());}
    }
    DeclarationMetadata::Ref copy_metadata(const TypeArena::Ref& arena,const std::map<NodeId,NodeId>& mapping,std::size_t& steps,
            const std::optional<AnnotationSite>& removed,NodeId root,const BuiltinOccurrence* removed_annotation,
            bool cumulative,PublicationWork* work=nullptr) const {
        // Legacy APIs keep their former independent sidecar step policy.
        auto* shared=work?&steps:nullptr;
        const auto visit_record=[&] {
            if (work) work->charge(1,1,0);
            else debit_validation_steps(steps,1);
        };
        // Reserve logical insertion + snapshot-copy work before the builder
        // allocates. Shared immutable payloads are charged as processing work.
        const auto retain_record=[&](std::size_t width) {
            if (work) {work->records(1,width);work->records(1,width);}
        };
        const auto retain_bytes=[&](std::size_t bytes) {
            if (work) {work->charge(0,0,bytes);work->charge(0,0,bytes);}
        };
        const auto retain_value=[&](const AnnotationValue& value) {
            if (work) {retain_record(sizeof(AnnotationValue));retain_bytes(value_bytes(value));}
        };
        const auto retain_range=[&](const NumericRange& value) {
            if (work) {
                retain_record(sizeof(NumericRange));
                if (value.min) retain_value(*value.min);
                if (value.max) retain_value(*value.max);
            }
        };
        const auto retain_text=[&](const BuiltinTextDetails& value) {
            if (!work) return;
            retain_record(sizeof(BuiltinTextDetails));
            if (value.unit()) retain_bytes(value.unit()->size());
            if (value.decoded_hash_id()) retain_bytes(value.decoded_hash_id()->size());
            for (const auto& v:value.verbatim()) {
                retain_record(sizeof(VerbatimText));retain_bytes(v.text.size());retain_bytes(v.language.size());
            }
        };
        const auto retain_usage=[&](const TypeUsageMetadata& value) {
            if (!work) return;
            retain_record(sizeof(TypeUsageMetadata));
            if (value.topic) {retain_bytes(value.topic->name.size());retain_bytes(value.topic->platform.size());}
        };
        const auto retain_lexical=[&](const std::shared_ptr<const AnnotationLexicalValues>& lexical) {
            if (!work || !lexical) return;
            for (const auto& arg:*lexical) {
                work->records(1,sizeof(arg));
                work->charge(0,0,arg.first.size());work->charge(0,0,arg.second.size());
            }
        };
        const auto retain_occurrence=[&](const BuiltinOccurrenceRef& value) {
            if (!work) return;
            retain_record(sizeof(BuiltinOccurrenceRef));
            work->charge(0,0,value->name.size());retain_lexical(value->lexical);
        };
        const auto retain_parameter=[&](const AnnotationParameter& value) {
            if (!work) return;
            retain_record(sizeof(AnnotationParameter));retain_bytes(value.name.size());
            if (value.default_value) retain_value(*value.default_value);
        };
        const auto retain_application=[&](const AppliedAnnotation& value) {
            if (!work) return;
            retain_record(sizeof(AppliedAnnotation));retain_lexical(value.lexical);
            for (const auto& v:value.values) {
                retain_value(v);
                // Extra indexed argument vector before apply + snapshot.
                work->records(1,sizeof(AnnotationArgument));work->charge(0,0,value_bytes(v));
            }
            if (value.decoded_origin) {
                work->records(1,sizeof(DecodedAnnotationOrigin));
                if (value.decoded_origin->parameter_indices)
                    work->records(value.decoded_origin->parameter_indices->size(),sizeof(std::size_t));
            }
        };
        const auto make_declaration=[&](NodeId node) {
            if (work) {
                work->records(1,sizeof(AnnotationDeclaration));
                return std::make_shared<const AnnotationDeclaration>(arena,node,AnnotationLimits{},steps);
            }
            return independent_sidecar([&]{return std::make_shared<const AnnotationDeclaration>(arena,node);});
        };
        const auto sidecar=[&](auto&& fn) {
            if (work) return std::forward<decltype(fn)>(fn)();
            return independent_sidecar(std::forward<decltype(fn)>(fn));
        };
        const auto surviving_index=[&](NodeId slot,std::size_t index)->std::optional<std::size_t> {
            auto adjusted=current_index(slot,index,steps);
            if (removed && slot==removed->node) {
                if (adjusted==removed->index) return {};
                if (adjusted>removed->index) --adjusted;
            }
            return adjusted;
        };
        const auto remap_site=[&](AnnotationSite& site,NodeId slot) {
            if (!indexed_member_site(site.kind)) return true;
            const auto index=surviving_index(slot,site.index);
            if (!index) return false;
            site.index=*index;return true;
        };
        using SourceMap=std::map<NodeId,NodeId>;
        std::map<DeclarationMetadata::Ref,SourceMap> groups;
        for (const auto& e:mapping) {
            visit_record();
            const auto& source=state_.slots[e.first].source;
            if (source && source.metadata()) groups[source.metadata()].emplace(source.node(),e.second);
        }
        if (groups.empty() && state_.applications.empty() && state_.builtin_occurrences.empty() && state_.defaults.empty() && state_.text.empty() && state_.enums.empty() &&
            state_.alias_defaults.empty() && state_.alias_ranges.empty() && state_.member_ranges.empty() && state_.usage.empty() &&
            state_.collection_names.empty()) return {};
        AnnotationAttachmentBuilder custom(arena);
        MemberDefaultBuilder defaults(arena);
        NumericRangeBuilder ranges(arena);
        TypeUsageBuilder usage(arena);
        BuiltinSiteBuilder builtin(arena);
        CollectionDeclarationIdentity::Names collection_names;
        auto collection_name_bytes=limits_.name_bytes;
        const auto add_collection_name=[&](NodeId dest,const std::string& name) {
            if (collection_names.size()>=limits_.metadata_items || name.size()>collection_name_bytes)
                throw std::length_error("collection identity copy limit");
            debit_validation_steps(steps,name.size());
            if (work) {retain_record(sizeof(std::string));retain_bytes(name.size());}
            collection_name_bytes-=name.size();
            if (!collection_names.emplace(dest,name).second)
                throw std::invalid_argument("duplicate collection identity copy");
        };
        bool c=false,d=false,r=false,u=false,b=false;
        for (const auto& group:groups) {
            const auto& p=group.first->parts();const auto& ids=group.second;
            const auto selected=[&](NodeId old)->std::optional<NodeId> {
                visit_record();const auto it=ids.find(old);
                return it==ids.end()?std::nullopt:std::optional<NodeId>{it->second};
            };
            if (p.collections) {
                p.collections->visit_records([&](NodeId old,const std::string& name) {
                    const auto dest=selected(old);
                    if (!dest) return;
                    const auto slot=state_.imports.at({group.first->arena(),group.first,old});
                    if (state_.collection_names.count(slot)) return;
                    add_collection_name(*dest,name);
                });
            }
            if (p.custom) {
                c=true;
                std::map<std::shared_ptr<const AnnotationDeclaration>,std::shared_ptr<const AnnotationDeclaration>> declarations;
                p.custom->visit_applications([&](AnnotationSite site,const AppliedAnnotation& a) {
                    const auto dest=selected(site.node);if (!dest) return;
                    if (!remap_site(site,state_.imports.at({group.first->arena(),group.first,site.node}))) return;
                    retain_application(a);
                    auto it=declarations.find(a.declaration);
                    if (it==declarations.end()) {
                        std::vector<AnnotationParameter> params;
                        for (const auto& param:a.declaration->parameters()) {
                            debit_validation_steps(steps,1);retain_parameter(param);
                            const auto& decl_arena=a.declaration->arena();
                            const Key param_key{decl_arena,decl_arena==group.first->arena()?group.first:DeclarationMetadata::Ref{},param.type};
                            AnnotationParameter next{param.name,mapping.at(state_.imports.at(param_key)),{},param.member_id};
                            if (param.default_value) next.default_value.emplace(clone_annotation_value(*param.default_value));
                            params.push_back(std::move(next));
                        }
                        NodeId schema_slot;
                        if (const auto node=a.declaration->annotation_node()) {
                            const auto& decl_arena=a.declaration->arena();
                            const Key decl_key{decl_arena,decl_arena==group.first->arena()?group.first:DeclarationMetadata::Ref{},*node};
                            schema_slot=state_.imports.at(decl_key);
                        } else schema_slot=state_.legacy_schemas.at({group.first,a.declaration});
                        auto decl=make_declaration(mapping.at(schema_slot));
                        check_annotation_remap(*a.declaration,*decl,params,steps);
                        it=declarations.emplace(a.declaration,std::move(decl)).first;
                    }
                    std::vector<AnnotationArgument> args;
                    for (std::size_t i=0;i<a.values.size();++i) {
                        debit_validation_steps(steps,1);args.push_back({i,clone_annotation_value(a.values[i])});
                    }
                    site.node=*dest;check_lexical_remap(a,*it->second,steps);
                    sidecar([&]{custom.add_remapped(site,it->second,args,a.lexical,a.order,a.decoded_origin,shared);});
                });
            }
            if (p.defaults) {
                d=true;
                p.defaults->visit_unknown_aliases([&](NodeId id){if (auto dest=selected(id)) {
                    if (!state_.alias_defaults.count(state_.imports.at({group.first->arena(),group.first,id})))
                        {retain_record(sizeof(NodeId));sidecar([&]{defaults.mark_unknown_alias_impl(*dest,shared);});}
                }});
                p.defaults->visit_unknown_members([&](MemberDefaultSite site){if (auto dest=selected(site.owner)) {
                    const auto slot=state_.imports.at({group.first->arena(),group.first,site.owner});
                    const auto index=surviving_index(slot,site.index);if (!index) return;
                    if (!state_.defaults.count({slot,*index}) && !member_default_target(*arena,{*dest,*index}).optional)
                        {retain_record(sizeof(MemberDefaultSite));sidecar([&]{defaults.mark_unknown_member_impl({*dest,*index},shared);});}
                }});
                p.defaults->visit_alias_explicit([&](NodeId id,const AnnotationValue& value){if (auto dest=selected(id)) {
                    if (!state_.alias_defaults.count(state_.imports.at({group.first->arena(),group.first,id}))) {retain_value(value);sidecar([&]{defaults.add_alias_impl(*dest,value,shared);});}
                }});
                p.defaults->visit_explicit([&](MemberDefaultSite site,const AnnotationValue& value){if (auto dest=selected(site.owner)) {
                    const auto slot=state_.imports.at({group.first->arena(),group.first,site.owner});
                    const auto index=surviving_index(slot,site.index);if (!index) return;
                    site.index=*index;
                    if (state_.defaults.count({slot,site.index})) return;
                    site.owner=*dest;retain_value(value);sidecar([&]{defaults.add_impl(site,value,shared);});
                }});
            }
            if (p.ranges) {
                r=true;
                p.ranges->visit_aliases([&](NodeId id,const NumericRange& value){if (auto dest=selected(id)) {
                    if (!state_.alias_ranges.count(state_.imports.at({group.first->arena(),group.first,id}))) {retain_range(value);sidecar([&]{ranges.add_alias_impl(*dest,value,shared);});}
                }});
                p.ranges->visit_members([&](MemberDefaultSite site,const NumericRange& value){if (auto dest=selected(site.owner)) {
                    const auto slot=state_.imports.at({group.first->arena(),group.first,site.owner});
                    const auto index=surviving_index(slot,site.index);if (!index) return;
                    site.index=*index;
                    if (state_.member_ranges.count({slot,site.index})) return;
                    site.owner=*dest;retain_range(value);sidecar([&]{ranges.add_member_impl(site,value,shared);});
                }});
                p.ranges->visit_collections([&](AnnotationSite site,const NumericRange& value){if (auto dest=selected(site.node)) {
                    debit_validation_steps(steps,1);site.node=*dest;retain_range(value);sidecar([&]{ranges.add_collection_impl(site,value,shared);});
                }});
            }
            if (p.usage) {
                u=true;p.usage->visit_entries([&](NodeId id,const TypeUsageMetadata& value){if (auto dest=selected(id)) {
                    if (!state_.usage.count(state_.imports.at({group.first->arena(),group.first,id}))) {retain_usage(value);usage.add(*dest,value);}
                }});
            }
            if (p.builtin) {
                b=true;
                p.builtin->visit_text([&](AnnotationSite site,const BuiltinTextDetails& value){if (auto dest=selected(site.node)) {
                    const auto old=state_.imports.at({group.first->arena(),group.first,site.node});
                    if (!remap_site(site,old)) return;
                    if (state_.text.count({old,site.kind,site.index})) return;
                    site.node=*dest;retain_text(value);builtin.add_text(site,value);
                }});
                p.builtin->visit_occurrences([&](AnnotationSite site,const BuiltinOccurrenceRef& occurrence){if (auto dest=selected(site.node)) {
                    const auto old=state_.imports.at({group.first->arena(),group.first,site.node});
                    if (!remap_site(site,old)) return;
                    if (old==root && site.kind==AnnotationSiteKind::Type && site.index==0 && occurrence.get()==removed_annotation) return;
                    site.node=*dest;retain_occurrence(occurrence);builtin.add_occurrence(site,occurrence);
                }});
                p.builtin->visit_enums([&](NodeId id,AnnotationSetting<bool> value){if (auto dest=selected(id)) {
                    if (!state_.enums.count(state_.imports.at({group.first->arena(),group.first,id}))) {retain_record(sizeof(AnnotationSetting<bool>));builtin.add_enum_setting(*dest,value);}
                }});
            }
        }
        // Same declaration adapter may refer to distinct metadata snapshots.
        // Dedup only when the actual imported schema slot also agrees.
        using DeclarationKey=std::pair<std::shared_ptr<const AnnotationDeclaration>,NodeId>;
        std::map<DeclarationKey,std::shared_ptr<const AnnotationDeclaration>> new_declarations;
        for (const auto& pending:state_.applications) {
            visit_record();
            const auto dest=mapping.find(pending.site.node); if (dest==mapping.end()) continue;
            const auto& a=*pending.application;
            retain_application(a);
            const DeclarationKey declaration_key{a.declaration,pending.annotation_type};
            auto it=new_declarations.find(declaration_key);
            if (it==new_declarations.end()) {
                std::vector<AnnotationParameter> params;
                for (std::size_t i=0;i<pending.parameters.size();++i) {
                    debit_validation_steps(steps,1); const auto& p=a.declaration->parameters()[i];retain_parameter(p);
                    AnnotationParameter next{p.name,mapping.at(pending.parameters[i]),{},p.member_id};
                    if (p.default_value) next.default_value.emplace(clone_annotation_value(*p.default_value));
                    params.push_back(std::move(next));
                }
                auto decl=make_declaration(mapping.at(pending.annotation_type));
                check_annotation_remap(*a.declaration,*decl,params,steps);
                it=new_declarations.emplace(declaration_key,std::move(decl)).first;
            }
            std::vector<AnnotationArgument> args;
            for (std::size_t i=0;i<a.values.size();++i) {debit_validation_steps(steps,1);args.push_back({i,clone_annotation_value(a.values[i])});}
            auto site=pending.site;site.node=dest->second;check_lexical_remap(a,*it->second,steps);
            sidecar([&]{custom.add_remapped(site,it->second,args,a.lexical,a.order,a.decoded_origin,shared);});c=true;
        }
        for (const auto& entry:state_.defaults) {
            visit_record();const auto dest=mapping.find(entry.first.owner);if (dest==mapping.end()) continue;
            retain_value(*entry.second);sidecar([&]{defaults.add_impl({dest->second,entry.first.index},*entry.second,shared);});d=true;
        }
        for (const auto& entry:state_.text) {
            visit_record();const auto dest=mapping.find(entry.first.node);
            if (dest==mapping.end() || empty_text(*entry.second)) continue;
            auto site=entry.first;site.node=dest->second;retain_text(*entry.second);builtin.add_text(site,*entry.second);b=true;
        }
        for (const auto& entry:state_.builtin_occurrences) {
            visit_record();const auto dest=mapping.find(entry.first.node);if (dest==mapping.end()) continue;
            auto site=entry.first;site.node=dest->second;retain_occurrence(entry.second);builtin.add_occurrence(site,entry.second);b=true;
        }
        for (const auto& entry:state_.enums) {
            visit_record();const auto dest=mapping.find(entry.first);
            if (dest==mapping.end() || !entry.second.present()) continue;
            retain_record(sizeof(AnnotationSetting<bool>));builtin.add_enum_setting(dest->second,entry.second);b=true;
        }
        for (const auto& entry:state_.alias_defaults) {
            visit_record();const auto dest=mapping.find(entry.first);
            if (dest!=mapping.end() && entry.second) {retain_value(*entry.second);sidecar([&]{defaults.add_alias_impl(dest->second,*entry.second,shared);});d=true;}
        }
        for (const auto& entry:state_.alias_ranges) {
            visit_record();const auto dest=mapping.find(entry.first);
            if (dest!=mapping.end() && entry.second) {retain_range(*entry.second);sidecar([&]{ranges.add_alias_impl(dest->second,*entry.second,shared);});r=true;}
        }
        for (const auto& entry:state_.member_ranges) {
            visit_record();const auto dest=mapping.find(entry.first.owner);
            if (dest!=mapping.end() && entry.second) {retain_range(*entry.second);sidecar([&]{ranges.add_member_impl({dest->second,entry.first.index},*entry.second,shared);});r=true;}
        }
        for (const auto& entry:state_.usage) {
            visit_record();const auto dest=mapping.find(entry.first);
            if (dest!=mapping.end() && entry.second) {retain_usage(*entry.second);usage.add(dest->second,*entry.second);u=true;}
        }
        for (const auto& entry:state_.collection_names) {
            visit_record();
            const auto dest=mapping.find(entry.first);
            if (dest!=mapping.end() && entry.second) add_collection_name(dest->second,*entry.second);
        }
        if (groups.empty() && !c && !d && !b && !r && !u && collection_names.empty()) return {};
        if (work) work->records(1,sizeof(DeclarationMetadata));
        DeclarationMetadataParts parts{
            c?custom.freeze():nullptr,d?defaults.freeze():nullptr,r?sidecar([&]{return ranges.freeze_shared(shared);}):nullptr,
            u?usage.freeze():nullptr,b?builtin.freeze():nullptr,
            collection_names.empty()?nullptr:std::make_shared<const CollectionDeclarationIdentity>(
                arena,std::move(collection_names),limits_.metadata_items,limits_.name_bytes,
                CollectionDeclarationIdentity::RetainedFormsTag{})};
        if (cumulative)
            return std::make_shared<const DeclarationMetadata>(arena,std::move(parts),steps,
                DeclarationMetadata::CumulativeBudgetTag{});
        return std::make_shared<const DeclarationMetadata>(arena,std::move(parts),steps);
    }
    const ArenaLimits limits_;
    const std::shared_ptr<const int> owner_=std::make_shared<const int>(0);
    State state_;
};
// Approved BLD_CORE entry points; use the same draft engine and quotas.
inline Status publish_draft(TypeGraphDraft& draft,const std::vector<TypeGraphDraft::Id>& roots,
        OperationBudget& budget,std::vector<TypeRef>& out) noexcept {
    return draft.publish(roots,budget,out);
}
inline Status set_collection_identity(TypeGraphDraft& draft,const TypeGraphDraft::Id& id,
        const std::optional<std::string>& name,CollectionIdentityRequirement requirement,
        OperationBudget& budget) noexcept {
    return draft.set_collection_identity(id,name,requirement,budget);
}
} // namespace dds::xtypes::detail
