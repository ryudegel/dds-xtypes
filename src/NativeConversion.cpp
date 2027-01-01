// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/NativeConversion.hpp>

namespace dds::xtypes::detail {

namespace {
void trim_conversion_text(ValueInput& value,std::size_t count) {
        if(value.kind==Kind::String8){
            auto& text=std::get<std::string>(value.scalar);
            // 이미 유효화한 UTF에서 뒤쪽 continuation을 자르지 않는다.
            while(count && (static_cast<unsigned char>(text[count])&0xc0u)==0x80u)--count;
            text.resize(count);
        }else{
            auto& text=std::get<std::u16string>(value.scalar);
            if(count && text[count]>=0xdc00u && text[count]<=0xdfffu)--count;
            text.resize(count);
        }
    }

// Only a proved reader domain or length mismatch may propagate to the enclosing
// TryConstruct owner. Malformed writer data, storage and resource errors remain Status values.
struct ConstructionFailure {};

Status apply_reader_policy(const NativeConversionPlan::Step& step,ValueInput& value,
                                    OperationBudget& budget,bool& use_default) {
    use_default=false;
    if(step.action==NativeConversionPlan::Action::CheckEnumDomain){
        const auto* raw=std::get_if<std::int64_t>(&value.scalar);
        if(!raw || value.kind!=Kind::Enum)return Status::Error;
        const auto st=budget.charge(binary_lookup_steps(step.enum_values.size()),0,0);if(st!=Status::Ok)return st;
        if(*raw>=(std::numeric_limits<std::int32_t>::min)() && *raw<=(std::numeric_limits<std::int32_t>::max)() &&
           std::binary_search(step.enum_values.begin(),step.enum_values.end(),static_cast<std::int32_t>(*raw)))
            return Status::Ok;
        if(step.key)return Status::LimitExceeded;
        if(step.on_failure!=TryConstruct::UseDefault)throw ConstructionFailure{};
        use_default=true;return Status::Ok;
    }
    if(step.action!=NativeConversionPlan::Action::CheckStringLength ||
       !step.target_bound || !*step.target_bound)return Status::Ok;
    const auto count=value.kind==Kind::String8?std::get<std::string>(value.scalar).size():
        std::get<std::u16string>(value.scalar).size();
    if(count<=*step.target_bound)return Status::Ok;
    // 데이터의 알려진 길이 위반에만 owner의 정책을 적용한다.
    // 키, 예산, 할당, 바인딩 실패는 값으로 대체할 수 없다.
    if(step.key)return Status::LimitExceeded;
    if(step.on_failure==TryConstruct::Discard)throw ConstructionFailure{};
    if(step.on_failure==TryConstruct::UseDefault){use_default=true;return Status::Ok;}
    if(step.on_failure!=TryConstruct::Trim)return Status::Unsupported;
    const auto st=budget.charge(4,0,0);if(st!=Status::Ok)return st;
    trim_conversion_text(value,*step.target_bound);
    return Status::Ok;
}

using Step=NativeConversionPlan::Step;
using Action=NativeConversionPlan::Action;

bool compound_action(Action action) noexcept {
    return action==Action::Structure || action==Action::Collection ||
           action==Action::Union || action==Action::Bitset;
}

struct Frame {
    const std::vector<Step>& children;
    const Frame* parent;
    std::size_t depth;
    const Step* definition=nullptr;
};

// Only inspect values skipped by a recovery policy. No second pass over
// ordinary samples, and no output allocation or changes to the staged reader.
Status check_skipped(const Step& step,std::uint64_t from,const ConstBoundAccess& read,
                     OperationBudget& budget,const Frame* parent,std::optional<std::size_t> suffix={}) {
    if(!step.guarded)return Status::Ok;
    if(parent && parent->depth>=64)return Status::BudgetExceeded;
    if(step.action==Action::RejectIfPresent){
        bool present=false;
        const auto st=read.slot_present(from,*step.source,present,budget);
        return st==Status::Ok && present?Status::Unsupported:st;
    }
    // Overflow recovery is already inside this collection's DepthGuard.
    std::optional<DepthGuard> depth;
    if(!suffix){
        depth.emplace(budget);
        if(depth->status()!=Status::Ok)return depth->status();
    }
    if(step.source){
        std::optional<ConstBoundAccess::ChildLocation> location;
        const auto st=read.resolve_child_location(from,*step.source,location,budget);
        if(st!=Status::Ok)return st;
        if(!location)return step.optional?Status::Ok:Status::Error;
        from=location->instance;
    }
    const auto* body=&step.children;
    if(step.ancestor_distance){
        const auto* ancestor=parent;
        for(std::size_t i=1;i<step.ancestor_distance && ancestor;++i)ancestor=ancestor->parent;
        if(!ancestor)return Status::Error;
        body=&ancestor->children;
    }
    const Frame frame{*body,parent,parent?parent->depth+1:1};
    if(step.action==Action::Collection){
        std::size_t count=0;
        auto st=read.collection_count(from,count,budget);if(st!=Status::Ok)return st;
        for(auto i=suffix.value_or(0);i<count;++i){
            std::uint64_t child=0;
            MapKey key{};
            st=step.kind==Kind::Map?read.map_entry(from,i,key,child,budget):
                read.collection_child(from,i,child,budget);
            if(st!=Status::Ok)return st;
            st=check_skipped(body->back(),child,read,budget,&frame);if(st!=Status::Ok)return st;
        }
        return Status::Ok;
    }
    std::optional<MemberId> active;
    if(step.action==Action::Union){
        const auto st=read.union_active_member(from,active,budget);if(st!=Status::Ok)return st;
        if(!active)return Status::Ok;
    }
    const auto debit=budget.charge(body->size(),0,0);if(debit!=Status::Ok)return debit;
    for(const auto& child:*body){
        if(!child.guarded || (active && child.writer_member!=active))continue;
        const auto st=check_skipped(child,from,read,budget,&frame);if(st!=Status::Ok)return st;
    }
    return Status::Ok;
}

Status execute_step(const Step& step,std::uint64_t from,std::uint64_t to,
                    const ConstBoundAccess& read,StagedWrite& stage,OperationBudget& budget,
                    const Frame* parent,bool union_branch=false);

Status copy_union(const Step& step,std::uint64_t from,std::uint64_t to,
                  const ConstBoundAccess& read,StagedWrite& stage,OperationBudget& budget,const Frame& frame) {
    ValueInput disc{};
    auto st=read.union_discriminator(from,disc,budget);if(st!=Status::Ok)return st;
    std::optional<MemberId> active;
    st=read.union_active_member(from,active,budget);if(st!=Status::Ok)return st;
    bool defaulted=false;
    if(!step.enum_values.empty()){
        const auto* raw=std::get_if<std::int64_t>(&disc.scalar);
        if(!raw || disc.kind!=Kind::Enum)return Status::Error;
        st=budget.charge(binary_lookup_steps(step.enum_values.size()),0,0);if(st!=Status::Ok)return st;
        if(!std::binary_search(step.enum_values.begin(),step.enum_values.end(),*raw)){
            if(step.discriminator_policy!=TryConstruct::UseDefault)throw ConstructionFailure{};
            st=stage.default_discriminator(to,disc,budget);if(st!=Status::Ok)return st;
            defaulted=true;
        }
    }
    std::optional<MemberId> selected;
    st=stage.projected_union_member(to,disc,selected,budget);if(st!=Status::Ok)return st;
    if(!selected)return stage.select_union(to,disc,budget);
    if(!active){
        st=stage.select_union(to,disc,budget);if(st!=Status::Ok)return st;
        return stage.clear_member_value(to,*selected,budget);
    }
    for(const auto& branch:step.children){
        st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
        if(branch.writer_member!=active || branch.member!=selected)continue;
        if(!branch.source || !branch.target)return Status::Error;
        if(compound_action(branch.action)){
            st=stage.select_union(to,disc,budget);if(st!=Status::Ok)return st;
            return execute_step(branch,from,to,read,stage,budget,&frame,true);
        }
        ValueInput value{};
        st=read.read_union_scalar(from,*branch.source,value,budget);if(st!=Status::Ok)return st;
        if(value.kind!=branch.kind)return Status::Error;
        bool reset=false;
        st=apply_reader_policy(branch,value,budget,reset);if(st!=Status::Ok)return st;
        if(reset){
            st=stage.select_union(to,disc,budget);if(st!=Status::Ok)return st;
            return stage.clear_member_value(to,*selected,budget);
        }
        return stage.write_union_branch(to,*selected,disc,value,budget);
    }
    return defaulted?Status::Unsupported:Status::Error;
}

// Table 17: a valid writer key outside the reader domain invalidates
// the whole map. Never trim or substitute a key (which could merge entries).
Status check_map_key(const Step& key_step,const MapKey& key,OperationBudget& budget) {
    if(key.kind!=key_step.kind)return Status::Error;
    if(key_step.action==Action::Copy)return Status::Ok;
    if(key_step.action!=Action::CheckStringLength || !key_step.target_bound)return Status::Unsupported;
    const auto debit=budget.charge(1,0,0);if(debit!=Status::Ok)return debit;
    std::size_t count=0;
    if(key.kind==Kind::String8){
        const auto* s=std::get_if<std::string>(&key.value);if(!s)return Status::Error;
        count=s->size();
    }else if(key.kind==Kind::String16){
        const auto* s=std::get_if<std::u16string>(&key.value);if(!s)return Status::Error;
        count=s->size();
    }else return Status::Error;
    if(*key_step.target_bound && count>*key_step.target_bound)throw ConstructionFailure{};
    return Status::Ok;
}

Status copy_collection(const Step& step,std::uint64_t from,std::uint64_t to,
                       std::size_t count,const ConstBoundAccess& read,StagedWrite& stage,OperationBudget& budget,const Frame& frame) {
    const bool map=step.kind==Kind::Map;
    auto st=map?stage.reset_map_for_conversion(to,budget):stage.prepare_collection(to,count,budget);
    if(st!=Status::Ok)return st;
    const auto& element=step.children.back();
    for(std::size_t i=0;i<count;++i){
        MapKey key{};
        if(compound_action(element.action)){
            std::uint64_t src=0,dst=0;
            st=map?read.map_entry(from,i,key,src,budget):read.collection_child(from,i,src,budget);
            if(st!=Status::Ok)return st;
            if(map){st=check_map_key(step.children.front(),key,budget);if(st!=Status::Ok)return st;}
            st=map?stage.prepare_map_entry(to,key,dst,budget):stage.collection_child(to,i,dst,budget);
            if(st!=Status::Ok)return st;
            st=execute_step(element,src,dst,read,stage,budget,&frame);if(st!=Status::Ok)return st;
            continue;
        }
        ValueInput value{};
        st=map?read.map_scalar_entry(from,i,key,value,budget):read.collection_value(from,i,value,budget);
        if(st!=Status::Ok)return st;
        if(value.kind!=element.kind)return Status::Error;
        if(map){st=check_map_key(step.children.front(),key,budget);if(st!=Status::Ok)return st;}
        bool reset=false;
        st=apply_reader_policy(element,value,budget,reset);if(st!=Status::Ok)return st;
        if(reset){
            st=map?stage.insert_default_map_value_for_conversion(to,key,budget):
                stage.reset_collection_element_for_conversion(to,i,budget);
        }else st=map?stage.write_map_scalar(to,key,value,budget):stage.write_collection_value(to,i,value,budget);
        if(st!=Status::Ok)return st;
    }
    return Status::Ok;
}

Status execute_step(const Step& step,std::uint64_t from,std::uint64_t to,
                    const ConstBoundAccess& read,StagedWrite& stage,OperationBudget& budget,
                    const Frame* parent,bool union_branch) {
    if(parent && parent->depth>=64)return Status::BudgetExceeded;
    auto restore=[&]()->Status {
        if(step.key)return Status::Unsupported;
        if(!step.member){
            if(step.target || !compound_action(step.action))return Status::Error;
            return stage.reset_subtree_for_conversion(to,budget);
        }
        if(step.optional && step.target)return stage.clear_optional(to,*step.target,budget);
        return stage.clear_member_value(to,*step.member,budget);
    };
    try {
    if(step.action==Action::RejectIfPresent){
        if(!step.source || step.target)return Status::Error;
        bool present=false;
        const auto st=read.slot_present(from,*step.source,present,budget);
        if(st!=Status::Ok)return st;
        // A missing reader cannot interpret this value. No enclosing
        // USE_DEFAULT may recover a must-understand violation.
        return present?Status::Unsupported:Status::Ok;
    }
    if(step.action==Action::DefaultMissing)return restore();
    if(step.action==Action::Copy || step.action==Action::CheckStringLength || step.action==Action::CheckEnumDomain){
        if(step.optional){
            if(!step.source)return Status::Error;
            bool present=false;
            const auto st=read.slot_present(from,*step.source,present,budget);if(st!=Status::Ok)return st;
            if(!present)return restore();
        }
        ValueInput value{};
        auto st=step.source?read.read_slot(from,*step.source,value,budget):read.read_root_value(value,budget);
        if(st!=Status::Ok)return st;
        if(value.kind!=step.kind)return Status::Error;
        bool reset=false;
        st=apply_reader_policy(step,value,budget,reset);if(st!=Status::Ok)return st;
        if(reset)return restore();
        return step.target?stage.write_slot(to,*step.target,value,budget):stage.write_root_value(value,budget);
    }
    const DepthGuard depth(budget);if(depth.status()!=Status::Ok)return depth.status();
    auto src=from,dst=to;
    Status st=Status::Ok;
    if(step.target){
        std::optional<ConstBoundAccess::ChildLocation> location;
        if(step.source){
            st=read.resolve_child_location(from,*step.source,location,budget);if(st!=Status::Ok)return st;
        }
        if(!location){
            if(!step.optional)return Status::Error;
            if(step.action==Action::Structure)return stage.clear_structure_child(to,*step.target,step.target_node,budget);
            return restore();
        }
        if(location->node!=step.source_node)return Status::Error;
        src=location->instance;
    }
    // reader 선언의 길이 위반만 복구한다. 예산 및 writer의 잘못된 입력은 실패 처리한다.
    std::size_t count=0;
    if(step.action==Action::Collection){
        st=read.collection_count(src,count,budget);if(st!=Status::Ok)return st;
        if(step.target_bound && *step.target_bound && count>*step.target_bound){
            if(step.key)return Status::LimitExceeded;
            if(step.on_failure==TryConstruct::Discard)throw ConstructionFailure{};
            if(step.guarded){
                const auto first=step.on_failure==TryConstruct::Trim?*step.target_bound:0u;
                st=check_skipped(step,from,read,budget,parent,first);
                if(st!=Status::Ok)return st;
            }
            if(step.on_failure==TryConstruct::UseDefault)return restore();
            if((step.kind!=Kind::Sequence && step.kind!=Kind::Map) ||
               step.on_failure!=TryConstruct::Trim)return Status::Unsupported;
            // TRIM limits retained entries, but must never mask a key-domain
            // failure in the discarded suffix. Inspect lengths without exporting values.
            if(step.kind==Kind::Map && step.children.front().action==Action::CheckStringLength){
                const auto& key=step.children.front();
                if(!key.target_bound)return Status::Error;
                for(std::size_t i=*step.target_bound;i<count;++i){
                    std::size_t units=0;
                    st=read.map_key_units(src,i,key.kind,units,budget);if(st!=Status::Ok)return st;
                    if(*key.target_bound && units>*key.target_bound)throw ConstructionFailure{};
                }
            }
            count=*step.target_bound;
        }
    }
    if(step.target){
        st=step.action==Action::Structure && !union_branch?
            stage.prepare_structure_child(to,*step.target,step.target_node,dst,budget,step.optional):
            stage.prepare_child(to,*step.target,dst,budget);
        if(st!=Status::Ok)return st;
    }
    const Step* definition=&step;
    const auto* body=&step.children;
    if(step.ancestor_distance){
        const auto* ancestor=parent;
        for(std::size_t i=1;i<step.ancestor_distance;++i){
            if(!ancestor)return Status::Error;
            ancestor=ancestor->parent;
        }
        if(!ancestor)return Status::Error;
        if(step.action==Action::Union){
            definition=ancestor->definition;
            if(!definition || definition->action!=Action::Union)return Status::Error;
        }else if(step.action!=Action::Structure)return Status::Error;
        body=&ancestor->children;
    }
    const Frame frame{*body,parent,parent?parent->depth+1:1,definition};
    if(step.action==Action::Collection)return copy_collection(step,src,dst,count,read,stage,budget,frame);
    if(step.action==Action::Union)return copy_union(*definition,src,dst,read,stage,budget,frame);
    if(step.action==Action::Bitset){
        for(auto position:step.bit_positions){
            ValueInput value{};
            st=read.read_bitfield(src,position,value,budget);if(st!=Status::Ok)return st;
            st=stage.write_bitfield(dst,position,value,budget);if(st!=Status::Ok)return st;
        }
        return Status::Ok;
    }
    if(step.action!=Action::Structure)return Status::Error;
    for(const auto& child:frame.children){
        st=execute_step(child,src,dst,read,stage,budget,&frame);if(st!=Status::Ok)return st;
    }
    return Status::Ok;
    }catch(const ConstructionFailure&){
        if(step.key || step.on_failure!=TryConstruct::UseDefault)throw;
        if(step.guarded){
            const auto st=check_skipped(step,from,read,budget,parent);
            if(st!=Status::Ok)return st;
        }
        return restore();
    }
}

} // namespace

Status NativeConversion::execute(const NativeConversionPlan& plan,NativeData& target,const NativeData& source,
                          OperationBudget& budget) noexcept {
        if(!plan || &target==&source)return Status::InvalidArgument;
        ConstBoundAccess read;
        auto st=source.bind_read(plan.source(),read);if(st!=Status::Ok)return st;
        StagedWrite stage;
        // 모든 원소를 교체하는 primitive root만 이전 블록 복제를 피한다.
        std::optional<std::size_t> replacement;
        if(plan.steps()->size()==1){
            const auto& root=plan.steps()->front();
            if(!root.target && root.action==Action::Collection &&
               root.kind!=Kind::Map && is_primitive(root.children.back().kind)){
                std::size_t count=0;
                st=read.collection_count(1,count,budget);if(st!=Status::Ok)return st;
                if(root.target_bound && *root.target_bound && count>*root.target_bound)return Status::LimitExceeded;
                replacement=count;
            }
        }
        // Keep the sparse journal for leaf-only edits. A graph replacement must
        // not copy old collection contents that the plan will immediately erase.
        const bool graph=!replacement && plan.state_->graph;
        st=target.begin_stage(plan.target(),stage,budget,false,replacement,nullptr,false,graph);
        if(st!=Status::Ok)return st;
        try{
            const Frame root{*plan.steps(),nullptr,0};
            for(const auto& step:*plan.steps()){
                st=execute_step(step,1,1,read,stage,budget,step.target?&root:nullptr);if(st!=Status::Ok)return st;
            }
            // 같은 target allocator/stage에서 전체 검증과 단일 발행을 기존 경로로 수행한다.
            return stage.commit_checked(budget);
        }catch(const ConstructionFailure&){return Status::LimitExceeded;}
         catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }

} // namespace dds::xtypes::detail
