// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "CompleteAggregateValidation.hpp"
#include "TypeObjectDto.hpp"
#include "TypeRef.hpp"
#include "TypeIdentityEvidence.hpp"
#include <limits>

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

namespace dds::xtypes::type_object_preview {
// 내부 디코딩 계약이며 OMG 수신 형식 또는 해시 검증을 보증하지 않는다.
enum class SccReferenceForm { DecodedPreview, HashInput, Resolved };
struct ImportPolicy {
    SccReferenceForm scc_references=SccReferenceForm::DecodedPreview;
    bool require_canonical_string_bounds=false;
    bool require_known_scc_order=false;
    bool accept_named_collections=false;
};

} // namespace dds::xtypes::type_object_preview

namespace dds::xtypes::detail {
// Verified native publication from an immutable, root-scoped evidence owner.
Status import_complete(const VerifiedTypeEvidence&,const TypeIdentifier&,OperationBudget&,TypeRef&) noexcept;

class CompleteObjectImport final {
    using Identifier=type_object_preview::TypeIdentifier;
    using Hash=type_object_preview::CompleteHash;
    using HashKey=decltype(Hash::bytes);
    using Object=type_object_preview::CompleteTypeObject;
    using Collection=Identifier::PlainCollection;

public:
    static TypeRef import(const Object& root,const type_object_preview::CompleteDependencies& dependencies,
                          ArenaLimits limits,const type_object_preview::CompleteComponents& components={},
                          type_object_preview::ImportPolicy policy={}) {
        CompleteObjectImport session(dependencies,components,limits,policy);
        return session.finish(session.define_object(root,0,nullptr));
    }

    static TypeRef import_component(const type_object_preview::CompleteComponentMemberId& root,
            const type_object_preview::CompleteComponents& components,
            const type_object_preview::CompleteDependencies& dependencies,ArenaLimits limits,
            type_object_preview::ImportPolicy policy={}) {
        CompleteObjectImport session(dependencies,components,limits,policy);
        return session.finish(session.component(root,0,nullptr));
    }

private:
    using BorrowedDependencies=std::map<HashKey,const Object*>;
    struct ImportBudgetFailure {};
    class MissingSourceWitness final : public std::invalid_argument {
    public:using std::invalid_argument::invalid_argument;
    };
    friend Status import_complete(const VerifiedTypeEvidence&,const TypeIdentifier&,OperationBudget&,TypeRef&) noexcept;
    CompleteObjectImport(const type_object_preview::CompleteDependencies& dependencies,
            const type_object_preview::CompleteComponents& components,ArenaLimits limits,
            type_object_preview::ImportPolicy policy)
        :CompleteObjectImport(&dependencies,nullptr,components,limits,policy,nullptr) {}
    CompleteObjectImport(const type_object_preview::CompleteDependencies* dependencies,
            const BorrowedDependencies* borrowed,
            const type_object_preview::CompleteComponents& components,ArenaLimits limits,
            type_object_preview::ImportPolicy policy,OperationBudget* budget)
        :dependencies_(dependencies),borrowed_(borrowed),components_(components),policy_(policy),arena_(limits),
         member_id_range_(limits.member_id_range),steps_(limits.validation_steps),
         sidecar_entries_((std::min)(limits.metadata_items,MemberDefaultLimits{}.entries)),
         collection_name_limit_(limits.name_bytes),remaining_collection_name_bytes_(limits.name_bytes),
         storage_budget_(budget) {}
    const Object* dependency(const HashKey& key) {
        if(dependencies_){
            const auto found=dependencies_->find(key);
            return found==dependencies_->end()?nullptr:&found->second;
        }
        debit(binary_lookup_steps(borrowed_->size()));
        const auto found=borrowed_->find(key);
        return found==borrowed_->end()?nullptr:found->second;
    }

    TypeRef finish(NodeId root) {
        // 수신 DTO lowering에서 사용한 validation allowance를 새로 시작하지 않는다.
        // 같은 candidate arena가 의미 검사를 통과한 뒤에만 sidecar를 발행한다.
        auto arena=arena_.freeze_with_budget(steps_);
        if (!component_nodes_.empty()) validate_components(*arena);
        DeclarationMetadataParts parts{};
        publish_unknown_defaults(arena,parts);
        if (!collection_names_.empty())
            parts.collections=std::make_shared<const CollectionDeclarationIdentity>(
                arena,std::move(collection_names_),sidecar_entries_,collection_name_limit_,
                CollectionDeclarationIdentity::RetainedFormsTag{});
        if (!parts.defaults && !parts.collections && pending_.empty() && builtin_types_.empty() && builtin_members_.empty())
            return TypeRef(std::move(arena),root);
        AttachmentLimits attachment_limits;
        attachment_limits.applications=sidecar_entries_;
        AnnotationAttachmentBuilder attachments(arena,attachment_limits);
        std::map<NodeId,std::shared_ptr<const AnnotationDeclaration>> declarations;
        for (const auto& item:pending_) {
            auto found=declarations.find(item.declaration);
            if (found==declarations.end()) {
                auto declaration=std::make_shared<const AnnotationDeclaration>(arena,item.declaration);
                found=declarations.emplace(item.declaration,std::move(declaration)).first;
            }
            // IDL lexical spelling, omitted arguments and source chronology are not recoverable.
            attachments.add_decoded(item.site,found->second,item.arguments,item.hash,item.parameters_present);
        }
        if (!pending_.empty()) parts.custom=attachments.freeze();
        publish_builtin(arena,parts);
        auto metadata=std::make_shared<const DeclarationMetadata>(arena,std::move(parts),steps_);
        return TypeRef(std::move(arena),root,std::move(metadata));
    }

    void validate_components(const TypeArena& arena) {
        const auto& graph=arena.graph();
        debit(graph.size());
        for (std::size_t i=0;i<graph.size();++i)
            debit(graph.dependencies(static_cast<NodeId>(i)).size());
        const auto components=graph.components();
        std::vector<std::size_t> component_sizes(components.count,0);
        for (const auto label:components.label) ++component_sizes[label];
        // Count all internal incoming edges, including aliases and nested collections.
        // A direct aggregate member is a provable containing site only if unique.
        debit(graph.size());
        std::vector<std::size_t> incoming(graph.size(),0);
        for (std::size_t i=0;i<graph.size();++i) {
            const auto& edges=graph.dependencies(static_cast<NodeId>(i));
            debit(edges.size());
            for (const auto& edge:edges)
                if (components.label[i]==components.label[edge.target]) ++incoming[edge.target];
        }
        for (const auto& entry:component_nodes_) {
            const auto& nodes=entry.second;
            const auto label=components.label[nodes.front()];
            if (component_sizes[label]!=nodes.size() ||
                !std::all_of(nodes.begin(),nodes.end(),[&](NodeId id){return components.label[id]==label;}))
                throw std::invalid_argument("Annex B SCC does not match the imported graph");
            validate_component_order(arena,nodes,components_.at(entry.first),incoming,components.label,label);
        }
    }

