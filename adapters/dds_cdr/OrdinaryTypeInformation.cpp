// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include "OrdinaryTypeInformation.hpp"
#include "MinimalXcdr2.hpp"
#include <dds/xtypes/detail/NativeTypeObjectProjection.hpp>
#include <dds/xtypes/detail/TypeArena.hpp>
#include <dds/xtypes/detail/TypeLookupStore.hpp>
#include <dds/xtypes/detail/TypeObjectImport.hpp>

#include <algorithm>
#include <limits>
#include <new>
#include <set>
#include <stdexcept>
#include <utility>
#include <variant>
#include <vector>

namespace dds::xtypes::type_object_preview {

// 이 TU의 native 투영만 직접 생성한 두 증거와 원본 카탈로그를 쌍으로 전달한다.
class NativeOrdinaryProjection final {
    using Status=detail::Status;
    using Node=detail::NodeId;
    using Site=detail::AnnotationSiteKind;
    const detail::TypeRef& root;
    detail::OperationBudget& budget;
    const std::size_t bytes,steps;
    std::map<Node,CompleteHash> done;
    std::set<Node> visiting;
    std::map<Node,std::int32_t> component_index;
    CompleteHash component_hash{};
    bool allow_external=false;
    // Allocated only for the explicit component path. No new ordinary
    // projection tables or per-sample traversal.
    struct Groups {
        std::map<Node,CompleteComponentMemberId> members;
        CompleteComponents complete;
        MinimalComponents minimal;
        std::map<EquivalenceHash,std::vector<std::uint8_t>> cb,mb;
        std::vector<Node> labels;
        std::vector<std::size_t> sizes;
    };
    Groups* groups=nullptr;
    CompleteDependencies complete;
    MinimalDependencies minimal;
    CompleteToMinimalIds ids;

