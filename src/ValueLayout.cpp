// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/ValueLayout.hpp>
#include <functional>
#include <memory>

namespace dds::xtypes::detail {

class ValueLayout::WorkResource final : public std::pmr::memory_resource {
    public:
        explicit WorkResource(OperationBudget& budget) noexcept : budget_(budget) {}
    private:
        void* do_allocate(std::size_t bytes,std::size_t alignment) override {
            require(budget_.charge(0,0,bytes));
            // Keep temporary graph entries and base chains in this compilation.
            // Every request is charged before use, including those served locally.
            void* address=storage_+used_;
            auto space=sizeof(storage_)-used_;
            if(bytes && std::align(alignment,bytes,address,space)){
                used_=sizeof(storage_)-space+bytes;
                return address;
            }
            return std::pmr::new_delete_resource()->allocate(bytes,alignment);
        }
        void do_deallocate(void* ptr,std::size_t bytes,std::size_t alignment) override {
            const auto before=std::less<const void*>{};
            if(before(ptr,storage_) || !before(ptr,storage_+sizeof(storage_)))
                std::pmr::new_delete_resource()->deallocate(ptr,bytes,alignment);
        }
        bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
            return this==&other;
        }
        OperationBudget& budget_;
        // Only temporary PMR containers borrow this fixed, non-recursive storage.
        alignas(std::max_align_t) std::byte storage_[384];
        std::size_t used_=0;
    };

template<class T>
void ValueLayout::reserve(std::vector<T>& values,std::size_t count,OperationBudget& budget) {
        if (count<=values.capacity()) return;
        if (count>values.max_size() || count>(std::numeric_limits<std::size_t>::max)()/sizeof(T))
            throw Failure{Status::LimitExceeded};
        const auto requested=count*sizeof(T);
        // relocation의 바이트 작업은 새 allocation과 별개로 계산한다.
        const auto moved=values.size()*sizeof(T);
        if (moved>(std::numeric_limits<std::size_t>::max)()-requested)
            throw Failure{Status::BudgetExceeded};
        require(budget.charge(values.size(),0,requested+moved));
        values.reserve(count);
    }

template<class T>
void ValueLayout::prepare_append(std::vector<T>& values,OperationBudget& budget) {
        if (values.size()<values.capacity()) return;
        const auto cap=values.capacity();
        const auto maximum=values.max_size();
        if (cap>=maximum) throw Failure{Status::LimitExceeded};
        const auto next=cap==0?std::size_t{1}:(cap>maximum-cap?maximum:cap*2);
        reserve(values,next,budget);
    }