    void validate_component_order(const TypeArena& arena,const std::vector<NodeId>& nodes,
            const std::vector<Object>& objects,const std::vector<std::size_t>& incoming,
            const std::vector<NodeId>& labels,NodeId component_label) {
        // 1.3 section 7.3.4.9.2 step 4(b): ContainingFQN.member.
        // Only infer labels for unambiguous direct aggregate members. The 1.3
        // rule for anonymous typedef/nested collection sites is incomplete
        // (DDSXTY14-35); never fabricate a label or claim full canonical proof.
        std::map<NodeId,std::string> inferred;
        const auto infer=[&](const std::string& owner,const auto& members) {
            debit(members.size());
            for (const auto& member:members) {
                const auto id=member.type;
                if (labels[id]!=component_label || incoming[id]!=1) continue;
                const auto& spec=arena.at(id);
                if (!std::holds_alternative<SequenceSpec>(spec) && !std::holds_alternative<MapSpec>(spec) &&
                    !std::holds_alternative<ArraySpec>(spec)) continue;
                debit(owner.size()+member.name.size()+1);
                inferred.emplace(id,owner+"."+member.name);
            }
        };
        debit(nodes.size());
        for (const auto id:nodes) {
            const auto& spec=arena.at(id);
            if (const auto* structure=std::get_if<StructSpec>(&spec)) infer(structure->name,structure->members);
            else if (const auto* variant=std::get_if<UnionSpec>(&spec)) infer(variant->name,variant->branches);
        }
        debit(nodes.size());
        std::string_view previous;
        for (std::size_t i=0;i<nodes.size();++i) {
            auto name=declared_name(objects[i]);
            if (name.empty()) {
                const auto found=inferred.find(nodes[i]);
                if (found!=inferred.end()) name=found->second;
            }
            if (name.empty()) {
                if (policy_.require_known_scc_order)
                    throw std::invalid_argument("unproven Annex B SCC sorting label");
                continue;
            }
            debit(name.size());
            if (!previous.empty() && name<=previous)
                throw std::invalid_argument("unordered or duplicate Annex B SCC sorting labels");
            previous=name;
        }
    }

    static void validate_name(std::string_view name,bool member) {
        if (name.size()>max_name_bytes) throw std::invalid_argument("Annex B name length");
        for (;;) {
            const auto separator=name.find("::");
            const auto part=name.substr(0,separator);
            const auto first=part.empty()?'\0':ascii_lower(part.front());
            if (part.empty() || first<'a' || first>'z')
                throw std::invalid_argument("invalid Annex B name component");
            for (const auto ch:part) {
                const auto lower=ascii_lower(ch);
                if ((lower<'a' || lower>'z') && (ch<'0' || ch>'9') && ch!='_')
                    throw std::invalid_argument("invalid Annex B name character");
            }
            if (separator==std::string_view::npos) return;
            if (member) throw std::invalid_argument("qualified Annex B member name");
            name.remove_prefix(separator+2);
        }
    }

    static TryConstruct try_construct(std::uint16_t flags) {
        switch (flags & 3u) {
        case 1:return TryConstruct::Discard;
        case 2:return TryConstruct::UseDefault;
        case 3:return TryConstruct::Trim;
        default:throw std::invalid_argument("invalid Annex B TryConstruct bits");
        }
    }

    static CollectionFlags collection_flags(std::uint16_t flags) {
        if (flags & ~0x7u) throw std::invalid_argument("invalid Annex B collection flags");
        return {try_construct(flags),bool(flags & 0x4u)};
    }

    void debit(std::size_t amount) {
        debit_validation_steps(steps_,amount,"Complete TypeObject work limit");
    }
    void charge_storage(std::size_t items,std::size_t bytes) {
        if(storage_budget_ && storage_budget_->charge(0,items,bytes)!=Status::Ok)
            throw ImportBudgetFailure{};
    }

    NodeId define(TypeSpec spec) {
        if(storage_budget_){
            const auto maximum=(std::numeric_limits<std::size_t>::max)();
            auto items=maximum,bytes=maximum;
            TypeArenaBuilder::charge_descriptor(spec,items,bytes);
            charge_storage(1,sizeof(TypeSpec));
            charge_storage(maximum-items,maximum-bytes);
        }
        const auto id=arena_.reserve_node();
        arena_.define_node(id,std::move(spec));
        return id;
    }

    struct PendingApplication {
        AnnotationSite site;
        NodeId declaration;
        std::vector<AnnotationArgument> arguments;
        HashKey hash;
        bool parameters_present;
    };

    void debit_annotation_value(const AnnotationValue& value) {
        if (const auto* text=std::get_if<std::string>(&value)) {
            if (text->size()>128) throw std::invalid_argument("annotation string bound");
            debit(text->size());
        } else if (const auto* text16=std::get_if<std::u16string>(&value)) {
            if (text16->size()>128) throw std::invalid_argument("annotation wide string bound");
            debit(text16->size()*2);
        } else debit(16);
    }

