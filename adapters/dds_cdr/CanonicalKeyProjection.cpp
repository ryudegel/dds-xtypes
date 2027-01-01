// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include "CanonicalKeyProjection.hpp"
#include <algorithm>
#include <string_view>

namespace dds::xtypes::detail {

Status CanonicalKeyProjection::lower(const ValueLayout& layout,std::size_t byte_limit,OperationBudget& budget,
                        CanonicalKeyProjection& out) noexcept {
        if(!layout || !byte_limit)return Status::InvalidArgument;
        SerializationIR ir;
        const auto st=SerializationIR::lower_native(layout,budget,ir);
        return st==Status::Ok?lower(ir,byte_limit,budget,out):st;
    }

Status CanonicalKeyProjection::lower(const SerializationIR& ir,std::size_t byte_limit,OperationBudget& budget,
                        CanonicalKeyProjection& out) noexcept {
        const auto layout=ir.layout();
        if(!ir || !byte_limit)return Status::InvalidArgument;
        if(!layout)return Status::Unsupported;
        try {
            auto st=budget.charge(1,0,sizeof(State));if(st!=Status::Ok)return st;
            auto next=std::make_shared<State>();next->layout=layout;next->source_ir=ir;next->byte_limit=byte_limit;
            st=append_structure(ir,ir.root(),0,budget,*next);
            if(st==Status::Unsupported){
                std::vector<Entry>().swap(next->entries);
                next->variable=false;
                st=lower_graph(ir,budget,*next);
                if(st!=Status::Ok)return st;
                CanonicalKeyProjection result;result.state_=std::move(next);
                out=std::move(result);return Status::Ok;
            }
            if(st!=Status::Ok)return st;
            cdr::CdrSizeCalculator size(cdr::CdrVersion::XCDR2,(std::numeric_limits<std::size_t>::max)());
            for(const auto& e:next->entries){
                st=budget.charge(1,1,0);if(st!=Status::Ok)return st;
                if(e.leaf){
                    st=e.leaf.advance_size(size,e.max_units);if(st!=Status::Ok)return st;
                }
            }
            // 실행 scratch cap을 canonical schema maximum 산정에 사용하지 않는다.
            next->maximum=size.size();
            CanonicalKeyProjection value;value.state_=std::move(next);out=std::move(value);return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }

// Only the selected closure is lowered. Non-key sample representations and
// non-key payloads do not participate in the canonical shape or its maximum.
Status CanonicalKeyProjection::lower_graph(const SerializationIR& ir,OperationBudget& budget,State& state) {
    const auto& l=*state.layout.state_;
    const auto root=ir.root();
    const auto& arena=*l.model.arena();
    const auto root_kind=l.nodes.at(root).kind;
    if(root_kind==Kind::Union){
        if(!arena.union_discriminator_is_key(l.model_nodes[root]))return Status::Ok;
    }else if(root_kind!=Kind::Structure)return Status::Unsupported;
    const auto count=ir.entry_count();
    const auto max=(std::numeric_limits<std::size_t>::max)();
    if(count!=l.nodes.size() || count>(max-sizeof(WirePlan::State))/sizeof(WirePlan::Entry))
        return Status::LimitExceeded;
    auto st=budget.charge(count,count,sizeof(WirePlan::State)+count*sizeof(WirePlan::Entry));
    if(st!=Status::Ok)return st;
    auto plan=std::make_shared<WirePlan::State>();
    plan->ir=ir;
    plan->profile={cdr::Endianness::BIG,state.byte_limit,max,cdr::CdrVersion::XCDR2};
    plan->entries.resize(count);
    const auto build=[&](const auto& self,std::uint32_t index,std::size_t depth)->Status {
        if(depth>=max_depth || depth>=budget.remaining().depth)return Status::BudgetExceeded;
        auto rc=budget.charge(1,1,0);if(rc!=Status::Ok)return rc;
        auto& e=plan->entries.at(index);
        if(e.kind!=Kind::None)return Status::Ok;
        const auto& node=l.nodes[index];
        e.kind=node.kind;
        if(e.kind==Kind::Map || e.kind==Kind::Bitset)return Status::Unsupported;
        if(e.kind==Kind::Array || e.kind==Kind::Sequence){
            rc=WirePlan::compile_collection(ir,l.nodes,e.kind,node.element,node.key,node.bound,plan->profile,e);
            if(rc!=Status::Ok)return rc;
            if(e.kind==Kind::Sequence && !node.bound)state.unbounded=true;
            return self(self,*e.element,depth+1);
        }
        if(e.kind!=Kind::Structure && e.kind!=Kind::Union){
            if((e.kind==Kind::String8 || e.kind==Kind::String16) && !node.bound)state.unbounded=true;
            auto leaf_profile=plan->profile;
            leaf_profile.max_bytes=max;
            return PrimitiveWirePlan::compile_node(state.layout,index,leaf_profile,budget,e.leaf);
        }
        // All aggregates use PLAIN_CDR2 even if sample encoding is mutable.
        const bool structure=e.kind==Kind::Structure;
        if(!structure){
            if(!node.discriminator)return Status::Error;
            const auto edge=ir.entry(*node.discriminator);if(!edge)return Status::Error;
            e.discriminator=edge->resolved;
            rc=self(self,*e.discriminator,depth+1);if(rc!=Status::Ok)return rc;
            e.discriminator_only=arena.union_discriminator_is_key(l.model_nodes[index]);
            if(e.discriminator_only)return Status::Ok;
        }
        rc=WirePlan::reserve_members(e,node.slots.size(),false,budget);if(rc!=Status::Ok)return rc;
        const bool keyed=structure && std::any_of(node.slots.begin(),node.slots.end(),
            [](const auto& slot){return slot.key;});
        for(std::size_t j=0;j<node.slots.size();++j){
            const auto& slot=node.slots[j];
            if(keyed && !slot.key)continue;
            const auto& site=l.member_sites[index][j];
            const auto& owner=arena.at(site.owner);
            if(structure){
                const auto& m=std::get<StructSpec>(owner).members.at(site.index);
                if(m.non_serialized)continue;
                if(m.optional)return Status::Unsupported;
            }else{
                const auto& cases=std::get<UnionSpec>(owner).branches.at(site.index).cases;
                if(cases.labels.empty() && !arena.union_default_reachable(l.model_nodes[index]))continue;
            }
            rc=WirePlan::append_member(ir,e,{state.layout.identity(),index,slot.slot},
                                       slot.member,slot.child,false,false,true);
            if(rc!=Status::Ok)return rc;
            rc=self(self,e.members.back().child,depth+1);if(rc!=Status::Ok)return rc;
        }
        if(structure)std::sort(e.members.begin(),e.members.end(),[&](const auto& a,const auto& b){
            if(budget.charge(1,0,0)!=Status::Ok)throw BudgetFailure{};
            return a.id<b.id;
        });
        return Status::Ok;
    };
    try{st=build(build,root,0);}catch(const BudgetFailure&){return Status::BudgetExceeded;}
    if(st!=Status::Ok)return st;
    state.graph.state_=std::move(plan);
    if(!state.unbounded){
        GraphSizeBound proof;
        st=GraphMaximum::prove(state.graph,budget,proof);if(st!=Status::Ok)return st;
        if(proof.knowledge!=GraphSizeBound::Knowledge::Exact)return Status::Unsupported;
        state.maximum=proof.bytes;
    }
    return Status::Ok;
}

Status CanonicalKeyProjection::append_structure(const SerializationIR& ir,std::uint32_t node,std::size_t depth,
                                   OperationBudget& budget,State& state) {
        if(depth>=max_depth || depth>=budget.remaining().depth)return Status::BudgetExceeded;
        const auto& l=*state.layout.state_;
        if(l.nodes[node].kind!=Kind::Structure)return Status::Unsupported;
        // ValueLayout already flattens base-first slots and preserves the
        // declaration owner. Apply the same key selection and size rules at
        // every depth, independent of where a member was declared.
        const auto& slots=l.nodes[node].slots;
        if(slots.size()>(std::numeric_limits<std::size_t>::max)()/sizeof(std::size_t))return Status::LimitExceeded;
        auto st=budget.charge(slots.size(),slots.size(),slots.size()*sizeof(std::size_t));
        if(st!=Status::Ok)return st;
        std::vector<std::size_t> selected;
        selected.reserve(slots.size());
        for(std::size_t i=0;i<slots.size();++i)if(slots[i].key)selected.push_back(i);
        // 루트 keyless 상태와 선택된 nested type에 key가 없는 경우는 다르다.
        // 후자는 §7.6.8의 모든 멤버를 유지하고 각 깊이의 MemberId 순서로 넣는다.
        if(selected.empty() && depth){
            if(slots.empty())return Status::Unsupported;
            st=budget.charge(slots.size(),0,0);if(st!=Status::Ok)return st;
            for(std::size_t i=0;i<slots.size();++i)selected.push_back(i);
        }
        try{
            std::sort(selected.begin(),selected.end(),[&](std::size_t a,std::size_t b){
                if(budget.charge(1,0,0)!=Status::Ok)throw BudgetFailure{};
                return slots[a].member<slots[b].member;
            });
        }catch(const BudgetFailure&){return Status::BudgetExceeded;}

        for(const auto i:selected){
            const auto& slot=slots[i];const auto& site=l.member_sites[node][i];
            const auto& m=std::get<StructSpec>(l.model.arena()->at(site.owner)).members.at(site.index);
            if(m.optional || m.non_serialized || m.try_construct!=TryConstruct::Discard)
                return Status::Unsupported;
            const auto edge=ir.entry(slot.child);if(!edge)return Status::Error;
            const auto child=edge->resolved;
            const auto kind=l.nodes[child].kind;
            PrimitiveWirePlan leaf;
            std::size_t max_units=1;
            if(kind!=Kind::Structure){
                const bool text=kind==Kind::String8 || kind==Kind::String16;
                if(text){
                    const auto bound=l.nodes[child].bound;
                    const auto wire_length=(std::numeric_limits<std::uint32_t>::max)();
                    // 선언 bound가 UTF-8 octet 또는 UTF-16 unit 기준으로
                    // 유한하며 Core length에 담길 때만 canonical 최대를 채택한다.
                    if(!bound || bound>(kind==Kind::String8?wire_length-1:wire_length/2))
                        return Status::Unsupported;
                    max_units=static_cast<std::size_t>(bound);
                    state.variable=true;
                }else if(kind==Kind::Array || kind==Kind::Sequence){
                    const auto element=l.nodes[child].element;
                    if(!element)return Status::Error;
                    const auto item=ir.entry(*element);
                    if(!item)return Status::Error;
                    if(!is_primitive(l.nodes[item->resolved].kind))return Status::Unsupported;
                    const auto bound=l.nodes[child].bound;
                    if(!bound || bound>(std::numeric_limits<std::uint32_t>::max)())return Status::Unsupported;
                    max_units=static_cast<std::size_t>(bound);
                    if(kind==Kind::Sequence)state.variable=true;
                }else if(kind!=Kind::Enum && kind!=Kind::Bitmask && !is_primitive(kind))return Status::Unsupported;
                const BarePrimitiveProfile profile{cdr::Endianness::BIG,
                    (std::numeric_limits<std::size_t>::max)(),max_units,cdr::CdrVersion::XCDR2};
                st=PrimitiveWirePlan::compile_node(state.layout,child,profile,budget,leaf);if(st!=Status::Ok)return st;
                if(leaf.collection() && !is_primitive(leaf.element()))return Status::Unsupported;
            }
            st=budget.charge(1,0,sizeof(Entry));if(st!=Status::Ok)return st;
            state.entries.push_back({m.id,{state.layout.identity(),node,slot.slot},std::move(leaf),depth,max_units,child});
            if(kind==Kind::Structure){
                st=append_structure(ir,child,depth+1,budget,state);if(st!=Status::Ok)return st;
            }
        }
        return Status::Ok;
    }

template<class Visitor>
Status BoundKeyHash::visit(const CanonicalKeyProjection::State& projection,const ConstBoundAccess& access,
                        OperationBudget& budget,Visitor&& visitor) {
        std::array<std::uint64_t,CanonicalKeyProjection::max_depth> parent{};
        auto root_status=access.root_instance(parent.front());
        if(root_status!=Status::Ok)return root_status;
        std::size_t available_depth=0;
        // 정렬된 nested projection은 같은 revision의 실제 child instance/node만 사용한다.
        // 이전 sibling의 stack entry를 잘못 재사용하지 않도록 활성 깊이도 확인한다.
        for(const auto& e:projection.entries){
            if(e.depth>=parent.size() || e.depth>available_depth)return Status::Error;
            available_depth=e.depth;
            if(!e.leaf){
                if(e.depth+1>=parent.size())return Status::Error;
                std::optional<ConstBoundAccess::ChildLocation> child;
                const auto st=access.resolve_child_location(parent[e.depth],e.address,child,budget);
                if(st!=Status::Ok)return st;
                if(!child)return Status::NotFound;
                if(child->node!=e.child_node)return Status::Error;
                parent[e.depth+1]=child->instance;
                available_depth=e.depth+1;
            }else if(e.leaf.collection()){
                std::optional<ConstBoundAccess::ChildLocation> child;
                auto st=access.resolve_child_location(parent[e.depth],e.address,child,budget);
                if(st!=Status::Ok)return st;
                if(!child)return Status::NotFound;
                if(child->node!=e.child_node)return Status::Error;
                std::size_t count=0;
                st=access.collection_count(child->instance,count,budget);if(st!=Status::Ok)return st;
                if(count>e.max_units || (!e.leaf.sequence() && count!=e.leaf.extent()))return Status::Error;
                st=visitor(e,ValueInput{},child->instance,count);if(st!=Status::Ok)return st;
            }else{
                ValueInput value{};
                auto st=access.read_slot(parent[e.depth],e.address,value,budget);if(st!=Status::Ok)return st;
                st=visitor(e,value,0,0);if(st!=Status::Ok)return st;
            }
        }
        return Status::Ok;
    }

Status BoundKeyHash::calculate(const NativeData& sample,OperationBudget& budget,KeyHash& out)const noexcept {
        if(!projection_)return Status::Precondition;
        try{
            const auto& p=*projection_.state_;
            ConstBoundAccess access;auto st=sample.bind_read(p.layout,access);if(st!=Status::Ok)return st;
            std::size_t measured=p.maximum;
            if(p.graph){
                st=GraphSizer(p.graph,access,budget).measure(measured);
                if(st!=Status::Ok)return st;
            }else if(p.variable){
                // 같은 immutable read binding의 실제 길이를 먼저 잰 뒤 정확한
                // scratch만 예약한다. 작은 값은 큰 schema에서도 cap 안에 들어갈 수 있다.
                cdr::CdrSizeCalculator size(cdr::CdrVersion::XCDR2,p.byte_limit);
                st=visit(p,access,budget,[&](const auto& e,const ValueInput& value,std::uint64_t,std::size_t count){
                    if(e.leaf.collection())return e.leaf.advance_size(size,count);
                    const auto units=!e.leaf.text()?std::size_t{1}:
                        e.leaf.element()==Kind::String8?std::get<std::string>(value.scalar).size():
                                                       std::get<std::u16string>(value.scalar).size();
                    return e.leaf.advance_size(size,units);
                });
                if(st!=Status::Ok)return st;
                measured=size.size();
            }
            if(measured>p.byte_limit)return Status::LimitExceeded;
            if(!p.unbounded && measured>p.maximum)return Status::Error;
            st=budget.charge(1,0,measured);if(st!=Status::Ok)return st;
            cdr::CdrBuffer buffer(cdr::CdrVersion::XCDR2,cdr::Endianness::BIG,measured);
            if(!buffer.reserve_output(measured))return Status::LimitExceeded;
            if(p.graph)st=GraphWriter(p.graph,access,budget).write(buffer);
            else st=visit(p,access,budget,[&](const auto& e,const ValueInput& value,std::uint64_t instance,std::size_t count){
                if(e.leaf.collection())
                    return PrimitiveBlockCodec::write_collection(buffer,access,instance,count,e.leaf,
                                                                  e.leaf.limit(),e.leaf.sequence(),budget);
                return PrimitiveScalarCodec::write(buffer,e.leaf,value)?Status::Ok:Status::Error;
            });
            if(st!=Status::Ok)return st;
            const auto actual=buffer.input_size();
            if(actual!=measured)return Status::Error;
            st=budget.charge(1,0,actual);if(st!=Status::Ok)return st;
            const auto* bytes=reinterpret_cast<const char*>(buffer.input_data());
            // 모드는 schema 최대, digest/padding의 입력은 이 표본의 실제 bytes다.
            const auto next=finish_key_hash(std::string_view(bytes,actual),
                declared_maximum(),p.byte_limit);
            out=next;return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }

} // namespace dds::xtypes::detail
