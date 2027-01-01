// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/NativeSchema.hpp>
#include <algorithm>
#include <limits>

namespace dds::xtypes::detail {
namespace {
template<class Entries,class Less>
Status order_schema_entries(Entries& entries,Less less,OperationBudget& budget) {
    const auto n=entries.size();
    if(n<2)return Status::Ok;
    auto st=budget.charge(n-1,0,0);if(st!=Status::Ok)return st;
    if(std::is_sorted(entries.begin(),entries.end(),less))return Status::Ok;
    // Conservative logical sorting cost, independent of the STL implementation.
    const auto factor=2*binary_lookup_steps(n);
    if(n>(std::numeric_limits<std::size_t>::max)()/factor)return Status::BudgetExceeded;
    st=budget.charge(n*factor,0,0);if(st!=Status::Ok)return st;
    std::sort(entries.begin(),entries.end(),less);
    return Status::Ok;
}
}

Status NativeSchema::from_type(const TypeRef& source,OperationBudget& budget,WireSchema& out) noexcept {
        ValueLayout layout;
        const auto st=ValueLayout::compile(source,budget,layout);
        return st==Status::Ok?from_layout(layout,budget,out):st;
    }

Status NativeSchema::from_layout(const ValueLayout& layout,OperationBudget& budget,WireSchema& out) noexcept {
        if(!layout)return Status::InvalidArgument;
        try{
            const auto& state=*layout.state_;
            const auto metadata=state.model.metadata();
            auto st=WireSchema::charge_nodes(state.nodes.size(),budget);if(st!=Status::Ok)return st;
            std::vector<WireSchemaNode> nodes;
            nodes.reserve(state.nodes.size());
            for(std::size_t i=0;i<state.nodes.size();++i){
                const auto& input=state.nodes[i];
                const auto& spec=state.model.arena()->at(state.model_nodes[i]);
                WireSchemaNode node;
                node.kind=input.kind;node.related=input.related;node.element=input.element;node.key=input.key;
                // Native의 선언 bound/flags만 사용한다. 실행 cap과 source에 없는 evidence는 채우지 않는다.
                if(const auto* text=std::get_if<StringSpec>(&spec))node.bound=text->bound;
                else if(const auto* seq=std::get_if<SequenceSpec>(&spec)){
                    node.bound=seq->bound;node.element_flags=flags(seq->element_flags);
                }else if(const auto* array=std::get_if<ArraySpec>(&spec)){
                    st=budget.charge(input.dimensions.size(),0,input.dimensions.size()*sizeof(std::uint32_t));
                    if(st!=Status::Ok)return st;
                    node.dimensions=input.dimensions;node.element_flags=flags(array->element_flags);
                }else if(const auto* map=std::get_if<MapSpec>(&spec)){
                    node.bound=map->bound;node.element_flags=flags(map->element_flags);node.key_flags=flags(map->key_flags);
                }else if(const auto* enumeration=std::get_if<EnumSpec>(&spec)){
                    node.bit_bound=static_cast<std::uint16_t>(enumeration->bound);
                    node.enumerated_ext=enumeration->ext;
                    // 같은 native arena에서 보존한 explicit/bare opt-in만 COMP로 전달한다.
                    if(metadata && metadata->parts().builtin){
                        st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
                        node.enum_ignore_literal_names=metadata->parts().builtin->enum_policy(state.model_nodes[i]).ignore();
                    }
                    // 기본 literal 탐색도 실제 선언 개수만큼 선차감한다.
                    st=budget.charge(enumeration->literals.size(),0,0);if(st!=Status::Ok)return st;
                    node.enum_default_value=enumeration->literals[default_literal_index(enumeration->literals)].value;
                    for(const auto& literal:enumeration->literals){
                        st=enumerated_entry(node,literal.value,literal.is_default?std::uint16_t{0x40}:std::uint16_t{0},
                            literal.name,budget);if(st!=Status::Ok)return st;
                    }
                }else if(const auto* mask=std::get_if<BitmaskSpec>(&spec)){
                    node.bit_bound=static_cast<std::uint16_t>(mask->bound);node.enumerated_ext=mask->ext;
                    for(const auto& flag:mask->flags){
                        st=enumerated_entry(node,static_cast<std::int32_t>(flag.position),0,flag.name,budget);
                        if(st!=Status::Ok)return st;
                    }
                }else if(std::holds_alternative<BitsetSpec>(spec)){
                    // Native bitset의 선언 extent와 상속된 절대 위치를 같은 Arena에서 취득.
                    st=project_bitset(*state.model.arena(),state.model_nodes[i],budget,node);
                    if(st!=Status::Ok)return st;
                }else if(const auto* structure=std::get_if<StructSpec>(&spec)){
                    const auto ext=structure->ext;
                    node.extensibility=ext==AggregateExt::Final?WireAggregateExt::Final:
                        ext==AggregateExt::Appendable?WireAggregateExt::Appendable:WireAggregateExt::Mutable;
                    const auto count=input.slots.size();
                    if(count>(std::numeric_limits<std::size_t>::max)()/sizeof(WireAggregateMember))
                        return Status::LimitExceeded;
                    st=budget.charge(count,count,count*sizeof(WireAggregateMember));if(st!=Status::Ok)return st;
                    node.members.reserve(count);
                    for(std::size_t j=0;j<count;++j){
                        const auto& site=state.member_sites[i][j];
                        const auto& member=std::get<StructSpec>(state.model.arena()->at(site.owner)).members.at(site.index);
                        if(member.non_serialized)continue;
                        st=budget.charge(1,0,member.name.size());if(st!=Status::Ok)return st;
                        const auto& slot=input.slots[j];
                        node.members.push_back({slot.member,slot.child,member.name,member.key,member.optional,
                            member.external,member.try_construct});
                        // MU의 차이를 원격 비교에서 양의 증거로 누락하지 않는다.
                        node.members.back().must_understand=member.must_understand;
                        node.members.back().source_declaration_index=slot.declaration_index;
                    }
                }else if(const auto* choice=std::get_if<UnionSpec>(&spec)){
                    const auto ext=choice->ext;
                    node.extensibility=ext==AggregateExt::Final?WireAggregateExt::Final:
                        ext==AggregateExt::Appendable?WireAggregateExt::Appendable:WireAggregateExt::Mutable;
                    node.discriminator=input.discriminator;
                    node.discriminator_try_construct=choice->discriminator_try_construct;
                    node.union_id_policy=choice->id_policy;
                    // 파생 union의 key는 선언 필드가 아닌 Arena의 상속 해소 결과다.
                    node.discriminator_key=state.model.arena()->union_discriminator_is_key(state.model_nodes[i]);
                    const auto count=input.slots.size();
                    if(count>(std::numeric_limits<std::size_t>::max)()/sizeof(WireAggregateMember))
                        return Status::LimitExceeded;
                    st=budget.charge(count,count,count*sizeof(WireAggregateMember));if(st!=Status::Ok)return st;
                    node.members.reserve(count);
                    for(std::size_t j=0;j<count;++j){
                        const auto& site=state.member_sites[i][j];
                        const auto& branch=std::get<UnionSpec>(state.model.arena()->at(site.owner)).branches.at(site.index);
                        const auto& slot=input.slots[j];
                        const auto labels=branch.cases.labels.size();
                        if(labels>(std::numeric_limits<std::size_t>::max)()/sizeof(std::uint64_t))
                            return Status::LimitExceeded;
                        st=budget.charge(labels,labels,labels*sizeof(std::uint64_t));
                        if(st!=Status::Ok)return st;
                        st=budget.charge(1,0,branch.name.size());if(st!=Status::Ok)return st;
                        WireAggregateMember member{slot.member,slot.child,branch.name,false,false,branch.external,
                            branch.try_construct};
                        member.source_declaration_index=slot.declaration_index;
                        // 현재 Arena는 union branch의 MU=true를 거부한다. 선언 값을 그대로 전달한다.
                        member.must_understand=branch.must_understand;
                        member.default_branch=branch.cases.is_default;
                        member.reachable=labels!=0 || (member.default_branch &&
                            state.model.arena()->union_default_reachable(state.model_nodes[i]));
                        member.labels.reserve(labels);
                        // Arena에서 유효화한 discriminator 라벨은 signed/unsigned
                        // 표기를 동일 64-bit 내부 키로 정규화할 수 있다.
                        for(const auto& label:branch.cases.labels)
                            member.labels.push_back(std::visit([](auto value){return static_cast<std::uint64_t>(value);},label));
                        node.members.push_back(std::move(member));
                    }
                }
                const auto by_value=[](const auto& a,const auto& b){return a.value<b.value;};
                st=order_schema_entries(node.enumerated,by_value,budget);
                if(st!=Status::Ok)return st;
                nodes.push_back(std::move(node));
            }
            st=WireSchema::validate(nodes,layout.root(),budget,true,true);if(st!=Status::Ok)return st;
            out.state_=std::make_shared<WireSchema::State>(WireSchema::State{layout.root(),std::move(nodes),true});
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }

Status NativeSchema::project_bitset(const TypeArena& arena,NodeId id,OperationBudget& budget,
                                 WireSchemaNode& node) {
        node.bitset_extent=arena.bitset_extent(id);
        for(;;){
            auto st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
            const auto& spec=std::get<BitsetSpec>(arena.at(id));
            for(std::size_t i=0;i<spec.fields.size();++i){
                const auto& field=spec.fields[i];
                const auto position=arena.bitfield_position(id,i);
                if(!valid_wire_bitfield(field.holder,field.width) || position>(std::numeric_limits<std::uint16_t>::max)())
                    return Status::Unsupported;
                st=budget.charge(1,1,sizeof(BitfieldSpec));if(st!=Status::Ok)return st;
                st=budget.charge(field.name.size(),0,field.name.size());if(st!=Status::Ok)return st;
                node.bitfields.push_back({field.name,position,field.width,field.holder});
            }
            if(!spec.base)break;
            id=*spec.base;
        }
        return order_schema_entries(node.bitfields,
            [](const auto& a,const auto& b){return a.position<b.position;},budget);
    }

Status NativeSchema::enumerated_entry(WireSchemaNode& node,std::int32_t value,std::uint16_t flags,
            const std::string& name,OperationBudget& budget) {
        auto st=budget.charge(1,1,sizeof(WireEnumeratedEntry));if(st!=Status::Ok)return st;
        st=budget.charge(name.size(),0,name.size());if(st!=Status::Ok)return st;
        node.enumerated.push_back({value,flags,name});return Status::Ok;
    }

WireCollectionFlags NativeSchema::flags(const CollectionFlags& value) noexcept {
        return {value.external,value.try_construct};
    }

} // namespace dds::xtypes::detail
