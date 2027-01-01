// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/TypeGraphDraft.hpp>

namespace dds::xtypes::detail {

void TypeGraphDraft::MemberEdit::shift(bool forward) noexcept {
    const auto start=index+(forward?0u:1u);
    const auto site=[&](const AnnotationSite& key){
        return key.node==slot && key.kind==kind && key.index>=start;
    };
    const auto adjust=[&](AnnotationSite& key){
        if(site(key)){if(forward)++key.index;else --key.index;}
    };
    for(auto& item:state.applications)adjust(item.site);
    for(auto& item:state.builtin_occurrences)adjust(item.first);
    move_keys(state.text,site,forward);
    if(aggregate){
        const auto member=[&](const MemberDefaultSite& key){return key.owner==slot && key.index>=start;};
        move_keys(state.defaults,member,forward);
        move_keys(state.member_ranges,member,forward);
    }
    shifted=forward;
}

TypeGraphDraft::MemberEdit::~MemberEdit() noexcept {
    if(committed)return;
    if(added_default)state.defaults.erase(MemberDefaultSite{slot,index});
    if(shifted)shift(false);
    if(!had_history)state.insertions.erase(slot);
    else {
        auto& entries=state.insertions.at(slot);
        while(entries.size()>history)entries.pop_back();
    }
    while(state.applications.size()>applications)state.applications.pop_back();
    if(state.slots.size()>first){
        erase_appended_imports(state.imports,first);
        erase_appended_imports(state.legacy_schemas,first);
        while(state.slots.size()>first)state.slots.pop_back();
    }
    state.slots[slot]=std::move(prior);
    state.items=items;state.bytes=bytes;state.edges=edges;
}

struct TypeGraphDraft::PublicationFailure { Status status; };
    // Synchronize legacy semantic steps before each explicit COMMON charge.
    // Only this operation owns the budget. A successful debit is not refunded.
class TypeGraphDraft::PublicationWork {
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
            if (steps>steps_) throw PublicationFailure{
                budget_.remaining().steps<=steps_?Status::BudgetExceeded:Status::LimitExceeded};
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

namespace {
    // Sidecar builders still have independent validation caps. Do not
    // classify their exhaustion as exhaustion of the caller's shared counter.
    template<class Fn> decltype(auto) independent_sidecar(Fn&& fn) {
        try { return std::forward<Fn>(fn)(); }
        catch (const ValidationStepsExceeded& e) {throw std::length_error(e.what());}
    }
} // namespace

TypeGraphDraft::Id TypeGraphDraft::import_type(const TypeRef& source) {
        auto steps=limits_.validation_steps;
        return import_type_impl(source,steps);
    }

TypeGraphDraft::Id TypeGraphDraft::import_type_with_budget(const TypeRef& source,std::size_t& remaining) {
        auto local=limits_.validation_steps;
        return with_validation_step_limit(local,&remaining,[&](std::size_t& active){
            return import_type_impl(source,active);
        });
    }

TypeGraphDraft::Id TypeGraphDraft::import_type_with_budget(const TypeRef& source,std::size_t& remaining,OperationBudget& budget) {
        auto local=limits_.validation_steps;
        return with_validation_step_limit(local,&remaining,[&](std::size_t& active){
            return import_type_impl(source,active,&budget);
        });
    }

TypeGraphDraft::Id TypeGraphDraft::import_type_impl(const TypeRef& source,std::size_t& steps,OperationBudget* budget) {
        const auto first=key(source,source.node());
        const auto found=state_.imports.find(first);
        if (found!=state_.imports.end()) return Id(owner_,found->second);
        // import_into only appends slots and two cache maps. Existing slots
        // are never restaged: ensure() only schedules newly reserved nodes.
        const auto first_slot=size();
        const auto items=state_.items,bytes=state_.bytes,edges=state_.edges;
        try {
            return Id(owner_,import_into(state_,source,steps,{},budget));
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

NodeId TypeGraphDraft::import_into(State& candidate,const TypeRef& source,std::size_t& steps,
            const std::optional<AnnotationSite>& removed,OperationBudget* budget) const {
        const auto existing=candidate.imports.find(key(source,source.node()));
        if (existing!=candidate.imports.end()) return existing->second;
        std::map<NodeId,std::vector<const AppliedAnnotation*>> annotation_deps;
        const auto metadata=source.metadata();
        const auto source_arena=source.arena();
        if (metadata && metadata->parts().custom)
            metadata->parts().custom->visit_applications([&](AnnotationSite site,const AppliedAnnotation& a){
                debit_validation_steps(steps,1);
                if (removed && site.node==removed->node && site.kind==removed->kind && site.index==removed->index) return;
                if (budget && annotation_deps.find(site.node)==annotation_deps.end())
                    charge_import_storage(budget,1,sizeof(NodeId)+sizeof(std::vector<const AppliedAnnotation*>));
                charge_import_storage(budget,1,sizeof(const AppliedAnnotation*));
                annotation_deps[site.node].push_back(&a);
            });
        std::vector<TypeRef> work;
        const auto ensure=[&](TypeRef type) {
            debit_validation_steps(steps,1);
            const auto k=key(type,type.node());
            const auto it=candidate.imports.find(k);
            if (it!=candidate.imports.end()) return it->second;
            charge_import_storage(budget,1,sizeof(Slot));
            charge_import_storage(budget,1,sizeof(Key)+sizeof(NodeId));
            charge_import_storage(budget,1,sizeof(TypeRef));
            const auto id=reserve(candidate);
            candidate.imports.emplace(k,id);work.push_back(std::move(type));
            return id;
        };
        const auto root=ensure(source);
        for (std::size_t i=0;i<work.size();++i) {
            const auto current=work[i]; // owns its snapshot even if ensure reallocates work
            const auto old=current.node(), slot=candidate.imports.at(key(current,old));
            if (budget) {
                const auto maximum=(std::numeric_limits<std::size_t>::max)();
                auto items=maximum,bytes=maximum;
                TypeArenaBuilder::charge_descriptor(current.spec(),items,bytes);
                charge_import_storage(budget,1,sizeof(TypeSpec));
                charge_import_storage(budget,maximum-items,maximum-bytes);
            }
            auto spec=copy_spec(current.spec());
            if (removed && current.same_snapshot(source)) {
                const auto erase=[&](auto& members) {
                    members.erase(members.begin()+static_cast<typename std::decay_t<decltype(members)>::difference_type>(removed->index));
                };
                if (auto* st=std::get_if<StructSpec>(&spec)) erase(st->members);
                else erase(std::get<UnionSpec>(spec).branches);
            }
            refs(spec,[&](NodeId& dep){dep=ensure(current.related(dep));});
            std::vector<NodeId> extra;
            if (current.same_model(source)) {
                const auto it=annotation_deps.find(old);
                if (it!=annotation_deps.end()) for (const auto* app:it->second) {
                    const auto& declaration=app->declaration;
                    const auto& decl_arena=declaration->arena();
                    const auto decl_metadata=decl_arena==source_arena?metadata:DeclarationMetadata::Ref{};
                    const auto annotation_node=declaration->annotation_node();
                    // Canonical declarations only need dependency witnesses.
                    // The temporary parameter mapping is needed by legacy schema construction.
                    std::vector<NodeId> parameters;
                    if (!annotation_node) {
                        const auto n=declaration->parameters().size();
                        if (budget && n>(std::numeric_limits<std::size_t>::max)()/sizeof(NodeId))
                            throw std::length_error("import parameter storage size");
                        charge_import_storage(budget,n,budget?n*sizeof(NodeId):0);
                        parameters.reserve(n);
                    }
                    for (const auto& p:declaration->parameters()) {
                        const auto dep=ensure(TypeRef(decl_arena,p.type,decl_metadata));
                        if (!annotation_node) parameters.push_back(dep);
                        charge_import_storage(budget,1,sizeof(NodeId));
                        extra.push_back(dep);
                    }
                    charge_import_storage(budget,1,sizeof(NodeId));
                    if (annotation_node)
                        extra.push_back(ensure(TypeRef(decl_arena,*annotation_node,decl_metadata)));
                    else extra.push_back(canonical_legacy(candidate,metadata,declaration,parameters,steps,budget));
                }
            }
            stage(candidate,slot,std::move(spec),current,std::move(extra));
        }
        return root;
    }

TypeRef TypeGraphDraft::without_aggregate_member(const TypeRef& source,std::size_t index,ArenaLimits limits) {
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

TypeRef TypeGraphDraft::without_aggregate_annotation(const TypeRef& source,std::string_view name,ArenaLimits limits) {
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
                aggregate.ext=aggregate.base?std::get<A>(source.spec_at(*aggregate.base)).ext:AggregateExt::Appendable;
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

void TypeGraphDraft::build_many(const std::vector<Id>& roots,std::vector<TypeRef>& out) const {
        auto steps=limits_.validation_steps;
        build_many_impl(roots,out,steps,false);
    }

void TypeGraphDraft::build_many_with_budget(const std::vector<Id>& roots,std::vector<TypeRef>& out,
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

Status TypeGraphDraft::publish(const std::vector<Id>& roots,OperationBudget& budget,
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

void TypeGraphDraft::build_many_impl(const std::vector<Id>& roots,std::vector<TypeRef>& out,
                         std::size_t& steps,bool cumulative,PublicationWork* work) const {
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

TypeRef TypeGraphDraft::build_filtered(const Id& root,const std::optional<AnnotationSite>& removed,const BuiltinOccurrence* removed_annotation) const {
        auto steps=limits_.validation_steps;
        auto local_root=local_id(root);
        auto [arena,metadata]=build_snapshot(&local_root,1,steps,removed,removed_annotation);
        return TypeRef(std::move(arena),local_root,std::move(metadata));
    }

std::pair<TypeArena::Ref,DeclarationMetadata::Ref> TypeGraphDraft::build_snapshot(
            NodeId* roots,std::size_t root_count,std::size_t& steps,
            const std::optional<AnnotationSite>& removed,const BuiltinOccurrence* removed_annotation,
            bool cumulative,PublicationWork* work) const {
        const auto old_root=roots[0];
        std::map<NodeId,NodeId> mapping;
        std::vector<NodeId> order;
        TypeArenaBuilder arena(limits_);
        const auto ensure=[&](NodeId old) {
            if (work) work->charge(1,1,0);
            else debit_validation_steps(steps,1);
            const auto it=mapping.lower_bound(old);
            if (it!=mapping.end() && it->first==old) return it->second;
            (void)defined(state_,old);
            if (work) work->charge(1,1,sizeof(NodeId)*3);
            const auto id=arena.reserve_node();mapping.emplace_hint(it,old,id);order.push_back(old);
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

DeclarationMetadata::Ref TypeGraphDraft::copy_metadata(const TypeArena::Ref& arena,const std::map<NodeId,NodeId>& mapping,std::size_t& steps,
            const std::optional<AnnotationSite>& removed,NodeId root,const BuiltinOccurrence* removed_annotation,
            bool cumulative,PublicationWork* work) const {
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
        const auto retain_lexical=[&](const auto& lexical) {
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
            if (source) {
                auto metadata=source.metadata();
                if (metadata) groups[std::move(metadata)].emplace(source.node(),e.second);
            }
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

} // namespace dds::xtypes::detail