    static void check(Status st){if(st!=Status::Ok)throw st;}
    void reserve(){check(budget.charge(steps,1,bytes));}
    void require_same_body(const std::vector<std::uint8_t>& prior,const std::vector<std::uint8_t>& candidate){
        if(prior.size()!=candidate.size())throw Status::Unsupported;
        check(budget.charge(prior.size(),0,0));
        if(prior!=candidate)throw Status::Unsupported;
    }
    void site(Node node,Site kind,std::size_t index=0){
        check(budget.charge(1,0,0));
        const detail::AnnotationSite at{node,kind,index};
        const auto metadata=root.metadata();
        if(!metadata)return;
        if(kind==Site::Type && std::holds_alternative<detail::StructSpec>(root.spec_at(node)))return;
        const auto& parts=metadata->parts();
        if(!root.custom_annotations(at).empty() ||
           (parts.builtin && parts.builtin->text_at(at)))throw Status::Unsupported;
        const auto& occurrences=root.builtin_occurrences(at);
        if(!occurrences.empty()){
            // CompleteUnionType::flags already carries the resolved nested bit.
            // Other built-ins still need their own verified projections.
            if(kind!=Site::Type || !std::holds_alternative<detail::UnionSpec>(root.spec_at(node)) ||
               occurrences.size()!=1 || (*occurrences.begin())->name!="nested")throw Status::Unsupported;
        }
        if(kind==Site::UnionBranch &&
           ((parts.defaults && parts.defaults->explicit_at({node,index})) ||
            (parts.ranges && parts.ranges->declared_member({node,index}))))throw Status::Unsupported;
        if((kind==Site::CollectionElement || kind==Site::MapKey) && parts.ranges &&
           parts.ranges->declared_collection(at))throw Status::Unsupported;
    }
    void name(const std::string& value){
        check(budget.charge(value.size(),1,value.size()));
        if(!detail::valid_complete_name(value))throw Status::Unsupported;
    }
    static std::uint16_t flags(detail::TryConstruct action,bool external=false){
        return static_cast<std::uint16_t>((action==detail::TryConstruct::Discard?1u:
            action==detail::TryConstruct::UseDefault?2u:3u)|(external?4u:0u));
    }
    static std::uint16_t flags(detail::CollectionFlags value){
        return flags(value.try_construct,value.external);
    }
    // Python's supported IDL grammar declares inline collections without
    // collection annotations. Retained object identities still take precedence.
    TypeIdentifier inline_collection(Node node,const detail::TypeSpec& spec){
        if(visiting.size()>=64 || !visiting.insert(node).second)throw Status::Unsupported;
        site(node,Site::CollectionElement);
        using Plain=TypeIdentifier::PlainCollection;
        Plain id{};
        id.equivalence_kind=0xf3;
        auto add=[&](Node n){
            auto entry=child(n);
            const auto* nested=std::get_if<Plain>(&entry.value);
            if(std::holds_alternative<CompleteHash>(entry.value) ||
               (nested && nested->equivalence_kind==0xf2))id.equivalence_kind=0xf2;
            id.children.push_back(std::move(entry));
        };
        if(const auto* seq=std::get_if<detail::SequenceSpec>(&spec)){
            id.discriminator=0x80;
            id.bounds={seq->bound};
            id.element_flags=flags(seq->element_flags);
            add(seq->element);
        }else if(const auto* arr=std::get_if<detail::ArraySpec>(&spec)){
            if(arr->dimensions.size()>32)throw Status::LimitExceeded;
            id.discriminator=0x90;
            id.bounds=arr->dimensions;
            id.element_flags=flags(arr->element_flags);
            add(arr->element);
        }else{
            site(node,Site::MapKey);
            const auto& map=std::get<detail::MapSpec>(spec);
            id.discriminator=0xa0;
            id.bounds={map.bound};
            id.element_flags=flags(map.element_flags);
            id.key_flags=flags(map.key_flags);
            add(map.element);
            add(map.key);
        }
        check(budget.charge(id.bounds.size(),1,id.bounds.size()*sizeof(std::uint32_t)+
                            id.children.size()*sizeof(TypeIdentifier)));
        for(auto bound:id.bounds)if(bound>255)id.discriminator|=1;
        visiting.erase(node);
        return {std::move(id)};
    }
    TypeIdentifier dependency_group(Node node){
        const auto known=groups->members.find(node);
        if(known!=groups->members.end())return {known->second};
        detail::DepthGuard depth(budget);
        check(depth.status());
        const auto ref=root.related(node);
        Groups nested;
        NativeOrdinaryProjection sub(ref,budget,bytes,steps);
        sub.groups=&nested;
        sub.allow_external=true;
        NativeClosedGroup result{};
        check(sub.closed(result,true));
        const auto merge_bodies=[&](auto& dst,auto& src){
            dst.merge(src);
            for(const auto& entry:src)require_same_body(dst.at(entry.first),entry.second);
        };
        merge_bodies(groups->cb,nested.cb);
        merge_bodies(groups->mb,nested.mb);
        groups->complete.merge(nested.complete);
        groups->minimal.merge(nested.minimal);
        groups->members.merge(nested.members);
        ids.components.merge(sub.ids.components);
        for(const auto& entry:sub.ids.components)
            if(ids.components.at(entry.first).bytes!=entry.second.bytes)throw Status::Unsupported;
        ids.objects.merge(sub.ids.objects);
        for(const auto& entry:sub.ids.objects)
            if(ids.objects.at(entry.first).bytes!=entry.second.bytes)throw Status::Unsupported;
        complete.merge(sub.complete);
        minimal.merge(sub.minimal);
        for(const auto& entry:sub.complete){
            reserve();reserve();
            require_same_body(complete_bytes(complete.at(entry.first)),complete_bytes(entry.second));
        }
        for(const auto& entry:sub.minimal){
            reserve();reserve();
            require_same_body(minimal_bytes(minimal.at(entry.first)),minimal_bytes(entry.second));
        }
        done.merge(sub.done);
        return {groups->members.at(node)};
    }
    std::vector<std::uint8_t> complete_bytes(const CompleteTypeObject& obj) const {
        if(groups && !groups->complete.empty())
            return CompleteXcdr2Wire::encode_object_with_components(obj,complete,groups->complete,bytes,steps);
        return CompleteXcdr2Wire::encode_wire_object(obj,bytes,steps);
    }
    std::vector<std::uint8_t> minimal_bytes(const MinimalTypeObject& obj) const {
        if(groups && !groups->minimal.empty())
            return MinimalXcdr2Wire::encode_object_with_components(obj,minimal,groups->minimal,bytes,steps);
        return MinimalXcdr2Wire::encode_object(obj,minimal,bytes,steps);
    }
    TypeIdentifier child(Node node){
        site(node,Site::Type);
        const auto& spec=root.spec_at(node);
        if(const auto* p=std::get_if<detail::PrimitiveSpec>(&spec))return {p->kind};
        if(const auto* s=std::get_if<detail::StringSpec>(&spec)){
            const auto tag=(s->kind==detail::Kind::String8?0x70u:0x72u)+(s->bound>255?1u:0u);
            return {StringIdentifier{static_cast<std::uint8_t>(tag),s->bound}};
        }
        if(!component_index.empty()){
            const auto member=component_index.find(node);
            if(member!=component_index.end())
                return {CompleteComponentMemberId{component_hash,static_cast<std::int32_t>(component_index.size()),member->second}};
            if(!allow_external)throw Status::Unsupported;
        }
        if(groups && groups->sizes[groups->labels[node]]>1)return dependency_group(node);
        if(generated_idl && detail::CollectionDeclarationIdentity::is_collection(spec)){
            const auto ref=root.related(node);
            if(!ref.collection_identity_record())return inline_collection(node,spec);
        }
        const auto known=done.find(node);
        if(known!=done.end())return {known->second};
        if(visiting.size()>=64 || visiting.count(node))throw Status::Unsupported;
        auto pair=project(node);
        reserve();
        const auto digest=[&](const auto& data){
            check(budget.charge(data.size(),0,0));
            return equivalence_hash_bytes({reinterpret_cast<const char*>(data.data()),data.size()});
        };
        const auto c=groups && !groups->complete.empty()?CompleteHash{digest(complete_bytes(pair.complete))}:
            CompleteXcdr2Wire::canonical_hash(pair.complete,bytes,steps);
        reserve();
        const auto m=groups && !groups->minimal.empty()?MinimalHash{digest(minimal_bytes(pair.minimal))}:
            MinimalXcdr2Wire::canonical_hash(pair.minimal,minimal,bytes,steps);
        // 별개 arena 노드도 같은 정규 본문을 가질 수 있다. 해시나 이름만으로 병합하지 않는다.
        const auto existing_complete=complete.find(c.bytes);
        if(existing_complete!=complete.end()){
            const auto mapping=ids.objects.find(c.bytes);
            if(mapping==ids.objects.end() || mapping->second.bytes!=m.bytes)throw Status::Unsupported;
            reserve();
            const auto prior=complete_bytes(existing_complete->second);
            reserve();
            const auto candidate=complete_bytes(pair.complete);
            require_same_body(prior,candidate);
        }
        const auto existing=minimal.find(m.bytes);
        if(existing!=minimal.end()){
            reserve();
            const auto prior=minimal_bytes(existing->second);
            reserve();
            const auto candidate=minimal_bytes(pair.minimal);
            require_same_body(prior,candidate);
        }else minimal.emplace(m.bytes,std::move(pair.minimal));
        if(existing_complete==complete.end()){
            complete.emplace(c.bytes,std::move(pair.complete));
            ids.objects.emplace(c.bytes,m);
        }
        done.emplace(node,c);
        return {c};
    }
    static const auto& enumeration_entries(const detail::EnumSpec& src){return src.literals;}
    static const auto& enumeration_entries(const detail::BitmaskSpec& src){return src.flags;}
    template<class Source,class Target>
    void enumerated(Node node,const Source& src,Target& dst){
        constexpr bool is_enum=std::is_same_v<Source,detail::EnumSpec>;
        name(src.name);
        dst.detail.type_name=src.name;
        dst.bit_bound=static_cast<std::uint16_t>(src.bound);
        const auto& entries=enumeration_entries(src);
        std::map<std::int32_t,std::size_t> sorted;
        for(std::size_t i=0;i<entries.size();++i){
            site(node,is_enum?Site::EnumLiteral:Site::BitFlag,i);
            name(entries[i].name);
            check(budget.charge(detail::binary_lookup_steps(entries.size()),1,sizeof(CompleteEnumeratedLiteral)));
            if constexpr(is_enum)sorted.emplace(entries[i].value,i);
            else sorted.emplace(static_cast<std::int32_t>(entries[i].position),i);
        }
        if(sorted.size()!=entries.size())throw Status::Unsupported;
        dst.projection=EnumeratedProjection{src.ext,{}};
        auto& order=dst.projection->declaration_order;
        order.resize(entries.size());
        std::size_t rank=0;
        for(const auto& item:sorted){
            order[item.second]=rank++;
            const auto& e=entries[item.second];
            if constexpr(is_enum)dst.literals.push_back({e.value,static_cast<std::uint16_t>(e.is_default?64:0),e.name});
            else dst.bits.push_back({static_cast<std::uint16_t>(e.position),0,e.name});
        }
    }
    CompleteTypeObject object(Node node){
        const auto& spec=root.spec_at(node);
        if(const auto* a=std::get_if<detail::AliasSpec>(&spec)){
            site(node,Site::AliasBase);
            if(const auto metadata=root.metadata()){
                const auto& parts=metadata->parts();
                if((parts.defaults && parts.defaults->explicit_alias(node)) ||
                   (parts.ranges && parts.ranges->declared_alias(node)))throw Status::Unsupported;
            }
            name(a->name);
            CompleteAliasType dto{};
            dto.detail.type_name=a->name;
            dto.related_type=child(a->base);
            return dto;
        }
        if(const auto* e=std::get_if<detail::EnumSpec>(&spec)){
            CompleteEnumeratedType dto{};enumerated(node,*e,dto);return dto;
        }
        if(const auto* m=std::get_if<detail::BitmaskSpec>(&spec)){
            CompleteBitmaskType dto{};enumerated(node,*m,dto);return dto;
        }
        if(const auto* b=std::get_if<detail::BitsetSpec>(&spec)){
            if(b->base)throw Status::Unsupported;
            name(b->name);
            CompleteBitsetType dto{};
            dto.detail.type_name=b->name;
            dto.unbased_extent=b->local_extent;
            for(std::size_t i=0;i<b->fields.size();++i){
                site(node,Site::Bitfield,i);
                const auto& field=b->fields[i];
                if(field.position>65535u || field.holder==detail::Kind::Boolean)throw Status::Unsupported;
                name(field.name);
                dto.fields.push_back({static_cast<std::uint16_t>(field.position),0,
                    static_cast<std::uint8_t>(field.width),field.holder,field.name});
            }
            std::sort(dto.fields.begin(),dto.fields.end(),[](const auto& l,const auto& r){return l.position<r.position;});
            return dto;
        }
        if(const auto* u=std::get_if<detail::UnionSpec>(&spec)){
            if(u->base)throw Status::Unsupported;
            name(u->name);
            CompleteUnionType dto{};
            dto.detail.type_name=u->name;
            dto.flags=static_cast<std::uint16_t>((u->ext==detail::AggregateExt::Final?1u:
                u->ext==detail::AggregateExt::Appendable?2u:4u)|(u->nested?8u:0u)|
                (u->autoid==detail::AutoId::Hash?16u:0u));
            site(node,Site::Discriminator);
            dto.discriminator=child(u->discriminator);
            dto.discriminator_flags=static_cast<std::uint16_t>(flags(u->discriminator_try_construct)|
                (u->discriminator_key?32u:0u));
            for(std::size_t i=0;i<u->branches.size();++i){
                site(node,Site::UnionBranch,i);
                const auto& branch=u->branches[i];
                name(branch.name);
                const auto count=branch.cases.labels.size();
                if(count>bytes/sizeof(std::int32_t))throw Status::LimitExceeded;
                check(budget.charge(count,count,count*sizeof(std::int32_t)));
                const auto bits=static_cast<std::uint16_t>(flags(branch.try_construct,branch.external)|
                    (branch.must_understand?16u:0u)|(branch.cases.is_default?64u:0u));
                dto.members.push_back({branch.id,bits,child(branch.type),
                    root.arena()->union_checked_v13_labels(node,i),branch.name});
            }
            return dto;
        }
        // Collections require a retained TypeObject decision. Missing metadata
        // cannot tell us whether to use a plain identifier or a hash.
        const auto ref=root.related(node);
        auto record=ref.collection_identity_record();
        if(!record){
            if(!component_index.count(node))throw Status::InsufficientInformation;
            record=std::string_view{};
        }
        check(budget.charge(record->size(),1,record->size()));
        CompleteTypeDetail detail_value{};
        detail_value.type_name=std::string(*record);
        site(node,Site::CollectionElement);
        if(const auto* s=std::get_if<detail::SequenceSpec>(&spec)){
            CompleteSequenceType dto{};
            if(!record->empty())dto.detail=detail_value;
            dto.bound=s->bound;dto.element_flags=flags(s->element_flags);dto.element=child(s->element);
            return dto;
        }
        if(const auto* a=std::get_if<detail::ArraySpec>(&spec)){
            CompleteArrayType dto{};
            dto.detail=detail_value;dto.dimensions=a->dimensions;
            dto.element_flags=flags(a->element_flags);dto.element=child(a->element);
            return dto;
        }
        if(const auto* m=std::get_if<detail::MapSpec>(&spec)){
            site(node,Site::MapKey);
            CompleteMapType dto{};
            if(!record->empty())dto.detail=detail_value;
            dto.bound=m->bound;dto.key_flags=flags(m->key_flags);dto.key=child(m->key);
            dto.element_flags=flags(m->element_flags);dto.element=child(m->element);
            return dto;
        }
        throw Status::Unsupported;
    }
    NativeLeafObjects project(Node node){
        detail::DepthGuard depth(budget);
        check(depth.status());
        site(node,Site::Type);
        visiting.insert(node);
        NativeLeafObjects pair;
        if(std::holds_alternative<detail::StructSpec>(root.spec_at(node))){
            check(native_projection::structure(root.related(node),budget,pair,ids,
                [&](Node target,TypeIdentifier& out) noexcept {
                    try{out=child(target);return Status::Ok;}
                    catch(Status failure){return failure;}
                    catch(const std::bad_alloc&){return Status::NoMemory;}
                    catch(const std::length_error&){return Status::LimitExceeded;}
                    catch(const std::invalid_argument&){return Status::Unsupported;}
                    catch(...){return Status::Error;}
                }));
        }else{
            reserve();
            pair.complete=object(node);
            reserve();
            pair.minimal=MinimalProjection::project(pair.complete,ids,steps);
        }
        visiting.erase(node);
        return pair;
    }
public:
    bool generated_idl=false;
    NativeOrdinaryProjection(const detail::TypeRef& source,detail::OperationBudget& account,
                             std::size_t limit,std::size_t work)
        :root(source),budget(account),bytes(limit),steps(work){}
    CompleteToMinimalIds take_mapping() noexcept {return std::move(ids);}
    Status component(NativeComponentPublication& out,bool allow_wrapper=false){
        allow_external=true;
        Groups dependencies;
        groups=&dependencies;
        NativeClosedGroup root_group{};
        std::optional<std::pair<CompleteHash,MinimalHash>> wrapper;
        auto st=closed(root_group,false,allow_wrapper?&wrapper:nullptr);
        if(st!=Status::Ok)return st;
        NativeComponentPublication next{root_group.complete,root_group.minimal,std::move(ids),{}};
        auto& records=next.snapshot.records;
        if(records.max_size()<2 || complete.size()>records.max_size()-2 ||
           minimal.size()>records.max_size()-2-complete.size())return Status::LimitExceeded;
        auto count=complete.size()+minimal.size()+2;
        for(auto n:{dependencies.cb.size(),dependencies.mb.size()}){
            if(n>records.max_size()-count)return Status::LimitExceeded;
            count+=n;
        }
        check(budget.charge(count,count,count*sizeof(detail::ObjectRecord)));
        records.reserve(count);
        if(wrapper){
            records.push_back({{wrapper->first},std::move(root_group.complete_body)});
            records.push_back({{wrapper->second},std::move(root_group.minimal_body)});
        }else{
            root_group.complete.index=root_group.minimal.index=0;
            records.push_back({{root_group.complete},std::move(root_group.complete_body)});
            records.push_back({{root_group.minimal},std::move(root_group.minimal_body)});
        }
        for(const auto& item:complete){
            reserve();
            records.push_back({{CompleteHash{item.first}},complete_bytes(item.second)});
        }
        for(const auto& item:minimal){
            reserve();
            records.push_back({{MinimalHash{item.first}},minimal_bytes(item.second)});
        }
        for(auto& entry:dependencies.cb)
            records.push_back({{CompleteComponentMemberId{{entry.first},
                static_cast<std::int32_t>(dependencies.complete.at(entry.first).size()),0}},std::move(entry.second)});
        for(auto& entry:dependencies.mb)
            records.push_back({{MinimalComponentMemberId{{entry.first},
                static_cast<std::int32_t>(dependencies.minimal.at(entry.first).size()),0}},std::move(entry.second)});
        out=std::move(next);return Status::Ok;
    }
    Status closed(NativeClosedGroup& out,bool nested_group=false,
                  std::optional<std::pair<CompleteHash,MinimalHash>>* wrapper=nullptr){
        const auto& graph=root.arena()->graph();
        const auto count=graph.size();
        if(count>bytes/(8*sizeof(std::size_t)))return Status::LimitExceeded;
        check(budget.charge(8*count,count,8*count*sizeof(std::size_t)));
        std::vector<std::size_t> incoming(count);
        for(std::size_t i=0;i<count;++i){
            const auto& edges=graph.dependencies(static_cast<Node>(i));
            if(edges.size()>bytes/sizeof(Node))return Status::LimitExceeded;
            check(budget.charge(4*edges.size(),edges.size(),edges.size()*sizeof(Node)));
        }
        const auto components=graph.components();
        const auto label=components.label.at(root.node());
        if(groups){
            check(budget.charge(count,count,count*(sizeof(Node)+sizeof(std::size_t))));
            groups->labels=components.label;
            groups->sizes.resize(components.count);
            for(auto id:groups->labels)++groups->sizes.at(id);
            if(wrapper && groups->sizes.at(label)==1){
                // An ordinary wrapper keeps its hash identity. A direct self
                // edge has no unambiguous ordinary hash construction.
                for(const auto& e:graph.dependencies(root.node()))
                    if(e.target==root.node())return Status::Unsupported;
                auto pair=project(root.node());
                if(groups->complete.empty())return Status::Unsupported;
                reserve();
                out.complete_body=complete_bytes(pair.complete);
                reserve();
                out.minimal_body=minimal_bytes(pair.minimal);
                const auto hash=[&](const auto& data){
                    check(budget.charge(data.size(),0,0));
                    return equivalence_hash_bytes({reinterpret_cast<const char*>(data.data()),data.size()});
                };
                wrapper->emplace(CompleteHash{hash(out.complete_body)},MinimalHash{hash(out.minimal_body)});
                return Status::Ok;
            }
        }
        // A reachable owner of a member in the root component necessarily
        // has a path back to the root. Ignore unrelated arena declarations.
        for(std::size_t i=0;i<count;++i){
            if(components.label[i]!=label)continue;
            for(const auto& edge:graph.dependencies(static_cast<Node>(i)))++incoming[edge.target];
        }
        std::map<Node,std::string> names;
        const auto infer=[&](Node current_owner,const auto& aggregate){
            for(const auto& member:aggregate){
                const auto target=member.type;
                if(components.label.at(target)!=label || incoming[target]!=1)continue;
                const auto& spec=root.spec_at(target);
                if(!std::holds_alternative<detail::SequenceSpec>(spec) &&
                   !std::holds_alternative<detail::ArraySpec>(spec) &&
                   !std::holds_alternative<detail::MapSpec>(spec))continue;
                const auto target_ref=root.related(target);
                if(!target_ref.collection_name().empty())continue;
                const auto& owner=names.at(current_owner);
                check(budget.charge(1,1,owner.size()+1+member.name.size()));
                names[target]=owner+"."+member.name;
            }
        };
        std::size_t members=0;
        for(std::size_t i=0;i<count;++i){
            if(components.label[i]!=label)continue;
            ++members;
            const auto node=static_cast<Node>(i);
            const auto& spec=root.spec_at(node);
            if(const auto* s=std::get_if<detail::StructSpec>(&spec)){
                name(s->name);names[node]=s->name;infer(node,s->members);
            }else if(const auto* u=std::get_if<detail::UnionSpec>(&spec)){
                name(u->name);names[node]=u->name;infer(node,u->branches);
            }else if(const auto* a=std::get_if<detail::AliasSpec>(&spec)){
                name(a->name);names[node]=a->name;
            }else{
                const auto ref=root.related(node);
                const auto value=ref.collection_name();
                if(!value.empty()){
                    check(budget.charge(value.size(),1,value.size()));
                    names[node]=std::string(value);
                }
            }
        }
        if(members<2 || names.size()!=members)return Status::Unsupported;
        if(members>static_cast<std::size_t>((std::numeric_limits<std::int32_t>::max)()))return Status::LimitExceeded;
        std::map<std::string,Node> ordered;
        for(auto& entry:names)
            if(!ordered.emplace(std::move(entry.second),entry.first).second)return Status::Unsupported;
        std::int32_t rank=0;
        for(const auto& entry:ordered)component_index.emplace(entry.second,++rank);
        // The first pass uses nonzero temporary domain keys. The existing
        // hash writers zero all internal references before serializing.
        CompleteComponentMemberId c{{},rank,0};
        MinimalComponentMemberId m{{},rank,1};
        c.component.bytes.front()=1;m.component.bytes.front()=2;
        std::vector<CompleteTypeObject> objects;
        MinimalComponents catalog;
        const auto build=[&]{
            objects.clear();
            catalog.clear();
            if(groups){
                for(const auto& entry:groups->minimal){(void)entry;reserve();}
                catalog=groups->minimal;
            }
            component_hash=c.component;
            if(!ids.components.emplace(c.component.bytes,m.component).second)throw Status::Unsupported;
            auto& minimal_objects=catalog[m.component.bytes];
            for(const auto& entry:ordered){
                auto pair=project(entry.second);
                objects.push_back(std::move(pair.complete));
                minimal_objects.push_back(std::move(pair.minimal));
            }
        };
        const auto digest=[&](const auto& data){
            check(budget.charge(data.size(),0,0));
            return equivalence_hash_bytes({reinterpret_cast<const char*>(data.data()),data.size()});
        };
        // Discover external groups before freezing the Minimal catalog.
        build();
        const auto complete_wire=[&](bool hashing){
            if(groups && !groups->complete.empty())
                return CompleteXcdr2Wire::encode_component_with_dependencies(c,objects,complete,groups->complete,hashing,bytes,steps);
            return CompleteXcdr2Wire::encode_component_with_ordinary(c,objects,complete,hashing,bytes,steps);
        };
        if(groups)for(const auto& dep:groups->minimal){
            reserve();
            if(!catalog.emplace(dep).second)throw Status::Unsupported;
        }
        reserve();
        ids.components.erase(c.component.bytes);
        c.component.bytes=digest(complete_wire(true));
        reserve();
        m.component.bytes=digest(MinimalXcdr2Wire::encode_ordered_component_for_hash(m,minimal,catalog,bytes,steps));
        build();
        reserve();
        auto cb=complete_wire(false);
        reserve();
        auto mb=MinimalXcdr2Wire::encode_ordered_component_resolved(m,minimal,catalog,bytes,steps);
        reserve();
        const std::string_view body{reinterpret_cast<const char*>(cb.data()),cb.size()};
        if(groups && !groups->complete.empty())
            (void)CompleteXcdr2Wire::decode_component_with_dependencies(c,body,complete,groups->complete,bytes,steps);
        else (void)CompleteXcdr2Wire::decode_component_with_ordinary(c,body,complete,bytes,steps);
        if(groups && nested_group){
            for(const auto& entry:component_index)
                groups->members.emplace(entry.first,CompleteComponentMemberId{c.component,c.length,entry.second});
            groups->complete.emplace(c.component.bytes,std::move(objects));
            groups->minimal.emplace(m.component.bytes,std::move(catalog.at(m.component.bytes)));
            groups->cb.emplace(c.component.bytes,std::move(cb));
            groups->mb.emplace(m.component.bytes,std::move(mb));
        }
        c.index=component_index.at(root.node());m.index=c.index;
        out=NativeClosedGroup{c,m,std::move(cb),std::move(mb)};
        return Status::Ok;
    }
    Status describe(std::optional<OrdinaryTypeInformation>& out,
                    std::vector<detail::VerifiedLookupObject>* records=nullptr){
        auto pair=project(root.node());
        const auto body=[](const auto& buffer){
            return std::string_view(reinterpret_cast<const char*>(buffer.data()),buffer.size());
        };
        reserve();
        const auto cb=CompleteXcdr2Wire::encode_wire_object(pair.complete,bytes,steps);
        reserve();
        const auto mb=MinimalXcdr2Wire::encode_object(pair.minimal,minimal,bytes,steps);
        check(budget.charge(cb.size(),0,0));
        const CompleteHash c{equivalence_hash_bytes(body(cb))};
        check(budget.charge(mb.size(),0,0));
        const MinimalHash m{equivalence_hash_bytes(body(mb))};
        if(records){
            const auto c_count=complete.size(),m_count=minimal.size();
            const auto max=(std::numeric_limits<std::size_t>::max)()/sizeof(detail::VerifiedLookupObject);
            if(max<2 || c_count>max-2 || m_count>max-2-c_count)return Status::LimitExceeded;
            const auto count=c_count+m_count+2;
            check(budget.charge(count,count,count*sizeof(detail::VerifiedLookupObject)));
            records->reserve(count);
        }
        // 양쪽 폐쇄 검사에서 해시와 extent를 확인한 의존 본문을 같은 후보에 모은다.
        reserve();
        auto ce=CompleteXcdr2Wire::decode_ordinary_evidence_impl(c,body(cb),complete,bytes,steps,records);
        reserve();
        auto me=MinimalXcdr2Wire::decode_ordinary_evidence_impl(m,body(mb),minimal,bytes,steps,records);
        // ROOT 디코딩에 쓴 동일한 카탈로그를 유지하고 두 도메인의 투영 검사는 그대로 거친다.
        const auto status=OrdinaryTypeInformation::describe_verified_closure(
            ce,me,complete,minimal,ids,bytes,steps,budget,out,nullptr);
        if(status!=Status::Ok || !records)return status;

        if(records->size()!=out->complete_dependencies().size()+out->minimal_dependencies().size())
            return Status::Error;
        records->push_back(std::move(ce).take_lookup_object());
        records->push_back(std::move(me).take_lookup_object());
        return Status::Ok;
    }
};

detail::Status project_native_sequence_snapshot(const detail::TypeRef& type,std::size_t bytes,
        std::size_t steps,detail::OperationBudget& budget,detail::MixedLookupReply& snapshot,
        CompleteToMinimalIds& mapping) noexcept {
    using detail::Status;
    if(!type || !bytes || !steps)return Status::InvalidArgument;
    try{
        NativeOrdinaryProjection session(type,budget,bytes,steps);
        NativeComponentPublication projected{};
        const auto st=session.component(projected,true);
        if(st!=Status::Ok)return st;
        snapshot=std::move(projected.snapshot);
        mapping=std::move(projected.mapping);
        return Status::Ok;
    }catch(Status failure){return failure;}
     catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(const std::length_error&){return Status::LimitExceeded;}
     catch(const std::invalid_argument&){return Status::Unsupported;}
     catch(...){return Status::Error;}
}

detail::Status project_native_component(const detail::TypeRef& type,std::size_t suboperation_bytes,
        std::size_t suboperation_steps,detail::OperationBudget& budget,NativeComponentPublication& out) noexcept {
    using detail::Status;
    if(!type || !suboperation_bytes || !suboperation_steps)return Status::InvalidArgument;
    try{
        NativeOrdinaryProjection session(type,budget,suboperation_bytes,suboperation_steps);
        return session.component(out);
    }catch(Status failure){return failure;}
     catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(const std::length_error&){return Status::LimitExceeded;}
     catch(const std::invalid_argument&){return Status::Unsupported;}
     catch(...){return Status::Error;}
}

detail::Status project_native_closed_group(const detail::TypeRef& type,std::size_t suboperation_bytes,
        std::size_t suboperation_steps,detail::OperationBudget& budget,NativeClosedGroup& out) noexcept {
    using detail::Status;
    if(!type || !suboperation_bytes || !suboperation_steps)return Status::InvalidArgument;
    try{
        NativeOrdinaryProjection session(type,budget,suboperation_bytes,suboperation_steps);
        return session.closed(out);
    }catch(Status failure){return failure;}
     catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(const std::length_error&){return Status::LimitExceeded;}
     catch(const std::invalid_argument&){return Status::Unsupported;}
     catch(...){return Status::Error;}
}

detail::Status publish_native_closed_group(const detail::TypeRef& root,detail::TypeLookupStore& store,
        detail::ArenaLimits limits,std::size_t bytes,std::size_t steps,detail::OperationBudget& budget,
        NativeClosedGroup& out) noexcept {
    using detail::Status;
    NativeClosedGroup next{};
    auto st=project_native_closed_group(root,bytes,steps,budget,next);
    if(st!=Status::Ok)return st;
    const auto max=(std::numeric_limits<std::uint32_t>::max)();
    if(next.complete_body.size()>max || next.minimal_body.size()>max)return Status::LimitExceeded;
    auto c=next.complete;auto m=next.minimal;
    c.index=0;m.index=0;
    const auto view=[](const auto& v){return std::string_view(
        reinterpret_cast<const char*>(v.data()),v.size());};
    std::optional<ClosedSccPairEvidence::LookupPair> pair;
    // These are local group extents. Do not advertise them as individual member sizes.
    st=ClosedSccPairEvidence::verify_lookup_objects(
        {{c},static_cast<std::uint32_t>(next.complete_body.size())},view(next.complete_body),
        {{m},static_cast<std::uint32_t>(next.minimal_body.size())},view(next.minimal_body),
        limits,bytes,steps,budget,pair);
    if(st!=Status::Ok)return st;
    st=store.insert_component_pair(pair->first,pair->second,budget);
    if(st==Status::Ok)out=std::move(next);
    return st;
}

detail::Status OrdinaryTypeInformation::from_native(const detail::TypeRef& type,std::size_t suboperation_bytes,
        std::size_t suboperation_steps,detail::OperationBudget& budget,
        std::optional<OrdinaryTypeInformation>& out) noexcept {
    using detail::Status;
    if(!type || !suboperation_bytes || !suboperation_steps)return Status::InvalidArgument;
    try{
        NativeOrdinaryProjection session(type,budget,suboperation_bytes,suboperation_steps);
        return session.describe(out);
    }catch(Status failure){return failure;}
     catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(const std::length_error&){return Status::LimitExceeded;}
     catch(const std::invalid_argument&){return Status::Unsupported;}
     catch(...){return Status::Error;}
}

detail::Status prepare_native_ordinary_advertisement(const detail::TypeRef& type,
        detail::TypeLookupStore& store,cdr::Endianness endian,std::size_t suboperation_bytes,
        std::size_t suboperation_steps,detail::OperationBudget& budget,std::vector<std::uint8_t>& out) noexcept {
    NativePublication result;
    const auto st=project_objects(type,store,endian,{},suboperation_bytes,suboperation_steps,budget,result);
    if(st==detail::Status::Ok)out.swap(result.body);
    return st;
}

static detail::Status project_impl(const detail::TypeRef& type,detail::TypeLookupStore& store,
        cdr::Endianness endian,AdvertisementLimits limits,std::size_t suboperation_bytes,
        std::size_t suboperation_steps,detail::OperationBudget& budget,NativePublication& out,bool generated) noexcept {
    using detail::Status;
    if(!type || !suboperation_bytes || !suboperation_steps ||
       (endian!=cdr::Endianness::LITTLE && endian!=cdr::Endianness::BIG))return Status::InvalidArgument;
    try{
        NativeOrdinaryProjection session(type,budget,suboperation_bytes,suboperation_steps);
        session.generated_idl=generated;
        std::optional<OrdinaryTypeInformation> information;
        std::vector<detail::VerifiedLookupObject> records;
        auto st=session.describe(information,&records);if(st!=Status::Ok)return st;
        st=budget.charge(suboperation_steps,0,suboperation_bytes);if(st!=Status::Ok)return st;
        auto body=TypeInformationWire::encode_partial(*information,limits.minimal,limits.complete,
            limits.hide_minimal_total,limits.hide_complete_total,suboperation_bytes,suboperation_steps,endian);
        NativePublication next{std::move(information),session.take_mapping(),std::move(body)};
        static_assert(std::is_nothrow_move_assignable_v<NativePublication>);
        // 마지막 실패 가능 단계에서 두 폐쇄를 동시에 저장한다. 본문 교체는 실패하지 않는다.
        st=store.insert_verified_snapshot(records,budget);if(st!=Status::Ok)return st;
        out=std::move(next);
        return Status::Ok;
    }catch(Status failure){return failure;}
     catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(const std::length_error&){return Status::LimitExceeded;}
     catch(const std::invalid_argument&){return Status::Unsupported;}
     catch(...){return Status::Error;}
}

detail::Status project_objects(const detail::TypeRef& type,detail::TypeLookupStore& store,
        cdr::Endianness endian,AdvertisementLimits limits,std::size_t suboperation_bytes,
        std::size_t suboperation_steps,detail::OperationBudget& budget,NativePublication& out) noexcept {
    return project_impl(type,store,endian,limits,suboperation_bytes,suboperation_steps,budget,out,false);
}

detail::Status project_generated_objects(const detail::TypeRef& type,detail::TypeLookupStore& store,
        cdr::Endianness endian,AdvertisementLimits limits,std::size_t suboperation_bytes,
        std::size_t suboperation_steps,detail::OperationBudget& budget,NativePublication& out) noexcept {
    return project_impl(type,store,endian,limits,suboperation_bytes,suboperation_steps,budget,out,true);
}

// Existing semantic proof entry points: preserve strict importer, budgets,
// received-body evidence and transactional output publication in one owner.

detail::Status OrdinaryTypeInformation::describe_closure(
            const CompleteOrdinaryWireEvidence& complete,const MinimalOrdinaryWireEvidence& minimal,
            const CompleteDependencies& complete_dependencies,const MinimalDependencies& minimal_dependencies,
            const CompleteToMinimalIds& ids,std::size_t suboperation_bytes,std::size_t suboperation_steps,
            detail::OperationBudget& budget,std::optional<OrdinaryTypeInformation>& out) noexcept {
        return describe_closure_impl(complete,minimal,complete_dependencies,minimal_dependencies,ids,
            suboperation_bytes,suboperation_steps,budget,out,nullptr);
    }

detail::Status OrdinaryTypeInformation::describe_closure_with_annotations(
            const CompleteOrdinaryWireEvidence& complete,const MinimalOrdinaryWireEvidence& minimal,
            const CompleteDependencies& complete_dependencies,const MinimalDependencies& minimal_dependencies,
            const CompleteToMinimalIds& ids,detail::ArenaLimits limits,
            std::size_t suboperation_bytes,std::size_t suboperation_steps,
            detail::OperationBudget& budget,std::optional<OrdinaryTypeInformation>& out) noexcept {
        return describe_closure_impl(complete,minimal,complete_dependencies,minimal_dependencies,ids,
            suboperation_bytes,suboperation_steps,budget,out,&limits);
    }

detail::Status OrdinaryTypeInformation::describe_closure_impl(
            const CompleteOrdinaryWireEvidence& complete,const MinimalOrdinaryWireEvidence& minimal,
            const CompleteDependencies& complete_dependencies,const MinimalDependencies& minimal_dependencies,
            const CompleteToMinimalIds& ids,std::size_t suboperation_bytes,std::size_t suboperation_steps,
            detail::OperationBudget& budget,std::optional<OrdinaryTypeInformation>& out,
            const detail::ArenaLimits* annotation_limits) noexcept {
        using detail::Status;
        if(!suboperation_bytes || !suboperation_steps || !ids.components.empty())
            return Status::InvalidArgument;
        const auto reserve=[&] {return budget.charge(suboperation_steps,0,suboperation_bytes);};
        const auto body=[](const auto& bytes) {
            return std::string_view(reinterpret_cast<const char*>(bytes.data()),bytes.size());
        };
        try {
            if(complete.root_bytes().empty() || minimal.root_bytes().empty())return Status::InvalidArgument;
            auto st=reserve();if(st!=Status::Ok)return st;
            const auto c=CompleteXcdr2Wire::decode_ordinary_evidence(complete.root_id(),body(complete.root_bytes()),
                complete_dependencies,suboperation_bytes,suboperation_steps);
            st=reserve();if(st!=Status::Ok)return st;
            const auto m=MinimalXcdr2Wire::decode_ordinary_evidence(minimal.root_id(),body(minimal.root_bytes()),
                minimal_dependencies,suboperation_bytes,suboperation_steps);
            return describe_verified_closure(c,m,complete_dependencies,minimal_dependencies,ids,
                suboperation_bytes,suboperation_steps,budget,out,annotation_limits);
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::invalid_argument&) {return Status::InsufficientInformation;}
          catch(...) {return Status::Error;}
    }

detail::Status OrdinaryTypeInformation::describe_verified_closure(
            const CompleteOrdinaryWireEvidence& c,const MinimalOrdinaryWireEvidence& m,
            const CompleteDependencies& complete_dependencies,const MinimalDependencies& minimal_dependencies,
            const CompleteToMinimalIds& ids,std::size_t suboperation_bytes,std::size_t suboperation_steps,
            detail::OperationBudget& budget,std::optional<OrdinaryTypeInformation>& out,
            const detail::ArenaLimits* annotation_limits) noexcept {
        return describe_catalog(CatalogOrigin::Caller,c,m,complete_dependencies,minimal_dependencies,
            ids,suboperation_bytes,suboperation_steps,budget,out,annotation_limits);
    }

detail::Status OrdinaryTypeInformation::describe_catalog(CatalogOrigin origin,
            const CompleteOrdinaryWireEvidence& c,const MinimalOrdinaryWireEvidence& m,
            const CompleteDependencies& complete_dependencies,const MinimalDependencies& minimal_dependencies,
            const CompleteToMinimalIds& ids,std::size_t suboperation_bytes,std::size_t suboperation_steps,
            detail::OperationBudget& budget,std::optional<OrdinaryTypeInformation>& out,
            const detail::ArenaLimits* annotation_limits) noexcept {
        using detail::Status;
        const auto reserve=[&] {return budget.charge(suboperation_steps,0,suboperation_bytes);};
        try {
            auto st=Status::Ok;
            const auto& cd=c.dependencies();const auto& md=m.dependencies();
            // 모든 Complete 의존성이 정확히 하나의 검증 가능한 Minimal
            // 의존성으로 대응해야 한다. 서로 다른 Complete가 같은 Minimal로
            // 축약되는 것은 허용하되 Minimal 폐쇄의 누락/외부 ID는 거부한다.
            if((!annotation_limits && ids.objects.size()!=cd.size()) || ids.objects.size()>cd.size())
                return Status::InsufficientInformation;
            std::set<EquivalenceHash> annotation_closure;
            if(annotation_limits){
                // Only the verifier's exact received catalog has already passed wire decoding.
                // Keep temporary declaration order and defaults isolated from the snapshot.
                CompleteDependencies decoded;
                for(const auto& dep:cd){
                    const auto source=complete_dependencies.find(dep.id.bytes);
                    if(source==complete_dependencies.end())return Status::InsufficientInformation;
                    st=reserve();if(st!=Status::Ok)return st;
                    CompleteTypeObject object;
                    if(origin==CatalogOrigin::Received){
                        object=source->second;
                    }else{
                        const auto bytes=CompleteXcdr2Wire::encode_wire_object(source->second,
                            suboperation_bytes,suboperation_steps);
                        st=reserve();if(st!=Status::Ok)return st;
                        object=CompleteXcdr2Wire::decode_wire_object(dep.id,
                            {reinterpret_cast<const char*>(bytes.data()),bytes.size()},suboperation_bytes,suboperation_steps);
                    }
                    st=budget.charge(1,1,sizeof(CompleteTypeObject));if(st!=Status::Ok)return st;
                    // wire에는 원본 annotation 선언 순서와 명시 default 여부가 없다.
                    // importer의 기존 값 검사를 위한 임시 순서/유효 default 표현만 구성한다.
                    // 아래 native 결과는 폐기하며 원본 IDL witness나 등록 정보로 발행하지 않는다.
                    if(auto* annotation=std::get_if<CompleteAnnotationType>(&object)){
                        st=budget.charge(annotation->parameters.size(),annotation->parameters.size(),
                            annotation->parameters.size()*sizeof(std::size_t));if(st!=Status::Ok)return st;
                        annotation->declaration_order.emplace();
                        for(std::size_t i=0;i<annotation->parameters.size();++i){
                            annotation->declaration_order->push_back(i);
                            annotation->parameters[i].explicit_default=true;
                        }
                    }
                    decoded.emplace(dep.id.bytes,std::move(object));
                }
                // 선언의 parameter type에서 alias chain을 따라 실제 metadata-only
                // 의존성을 수집한다. data 경로가 같은 ID를 요구하면 아래 Minimal
                // projection에서 mapping 누락이 검출된다. enum 원본 witness는 추정하지 않는다.
                for(const auto& entry:decoded){
                    if(ids.objects.count(entry.first))continue;
                    const auto* annotation=std::get_if<CompleteAnnotationType>(&entry.second);
                    if(!annotation)continue;
                    st=budget.charge(1,1,sizeof(EquivalenceHash));if(st!=Status::Ok)return st;
                    annotation_closure.insert(entry.first);
                    for(const auto& parameter:annotation->parameters){
                        const auto* type=&parameter.type;
                        for(std::size_t depth=0;;++depth){
                            if(depth>=64)return Status::LimitExceeded;
                            st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
                            if(std::holds_alternative<detail::Kind>(type->value) ||
                               std::holds_alternative<StringIdentifier>(type->value))break;
                            const auto* hash=std::get_if<CompleteHash>(&type->value);
                            if(!hash)return Status::InsufficientInformation;
                            const auto found=decoded.find(hash->bytes);
                            if(found==decoded.end())return Status::InsufficientInformation;
                            const auto* alias=std::get_if<CompleteAliasType>(&found->second);
                            if(!alias || alias->detail.ann_builtin || alias->related_ann_builtin ||
                               !alias->ann_custom.empty() || !alias->related_ann_custom.empty())
                                return Status::InsufficientInformation;
                            if(!ids.objects.count(hash->bytes)){
                                st=budget.charge(1,1,sizeof(EquivalenceHash));if(st!=Status::Ok)return st;
                                annotation_closure.insert(hash->bytes);
                            }
                            type=&alias->related_type;
                        }
                    }
                }
                auto limits=*annotation_limits;
                limits.validation_steps=(std::min)(limits.validation_steps,suboperation_steps);
                st=reserve();if(st!=Status::Ok)return st;
                (void)detail::CompleteObjectImport::import(c.root(),decoded,limits,{},
                    {SccReferenceForm::Resolved,true,true});
            }
            const auto verify_pair=[&](const CompleteTypeObject& input,const std::vector<std::uint8_t>& actual) {
                auto status=reserve();if(status!=Status::Ok)return status;
                const auto projected=MinimalProjection::project(input,ids,suboperation_steps);
                status=reserve();if(status!=Status::Ok)return status;
                const auto expected=MinimalXcdr2Wire::encode_object(projected,minimal_dependencies,
                    suboperation_bytes,suboperation_steps);
                status=budget.charge(expected.size(),0,0);if(status!=Status::Ok)return status;
                return expected==actual?Status::Ok:Status::InsufficientInformation;
            };
            st=verify_pair(c.root(),m.root_bytes());if(st!=Status::Ok)return st;
            std::set<EquivalenceHash> covered;
            std::vector<CompleteHash> annotation_only;
            std::size_t mapped_count=0;
            for(const auto& dep:cd) {
                st=budget.charge(1,1,sizeof(EquivalenceHash));if(st!=Status::Ok)return st;
                const auto mapped=ids.objects.find(dep.id.bytes);
                const auto source=complete_dependencies.find(dep.id.bytes);
                if(source==complete_dependencies.end())return Status::InsufficientInformation;
                if(mapped==ids.objects.end()){
                    if(!annotation_limits)return Status::InsufficientInformation;
                    if(!annotation_closure.count(dep.id.bytes))return Status::InsufficientInformation;
                    st=budget.charge(1,1,sizeof(CompleteHash));if(st!=Status::Ok)return st;
                    annotation_only.push_back(dep.id);
                    continue;
                }
                ++mapped_count;
                const auto target=std::lower_bound(md.begin(),md.end(),mapped->second.bytes,
                    [](const auto& item,const auto& hash){return item.id.bytes<hash;});
                if(target==md.end() || target->id.bytes!=mapped->second.bytes)
                    return Status::InsufficientInformation;
                const auto object=minimal_dependencies.find(mapped->second.bytes);
                if(object==minimal_dependencies.end())return Status::InsufficientInformation;
                st=reserve();if(st!=Status::Ok)return st;
                const auto actual=MinimalXcdr2Wire::encode_object(object->second,minimal_dependencies,
                    suboperation_bytes,suboperation_steps);
                if(actual.size()!=target->serialized_body_size)return Status::Malformed;
                st=verify_pair(source->second,actual);if(st!=Status::Ok)return st;
                covered.insert(mapped->second.bytes);
            }
            if(mapped_count!=ids.objects.size() || covered.size()!=md.size())return Status::InsufficientInformation;

            const auto limit=(std::numeric_limits<std::uint32_t>::max)();
            const auto count_limit=(std::numeric_limits<std::int32_t>::max)();
            if(!c.root_serialized_body_size() || c.root_serialized_body_size()>limit ||
               !m.root_serialized_body_size() || m.root_serialized_body_size()>limit ||
               cd.size()>static_cast<std::size_t>(count_limit) || md.size()>static_cast<std::size_t>(count_limit))
                return Status::LimitExceeded;
            OrdinaryTypeInformation candidate(
                {c.root_id(),static_cast<std::uint32_t>(c.root_serialized_body_size()),static_cast<std::int32_t>(cd.size())},
                {m.root_id(),static_cast<std::uint32_t>(m.root_serialized_body_size()),static_cast<std::int32_t>(md.size())});
            if(!cd.empty()) {
                CompleteOrdinaryWireEvidence::DependencyPage page;
                st=c.dependency_page(0,cd.size(),budget,page);if(st!=Status::Ok)return st;
                candidate.complete_dependencies_=std::move(page.ids);
            }
            if(!md.empty()) {
                MinimalOrdinaryWireEvidence::DependencyPage page;
                st=m.dependency_page(0,md.size(),budget,page);if(st!=Status::Ok)return st;
                candidate.minimal_dependencies_=std::move(page.ids);
            }
            candidate.annotation_only_=std::move(annotation_only);
            candidate.annotation_semantics_verified_=annotation_limits!=nullptr;
            // 양쪽 root/폐쇄/extent의 모든 검증 후에만 결과를 교체한다.
            out=std::move(candidate);return Status::Ok;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::invalid_argument&) {return Status::InsufficientInformation;}
          catch(...) {return Status::Error;}
    }

detail::Status OrdinarySccPairEvidence::verify(CompleteHash c,std::string_view cb,MinimalHash m,std::string_view mb,
            const CompleteDependencies& cd,const CompleteComponents& cc,
            const MinimalDependencies& md,const MinimalComponents& mc,const CompleteToMinimalIds& ids,
            detail::ArenaLimits limits,std::size_t bytes,std::size_t steps,
            detail::OperationBudget& budget,std::optional<OrdinarySccPairEvidence>& out) noexcept {
        using detail::Status;
        if(!bytes || !steps || cc.empty() || mc.empty())return Status::InvalidArgument;
        try{
            // root codec 2회, strict native import, projection 및 재인코딩.
            // 객체/그룹별 추가 투영 비용도 별도로 예약한다.
            const auto reserve=[&](){return budget.charge(steps,0,bytes);};
            for(unsigned i=0;i<7;++i){const auto st=reserve();if(st!=Status::Ok)return st;}
            for(const auto& dep:cd){(void)dep;for(unsigned i=0;i<4;++i){
                const auto st=reserve();if(st!=Status::Ok)return st;}}
            for(const auto& group:cc){(void)group;for(unsigned i=0;i<4;++i){
                const auto st=reserve();if(st!=Status::Ok)return st;}}
            const auto complete=CompleteXcdr2Wire::decode_object_with_components(c,cb,cd,cc,bytes,steps);
            const auto minimal=MinimalXcdr2Wire::decode_object_with_components(m,mb,md,mc,bytes,steps);
            MinimalXcdr2::verify_ordinary_projection(complete,minimal,cd,cc,md,mc,ids,limits,bytes,steps);
            out=OrdinarySccPairEvidence(c,m);return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(const std::invalid_argument&){return Status::Malformed;}
         catch(...){return Status::Error;}
    }

detail::Status OrdinarySccPairEvidence::verify_received(CompleteHash c,std::string_view cb,MinimalHash m,std::string_view mb,
            const CompleteDependencies& cd,const CompleteComponents& cc,
            const MinimalDependencies& md,const MinimalComponents& mc,const CompleteToMinimalIds& ids,
            const ReceivedBodies& cdo,const ReceivedBodies& cco,const ReceivedBodies& mdo,const ReceivedBodies& mco,
            detail::ArenaLimits limits,std::size_t bytes,std::size_t steps,
            detail::OperationBudget& budget,std::optional<OrdinarySccPairEvidence>& out) noexcept {
        using detail::Status;
        if(cb.size()>bytes || mb.size()>bytes)return Status::LimitExceeded;
        std::optional<OrdinarySccPairEvidence> candidate;
        const auto verified=verify(c,cb,m,mb,cd,cc,md,mc,ids,limits,bytes,steps,budget,candidate);
        if(verified!=Status::Ok)return verified;
        try{
            auto st=budget.charge(steps,0,bytes);if(st!=Status::Ok)return st;
            CompleteXcdr2Wire::match_catalog_received(cd,cc,cdo,cco,bytes-cb.size(),steps);
            st=budget.charge(steps,0,bytes);if(st!=Status::Ok)return st;
            MinimalXcdr2Wire::match_catalog_received(md,mc,mdo,mco,bytes-mb.size(),steps);
            candidate->all_received_=true;
            candidate->complete_size_=cb.size();candidate->minimal_size_=mb.size();
            out=std::move(candidate);return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(const std::invalid_argument&){return Status::Malformed;}
         catch(...){return Status::Error;}
    }

detail::Status ClosedSccPairEvidence::verify_received(const detail::TypeIdentifierWithSize& complete,
            std::string_view complete_received,const detail::TypeIdentifierWithSize& minimal,
            std::string_view minimal_received,detail::ArenaLimits limits,
            std::size_t suboperation_bytes,std::size_t suboperation_steps,detail::OperationBudget& budget,
            std::optional<ClosedSccPairEvidence>& out) noexcept {
        using detail::Status;
        const auto* m=std::get_if<MinimalComponentMemberId>(&minimal.id.value);
        if(!m || m->index!=0 || m->length<2 || !suboperation_bytes || !suboperation_steps)
            return Status::InvalidArgument;
        try {
            const auto work=budget.charge(suboperation_steps,0,suboperation_bytes);
            if(work!=Status::Ok)return work;
            MinimalComponents catalog;
            MinimalXcdr2::receive_ordered_component({m->component,m->length,1},minimal_received,{},catalog,
                suboperation_bytes,suboperation_steps);
            std::optional<ClosedSccPairEvidence> candidate;
            const auto st=verify(complete,complete_received,minimal,catalog,limits,suboperation_bytes,
                suboperation_steps,budget,candidate);
            if(st!=Status::Ok)return st;
            candidate->closed_minimal_=std::make_shared<const MinimalComponents>(std::move(catalog));
            candidate->complete_sequence_=complete_received.size();
            candidate->minimal_sequence_=minimal_received.size();
            candidate->all_received_=true;
            out=std::move(candidate);return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(const std::invalid_argument&){return Status::Malformed;}
         catch(...){return Status::Error;}
    }

detail::Status ClosedSccPairEvidence::closed_identity(std::int32_t member,std::size_t bytes,std::size_t steps,
        detail::OperationBudget& budget,detail::VerifiedTypeEvidence& out) const noexcept {
    using detail::Status;
    using Evidence=detail::VerifiedTypeEvidence;
    if(!all_received_ || !groups_ || !closed_minimal_)return Status::InsufficientInformation;
    if(member<1 || member>complete_.length || !bytes || !steps)return Status::InvalidArgument;
    try{
        const auto& cs=groups_->at(complete_.component.bytes);
        const auto& ms=closed_minimal_->at(minimal_.component.bytes);
        if(cs.size()!=ms.size() || cs.size()!=static_cast<std::size_t>(complete_.length))return Status::Malformed;
        const auto unit=sizeof(detail::TypeObjectRecord)+sizeof(detail::OrdinaryRecordExtent);
        if(cs.size()>(std::numeric_limits<std::size_t>::max)()/2/unit)return Status::LimitExceeded;
        const auto count=cs.size()*2;
        auto st=budget.charge(count,count,count*unit);if(st!=Status::Ok)return st;
        auto next=std::make_shared<Evidence::State>();
        next->scope.selection=detail::EquivalenceSelection::Both;
        next->scope.ordering=detail::OrderingEvidence::VerifiedSourceNames;
        next->scope.profile.idl_edition=detail::TypeObjectIdlEdition::PdfAnnexB13;
        auto c=complete_;auto m=minimal_;c.index=m.index=member;
        next->graph.roots={{c},{m}};
        next->graph.records.reserve(count);
        // Zeroing the fixed-width internal hash changes no alignment or
        // sequence length. Never substitute the advertised size here.
        next->components={{{complete_},{},complete_sequence_,complete_sequence_},
                          {{minimal_},{},minimal_sequence_,minimal_sequence_}};
        for(auto& group:next->components)group.resolved_members.reserve(cs.size());
        for(std::size_t i=0;i<cs.size();++i){
            c.index=m.index=static_cast<std::int32_t>(i+1);
            st=budget.charge(steps,1,bytes);if(st!=Status::Ok)return st;
            auto cb=CompleteXcdr2Wire::encode_object_with_components(cs[i],{},*groups_,bytes,steps);
            st=budget.charge(steps,1,bytes);if(st!=Status::Ok)return st;
            auto mb=MinimalXcdr2Wire::encode_object_with_components(ms[i],{},*closed_minimal_,bytes,steps);
            const auto index=static_cast<std::uint32_t>(next->graph.records.size());
            next->components[0].resolved_members.push_back({index,cb.size()});
            next->components[1].resolved_members.push_back({index+1,mb.size()});
            next->graph.records.push_back({{c},cs[i],std::move(cb)});
            next->graph.records.push_back({{m},ms[i],std::move(mb)});
        }
        out.state_=std::move(next);return Status::Ok;
    }catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(const std::length_error&){return Status::LimitExceeded;}
     catch(const std::invalid_argument&){return Status::Malformed;}
     catch(...){return Status::Error;}
}

detail::Status ClosedSccPairEvidence::verify_lookup_objects(const detail::TypeIdentifierWithSize& complete,
            std::string_view complete_received,const detail::TypeIdentifierWithSize& minimal,
            std::string_view minimal_received,detail::ArenaLimits limits,
            std::size_t suboperation_bytes,std::size_t suboperation_steps,detail::OperationBudget& budget,
            std::optional<LookupPair>& out) noexcept {
        using detail::Status;
        if(complete_received.empty() || minimal_received.empty())return Status::Malformed;
        if(complete_received.size()>suboperation_bytes || minimal_received.size()>suboperation_bytes)
            return Status::LimitExceeded;
        auto st=budget.charge(complete_received.size(),1,complete_received.size());if(st!=Status::Ok)return st;
        st=budget.charge(minimal_received.size(),1,minimal_received.size());if(st!=Status::Ok)return st;
        try {
            // 발행할 소유 버퍼 자체를 검사한다. caller는 최초 복사까지 입력을
            // 변경하지 않아야 하며, 이후 검증은 외부 borrow에 의존하지 않는다.
            detail::VerifiedLookupObject c(complete.id,{complete_received.begin(),complete_received.end()});
            detail::VerifiedLookupObject m(minimal.id,{minimal_received.begin(),minimal_received.end()});
            const auto range=[](const auto& body){return std::string_view(
                reinterpret_cast<const char*>(body.data()),body.size());};
            std::optional<ClosedSccPairEvidence> proof;
            st=verify_received(complete,range(c.body_),minimal,range(m.body_),limits,
                suboperation_bytes,suboperation_steps,budget,proof);
            if(st!=Status::Ok)return st;
            out=LookupPair(std::move(c),std::move(m));return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }

detail::Status ClosedSccPairEvidence::verify(const detail::TypeIdentifierWithSize& complete,
            std::string_view complete_received,const detail::TypeIdentifierWithSize& minimal,
            const MinimalComponents& minimal_components,detail::ArenaLimits limits,
            std::size_t suboperation_bytes,std::size_t suboperation_steps,detail::OperationBudget& budget,
            std::optional<ClosedSccPairEvidence>& out) noexcept {
        using detail::Status;
        const auto* c=std::get_if<CompleteComponentMemberId>(&complete.id.value);
        const auto* m=std::get_if<MinimalComponentMemberId>(&minimal.id.value);
        if(!c || !m || c->index || m->index || c->length!=m->length || c->length<2 ||
           !complete.serialized_body_size || !minimal.serialized_body_size ||
           !suboperation_bytes || !suboperation_steps)return Status::InvalidArgument;
        try {
            // 기존 하위 verifier는 각 단계에서 독립 allowance를 쓴다.
            // decode/encode, semantic import, projection/hash 및 비교의
            // 상한을 누적 장부에서 선차감한다(실제 peak allocation과 별개).
            for(unsigned i=0;i<6;++i){
                const auto st=budget.charge(suboperation_steps,0,suboperation_bytes);
                if(st!=Status::Ok)return st;
            }
            auto objects=CompleteXcdr2Wire::decode_closed_component(*c,complete_received,
                suboperation_bytes,suboperation_steps);
            CompleteComponents catalog;catalog.emplace(c->component.bytes,std::move(objects));
            MinimalXcdr2::verify_closed_component_projection({c->component,c->length,1},catalog,
                {m->component,m->length,1},minimal_components,limits,suboperation_bytes,suboperation_steps);
            out=ClosedSccPairEvidence(*c,*m,complete.serialized_body_size,minimal.serialized_body_size,
                std::move(catalog),CompleteDependencies{});
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(const std::invalid_argument&){return Status::Malformed;}
         catch(...){return Status::Error;}
    }

detail::Status ClosedSccPairEvidence::verify_with_ordinary(const detail::TypeIdentifierWithSize& complete,
            std::string_view complete_received,const detail::TypeIdentifierWithSize& minimal,
            const CompleteDependencies& cd,const MinimalDependencies& md,
            const MinimalComponents& minimal_components,const CompleteToMinimalIds& ids,
            detail::ArenaLimits limits,std::size_t suboperation_bytes,std::size_t suboperation_steps,
            detail::OperationBudget& budget,std::optional<ClosedSccPairEvidence>& out) noexcept {
        using detail::Status;
        const auto* c=std::get_if<CompleteComponentMemberId>(&complete.id.value);
        const auto* m=std::get_if<MinimalComponentMemberId>(&minimal.id.value);
        if(!c || !m || c->index || m->index || c->length!=m->length || c->length<2 ||
           !complete.serialized_body_size || !minimal.serialized_body_size ||
           !suboperation_bytes || !suboperation_steps)return Status::InvalidArgument;
        try {
            // 각 독립 하위 검증의 전체 allowance를 선차감한다. ordinary
            // pair별 재인코딩/투영도 누적 예산에 포함하며 환불하지 않는다.
            for(unsigned i=0;i<8;++i){
                const auto st=budget.charge(suboperation_steps,0,suboperation_bytes);if(st!=Status::Ok)return st;
            }
            for(const auto& dependency:cd){
                (void)dependency;
                for(unsigned i=0;i<4;++i){
                    const auto st=budget.charge(suboperation_steps,1,suboperation_bytes);if(st!=Status::Ok)return st;
                }
            }
            auto objects=CompleteXcdr2Wire::decode_component_with_ordinary(*c,complete_received,cd,
                suboperation_bytes,suboperation_steps);
            CompleteComponents catalog;catalog.emplace(c->component.bytes,std::move(objects));
            MinimalXcdr2::verify_component_with_ordinary_projection({c->component,c->length,1},catalog,cd,
                {m->component,m->length,1},minimal_components,md,ids,limits,suboperation_bytes,suboperation_steps);
            out=ClosedSccPairEvidence(*c,*m,complete.serialized_body_size,minimal.serialized_body_size,
                std::move(catalog),cd);
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(const std::invalid_argument&){return Status::Malformed;}
         catch(...){return Status::Error;}
    }

detail::Status ClosedSccPairEvidence::verify_with_dependencies(const detail::TypeIdentifierWithSize& complete,
            std::string_view complete_received,const detail::TypeIdentifierWithSize& minimal,
            const CompleteDependencies& cd,const CompleteComponents& external,
            const MinimalDependencies& md,const MinimalComponents& mc,const CompleteToMinimalIds& ids,
            detail::ArenaLimits limits,std::size_t suboperation_bytes,std::size_t suboperation_steps,
            detail::OperationBudget& budget,std::optional<ClosedSccPairEvidence>& out) noexcept {
        using detail::Status;
        const auto* c=std::get_if<CompleteComponentMemberId>(&complete.id.value);
        const auto* m=std::get_if<MinimalComponentMemberId>(&minimal.id.value);
        if(!c || !m || c->index || m->index || c->length!=m->length || c->length<2 ||
           !complete.serialized_body_size || !minimal.serialized_body_size ||
           !suboperation_bytes || !suboperation_steps)return Status::InvalidArgument;
        try {
            // 별도 allowance를 갖는 decode/import/projection 작업의 상한을
            // 누적 장부에 먼저 예약한다. 실제 heap peak 검증과는 별개다.
            for(unsigned i=0;i<8;++i){
                const auto st=budget.charge(suboperation_steps,0,suboperation_bytes);if(st!=Status::Ok)return st;
            }
            for(const auto& dependency:cd){
                (void)dependency;
                for(unsigned i=0;i<4;++i){
                    const auto st=budget.charge(suboperation_steps,1,suboperation_bytes);if(st!=Status::Ok)return st;
                }
            }
            for(const auto& group:external){
                (void)group;
                for(unsigned i=0;i<4;++i){
                    const auto st=budget.charge(suboperation_steps,1,suboperation_bytes);if(st!=Status::Ok)return st;
                }
            }
            auto objects=CompleteXcdr2Wire::decode_component_with_dependencies(*c,complete_received,cd,external,
                suboperation_bytes,suboperation_steps);
            CompleteComponents catalog=external;
            if(!catalog.emplace(c->component.bytes,std::move(objects)).second)return Status::Malformed;
            MinimalXcdr2::verify_dependency_projection({c->component,c->length,1},catalog,cd,
                {m->component,m->length,1},mc,md,ids,limits,suboperation_bytes,suboperation_steps);
            out=ClosedSccPairEvidence(*c,*m,complete.serialized_body_size,minimal.serialized_body_size,
                std::move(catalog),cd);
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(const std::invalid_argument&){return Status::Malformed;}
         catch(...){return Status::Error;}
    }

detail::Status ClosedSccPairEvidence::verify_received_with_dependencies(
            const detail::TypeIdentifierWithSize& complete,std::string_view complete_received,
            const detail::TypeIdentifierWithSize& minimal,const CompleteDependencies& cd,
            const CompleteComponents& external,const MinimalDependencies& md,const MinimalComponents& mc,
            const CompleteToMinimalIds& ids,const OrdinarySccPairEvidence::ReceivedBodies& cdo,
            const OrdinarySccPairEvidence::ReceivedBodies& cco,const OrdinarySccPairEvidence::ReceivedBodies& mdo,
            const OrdinarySccPairEvidence::ReceivedBodies& mco,detail::ArenaLimits limits,
            std::size_t bytes,std::size_t steps,detail::OperationBudget& budget,
            std::optional<ClosedSccPairEvidence>& out) noexcept {
        using detail::Status;
        if(complete_received.size()>bytes)return Status::LimitExceeded;
        std::optional<ClosedSccPairEvidence> candidate;
        auto st=verify_with_dependencies(complete,complete_received,minimal,cd,external,md,mc,ids,
            limits,bytes,steps,budget,candidate);
        if(st!=Status::Ok)return st;
        try{
            st=budget.charge(steps,0,bytes);if(st!=Status::Ok)return st;
            CompleteXcdr2Wire::match_catalog_received(cd,external,cdo,cco,bytes-complete_received.size(),steps);
            st=budget.charge(steps,0,bytes);if(st!=Status::Ok)return st;
            MinimalXcdr2Wire::match_catalog_received(md,mc,mdo,mco,bytes,steps);
            candidate->all_received_=true;
            out=std::move(candidate);return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(const std::invalid_argument&){return Status::Malformed;}
         catch(...){return Status::Error;}
    }

} // namespace dds::xtypes::type_object_preview
namespace dds::xtypes::detail {
Status verify_closure(const ParsedTypeObjectSet& input,const IdentityPolicy& policy,ArenaLimits limits,
        std::size_t bytes,std::size_t steps,OperationBudget& budget,VerifiedTypeEvidence& out) noexcept {
    namespace w=type_object_preview;
    if(input.scc_groups.empty())return verify_closure(input,policy,budget,out);
    const auto& p=policy.profile;
    if(p.member_order!=MinimalMemberOrder::RequireAgreement || p.member_flags!=MinimalMemberFlags::RequireAgreement ||
       p.idl_edition!=TypeObjectIdlEdition::PdfAnnexB13 || p.singleton!=SccSingletonPolicy::RejectAmbiguousSelfCycle)
        return Status::Unsupported;
    if(!bytes || !steps)return Status::InvalidArgument;
    if(input.scc_groups.size()!=2 || input.graph.roots.size()!=2 || !input.ordinary_edges.empty())
        return Status::Unsupported;
    const auto* c=std::get_if<w::CompleteComponentMemberId>(&input.graph.roots[0].value);
    const auto* m=std::get_if<w::MinimalComponentMemberId>(&input.graph.roots[1].value);
    if(!c || !m || c->length<2 || c->length!=m->length || c->index<1 ||
       c->index>c->length || c->index!=m->index)return Status::Malformed;
    const auto count=static_cast<std::size_t>(c->length);
    if(input.scc_groups[0].size()!=count || input.scc_groups[1].size()!=count ||
       input.graph.records.size()!=count*2)return Status::Malformed;
    if(count>bytes/(sizeof(w::CompleteTypeObject)+sizeof(w::MinimalTypeObject)))return Status::LimitExceeded;
    auto st=budget.charge(count,count,count*(sizeof(w::CompleteTypeObject)+sizeof(w::MinimalTypeObject)));
    if(st!=Status::Ok)return st;
    try{
        auto cg=*c;auto mg=*m;cg.index=mg.index=0;
        const auto raw=[](const auto& v){return std::string_view(reinterpret_cast<const char*>(v.data()),v.size());};
        w::CompleteComponents complete_groups;
        auto& complete=complete_groups[cg.component.bytes];
        w::MinimalComponents groups;
        auto& minimal=groups[mg.component.bytes];
        complete.reserve(count);minimal.reserve(count);
        for(std::size_t i=0;i<count;++i){
            const auto ci=input.scc_groups[0][i],mi=input.scc_groups[1][i];
            if(ci>=count*2 || mi>=count*2)return Status::Malformed;
            const auto& cr=input.graph.records[ci];const auto& mr=input.graph.records[mi];
            const auto* a=std::get_if<w::CompleteComponentMemberId>(&cr.id.value);
            const auto* b=std::get_if<w::MinimalComponentMemberId>(&mr.id.value);
            const auto index=static_cast<std::int32_t>(i+1);
            if(!a || !b || a->index!=index || b->index!=index || a->length!=cg.length || b->length!=mg.length ||
               a->component.bytes!=cg.component.bytes || b->component.bytes!=mg.component.bytes ||
               cr.canonical.empty() || mr.canonical.empty())return Status::Malformed;
            // Disjoint domains and unique one-based indices cover every record.
            const auto* co=std::get_if<w::CompleteTypeObject>(&cr.object);
            const auto* mo=std::get_if<w::MinimalTypeObject>(&mr.object);
            if(!co || !mo)return Status::Malformed;
            for(const auto* item:{&cr,&mr}){
                if(item->canonical.size()>bytes)return Status::LimitExceeded;
                st=budget.charge(item->canonical.size(),1,item->canonical.size());if(st!=Status::Ok)return st;
            }
            auto remaining=steps;
            st=budget.charge(steps,1,bytes);if(st!=Status::Ok)return st;
            complete.push_back(w::CompleteXcdr2Wire::decode_object_candidate(raw(cr.canonical),bytes,remaining));
            st=budget.charge(steps,1,bytes);if(st!=Status::Ok)return st;
            remaining=steps;
            minimal.push_back(w::MinimalXcdr2Wire::decode_object_candidate(raw(mr.canonical),bytes,remaining));
        }
        for(std::size_t i=0;i<count;++i){
            const auto& cr=input.graph.records[input.scc_groups[0][i]];
            const auto& mr=input.graph.records[input.scc_groups[1][i]];
            st=budget.charge(steps,1,bytes);if(st!=Status::Ok)return st;
            if(w::CompleteXcdr2Wire::encode_object_with_components(std::get<w::CompleteTypeObject>(cr.object),
                {},complete_groups,bytes,steps)!=cr.canonical)return Status::Malformed;
            st=budget.charge(steps,1,bytes);if(st!=Status::Ok)return st;
            if(w::MinimalXcdr2Wire::encode_object_with_components(std::get<w::MinimalTypeObject>(mr.object),
                {},groups,bytes,steps)!=mr.canonical)return Status::Malformed;
        }
        st=budget.charge(steps,1,bytes);if(st!=Status::Ok)return st;
        auto cb=w::CompleteXcdr2Wire::encode_closed_component(cg,complete,bytes,steps);
        st=budget.charge(steps,1,bytes);if(st!=Status::Ok)return st;
        auto mb=w::MinimalXcdr2Wire::encode_ordered_component_resolved(*m,{},groups,bytes,steps);
        if(cb.size()>UINT32_MAX || mb.size()>UINT32_MAX)return Status::LimitExceeded;
        std::optional<w::ClosedSccPairEvidence> pair;
        st=w::ClosedSccPairEvidence::verify_received({{cg},static_cast<std::uint32_t>(cb.size())},raw(cb),
            {{mg},static_cast<std::uint32_t>(mb.size())},raw(mb),limits,bytes,steps,budget,pair);
        if(st!=Status::Ok)return st;
        VerifiedTypeEvidence candidate;
        st=pair->closed_identity(c->index,bytes,steps,budget,candidate);if(st!=Status::Ok)return st;
        for(std::size_t i=0;i<count;++i)for(std::size_t domain=0;domain<2;++domain){
            const auto& supplied=input.graph.records[input.scc_groups[domain][i]];
            if(supplied.canonical!=candidate.graph()->records[2*i+domain].canonical)return Status::Malformed;
        }
        out=std::move(candidate);return Status::Ok;
    }catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(const std::length_error&){return Status::LimitExceeded;}
     catch(const std::invalid_argument&){return Status::Malformed;}
     catch(const std::out_of_range&){return Status::Malformed;}
     catch(...){return Status::Error;}
}
} // namespace dds::xtypes::detail