Status ValueLayout::compile(const TypeRef& type,OperationBudget& budget,ValueLayout& out) noexcept {
        if (!type) return Status::InvalidArgument;
        try {
            State candidate;
            candidate.model=type;
            const auto arena=type.arena();
            WorkResource scratch(budget);
            std::pmr::map<NodeId,std::uint32_t> index(&scratch);

            // 발견 순서대로 번호를 발급하고 먼저 등록하여 순환 참조를 끊는다.
            // 별도 editable 타입 모델 또는 Arena는 만들지 않는다.
            const auto intern=[&](NodeId source)->std::uint32_t {
                require(budget.charge(1,1,0));
                // One search also locates the insertion position for a new node.
                const auto found=index.lower_bound(source);
                if (found!=index.end() && found->first==source) return found->second;
                const auto number=checked_index(candidate.model_nodes.size());
                prepare_append(candidate.model_nodes,budget);
                index.emplace_hint(found,source,number);
                candidate.model_nodes.push_back(source);
                return number;
            };
            candidate.root=intern(type.node());

            // 기존 alias 해소기는 제한된 steps 사본 안에서 실행하고 즉시 실제 소비량을
            // 같은 상위 budget에 반영한다. 중첩 호출이나 콜백 사이에 사본을 보존하지 않는다.
            const auto resolve=[&](NodeId source)->NodeId {
                const auto initial=budget.remaining().steps;
                auto left=initial;
                NodeId resolved=0;
                try {
                    resolved=resolve_alias_node(source,[&](NodeId node)->const TypeSpec& {
                        return arena->at(node);
                    },left);
                } catch (const std::length_error&) {
                    require(budget.charge(initial-left,0,0));
                    throw Failure{Status::BudgetExceeded};
                } catch (...) {
                    require(budget.charge(initial-left,0,0));
                    throw;
                }
                require(budget.charge(initial-left,0,0));
                return resolved;
            };

            for (std::size_t i=0;i<candidate.model_nodes.size();++i) {
                require(budget.charge(1,1,0));
                const auto source=candidate.model_nodes[i];
                const auto& spec=arena->at(source);
                LayoutNode node;
                std::vector<MemberDefaultSite> sites; // 선언 owner/local index, base-first
                node.kind=binding_kind(spec);

                if (const auto* alias=std::get_if<AliasSpec>(&spec)) {
                    node.related=intern(alias->base);
                } else if (const auto* text=std::get_if<StringSpec>(&spec)) {
                    // 문자열 bound 단위와 실제 encoding은 기존 선언/codec의 책임이다.
                    node.bound=text->bound;
                } else if (const auto* sequence=std::get_if<SequenceSpec>(&spec)) {
                    node.bound=sequence->bound;
                    node.element=intern(sequence->element);
                } else if (const auto* array=std::get_if<ArraySpec>(&spec)) {
                    require(budget.charge(array->dimensions.size(),array->dimensions.size(),0));
                    const auto extent=array->array_extent();
                    reserve(node.dimensions,array->dimensions.size(),budget);
                    node.dimensions.assign(array->dimensions.begin(),array->dimensions.end());
                    node.bound=extent;
                    node.element=intern(array->element);
                } else if (const auto* map=std::get_if<MapSpec>(&spec)) {
                    node.bound=map->bound;
                    node.key=intern(map->key);
                    node.element=intern(map->element);
                } else if (const auto* enumeration=std::get_if<EnumSpec>(&spec)) {
                    node.bound=enumeration->bound;
                } else if (const auto* mask=std::get_if<BitmaskSpec>(&spec)) {
                    node.bound=mask->bound;
                } else if (node.kind==Kind::Structure || node.kind==Kind::Union) {
                    if (const auto* choice=std::get_if<UnionSpec>(&spec))
                        node.discriminator=intern(choice->discriminator);

                    // 기존 TypeView가 제공하는 base-first 선언 순서를 그대로 재사용한다.
                    // label/default/name 등의 의미 정보는 복제하지 않고 원본 모델에서 읽는다.
                    auto append_member=[&](const MemberView& member) {
                        require(budget.charge(0,1,0));
                        const auto site=member.site();
                        MemberId id{};
                        NodeId declared{};
                        bool optional=false,key=false;
                        if (node.kind==Kind::Structure && site.kind==AnnotationSiteKind::StructMember) {
                            // TypeView가 찾은 실제 선언(상속 포함)을 이 순회 동안만 빌린다.
                            // 같은 불변 Arena에서 멤버와 자식 노드의 범위를 모두 확인한다.
                            const auto& owner=std::get<StructSpec>(type.spec_at(site.node));
                            const auto& field=owner.members.at(site.index);
                            (void)type.spec_at(field.type);
                            id=field.id;
                            declared=field.type;
                            optional=field.optional;
                            key=field.key;
                        } else {
                            const auto member_id=member.get_id();
                            const auto member_type=member.get_type();
                            if (!member_id || !member_type) throw Failure{Status::InsufficientInformation};
                            id=*member_id;
                            declared=member_type.node();
                        }
                        const auto slot=checked_index(node.slots.size());
                        const auto ordinal=checked_index(member.index());
                        if (ordinal!=slot) throw Failure{Status::Error};
                        const auto child=intern(declared);
                        prepare_append(node.slots,budget);
                        node.slots.push_back({id,ordinal,slot,child,optional,key});
                        prepare_append(sites,budget);
                        sites.push_back({site.node,site.index});
                        return true;
                    };
                    TypeView(type.related(source)).visit_members_impl(
                        resolve,[&]{require(budget.charge(1,0,0));},append_member,
                        std::pmr::polymorphic_allocator<NodeId>(&scratch));
                } else if (node.kind==Kind::Bitset) {
                    // 위치 기반 native 확장만 제공한다. MemberId를 합성하지 않으며
                    // 상속 필드의 원본 정보는 같은 Arena에서 조회한다.
                    node.bound=arena->bitset_extent(source);
                } else if (node.kind==Kind::Annotation) {
                    throw Failure{Status::Unsupported};
                } else if (!is_primitive(node.kind)) {
                    throw Failure{Status::Unsupported};
                }

                // intern()이 work list를 확장하더라도 현재 LayoutNode는 지역 변수다.
                // 불변 그래프의 index와 nodes 위치를 동일하게 유지한다.
                prepare_append(candidate.nodes,budget);
                candidate.nodes.push_back(std::move(node));
                prepare_append(candidate.member_sites,budget);
                candidate.member_sites.push_back(std::move(sites));
            }

            // root는 선언 alias를 보존하고 멤버 조회에는 해소된 aggregate를 사용한다.
            const auto resolved_source=resolve(type.node());
            const auto found=index.find(resolved_source);
            if (found==index.end()) throw Failure{Status::Error};
            candidate.resolved_root=found->second;
            // Cache the declaration, not the key projection of a nested value.
            const auto root_kind=candidate.nodes[candidate.resolved_root].kind;
            if(root_kind==Kind::Structure)
                candidate.root_keyed=arena->structure_is_keyed(resolved_source);
            else if(root_kind==Kind::Union)
                candidate.root_keyed=arena->union_discriminator_is_key(resolved_source);
            // node마다 vector를 할당하지 않고 한 flat 역색인과 offset으로 관리한다.
            // 원래 선언/저장 순서는 그대로이며 empty node는 같은 offset을 공유한다.
            const auto max=(std::numeric_limits<std::size_t>::max)();
            if(candidate.nodes.size()==max) throw Failure{Status::LimitExceeded};
            reserve(candidate.member_offsets,candidate.nodes.size()+1,budget);
            candidate.member_offsets.push_back(0);
            std::size_t total=0;
            for(const auto& node:candidate.nodes) {
                require(budget.charge(1,0,0));
                if(node.slots.size()>max-total) throw Failure{Status::LimitExceeded};
                total+=node.slots.size();
                candidate.member_offsets.push_back(total);
            }
            reserve(candidate.member_indices,total,budget);
            for(const auto& node:candidate.nodes) {
                const auto first=candidate.member_indices.size();
                for(const auto& slot:node.slots) {
                    require(budget.charge(1,1,0));
                    candidate.member_indices.emplace_back(slot.member,slot.slot);
                }
                if(node.slots.empty()) continue;
                auto begin=candidate.member_indices.begin()+first;
                const auto end=candidate.member_indices.end();
                std::sort(begin,end,[&](const auto& left,const auto& right) {
                    require(budget.charge(1,0,0));
                    return left.first<right.first;
                });
                for(auto it=begin+1;it!=end;++it) {
                    require(budget.charge(1,0,0));
                    if((it-1)->first==it->first) throw Failure{Status::Error};
                }
            }
            // compile의 기존 ordered NodeId map을 compact 역색인으로 보존한다.
            // 별도 layout 간 동일 Arena node 재매핑에 전체 model_nodes 선형 조회가 필요 없다.
            reserve(candidate.model_index,index.size(),budget);
            for(const auto& entry:index) {
                require(budget.charge(1,1,0));
                candidate.model_index.emplace_back(entry.first,entry.second);
            }

            // ID는 성공 후보에만 부여하며 재사용/overflow를 허용하지 않는다.
            // std::make_shared 제어 블록 overhead는 작업 바이트의 보증 범위가 아니다.
            require(budget.charge(1,0,sizeof(State)));
            auto state=std::make_shared<State>(std::move(candidate));
            state->layout_id=next_identity();
            state->revision=1;
            out.state_=std::move(state);
            return Status::Ok;
        } catch (const Failure& failure) {
            return failure.status;
        } catch (const std::bad_alloc&) {
            return Status::NoMemory;
        } catch (const std::overflow_error&) {
            return Status::LimitExceeded;
        } catch (const std::length_error&) {
            return Status::LimitExceeded;
        } catch (...) {
            return Status::Error;
        }
    }