    void collect_custom(AnnotationSite site,const type_object_preview::AppliedAnnotationSeq& applications,
                        std::size_t depth,const HashKey* enclosing) {
        if (applications.size()>sidecar_entries_-pending_.size())
            throw std::length_error("Complete TypeObject annotation entry limit");
        debit(applications.size());
        std::optional<HashKey> previous;
        for (const auto& app:applications) {
            if (previous && app.annotation_typeid.bytes<*previous)
                throw std::invalid_argument("unordered Annex B applied annotations");
            previous=app.annotation_typeid.bytes;
            const auto node=identifier(Identifier{app.annotation_typeid},depth+1,enclosing);
            const auto* declaration=std::get_if<AnnotationSpec>(&arena_.defined_at(node));
            if (!declaration) throw std::invalid_argument("applied annotation is not an annotation declaration");
            std::map<NameHash,std::size_t> hashes;
            debit(declaration->parameters.size());
            for (std::size_t i=0;i<declaration->parameters.size();++i) {
                const auto& parameter=declaration->parameters[i];
                debit(parameter.name.size());
                if (!hashes.emplace(name_hash_bytes(parameter.name),i).second)
                    throw std::invalid_argument("ambiguous annotation parameter NameHash");
                if (parameter.default_value) debit_annotation_value(*parameter.default_value);
            }
            debit(14);
            PendingApplication pending{site,node,{},app.annotation_typeid.bytes,bool(app.param_seq)};
            if (app.param_seq) {
                if (app.param_seq->size()>hashes.size())
                    throw std::invalid_argument("applied annotation parameter count");
                debit(app.param_seq->size());
                pending.arguments.reserve(app.param_seq->size());
                std::optional<NameHash> prior_hash;
                for (const auto& parameter:*app.param_seq) {
                    if (prior_hash && parameter.paramname_hash<=*prior_hash)
                        throw std::invalid_argument("unordered or duplicate annotation parameter NameHash");
                    prior_hash=parameter.paramname_hash;
                    const auto match=hashes.find(parameter.paramname_hash);
                    if (match==hashes.end()) throw std::invalid_argument("unknown annotation parameter NameHash");
                    const auto& declared=declaration->parameters[match->second];
                    const auto resolved=resolve_alias_node(declared.type,[&](NodeId id) -> const TypeSpec& {
                        return arena_.defined_at(id);
                    },steps_);
                    const auto& type=arena_.defined_at(resolved);
                    if (binding_kind(type)!=parameter.value_kind)
                        throw std::invalid_argument("applied annotation value discriminator mismatch");
                    debit_annotation_value(parameter.value);
                    AnnotationConstant::validate(type,parameter.value,steps_);
                    pending.arguments.push_back({match->second,clone_annotation_value(parameter.value)});
                }
            }
            // Resolving an annotation dependency can itself collect applications.
            if (pending_.size()>=sidecar_entries_)
                throw std::length_error("Complete TypeObject annotation entry limit");
            pending_.push_back(std::move(pending));
        }
    }

    using BuiltinType=type_object_preview::AppliedBuiltinTypeAnnotations;
    using BuiltinMember=type_object_preview::AppliedBuiltinMemberAnnotations;
    void collect_builtin(AnnotationSite site,const std::optional<BuiltinType>& value) {
        if (!value) return;
        debit(1);
        if (!value->verbatim) return;
        const auto& v=*value->verbatim;
        if (v.placement.size()>32 || v.language.size()>32)
            throw std::invalid_argument("Annex B verbatim bound");
        debit(v.placement.size());debit(v.language.size());debit(v.text.size());
        builtin_types_.emplace_back(site,&*value);
    }
    void collect_builtin(AnnotationSite site,const std::optional<BuiltinMember>& value) {
        if (!value) return;
        debit(1);
        if (value->hash_id) debit(value->hash_id->size());
        if (value->unit) debit(value->unit->size());
        for (const auto* bound:{&value->min,&value->max})
            if (*bound) debit_annotation_value((*bound)->value);
        if (value->unit || value->min || value->max || value->hash_id) builtin_members_.emplace_back(site,&*value);
    }
    static VerbatimPlacement verbatim_placement(std::string_view value) {
        constexpr std::string_view names[]={"BEGIN_FILE","BEFORE_DECLARATION","BEGIN_DECLARATION",
            "END_DECLARATION","AFTER_DECLARATION","END_FILE"};
        for (std::size_t i=0;i<6;++i) if (value==names[i]) return static_cast<VerbatimPlacement>(i);
        throw std::invalid_argument("unknown Annex B verbatim placement");
    }
    // Annex B AppliedBuiltinMemberAnnotations has no @default value. Keep
    // uncertainty at the declaring site, including all dependency nodes.
    void publish_unknown_defaults(const TypeArena::Ref& arena,DeclarationMetadataParts& parts) {
        MemberDefaultBuilder defaults(arena,{sidecar_entries_,0,steps_});
        bool any=false;
        for (std::size_t i=0;i<arena->size();++i) {
            debit(1);
            const auto id=static_cast<NodeId>(i);
            const auto& spec=arena->at(id);
            if (std::holds_alternative<AliasSpec>(spec)) {
                debit(1);defaults.mark_unknown_alias(id);any=true;
            } else if (const auto* st=std::get_if<StructSpec>(&spec)) {
                for (std::size_t j=0;j<st->members.size();++j) {
                    debit(1);
                    if (!st->members[j].optional) {defaults.mark_unknown_member({id,j});any=true;}
                }
            } else if (const auto* u=std::get_if<UnionSpec>(&spec)) {
                for (std::size_t j=0;j<u->branches.size();++j) {
                    debit(1);defaults.mark_unknown_member({id,j});any=true;
                }
            }
        }
        if (any) parts.defaults=defaults.freeze();
    }

    void publish_builtin(const TypeArena::Ref& arena,DeclarationMetadataParts& parts) {
        if (builtin_types_.empty() && builtin_members_.empty()) return;
        BuiltinSiteLimits text_limits;
        text_limits.sites=sidecar_entries_;
        BuiltinSiteBuilder text(arena,text_limits);
        NumericRangeBuilder ranges(arena,sidecar_entries_,steps_);
        bool has_ranges=false;
        // Merge alias body unit with type-level verbatim at the existing source site.
        std::map<AnnotationSite,BuiltinTextBuilder> combined;
        for (const auto& entry:builtin_types_) {
            const auto& v=*entry.second->verbatim;
            combined[entry.first].add_verbatim(v.text,v.language,verbatim_placement(v.placement));
        }
        for (const auto& entry:builtin_members_) {
            const auto site=entry.first;
            const auto& value=*entry.second;
            if (value.unit) combined[site].set_unit(*value.unit);
            if (value.hash_id) combined[site].set_decoded_hash_id(*value.hash_id);
            if (!value.min && !value.max) continue;
            const bool alias=site.kind==AnnotationSiteKind::Type;
            const bool collection=site.kind==AnnotationSiteKind::CollectionElement || site.kind==AnnotationSiteKind::MapKey;
            if (!alias && !collection && site.kind!=AnnotationSiteKind::StructMember && site.kind!=AnnotationSiteKind::UnionBranch)
                throw std::invalid_argument("unprojected Annex B range site");
            const auto target=alias?site.node:collection?collection_range_target(*arena,site):
                member_default_target(*arena,{site.node,site.index}).type;
            const auto resolved=resolve_alias_node(target,[&](NodeId id)->const TypeSpec& {return arena->at(id);},steps_);
            const auto kind=binding_kind(arena->at(resolved));
            NumericRange range;
            const auto convert=[&](const auto& bound)->std::optional<AnnotationValue> {
                if (!bound) return {};
                if (bound->value_kind!=kind) throw std::invalid_argument("Annex B range discriminator mismatch");
                return clone_annotation_value(bound->value);
            };
            range.min=convert(value.min);range.max=convert(value.max);
            if (alias) ranges.add_alias(site.node,range);
            else if (collection) ranges.add_collection(site,range);
            else ranges.add_member({site.node,site.index},range);
            has_ranges=true;
        }
        for (const auto& entry:combined) text.add_text(entry.first,entry.second.freeze());
        if (!combined.empty()) parts.builtin=text.freeze();
        if (has_ranges) parts.ranges=ranges.freeze(steps_);
        // No source occurrences: spelling, @range versus @min/@max and order are unknown.
    }

