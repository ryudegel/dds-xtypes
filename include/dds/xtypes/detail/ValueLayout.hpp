#pragma once
#include "OperationBudget.hpp"
#include "TypeView.hpp"
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <memory>
#include <memory_resource>
#include <new>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {

// Layout 주소는 특정 immutable layout 안에서만 유효하다.
// node/slot은 TypeArena NodeId 및 DDS MemberId와 동일한 번호 체계가 아니다.
struct LayoutAddress { std::uint64_t layout_id; std::uint32_t node; std::uint32_t slot; };
struct LayoutMemberDeclaration {TypeRef owner;std::size_t index=0;};
struct LayoutSlot {
    MemberId member;
    std::uint32_t declaration_index,slot,child;
    bool optional,key;
};
struct BitfieldSlot { MemberId member; std::uint32_t offset,width; Kind holder; };
struct LayoutNode {
    Kind kind=Kind::None;
    std::vector<LayoutSlot> slots;
    std::vector<BitfieldSlot> bitfields;
    std::vector<std::uint32_t> dimensions;
    std::uint64_t bound=0;
    std::optional<std::uint32_t> element,key,discriminator,related;
};

/**
 * @brief 하나의 기존 TypeRef로부터 접근용 불변 배치 그래프를 구성한다.
 * @note TypeArena의 선언/metadata가 원본 권한이며 Layout은 값 저장 계획만 보유한다.
 *       동일 Arena 노드를 한 번만 등록하며 재귀 참조는 인덱스로 연결한다.
 *       타입의 유효한 표현과 실제 NativeData 생성/와이어 지원은 별개다.
 */
class ValueLayout final {
public:
    ValueLayout() noexcept=default;