Status ValueLayout::resolve_declared(MemberId member,LayoutAddress& out) const noexcept {
        if (!state_) return Status::Precondition;
        std::size_t slot=0;
        const auto status=find_member_slot(state_->resolved_root,member,slot);
        if(status==Status::Ok) out={state_->layout_id,state_->resolved_root,static_cast<std::uint32_t>(slot)};
        return status;
    }

Status ValueLayout::resolve_alias(std::uint32_t& index,OperationBudget& budget) const noexcept {
        if(!state_)return Status::Precondition;
        const auto& nodes=state_->nodes;
        if(index>=nodes.size())return Status::InvalidArgument;
        auto candidate=index;
        std::size_t edges=0;
        while(nodes[candidate].related){
            const auto st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
            const auto next=*nodes[candidate].related;
            // 발행된 layout은 검증된 alias DAG다. 손상된 edge는 추정하지 않는다.
            if(nodes[candidate].kind!=Kind::Alias || next>=nodes.size() || ++edges>=nodes.size())
                return Status::Error;
            candidate=next;
        }
        if(nodes[candidate].kind==Kind::Alias)return Status::Error;
        index=candidate;
        return Status::Ok;
    }

Status ValueLayout::resolve_structure_member(std::uint32_t node,MemberId id,OperationBudget& budget,
                                    LayoutAddress& out) const noexcept {
        const auto resolved=resolve_alias(node,budget);
        if(resolved!=Status::Ok)return resolved;
        const auto& structure=state_->nodes[node];
        if(structure.kind!=Kind::Structure)return Status::Unsupported;
        std::size_t slot=0;
        const auto status=find_member_slot(node,id,slot,&budget,0);
        if(status==Status::Ok) out={state_->layout_id,node,static_cast<std::uint32_t>(slot)};
        return status;
    }