    void require_named_collection(const type_object_preview::CompleteTypeDetail& def,const HashKey* enclosing) {
        if (!policy_.accept_named_collections || enclosing || def.ann_builtin)
            throw std::invalid_argument("unsupported Complete named collection");
        validate_detail(def);
    }

    void remember_collection_name(NodeId node,const std::string& name) {
        if (collection_names_.size()>=sidecar_entries_ || name.size()>remaining_collection_name_bytes_)
            throw std::length_error("Complete collection declaration identity limit");
        debit(name.size());
        remaining_collection_name_bytes_-=name.size();
        if (!collection_names_.emplace(node,name).second)
            throw std::invalid_argument("duplicate Complete collection declaration identity");
    }

    void collect_annotations(NodeId node,const Object& input,std::size_t depth,const HashKey* enclosing) {
        std::visit([&](const auto& value) {
            using T=std::decay_t<decltype(value)>;
            if constexpr (!std::is_same_v<T,type_object_preview::CompleteSequenceType> &&
                          !std::is_same_v<T,type_object_preview::CompleteMapType> &&
                          !std::is_same_v<T,type_object_preview::CompleteAnnotationType>)
                collect_builtin({node,AnnotationSiteKind::Type},value.detail.ann_builtin);
        },input);
        if (const auto* structure=std::get_if<type_object_preview::CompleteStructType>(&input)) {
            collect_custom({node,AnnotationSiteKind::Type},structure->ann_custom,depth,enclosing);
            debit(structure->members.size());
            for (std::size_t i=0;i<structure->members.size();++i) {
                collect_custom({node,AnnotationSiteKind::StructMember,i},structure->members[i].ann_custom,depth,enclosing);
                collect_builtin({node,AnnotationSiteKind::StructMember,i},structure->members[i].ann_builtin);
            }
        } else if (const auto* variant=std::get_if<type_object_preview::CompleteUnionType>(&input)) {
            collect_custom({node,AnnotationSiteKind::Type},variant->ann_custom,depth,enclosing);
            collect_custom({node,AnnotationSiteKind::Discriminator},variant->discriminator_ann_custom,depth,enclosing);
            collect_builtin({node,AnnotationSiteKind::Discriminator},variant->discriminator_ann_builtin);
            debit(variant->members.size());
            for (std::size_t i=0;i<variant->members.size();++i) {
                collect_custom({node,AnnotationSiteKind::UnionBranch,i},variant->members[i].ann_custom,depth,enclosing);
                collect_builtin({node,AnnotationSiteKind::UnionBranch,i},variant->members[i].ann_builtin);
            }
        } else if (const auto* alias=std::get_if<type_object_preview::CompleteAliasType>(&input)) {
            collect_custom({node,AnnotationSiteKind::Type},alias->ann_custom,depth,enclosing);
            collect_custom({node,AnnotationSiteKind::AliasBase},alias->related_ann_custom,depth,enclosing);
            collect_builtin({node,AnnotationSiteKind::Type},alias->related_ann_builtin);
        } else if (const auto* sequence=std::get_if<type_object_preview::CompleteSequenceType>(&input)) {
            // A received Complete collection is declaration evidence even without a name.
            // Keep the empty record distinct from an inferred plain identifier.
            remember_collection_name(node,sequence->detail ? sequence->detail->type_name : std::string{});
            collect_custom({node,AnnotationSiteKind::CollectionElement},sequence->element_ann_custom,depth,enclosing);
            collect_builtin({node,AnnotationSiteKind::CollectionElement},sequence->element_ann_builtin);
        } else if (const auto* map=std::get_if<type_object_preview::CompleteMapType>(&input)) {
            remember_collection_name(node,map->detail ? map->detail->type_name : std::string{});
            collect_custom({node,AnnotationSiteKind::MapKey},map->key_ann_custom,depth,enclosing);
            collect_builtin({node,AnnotationSiteKind::MapKey},map->key_ann_builtin);
            collect_custom({node,AnnotationSiteKind::CollectionElement},map->element_ann_custom,depth,enclosing);
            collect_builtin({node,AnnotationSiteKind::CollectionElement},map->element_ann_builtin);
        } else if (const auto* array=std::get_if<type_object_preview::CompleteArrayType>(&input)) {
            remember_collection_name(node,array->detail.type_name);
            collect_custom({node,AnnotationSiteKind::Type},array->ann_custom,depth,enclosing);
            collect_custom({node,AnnotationSiteKind::CollectionElement},array->element_ann_custom,depth,enclosing);
            collect_builtin({node,AnnotationSiteKind::CollectionElement},array->element_ann_builtin);
        } else if (const auto* enumeration=std::get_if<type_object_preview::CompleteEnumeratedType>(&input)) {
            collect_custom({node,AnnotationSiteKind::Type},enumeration->ann_custom,depth,enclosing);
            const auto& order=enumeration->projection->declaration_order; // validated by object()
            debit(order.size());
            for (std::size_t i=0;i<order.size();++i) {
                collect_custom({node,AnnotationSiteKind::EnumLiteral,i},enumeration->literals[order[i]].ann_custom,depth,enclosing);
                collect_builtin({node,AnnotationSiteKind::EnumLiteral,i},enumeration->literals[order[i]].ann_builtin);
            }
        } else if (const auto* mask=std::get_if<type_object_preview::CompleteBitmaskType>(&input)) {
            collect_custom({node,AnnotationSiteKind::Type},mask->ann_custom,depth,enclosing);
            const auto& order=mask->projection->declaration_order;
            debit(order.size());
            for (std::size_t i=0;i<order.size();++i) {
                collect_custom({node,AnnotationSiteKind::BitFlag,i},mask->bits[order[i]].ann_custom,depth,enclosing);
                collect_builtin({node,AnnotationSiteKind::BitFlag,i},mask->bits[order[i]].ann_builtin);
            }
        } else if (const auto* bitset=std::get_if<type_object_preview::CompleteBitsetType>(&input)) {
            collect_custom({node,AnnotationSiteKind::Type},bitset->ann_custom,depth,enclosing);
            debit(bitset->fields.size());
            for (std::size_t i=0;i<bitset->fields.size();++i) {
                collect_custom({node,AnnotationSiteKind::Bitfield,i},bitset->fields[i].ann_custom,depth,enclosing);
                collect_builtin({node,AnnotationSiteKind::Bitfield,i},bitset->fields[i].ann_builtin);
            }
        }
    }

