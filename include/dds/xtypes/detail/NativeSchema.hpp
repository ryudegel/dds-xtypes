#pragma once

#include "ValueLayout.hpp"
#include "WireSchema.hpp"

namespace dds::xtypes::detail {

class NativeSchema final {
public:
    static Status from_type(const TypeRef& source,OperationBudget& budget,WireSchema& out) noexcept {
        ValueLayout layout;
        const auto st=ValueLayout::compile(source,budget,layout);
        return st==Status::Ok?from_layout(layout,budget,out):st;
    }

    static Status from_layout(const ValueLayout& layout,OperationBudget& budget,WireSchema& out) noexcept {
        if(!layout)return Status::InvalidArgument;
        try{
            const auto& state=*layout.state_;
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
                }else if(const auto* structure=std::get_if<StructSpec>(&spec)){
                    const auto ext=structure->ext;
                    node.extensibility=ext==AggregateExt::Final?WireAggregateExt::Final:
                        ext==AggregateExt::Appendable?WireAggregateExt::Appendable:WireAggregateExt::Mutable;
                    const auto count=input.slots.size();
                    if(count>(std::numeric_limits<std::size_t>::max)()/sizeof(WireStructureMember))
                        return Status::LimitExceeded;
                    st=budget.charge(count,count,count*sizeof(WireStructureMember));if(st!=Status::Ok)return st;
                    node.members.reserve(count);
                    for(std::size_t j=0;j<count;++j){
                        const auto& site=state.member_sites[i][j];
                        const auto& member=std::get<StructSpec>(state.model.arena()->at(site.owner)).members.at(site.index);
                        if(member.non_serialized)continue;
                        st=budget.charge(1,0,member.name.size());if(st!=Status::Ok)return st;
                        const auto& slot=input.slots[j];
                        node.members.push_back({slot.member,slot.child,member.name,member.key,member.optional,
                            member.external,member.try_construct});
                    }
                }
                nodes.push_back(std::move(node));
            }
            st=WireSchema::validate(nodes,layout.root(),budget,true);if(st!=Status::Ok)return st;
            out.state_=std::make_shared<WireSchema::State>(WireSchema::State{layout.root(),std::move(nodes)});
            return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }

private:
    static WireCollectionFlags flags(const CollectionFlags& value) noexcept {
        return {value.external,value.try_construct};
    }
};

} // namespace dds::xtypes::detail