Status ValueLayout::structure_member_declaration(LayoutAddress address,OperationBudget& budget,
                                        LayoutMemberDeclaration& out) const noexcept {
        if(!state_)return Status::Precondition;
        if(address.layout_id!=state_->layout_id || address.node>=state_->nodes.size())
            return Status::InvalidArgument;
        if(state_->nodes[address.node].kind!=Kind::Structure)return Status::Unsupported;
        const auto& sites=state_->member_sites[address.node];
        if(address.slot>=sites.size())return Status::InvalidArgument;
        const auto st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
        const auto& site=sites[address.slot];
        out={state_->model.related(site.owner),site.index};
        return Status::Ok;
    }

Status ValueLayout::find_member_slot(std::uint32_t node,MemberId id,std::size_t& out,
                            OperationBudget* budget,std::size_t items) const noexcept {
        const auto first=state_->member_offsets[node],last=state_->member_offsets[node+1];
        if(budget) {
            const auto status=budget->charge(binary_lookup_steps(last-first),items,0);
            if(status!=Status::Ok) return status;
        }
        if(first==last) return Status::NotFound;
        const auto begin=state_->member_indices.begin()+first,end=state_->member_indices.begin()+last;
        // A contiguous ID run can start anywhere. Verify the predicted
        // key before using its slot; sparse and inherited IDs still work.
        if(id>=begin->first){
            const auto offset=id-begin->first;
            if(offset<last-first && begin[offset].first==id){
                out=begin[offset].second;
                return Status::Ok;
            }
        }
        const auto found=std::lower_bound(begin,end,id,
            [](const auto& entry,MemberId member){return entry.first<member;});
        if(found==end || found->first!=id) return Status::NotFound;
        out=found->second;return Status::Ok;
    }

Status ValueLayout::find_model_node(NodeId node,std::uint32_t& out,OperationBudget& budget) const noexcept {
        const auto& entries=state_->model_index;
        const auto status=budget.charge(binary_lookup_steps(entries.size()),1,0);
        if(status!=Status::Ok) return status;
        const auto found=std::lower_bound(entries.begin(),entries.end(),node,
            [](const auto& entry,NodeId id){return entry.first<id;});
        if(found==entries.end() || found->first!=node) return Status::InvalidArgument;
        out=found->second;return Status::Ok;
    }

void ValueLayout::require(Status status) {
        if (status!=Status::Ok) throw Failure{status};
    }

std::uint32_t ValueLayout::checked_index(std::size_t value) {
        if (value>(std::numeric_limits<std::uint32_t>::max)())
            throw Failure{Status::LimitExceeded};
        return static_cast<std::uint32_t>(value);
    }

std::uint64_t ValueLayout::next_identity() {
        static std::atomic<std::uint64_t> next{1};
        auto current=next.load(std::memory_order_relaxed);
        for (;;) {
            if (current==(std::numeric_limits<std::uint64_t>::max)())
                throw Failure{Status::LimitExceeded};
            if (next.compare_exchange_weak(current,current+1,std::memory_order_relaxed))
                return current;
        }
    }

} // namespace dds::xtypes::detail