    NodeId define_object(const Object& input,std::size_t depth,const HashKey* enclosing) {
        const auto id=define(object(input,depth,enclosing));
        collect_annotations(id,input,depth,enclosing);
        return id;
    }

    NodeId scalar(Kind kind,std::uint32_t bound=0) {
        const auto key=std::make_pair(kind,bound);
        const auto cached=scalars_.find(key);
        if (cached!=scalars_.end()) return cached->second;
        const auto id=kind==Kind::String8 || kind==Kind::String16
            ? define(StringSpec{kind,bound}) : define(PrimitiveSpec{kind});
        scalars_.emplace(key,id);
        return id;
    }

    NodeId string(const type_object_preview::StringIdentifier& id) {
        switch (id.discriminator) {
        case 0x70:case 0x72:
            if (id.bound>255) throw std::invalid_argument("invalid short string bound");
            break;
        case 0x71:case 0x73:
            // Table 29: 정규 문자열 생성 시 unbounded 및 255 이하에는 SMALL.
            if (policy_.require_canonical_string_bounds && id.bound<=255)
                throw std::invalid_argument("noncanonical Annex B string bound discriminator");
            break;
        default:throw std::invalid_argument("invalid string identifier discriminator");
        }
        return scalar(id.discriminator<=0x71?Kind::String8:Kind::String16,id.bound);
    }

    static bool uses_complete_hash(const Identifier& id) {
        if (std::holds_alternative<Hash>(id.value) ||
            std::holds_alternative<type_object_preview::CompleteComponentMemberId>(id.value)) return true;
        const auto* collection=std::get_if<Collection>(&id.value);
        return collection && collection->equivalence_kind==0xf2;
    }

    NodeId collection(const Collection& input,std::size_t depth,const HashKey* enclosing) {
        const bool sequence=input.discriminator==0x80 || input.discriminator==0x81;
        const bool array=input.discriminator==0x90 || input.discriminator==0x91;
        const bool map=input.discriminator==0xa0 || input.discriminator==0xa1;
        if ((!sequence && !array && !map) || input.children.size()!=(map?2u:1u) ||
            (!array && input.bounds.size()!=1) || (!map && input.key_flags))
            throw std::invalid_argument("invalid plain collection identifier");
        if (array && (input.bounds.empty() || input.bounds.size()>32))
            throw std::invalid_argument("invalid plain array dimensions");
        debit(input.bounds.size());
        const bool small=(input.discriminator & 1u)==0;
        for (const auto bound:input.bounds) {
            if ((small && bound>255) || (array && !bound))
                throw std::invalid_argument("invalid plain collection bound");
        }
        const bool complete=uses_complete_hash(input.children.front()) ||
            (map && uses_complete_hash(input.children[1]));
        if (input.equivalence_kind!=(complete?0xf2:0xf3))
            throw std::invalid_argument("inconsistent plain collection equivalence kind");
        const auto element_flags=collection_flags(input.element_flags);
        const auto element=identifier(input.children.front(),depth+1,enclosing);
        if (sequence) return define(SequenceSpec{element,input.bounds.front(),element_flags});
        if (array) return define(ArraySpec{element,input.bounds,element_flags});
        const auto key_flags=collection_flags(input.key_flags);
        const auto key=identifier(input.children[1],depth+1,enclosing);
        return define(MapSpec{key,element,input.bounds.front(),key_flags,element_flags});
    }

    NodeId identifier(const Identifier& input,std::size_t depth,const HashKey* enclosing) {
        if (depth>64) throw std::length_error("Complete TypeObject reference nesting");
        std::optional<DepthGuard> guard;
        if(storage_budget_){
            guard.emplace(*storage_budget_);
            if(guard->status()!=Status::Ok)throw ImportBudgetFailure{};
        }
        debit(1);
        if (const auto* kind=std::get_if<Kind>(&input.value)) {
            // 1.3 PDF Table 29 includes Int8/UInt8; standalone IDL omission: DDSXTY14-52.
            if (!is_primitive(*kind))
                throw std::invalid_argument("invalid Annex B primitive identifier");
            return scalar(*kind);
        }
        if (const auto* value=std::get_if<type_object_preview::StringIdentifier>(&input.value))
            return string(*value);
        if (const auto* value=std::get_if<Collection>(&input.value))
            return collection(*value,depth,enclosing);
        if (const auto* value=std::get_if<type_object_preview::CompleteComponentMemberId>(&input.value))
            return component(*value,depth,enclosing);
        const auto* hash=std::get_if<Hash>(&input.value);
        if (!hash) throw std::invalid_argument("Minimal identifier in Complete import");
        const auto& key=hash->bytes;
        const auto cached=resolved_.find(key);
        if (cached!=resolved_.end()) return cached->second;
        const auto* resolved_dependency=dependency(key);
        if (!resolved_dependency) throw std::invalid_argument("missing Complete TypeObject dependency");
        charge_storage(1,sizeof(HashKey));
        if (!active_.insert(key).second) throw std::invalid_argument("recursive direct TypeObject hash");
        const auto id=define_object(*resolved_dependency,depth,nullptr);
        charge_storage(1,sizeof(HashKey)+sizeof(NodeId));
        active_.erase(key);
        resolved_.emplace(key,id);
        return id;
    }