    /**
     * @brief 도달 가능한 값 타입의 배치 계획을 구성하고 성공 시에만 out을 교체한다.
     * @param type 검증되어 발행된 TypeRef
     * @param budget 전체 호출의 누적 작업량 (실패 시에도 성공 차감은 유지)
     * @param out 결과 layout; 실패하면 기존 handle을 보존
     * @return Ok, InvalidArgument, Unsupported, BudgetExceeded, LimitExceeded,
     *         NoMemory 또는 Error
     * @note 그래프는 반복 순회하므로 재귀 타입을 값 인스턴스로 전개하지 않는다.
     *       Bitset은 native 위치 접근용 extent만 기록하며 MemberId 및 annotation 값 타입은 미지원.
     */
    static Status compile(const TypeRef& type,OperationBudget& budget,ValueLayout& out) noexcept {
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
                const auto found=index.find(source);
                if (found!=index.end()) return found->second;
                const auto number=checked_index(candidate.model_nodes.size());
                prepare_append(candidate.model_nodes,budget);
                index.emplace(source,number);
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
                        const auto id=member.get_id();
                        const auto declared=member.get_type();
                        if (!id || !declared) throw Failure{Status::InsufficientInformation};
                        const auto slot=checked_index(node.slots.size());
                        const auto ordinal=checked_index(member.index());
                        if (ordinal!=slot) throw Failure{Status::Error};
                        bool optional=false,key=false;
                        if (node.kind==Kind::Structure) {
                            const auto owner=member.declaring_type();
                            const auto& declaration=std::get<StructSpec>(owner.spec()).members.at(member.site().index);
                            optional=declaration.optional;
                            key=declaration.key;
                        }
                        const auto child=intern(declared.node());
                        prepare_append(node.slots,budget);
                        node.slots.push_back({*id,ordinal,slot,child,optional,key});
                        prepare_append(sites,budget);
                        sites.push_back({member.site().node,member.site().index});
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

    /**
     * @brief root 선언의 멤버 ID를 해당 layout의 dense slot 주소로 변환한다.
     * @note alias는 해소하지만 ID 및 선언 순서는 변경하지 않는다.
     *       Union discriminator는 별도 selector이며 branch slot으로 만들지 않는다.
     *       실패 시 out은 변경하지 않는다.
     */
    Status resolve_declared(MemberId member,LayoutAddress& out) const noexcept {
        if (!state_) return Status::Precondition;
        std::size_t slot=0;
        const auto status=find_member_slot(state_->resolved_root,member,slot);
        if(status==Status::Ok) out={state_->layout_id,state_->resolved_root,static_cast<std::uint32_t>(slot)};
        return status;
    }

    // 어느 구조체 node에서 보는 MemberId인지 명시한다. alias가 있으면 동일 layout 안에서만 해소한다.
    // 결과는 layout slot이며, 해당 값 instance에 실제로 접근할 수 있는지는 DAT가 따로 검사한다.
    Status resolve_structure_member(std::uint32_t node,MemberId id,OperationBudget& budget,
                                    LayoutAddress& out) const noexcept {
        if(!state_)return Status::Precondition;
        if(node>=state_->nodes.size())return Status::InvalidArgument;
        while(state_->nodes[node].related){
            const auto st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
            node=*state_->nodes[node].related;
        }
        const auto& structure=state_->nodes[node];
        if(structure.kind!=Kind::Structure)return Status::Unsupported;
        std::size_t slot=0;
        const auto status=find_member_slot(node,id,slot,&budget,0);
        if(status==Status::Ok) out={state_->layout_id,node,static_cast<std::uint32_t>(slot)};
        return status;
    }

    // 현재 layout의 구조체 slot에서 실제 선언 type과 local index를 조회한다.
    // 전달된 숫자 주소가 다른 layout을 가리키거나 slot이 없으면 출력을 유지한다.
    Status structure_member_declaration(LayoutAddress address,OperationBudget& budget,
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

    // 복사된 handle은 동일 불변 layout과 TypeRef를 공유한다.
    TypeRef model_type() const noexcept { return state_?state_->model:TypeRef{}; }
    std::uint64_t identity() const noexcept { return state_?state_->layout_id:0; }
    std::uint32_t root() const noexcept { return state_?state_->root:0; }
    // 동일 Kind만으로 선언 provenance를 판단하지 않는다.
    // 원래 arena/metadata snapshot 및 해당 layout node의 원본 NodeId가 모두 같아야 한다.
    bool matches_declared_node(std::uint32_t node,const TypeRef& declared) const noexcept {
        return state_ && declared && node<state_->model_nodes.size() &&
            state_->model.arena()==declared.arena() &&
            state_->model.metadata()==declared.metadata() &&
            state_->model_nodes[node]==declared.node();
    }
    // 임시 handle에서 raw vector를 빌릴 수 없다. lvalue의 snapshot 수명 내에서만 사용한다.
    const std::vector<LayoutNode>* nodes() const & noexcept { return state_?&state_->nodes:nullptr; }
    const std::vector<LayoutNode>* nodes() const && =delete;
    explicit operator bool() const noexcept {return bool(state_);}

private:
    friend class NativeData;
    friend class BindingDataReference;
    friend class FinalAggregatePlan;
    friend class WirePlan;
    friend class NativeSchema;
    friend class CanonicalKeyProjection;
    struct State {
        TypeRef model;
        std::uint64_t layout_id=0,revision=0;
        std::uint32_t root=0,resolved_root=0;
        std::vector<LayoutNode> nodes;
        // layout index -> 원래 Arena node. NativeData는 이후 이 provenance로
        // 선언 기본값/유효 범위를 조회한다. 독립적인 의미 모델을 만들지 않는다.
        std::vector<NodeId> model_nodes;
        // 동일 layout node/slot 순서의 원본 선언 위치. 기본값/범위 정보는 복제하지 않는다.
        std::vector<std::vector<MemberDefaultSite>> member_sites;
        std::vector<std::size_t> member_offsets;
        std::vector<std::pair<MemberId,std::uint32_t>> member_indices;
        std::vector<std::pair<NodeId,std::uint32_t>> model_index;
    };
    // resolved node의 MemberId 역색인 공통 경로. budget이 있는 호출은 비교 상한을 먼저 차감한다.
    Status find_member_slot(std::uint32_t node,MemberId id,std::size_t& out,
                            OperationBudget* budget=nullptr,std::size_t items=1) const noexcept {
        const auto first=state_->member_offsets[node],last=state_->member_offsets[node+1];
        if(budget) {
            const auto status=budget->charge(lookup_steps(last-first),items,0);
            if(status!=Status::Ok) return status;
        }
        if(first==last) return Status::NotFound;
        const auto begin=state_->member_indices.begin()+first,end=state_->member_indices.begin()+last;
        const auto found=std::lower_bound(begin,end,id,
            [](const auto& entry,MemberId member){return entry.first<member;});
        if(found==end || found->first!=id) return Status::NotFound;
        out=found->second;return Status::Ok;
    }
    static std::size_t lookup_steps(std::size_t count) noexcept {
        std::size_t steps=1;
        for(;count;count/=2) ++steps;
        return steps;
    }
    Status find_model_node(NodeId node,std::uint32_t& out,OperationBudget& budget) const noexcept {
        const auto& entries=state_->model_index;
        const auto status=budget.charge(lookup_steps(entries.size()),1,0);
        if(status!=Status::Ok) return status;
        const auto found=std::lower_bound(entries.begin(),entries.end(),node,
            [](const auto& entry,NodeId id){return entry.first<id;});
        if(found==entries.end() || found->first!=node) return Status::InvalidArgument;
        out=found->second;return Status::Ok;
    }
    struct Failure { Status status; };
    static void require(Status status) {
        if (status!=Status::Ok) throw Failure{status};
    }
    static std::uint32_t checked_index(std::size_t value) {
        if (value>(std::numeric_limits<std::uint32_t>::max)())
            throw Failure{Status::LimitExceeded};
        return static_cast<std::uint32_t>(value);
    }

    // 임시 map/상속 chain은 실제 allocator 요청을 차감하고 deallocate 때
    // 작업량을 환불하지 않는다. resource는 compile 스코프 밖으로 나가지 않는다.
    class WorkResource final : public std::pmr::memory_resource {
    public:
        explicit WorkResource(OperationBudget& budget) noexcept : budget_(budget) {}
    private:
        void* do_allocate(std::size_t bytes,std::size_t alignment) override {
            require(budget_.charge(0,0,bytes));
            return std::pmr::new_delete_resource()->allocate(bytes,alignment);
        }
        void do_deallocate(void* ptr,std::size_t bytes,std::size_t alignment) override {
            std::pmr::new_delete_resource()->deallocate(ptr,bytes,alignment);
        }
        bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
            return this==&other;
        }
        OperationBudget& budget_;
    };

    // std::vector 계약을 유지하되 명시 reserve 요청과 기존 원소 이동 작업을
    // 먼저 차감한다. stdlib 내부 over-allocation/RSS의 hard cap은 아니다.
    template<class T>
    static void reserve(std::vector<T>& values,std::size_t count,OperationBudget& budget) {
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
    static void prepare_append(std::vector<T>& values,OperationBudget& budget) {
        if (values.size()<values.capacity()) return;
        const auto cap=values.capacity();
        const auto maximum=values.max_size();
        if (cap>=maximum) throw Failure{Status::LimitExceeded};
        const auto next=cap==0?std::size_t{1}:(cap>maximum-cap?maximum:cap*2);
        reserve(values,next,budget);
    }

    // 한 제품 내부의 프로세스-local layout ID. wire ID/TypeIdentifier가 아니다.
    // 최종 단일 라이브러리 packaging에서 DSO별 중복 권한 방지 검증이 필요하다.
    static std::uint64_t next_identity() {
        static std::atomic<std::uint64_t> next{1};
        auto current=next.load(std::memory_order_relaxed);
        for (;;) {
            if (current==(std::numeric_limits<std::uint64_t>::max)())
                throw Failure{Status::LimitExceeded};
            if (next.compare_exchange_weak(current,current+1,std::memory_order_relaxed))
                return current;
        }
    }
    std::shared_ptr<const State> state_;
};

} // namespace dds::xtypes::detail
