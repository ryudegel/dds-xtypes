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
};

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
    const auto* body=&step.children;
    if(step.ancestor_distance){
        const auto* ancestor=parent;
        for(std::size_t i=1;i<step.ancestor_distance;++i){
            if(!ancestor)return Status::Error;
            ancestor=ancestor->parent;
        }
        if(!ancestor || step.action!=Action::Structure)return Status::Error;
        body=&ancestor->children;
    }
    const Frame frame{*body,parent,parent?parent->depth+1:1};
    if(step.action==Action::Collection)return copy_collection(step,src,dst,count,read,stage,budget,frame);
    if(step.action==Action::Union)return copy_union(step,src,dst,read,stage,budget,frame);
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
        return restore();
    }
}

} // namespace

Status NativeConversionPlan::make(const ValueLayout& target,const ValueLayout& source,
                       OperationBudget& budget,NativeConversionPlan& out,
                       std::optional<RepresentationId> writer_encoding) noexcept {
        try{
            WireSchema to,from;
            auto st=NativeSchema::from_layout(target,budget,to);if(st!=Status::Ok)return st;
            // 동일 immutable layout State를 참조할 때만 WireSchema snapshot 공유.
            // 별도 layout의 동등 타입 추정이나 ID-only shortcut은 사용하지 않는다.
            if(target.nodes()==source.nodes())from=to;
            else{
                st=NativeSchema::from_layout(source,budget,from);if(st!=Status::Ok)return st;
            }
            auto r=to.root(),w=from.root();
            st=resolve(to,r,budget);if(st!=Status::Ok)return st;
            st=resolve(from,w,budget);if(st!=Status::Ok)return st;
            const auto& reader=(*to.nodes())[r];const auto& writer=(*from.nodes())[w];
            // Bitset 샘플 전송 규칙은 미확정이다. 로컬 값 복사만 별도로 검증한다.
            if(reader.kind!=Kind::Bitset || writer.kind!=Kind::Bitset || writer_encoding){
                WireAssignment verdict;
                st=WireAssignability::compare(to,from,budget,verdict,writer_encoding);if(st!=Status::Ok)return st;
                if(verdict.verdict!=WireAssignmentVerdict::Assignable)return Status::Unsupported;
            }
            const bool structure=reader.kind==Kind::Structure;
            // 양의 wire assignability는 모든 native execution action의 지원을 보증하지 않는다.
            // Extra writer fields were already decoded and validated. Only
            // emit reader actions after the directional wire comparison.
            if(structure){
                if(writer.kind!=Kind::Structure)
                    return Status::Unsupported;
            }else if(reader.kind!=writer.kind)return Status::Unsupported;
            const auto count=structure?reader.members.size():1;
            const auto max=(std::numeric_limits<std::size_t>::max)();
            if(count>(max-sizeof(State))/sizeof(Step))return Status::LimitExceeded;
            st=budget.charge(count,count,sizeof(State)+count*sizeof(Step));if(st!=Status::Ok)return st;
            auto next=std::make_shared<State>();
            next->target=target;next->source=source;next->steps.reserve(count);
            Path path{};path.encoding=writer_encoding;
            if(!structure){
                auto item=step(reader,{},std::nullopt,std::nullopt,TryConstruct::Discard,false);
                if(!wire_leaf_kind(reader.kind) && reader.kind!=Kind::Enum && reader.kind!=Kind::Bitmask){
                    item.target_node=r;item.source_node=w;
                    st=compound_step(target,source,to,from,item,0,writer_encoding.has_value(),budget,path);
                    if(st!=Status::Ok)return st;
                }else{
                    st=leaf_step(reader,writer,item,budget);if(st!=Status::Ok)return st;
                }
                next->steps.push_back(std::move(item));
            }else{
                std::size_t root_distance=0;
                st=structure_steps(target,source,to,from,r,w,0,writer_encoding.has_value(),budget,next->steps,path,root_distance);
                if(st!=Status::Ok)return st;
            }
            out.state_=std::move(next);return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }

Status NativeConversionPlan::compound_step(const ValueLayout& target,const ValueLayout& source,
        const WireSchema& to,const WireSchema& from,Step& item,std::size_t level,
        bool writer_receive,OperationBudget& budget,Path& path) {
    if(level>=32)return Status::Unsupported;
    if(level>=budget.remaining().depth)return Status::BudgetExceeded;
    path.pairs[level]={item.target_node,item.source_node};
    const auto& r=(*to.nodes())[item.target_node];const auto& w=(*from.nodes())[item.source_node];
    if(r.kind!=w.kind || (item.key && r.kind==Kind::Map))return Status::Unsupported;
    if(item.key && r.kind==Kind::Sequence && WireAssignability::all_lengths_fit(r,w)!=true)
        return Status::Unsupported;
    if(r.kind==Kind::Bitset){
        if(writer_receive || !r.bitset_extent || r.bitset_extent!=w.bitset_extent ||
           r.bitfields.size()!=w.bitfields.size())return Status::Unsupported;
        const auto count=r.bitfields.size();
        if(count>(std::numeric_limits<std::size_t>::max)()/sizeof(std::uint32_t))return Status::LimitExceeded;
        auto st=budget.charge(count,count,count*sizeof(std::uint32_t));if(st!=Status::Ok)return st;
        item.action=Action::Bitset;item.bit_positions.reserve(count);
        for(std::size_t i=0;i<count;++i){
            const auto& a=r.bitfields[i];const auto& b=w.bitfields[i];
            st=budget.charge((std::min)(a.name.size(),b.name.size()),0,0);if(st!=Status::Ok)return st;
            if(a.position!=b.position || a.holder!=b.holder || a.width!=b.width || a.name!=b.name)
                return Status::Unsupported;
            item.bit_positions.push_back(a.position);
        }
        return Status::Ok;
    }
    const auto child_step=[&](std::uint32_t a,std::uint32_t b,TryConstruct policy,
                                  bool fit,bool allow_compound)->Status {
        auto st=resolve(to,a,budget);if(st!=Status::Ok)return st;
        st=resolve(from,b,budget);if(st!=Status::Ok)return st;
        const auto& x=(*to.nodes())[a];const auto& y=(*from.nodes())[b];
        const bool key=item.key && !(r.kind==Kind::Union && r.discriminator_key);
        auto next=step(x,{},std::nullopt,std::nullopt,policy,key);
        if(x.kind!=y.kind)return Status::Unsupported;
        if(!wire_leaf_kind(x.kind) && x.kind!=Kind::Enum && x.kind!=Kind::Bitmask){
            if(!allow_compound)return Status::Unsupported;
            next.target_node=a;next.source_node=b;
            if(x.kind==Kind::Structure){
                next.action=Action::Structure;
                st=structure_steps(target,source,to,from,a,b,level+1,writer_receive,budget,next.children,path,next.ancestor_distance,key);
            }else st=compound_step(target,source,to,from,next,level+1,writer_receive,budget,path);
        }else st=leaf_step(x,y,next,budget,fit || key);
        if(st!=Status::Ok)return st;
        item.children.push_back(std::move(next));return Status::Ok;
    };
    if(r.kind==Kind::Union){
        if(r.discriminator_key!=w.discriminator_key || !r.discriminator || !w.discriminator)return Status::Unsupported;
        auto a=*r.discriminator,b=*w.discriminator;
        auto st=resolve(to,a,budget);if(st!=Status::Ok)return st;
        st=resolve(from,b,budget);if(st!=Status::Ok)return st;
        if((*to.nodes())[a].kind!=(*from.nodes())[b].kind)return Status::Unsupported;
        if((*to.nodes())[a].kind==Kind::Enum){
            if(!r.discriminator_try_construct)return Status::InsufficientInformation;
            item.discriminator_policy=*r.discriminator_try_construct;
            auto domain=step((*to.nodes())[a],{},std::nullopt,std::nullopt,item.discriminator_policy,item.key || r.discriminator_key);
            st=leaf_step((*to.nodes())[a],(*from.nodes())[b],domain,budget);if(st!=Status::Ok)return st;
            item.enum_values=std::move(domain.enum_values);
        }
        // Build a route for each actual overlap, including explicit/default splits.
        // The native discriminator lookup selects the route at execution time.
        item.action=Action::Union;
        const auto explicit_slot=[&](const WireSchemaNode& node,std::uint64_t label,std::size_t& slot)->Status {
            slot=node.members.size();
            for(std::size_t k=0;k<node.members.size();++k){
                const auto& labels=node.members[k].labels;
                auto debit=budget.charge(1,0,0);if(debit!=Status::Ok)return debit;
                debit=budget.charge(labels.size(),0,0);if(debit!=Status::Ok)return debit;
                if(std::find(labels.begin(),labels.end(),label)!=labels.end()){slot=k;break;}
            }
            return Status::Ok;
        };
        std::size_t fallback=r.members.size();
        const bool may_default=!item.enum_values.empty() && item.discriminator_policy==TryConstruct::UseDefault;
        if(may_default){
            const auto value=(*to.nodes())[a].enum_default_value;
            if(!value)return Status::InsufficientInformation;
            st=explicit_slot(r,static_cast<std::uint64_t>(*value),fallback);if(st!=Status::Ok)return st;
        }
        for(std::size_t i=0;i<r.members.size();++i){
            const auto& x=r.members[i];
            for(std::size_t j=0;j<w.members.size();++j){
                const auto& y=w.members[j];
                st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
                bool overlap=x.default_branch && y.default_branch;
                for(auto label:y.labels){
                    std::size_t slot=0;
                    st=explicit_slot(r,label,slot);if(st!=Status::Ok)return st;
                    if(slot==i || (slot==r.members.size() && x.default_branch)){overlap=true;break;}
                }
                if(!overlap && y.default_branch)for(auto label:x.labels){
                    std::size_t slot=0;
                    st=explicit_slot(w,label,slot);if(st!=Status::Ok)return st;
                    if(slot==w.members.size()){overlap=true;break;}
                }
                if(!overlap && may_default && (i==fallback || (fallback==r.members.size() && x.default_branch))){
                    bool reachable=false;
                    for(const auto& literal:(*from.nodes())[b].enumerated){
                        st=budget.charge(1+binary_lookup_steps(item.enum_values.size()),0,0);
                        if(st!=Status::Ok)return st;
                        if(std::binary_search(item.enum_values.begin(),item.enum_values.end(),literal.value))continue;
                        std::size_t slot=0;
                        st=explicit_slot(w,static_cast<std::uint64_t>(literal.value),slot);if(st!=Status::Ok)return st;
                        if(slot==j || (slot==w.members.size() && y.default_branch)){reachable=true;break;}
                    }
                    if(!reachable)continue;
                    // A defaulted discriminator can select a different partition.
                    // The normal overlap proof says nothing about this child pair.
                    auto rx=x.child,wy=y.child;
                    st=resolve(to,rx,budget);if(st!=Status::Ok)return st;
                    st=resolve(from,wy,budget);if(st!=Status::Ok)return st;
                    const auto kind=(*to.nodes())[rx].kind;
                    if(kind!=(*from.nodes())[wy].kind)continue;
                    WireAssignment evidence{};
                    st=WireAssignability::compare_branch(to,from,rx,wy,level+1,path.encoding,budget,evidence);
                    if(st!=Status::Ok)return st;
                    overlap=evidence.verdict==WireAssignmentVerdict::Assignable;
                }
                if(!overlap)continue;
                st=budget.charge(1,1,sizeof(Step));if(st!=Status::Ok)return st;
                st=child_step(x.child,y.child,x.try_construct,false,true);if(st!=Status::Ok)return st;
                auto& branch=item.children.back();branch.member=x.id;branch.writer_member=y.id;
                branch.source=LayoutAddress{source.identity(),item.source_node,static_cast<std::uint32_t>(j)};
                branch.target=LayoutAddress{target.identity(),item.target_node,static_cast<std::uint32_t>(i)};
            }
        }
        return Status::Ok;
    }
    if((r.kind!=Kind::Array && r.kind!=Kind::Sequence && r.kind!=Kind::Map) ||
       !r.element || !w.element || !r.element_flags.try_construct)return Status::Unsupported;
    const auto count=r.kind==Kind::Map?2u:1u;
    auto st=budget.charge(count,count,count*sizeof(Step));if(st!=Status::Ok)return st;
    item.action=Action::Collection;item.children.reserve(count);
    if(r.kind==Kind::Map){
        if(!r.key || !w.key)return Status::Unsupported;
        st=child_step(*r.key,*w.key,TryConstruct::Discard,!writer_receive,false);if(st!=Status::Ok)return st;
    }
    auto a=*r.element,b=*w.element;
    st=resolve(to,a,budget);if(st!=Status::Ok)return st;
    st=resolve(from,b,budget);if(st!=Status::Ok)return st;
    const auto& x=(*to.nodes())[a];const auto& y=(*from.nodes())[b];
    if(x.kind!=y.kind)return Status::Unsupported;
    return child_step(a,b,*r.element_flags.try_construct,false,true);
}

Status NativeConversionPlan::structure_steps(const ValueLayout& target,const ValueLayout& source,
        const WireSchema& to,const WireSchema& from,std::uint32_t r,std::uint32_t w,
        std::size_t level,bool writer_receive,OperationBudget& budget,std::vector<Step>& out,Path& path,std::size_t& distance,bool key_context) {
    if(level>=32)return Status::Unsupported;
    if(level>=budget.remaining().depth)return Status::BudgetExceeded;
    const bool nested=level!=0;
    const auto pair=std::make_pair(r,w);
    const auto scan=budget.charge(level,0,0);if(scan!=Status::Ok)return scan;
    for(std::size_t i=0;i<level;++i){
        if(path.pairs[i]!=pair)continue;
        if(key_context)return Status::Unsupported;
        // WireAssignability already proved this native recursive pair. Reuse the
        // ancestor body, retaining the edge's own optional and address semantics.
        distance=level-i;return Status::Ok;
    }
    path.pairs[level]=pair;
    if(!writer_receive && (*to.nodes())[r].members.size()!=(*from.nodes())[w].members.size())
        return Status::Unsupported;
    const auto& reader=(*to.nodes())[r];
    if(nested){
        const auto count=reader.members.size();
        const auto writer_count=(*from.nodes())[w].members.size();
        // 기존 방향성 검사가 생략 가능한 멤버를 판정한다. 수신은 reader에
        // 쓰기 전에 writer 전체를 디코딩하므로 writer 전용 값도 검증된다.
        if(!count || (count!=writer_count && !writer_receive))return Status::Unsupported;
        if(count>(std::numeric_limits<std::size_t>::max)()/sizeof(Step))return Status::LimitExceeded;
        const auto st=budget.charge(count,count,count*sizeof(Step));if(st!=Status::Ok)return st;
        out.reserve(count);
    }
    Status st=Status::Ok;
    // Check unknown optional MU fields before applying any reader action.
    const auto& incoming=(*from.nodes())[w].members;
    st=budget.charge(incoming.size(),0,0);if(st!=Status::Ok)return st;
    for(const auto& wm:incoming){
        if(!wm.optional || !wm.must_understand)continue;
        bool known=false;
        for(const auto& rm:reader.members){
            st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
            if(rm.id==wm.id){known=true;break;}
        }
        if(known)continue;
        if(!writer_receive)return Status::Unsupported;
        LayoutAddress address{};
        st=source.resolve_structure_member(w,wm.id,budget,address);if(st!=Status::Ok)return st;
        if(reader.members.size()>=out.max_size()-out.size())return Status::LimitExceeded;
        const auto capacity=reader.members.size()+out.size()+1;
        if(capacity>(std::numeric_limits<std::size_t>::max)()/sizeof(Step))return Status::LimitExceeded;
        st=budget.charge(capacity,1,capacity*sizeof(Step));if(st!=Status::Ok)return st;
        out.reserve(capacity);
        auto guard=step((*from.nodes())[wm.child],wm.id,std::nullopt,address,TryConstruct::Discard,false);
        guard.action=Action::RejectIfPresent;
        out.push_back(std::move(guard));
    }
    bool implicit_keys=key_context;
    if(key_context){
        st=budget.charge(reader.members.size(),0,0);if(st!=Status::Ok)return st;
        for(const auto& member:reader.members)if(member.key){implicit_keys=false;break;}
    }
    for(std::size_t i=0;i<reader.members.size();++i){
        const auto& rm=reader.members[i];
        // In a holder with no declared key every field must convert losslessly.
        const bool key=rm.key || implicit_keys;
        if(key && rm.optional)return Status::Unsupported;
        LayoutAddress ra{},wa{};
        // NativeSchema는 동일 layout node 번호를 보존한다. 기존 MemberId 역색인을
        // 재사용하여 MUTABLE의 선언 순서 차이와 non-serialized 슬롯을 구별한다.
        st=target.resolve_structure_member(r,rm.id,budget,ra);if(st!=Status::Ok)return st;
        auto child=rm.child;
        st=resolve(to,child,budget);if(st!=Status::Ok)return st;
        const auto& leaf=(*to.nodes())[child];
        st=source.resolve_structure_member(w,rm.id,budget,wa);
        if(st==Status::NotFound){
            if(!writer_receive || key || (rm.must_understand && !rm.optional))return Status::Unsupported;
            auto missing=step(leaf,rm.id,ra,std::nullopt,rm.try_construct,false);
            missing.optional=rm.optional;
            if(leaf.kind==Kind::Structure && rm.optional){
                // 양의 wire 진화 근거가 있는 reader-only 필드는 자식을 물질화하지 않는다.
                missing.action=Action::Structure;
                missing.optional=true;
                missing.target_node=child;
            }else{
                if(!wire_leaf_kind(leaf.kind) && leaf.kind!=Kind::Enum && leaf.kind!=Kind::Bitmask && !rm.optional && leaf.kind!=Kind::Structure &&
                   leaf.kind!=Kind::Array && leaf.kind!=Kind::Sequence && leaf.kind!=Kind::Map &&
                   leaf.kind!=Kind::Union)return Status::Unsupported;
                missing.action=Action::DefaultMissing;
            }
            out.push_back(std::move(missing));
            continue;
        }
        if(st!=Status::Ok)return st;
        LayoutMemberDeclaration declared;
        st=source.structure_member_declaration(wa,budget,declared);if(st!=Status::Ok)return st;
        const auto& wm=std::get<StructSpec>(declared.owner.spec()).members.at(declared.index);
        if(wm.non_serialized || wm.optional!=rm.optional || wm.key!=rm.key)return Status::Unsupported;
        auto source_child=(*source.nodes())[wa.node].slots[wa.slot].child;
        st=resolve(from,source_child,budget);if(st!=Status::Ok)return st;
        const auto& writer_leaf=(*from.nodes())[source_child];
        if(leaf.kind==Kind::Structure && writer_leaf.kind==Kind::Structure){
            // 자식별 layout과 instance 좌표를 독립 유지한다.
            auto item=step(leaf,rm.id,ra,wa,rm.try_construct,key);
            item.action=Action::Structure;
            item.optional=rm.optional;
            item.target_node=child;item.source_node=source_child;
            st=structure_steps(target,source,to,from,child,source_child,level+1,writer_receive,budget,item.children,path,item.ancestor_distance,key);
            if(st!=Status::Ok)return st;
            out.push_back(std::move(item));
            continue;
        }
        if(!wire_leaf_kind(leaf.kind) && leaf.kind!=Kind::Enum && leaf.kind!=Kind::Bitmask){
            auto item=step(leaf,rm.id,ra,wa,rm.try_construct,key);
            item.optional=rm.optional;item.target_node=child;item.source_node=source_child;
            st=compound_step(target,source,to,from,item,level+1,writer_receive,budget,path);
            if(st!=Status::Ok)return st;
            out.push_back(std::move(item));continue;
        }
        auto item=step(leaf,rm.id,ra,wa,rm.try_construct,key);
        st=leaf_step(leaf,writer_leaf,item,budget,key);if(st!=Status::Ok)return st;
        if(nested){
            if(item.action==Action::CheckStringLength){
                if(WireAssignability::all_lengths_fit(leaf,writer_leaf)==true)item.action=Action::Copy;
                // 좁은 reader의 길이 조건은 writer 전체 exact decode 이후에 검사한다.
                else if(!writer_receive)return Status::Unsupported;
            }
        }
        item.optional=rm.optional;
        out.push_back(std::move(item));
    }
    return Status::Ok;
}

Status NativeConversionPlan::leaf_step(const WireSchemaNode& r,const WireSchemaNode& w,
        Step& item,OperationBudget& budget,bool require_fit) {
    if(r.kind!=w.kind)return Status::Unsupported;
    if(r.kind==Kind::Enum){
        // 앞 단계의 wire assignability가 선언 관계를 검증했다.
        // APPENDABLE writer의 추가 literal은 각 sample에서 reader domain과 비교한다.
        bool fit=true;
        for(const auto& literal:w.enumerated){
            auto st=budget.charge(binary_lookup_steps(r.enumerated.size()),0,0);if(st!=Status::Ok)return st;
            const auto pos=std::lower_bound(r.enumerated.begin(),r.enumerated.end(),literal.value,
                [](const auto& a,std::int32_t value){return a.value<value;});
            if(pos==r.enumerated.end() || pos->value!=literal.value){fit=false;break;}
        }
        if(fit)return Status::Ok;
        if(require_fit || item.key)return Status::Unsupported;
        const auto count=r.enumerated.size();
        if(count>(std::numeric_limits<std::size_t>::max)()/sizeof(std::int32_t))return Status::LimitExceeded;
        auto st=budget.charge(count,count,count*sizeof(std::int32_t));if(st!=Status::Ok)return st;
        item.action=Action::CheckEnumDomain;
        item.enum_values.reserve(count);
        for(const auto& literal:r.enumerated)item.enum_values.push_back(literal.value);
        return Status::Ok;
    }
    if(r.kind==Kind::Bitmask)return Status::Ok;
    if(wire_leaf_assignment(r.kind,w.kind)!=true)return Status::Unsupported;
    if(item.action==Action::CheckStringLength){
        if(WireAssignability::all_lengths_fit(r,w)==true)item.action=Action::Copy;
        else if(require_fit)return Status::Unsupported;
    }
    return Status::Ok;
}

NativeConversionPlan::Step NativeConversionPlan::step(const WireSchemaNode& leaf,std::optional<MemberId> member,
                     std::optional<LayoutAddress> to,std::optional<LayoutAddress> from,
                     TryConstruct failure,bool key) noexcept {
        const bool text=leaf.kind==Kind::String8 || leaf.kind==Kind::String16;
        return {member,to,from,leaf.kind,text?Action::CheckStringLength:Action::Copy,leaf.bound,failure,key};
    }

Status NativeConversionPlan::resolve(const WireSchema& schema,std::uint32_t& index,OperationBudget& budget) noexcept {
        const auto& nodes=*schema.nodes();
        while(nodes[index].related){
            const auto st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
            index=*nodes[index].related;
        }
        return Status::Ok;
    }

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
        bool graph=false;
        if(!replacement){
            st=budget.charge(plan.steps()->size(),0,0);if(st!=Status::Ok)return st;
            for(const auto& step:*plan.steps())if(compound_action(step.action)){
                graph=true;break;
            }
        }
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