    static std::string_view declared_name(const Object& object) {
        return std::visit([](const auto& value) -> std::string_view {
            using T=std::decay_t<decltype(value)>;
            if constexpr (std::is_same_v<T,type_object_preview::CompleteSequenceType> ||
                          std::is_same_v<T,type_object_preview::CompleteMapType>)
                return value.detail?std::string_view(value.detail->type_name):std::string_view{};
            else
                return value.detail.type_name;
        },object);
    }

    NodeId component(const type_object_preview::CompleteComponentMemberId& input,
                     std::size_t depth,const HashKey* enclosing) {
        if (input.length<2 || input.index<1 || input.index>input.length)
            throw std::invalid_argument("invalid Annex B SCC member index or length");
        const auto& raw=input.component.bytes;
        const bool relative=raw==HashKey{};
        if (relative && !enclosing)
            throw std::invalid_argument("unscoped zero Annex B SCC hash");
        using Form=type_object_preview::SccReferenceForm;
        if (relative && policy_.scc_references==Form::Resolved)
            throw std::invalid_argument("relative SCC hash in resolved input");
        if (!relative && enclosing && raw==*enclosing && policy_.scc_references==Form::HashInput)
            throw std::invalid_argument("resolved SCC hash in hash input");
        const auto& key=relative?*enclosing:raw;
        const auto length=static_cast<std::size_t>(input.length);
        const auto offset=static_cast<std::size_t>(input.index-1);
        const auto found=component_nodes_.find(key);
        if (found!=component_nodes_.end()) {
            if (found->second.size()!=length)
                throw std::invalid_argument("inconsistent Annex B SCC length");
            return found->second[offset];
        }
        const auto declared=components_.find(key);
        if (declared==components_.end() || declared->second.size()!=length)
            throw std::invalid_argument("missing or inconsistent Annex B SCC closure");
        debit(length);
        std::vector<NodeId> nodes;
        // 예약을 먼저 완료하여 순환 참조가 바로 같은 노드를 가리키게 한다.
        for (std::size_t i=0;i<length;++i) nodes.push_back(arena_.reserve_node());
        const auto& slots=component_nodes_.emplace(key,std::move(nodes)).first->second;
        std::string_view previous;
        for (std::size_t i=0;i<length;++i) {
            const auto& entry=declared->second[i];
            const auto name=declared_name(entry);
            if (!name.empty()) {
                if (!previous.empty() && name<=previous)
                    throw std::invalid_argument("unordered or duplicate Annex B SCC type names");
                previous=name;
            }
            arena_.define_node(slots[i],object(entry,depth,&key));
            collect_annotations(slots[i],entry,depth,&key);
        }
        return slots[offset];
    }

    TypeSpec object(const Object& input,std::size_t depth,const HashKey* enclosing) {
        debit(1);
        if (const auto* alias=std::get_if<type_object_preview::CompleteAliasType>(&input)) {
            validate_detail(alias->detail);
            if (alias->flags || alias->related_flags || alias->has_body_annotations)
                throw std::invalid_argument("unsupported Annex B alias flags or annotations");
            return AliasSpec{alias->detail.type_name,identifier(alias->related_type,depth+1,enclosing)};
        }
        if (const auto* structure=std::get_if<type_object_preview::CompleteStructType>(&input))
            return import_structure(*structure,depth,enclosing);
        if (const auto* sequence=std::get_if<type_object_preview::CompleteSequenceType>(&input)) {
            if (sequence->flags || !sequence->ann_custom.empty() || sequence->has_element_annotations)
                throw std::invalid_argument("unsupported Complete sequence flags or annotations");
            if (sequence->detail) {
                require_named_collection(*sequence->detail,enclosing);
                if (!sequence->element_ann_custom.empty() || sequence->element_ann_builtin)
                    throw std::invalid_argument("unsupported Complete named sequence annotations");
            }
            return SequenceSpec{identifier(sequence->element,depth+1,enclosing),
                                sequence->bound,collection_flags(sequence->element_flags)};
        }
        if (const auto* map=std::get_if<type_object_preview::CompleteMapType>(&input)) {
            if (map->flags || !map->ann_custom.empty() || map->has_key_annotations || map->has_element_annotations)
                throw std::invalid_argument("unsupported Complete map flags or annotations");
            if (map->detail) {
                require_named_collection(*map->detail,enclosing);
                if (!map->key_ann_custom.empty() || !map->element_ann_custom.empty() ||
                        map->key_ann_builtin || map->element_ann_builtin)
                    throw std::invalid_argument("unsupported Complete named map annotations");
            }
            const auto key_flags=collection_flags(map->key_flags);
            const auto element_flags=collection_flags(map->element_flags);
            const auto key=identifier(map->key,depth+1,enclosing);
            const auto element=identifier(map->element,depth+1,enclosing);
            return MapSpec{key,element,map->bound,key_flags,element_flags};
        }
        if (const auto* array=std::get_if<type_object_preview::CompleteArrayType>(&input)) {
            if (array->flags || array->detail.has_annotations || array->has_element_annotations)
                throw std::invalid_argument("unsupported Complete array flags or annotations");
            if (!array->detail.type_name.empty()) {
                require_named_collection(array->detail,enclosing);
                if (!array->ann_custom.empty() || !array->element_ann_custom.empty() || array->element_ann_builtin)
                    throw std::invalid_argument("unsupported Complete named array annotations");
            }
            if (array->dimensions.empty() || array->dimensions.size()>32)
                throw std::invalid_argument("invalid Complete array dimensions");
            debit(array->dimensions.size());
            for (const auto bound:array->dimensions)
                if (!bound) throw std::invalid_argument("invalid Complete array bound");
            const auto flags=collection_flags(array->element_flags);
            const auto element=identifier(array->element,depth+1,enclosing);
            return ArraySpec{element,array->dimensions,flags};
        }
        if (const auto* enumeration=std::get_if<type_object_preview::CompleteEnumeratedType>(&input))
            return import_enumeration(*enumeration);
        if (const auto* mask=std::get_if<type_object_preview::CompleteBitmaskType>(&input))
            return import_bitmask(*mask);
        if (const auto* bitset=std::get_if<type_object_preview::CompleteBitsetType>(&input))
            return import_bitset(*bitset);
        if (const auto* annotation=std::get_if<type_object_preview::CompleteAnnotationType>(&input))
            return import_annotation(*annotation,depth,enclosing);
        return import_union(std::get<type_object_preview::CompleteUnionType>(input),depth,enclosing);
    }

    // 원본 선언 순서가 wire 정렬 순서의 정확한 순열인지 검증한다.
    void validate_order(const std::vector<std::size_t>& order,std::size_t count) {
        if (order.size()!=count) throw std::invalid_argument("incomplete declaration order witness");
        debit(count);
        std::vector<bool> seen(count,false);
        for (const auto index:order) {
            if (index>=count || seen[index]) throw std::invalid_argument("invalid declaration order witness");
            seen[index]=true;
        }
    }

    EnumSpec import_enumeration(const type_object_preview::CompleteEnumeratedType& input) {
        validate_detail(input.detail);
        if (!input.projection)throw MissingSourceWitness("unsupported Complete enum flags or unknown provenance");
        if (input.flags || !valid_ext(input.projection->extensibility))
            throw std::invalid_argument("unsupported Complete enum flags or unknown provenance");
        debit(input.literals.size());
        validate_order(input.projection->declaration_order,input.literals.size());
        std::optional<std::int32_t> previous;
        for (const auto& literal:input.literals) {
            validate_name(literal.name,true);
            if ((literal.flags & ~0x40u) || literal.has_annotations ||
                (previous && literal.value<=*previous))
                throw std::invalid_argument("invalid Complete enumerated literal");
            previous=literal.value;
        }
        EnumSpec result{input.detail.type_name,input.bit_bound,input.projection->extensibility,{}};
        result.literals.reserve(input.literals.size());
        for (const auto index:input.projection->declaration_order) {
            const auto& literal=input.literals[index];
            result.literals.push_back({literal.name,literal.value,bool(literal.flags & 0x40u)});
        }
        return result;
    }

    BitmaskSpec import_bitmask(const type_object_preview::CompleteBitmaskType& input) {
        validate_detail(input.detail);
        if (!input.projection)throw MissingSourceWitness("unsupported Complete bitmask flags or unknown provenance");
        if (input.flags || !valid_ext(input.projection->extensibility))
            throw std::invalid_argument("unsupported Complete bitmask flags or unknown provenance");
        debit(input.bits.size());
        validate_order(input.projection->declaration_order,input.bits.size());
        std::optional<std::uint16_t> previous;
        for (const auto& bit:input.bits) {
            validate_name(bit.name,true);
            if (bit.flags || bit.has_annotations || (previous && bit.position<=*previous))
                throw std::invalid_argument("invalid Complete bitflag");
            previous=bit.position;
        }
        BitmaskSpec result{input.detail.type_name,input.bit_bound,input.projection->extensibility,{}};
        result.flags.reserve(input.bits.size());
        for (const auto index:input.projection->declaration_order) {
            const auto& bit=input.bits[index];
            result.flags.push_back({bit.name,bit.position});
        }
        return result;
    }

    BitsetSpec import_bitset(const type_object_preview::CompleteBitsetType& input) {
        validate_detail(input.detail);
        if (!input.unbased_extent)throw MissingSourceWitness("unsupported Complete bitset flags or unknown provenance");
        if (input.flags)
            throw std::invalid_argument("unsupported Complete bitset flags or unknown provenance");
        debit(input.fields.size());
        BitsetSpec result{input.detail.type_name,*input.unbased_extent,{}};
        result.fields.reserve(input.fields.size());
        std::optional<std::uint16_t> previous;
        for (const auto& field:input.fields) {
            validate_name(field.name,true);
            if (field.flags || field.has_annotations || (previous && field.position<=*previous) ||
                !valid_wire_bitfield(field.holder_type,field.bitcount))
                throw std::invalid_argument("unsupported Complete bitfield");
            previous=field.position;
            result.fields.push_back({field.name,field.position,field.bitcount,field.holder_type});
        }
        return result;
    }

    TypeSpec import_annotation(const type_object_preview::CompleteAnnotationType& input,
                               std::size_t depth,const HashKey* enclosing) {
        validate_detail(input.detail);
        if (!input.declaration_order)throw MissingSourceWitness("unsupported Complete annotation flags or unknown provenance");
        if (input.flags || input.detail.ann_builtin)
            throw std::invalid_argument("unsupported Complete annotation flags or unknown provenance");
        debit(input.parameters.size());
        validate_order(*input.declaration_order,input.parameters.size());
        TypeSpec result=AnnotationSpec{input.detail.type_name,{}};
        auto& parameters=std::get<AnnotationSpec>(result).parameters;
        parameters.reserve(input.parameters.size());
        for (const auto index:*input.declaration_order) {
            const auto& parameter=input.parameters[index];
            validate_name(parameter.name,true);
            if (!parameter.explicit_default)throw MissingSourceWitness("unsupported annotation parameter flags or unknown default provenance");
            if (parameter.flags)
                throw std::invalid_argument("unsupported annotation parameter flags or unknown default provenance");
            const auto id=identifier(parameter.type,depth+1,enclosing);
            const auto resolved=resolve_alias_node(id,[&](NodeId node) -> const TypeSpec& {
                const auto* value=arena_.try_defined_at(node);
                if (!value) throw std::invalid_argument("unresolved annotation parameter type");
                return *value;
            },steps_);
            const auto& type=arena_.defined_at(resolved);
            const auto kind=[&] {
                if (const auto* primitive=std::get_if<PrimitiveSpec>(&type)) return primitive->kind;
                if (const auto* string=std::get_if<StringSpec>(&type)) return string->kind;
                if (std::holds_alternative<EnumSpec>(type)) return Kind::Enum;
                throw std::invalid_argument("unsupported Complete annotation parameter type");
            }();
            if (kind!=parameter.value_kind) throw std::invalid_argument("annotation value discriminator mismatch");
            if (const auto* value=std::get_if<std::string>(&parameter.default_value)) {
                if (value->size()>128) throw std::invalid_argument("annotation string bound");
                debit(value->size());
            } else if (const auto* wide=std::get_if<std::u16string>(&parameter.default_value)) {
                if (wide->size()>128) throw std::invalid_argument("annotation wide string bound");
                // UTF-16 검증 작업량은 기존대로 code unit 수로 차감한다.
                debit(wide->size());
            }
            AnnotationConstant::validate(type,parameter.default_value,steps_);
            if (!*parameter.explicit_default) {
                const auto implicit=AnnotationConstant::implicit_default(type,steps_);
                const auto* f=std::get_if<float>(&parameter.default_value);
                const auto* d=std::get_if<double>(&parameter.default_value);
                if (parameter.default_value!=implicit || (f && std::signbit(*f)) || (d && std::signbit(*d)))
                    throw std::invalid_argument("annotation implicit default witness mismatch");
            }
            parameters.emplace_back(parameter.name,id);
        }
        // 의존 타입을 모두 해소한 뒤 기존 arena 장부로 이름과 item을 포함한
        // 후보를 점검한다. 명시 기본값은 복제 전에 누적 논리 바이트를
        // 차감한다. UTF-16 code unit당 2바이트 및 overflow 검사는 공용
        // charge_value를 재사용한다. 암시 기본값 증거는 보관하지 않는다.
        auto retained_bytes=arena_.remaining_descriptor_bytes_after(result);
        for (const auto index:*input.declaration_order) {
            const auto& parameter=input.parameters[index];
            if (*parameter.explicit_default)
                AnnotationConstant::charge_value(parameter.default_value,retained_bytes);
        }
        for (std::size_t i=0;i<parameters.size();++i) {
            const auto& parameter=input.parameters[(*input.declaration_order)[i]];
            if (*parameter.explicit_default)
                parameters[i].default_value.emplace(clone_annotation_value(parameter.default_value));
        }
        return result;
    }

    StructSpec import_structure(const type_object_preview::CompleteStructType& structure,
                                std::size_t depth,const HashKey* enclosing) {
        validate_detail(structure.detail);
        // DTO 로컬 검사를 wire evidence와 공유한다. 상속 관계와 타입
        // 참조는 변환 뒤 TypeArena의 기존 검증에서 확인한다.
        CompleteAggregateValidation::validate(structure,member_id_range_,steps_);
        const auto ext=aggregate_ext(structure.flags);
        std::optional<NodeId> base;
        const auto* base_kind=std::get_if<Kind>(&structure.base.value);
        if (!base_kind || *base_kind!=Kind::None) base=identifier(structure.base,depth+1,enclosing);
        StructSpec spec{structure.detail.type_name,ext,base,{},
            bool(structure.flags & 0x8u),(structure.flags & 0x10u)?AutoId::Hash:AutoId::Sequential};
        spec.members.reserve(structure.members.size());
        for (const auto& member:structure.members) {
            validate_name(member.name,true);
            const auto action=try_construct(member.flags);
            spec.members.push_back({member.id,member.name,identifier(member.type,depth+1,enclosing),
                bool(member.flags & 0x20u),bool(member.flags & 0x8u),bool(member.flags & 0x10u),
                bool(member.flags & 0x4u),action});
        }
        return spec;
    }

    UnionSpec import_union(const type_object_preview::CompleteUnionType& input,
                           std::size_t depth,const HashKey* enclosing) {
        validate_detail(input.detail);
        // 원본 라벨의 유일성과 default 형태는 공용 검사에서 확인한다.
        // alias/enum이 해소된 실제 discriminator 도메인 검사는 아래가 담당한다.
        CompleteAggregateValidation::validate(input,member_id_range_,steps_);
        const auto ext=aggregate_ext(input.flags);
        const auto action=try_construct(input.discriminator_flags);
        const auto discriminator=identifier(input.discriminator,depth+1,enclosing);
        const auto resolved=resolve_alias_node(discriminator,[&](NodeId id) -> const TypeSpec& {
            const auto* spec=arena_.try_defined_at(id);
            if (!spec) throw std::invalid_argument("unresolved Annex B discriminator type");
            return *spec;
        },steps_);
        const auto& discriminator_type=arena_.defined_at(resolved);
        const auto* primitive=std::get_if<PrimitiveSpec>(&discriminator_type);
        const auto domain=[&] {
            if (primitive) return DiscriminatorDomain::primitive(primitive->kind);
            if (const auto* enumeration=std::get_if<EnumSpec>(&discriminator_type)) {
                debit(enumeration->literals.size());
                return DiscriminatorDomain::enumeration(enumeration->literals,enumeration->literals.size());
            }
            throw std::invalid_argument("unsupported Annex B discriminator type");
        }();
        const bool signed_labels=!primitive || AnnotationConstant::signed_kind(primitive->kind);
        UnionSpec result{input.detail.type_name,ext,discriminator,{},
            bool(input.discriminator_flags & 0x20u),bool(input.flags & 0x8u),
            (input.flags & 0x10u)?AutoId::Hash:AutoId::Sequential,action};
        result.branches.reserve(input.members.size());
        for (const auto& member:input.members) {
            validate_name(member.name,true);
            UnionCaseLabels cases;
            cases.is_default=bool(member.flags & 0x40u);
            cases.labels.reserve(member.labels.size());
            for (const auto label:member.labels) {
                const auto normalized=domain.normalize(std::int64_t{label});
                if (signed_labels) cases.labels.emplace_back(std::int64_t{label});
                else cases.labels.emplace_back(normalized);
            }
            result.branches.push_back({member.id,member.name,identifier(member.type,depth+1,enclosing),std::move(cases),
                bool(member.flags & 0x4u),false,try_construct(member.flags)});
        }
        return result;
    }

    static void validate_detail(const type_object_preview::CompleteTypeDetail& value) {
        validate_name(value.type_name,false);
        if (value.has_annotations) throw std::invalid_argument("unsupported Annex B type annotations");
    }

    static AggregateExt aggregate_ext(std::uint16_t flags) {
        switch (flags & 7u) {
        case 1:return AggregateExt::Final;
        case 2:return AggregateExt::Appendable;
        case 4:return AggregateExt::Mutable;
        default:throw std::invalid_argument("invalid Annex B aggregate extensibility");
        }
    }

    const type_object_preview::CompleteDependencies* dependencies_;
    const BorrowedDependencies* borrowed_;
    const type_object_preview::CompleteComponents& components_;
    type_object_preview::ImportPolicy policy_;
    std::map<HashKey,std::vector<NodeId>> component_nodes_;
    TypeArenaBuilder arena_;
    const MemberIdRange member_id_range_;
    std::size_t steps_;
    std::size_t sidecar_entries_;
    const std::size_t collection_name_limit_;
    std::size_t remaining_collection_name_bytes_;
    CollectionDeclarationIdentity::Names collection_names_;
    std::map<std::pair<Kind,std::uint32_t>,NodeId> scalars_;
    std::map<HashKey,NodeId> resolved_;
    std::set<HashKey> active_;
    std::vector<PendingApplication> pending_;
    std::vector<std::pair<AnnotationSite,const BuiltinType*>> builtin_types_;
    std::vector<std::pair<AnnotationSite,const BuiltinMember*>> builtin_members_;
    OperationBudget* storage_budget_;
};
} // namespace dds::xtypes::detail
