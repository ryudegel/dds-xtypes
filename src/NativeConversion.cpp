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

Status apply_conversion_text_policy(const NativeConversionPlan::Step& step,ValueInput& value,
                                    OperationBudget& budget,bool& use_default) {
    use_default=false;
    if(step.action!=NativeConversionPlan::Action::CheckStringLength ||
       !step.target_bound || !*step.target_bound)return Status::Ok;
    const auto count=value.kind==Kind::String8?std::get<std::string>(value.scalar).size():
        std::get<std::u16string>(value.scalar).size();
    if(count<=*step.target_bound)return Status::Ok;
    // 데이터의 알려진 길이 위반에만 owner의 정책을 적용한다.
    // 키, 예산, 할당, 바인딩 실패는 값으로 대체할 수 없다.
    if(step.key || step.on_failure==TryConstruct::Discard)return Status::LimitExceeded;
    if(step.on_failure==TryConstruct::UseDefault){use_default=true;return Status::Ok;}
    if(step.on_failure!=TryConstruct::Trim)return Status::Unsupported;
    const auto st=budget.charge(4,0,0);if(st!=Status::Ok)return st;
    trim_conversion_text(value,*step.target_bound);
    return Status::Ok;
}

Status copy_structure_child(const NativeConversionPlan::Step& step,const ConstBoundAccess& read,
                            StagedWrite& stage,OperationBudget& budget) {
    if(!step.target)return Status::Error;
    const DepthGuard depth(budget);if(depth.status()!=Status::Ok)return depth.status();
    std::optional<ConstBoundAccess::ChildLocation> source;
    if(step.source){
        const auto st=read.resolve_child_location(1,*step.source,source,budget);if(st!=Status::Ok)return st;
    }
    // writer 선언에 없거나 sample에서 생략된 optional은 이전 reader 인스턴스를 지운다.
    if(!source){
        if(!step.optional)return Status::Error;
        return stage.clear_structure_child(1,*step.target,step.target_node,budget);
    }
    if(source->node!=step.source_node)return Status::Error;
    std::uint64_t target=0;
    // present optional만 같은 reader stage/account에서 신규 자식을 만들 수 있다.
    auto st=stage.prepare_structure_child(1,*step.target,step.target_node,target,budget,step.optional);
    if(st!=Status::Ok)return st;
    for(const auto& field:step.children){
        if(!field.target)return Status::Error;
        if(field.action==NativeConversionPlan::Action::DefaultMissing){
            if(!field.optional || field.source)return Status::Error;
            // 중첩 reader 전용 optional 기본형은 같은 자식 stage에서 부재로 바꾼다.
            st=stage.clear_optional(target,*field.target,budget);if(st!=Status::Ok)return st;
            continue;
        }
        if(!field.source || (field.action!=NativeConversionPlan::Action::Copy &&
                            field.action!=NativeConversionPlan::Action::CheckStringLength))return Status::Error;
        if(field.optional){
            // optional 기본형은 자식의 실제 슬롯에서 부재와 값을 구분한다.
            bool present=false;
            st=read.slot_present(source->instance,*field.source,present,budget);if(st!=Status::Ok)return st;
            if(!present){
                st=stage.clear_optional(target,*field.target,budget);if(st!=Status::Ok)return st;
                continue;
            }
        }
        ValueInput value{};
        st=read.read_slot(source->instance,*field.source,value,budget);if(st!=Status::Ok)return st;
        if(value.kind!=field.kind)return Status::Error;
        bool use_default=false;
        st=apply_conversion_text_policy(field,value,budget,use_default);if(st!=Status::Ok)return st;
        if(use_default)return Status::Unsupported;
        st=stage.write_slot(target,*field.target,value,budget);if(st!=Status::Ok)return st;
    }
    return Status::Ok;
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
            WireAssignment verdict;
            // 실제 RX 표현이 있는 호출만 APPENDABLE 자식의 구분 가능성을 증명한다.
            st=WireAssignability::compare(to,from,budget,verdict,writer_encoding);if(st!=Status::Ok)return st;
            if(verdict.verdict!=WireAssignmentVerdict::Assignable)return Status::Unsupported;
            auto r=to.root(),w=from.root();
            st=resolve(to,r,budget);if(st!=Status::Ok)return st;
            st=resolve(from,w,budget);if(st!=Status::Ok)return st;
            const auto& reader=(*to.nodes())[r];const auto& writer=(*from.nodes())[w];
            const bool structure=reader.kind==Kind::Structure;
            // 양의 wire assignability는 모든 native execution action의 지원을 보증하지 않는다.
            // Extra writer fields were already decoded and validated. Only
            // emit reader actions after the directional wire comparison.
            if(structure){
                if(writer.kind!=Kind::Structure)
                    return Status::Unsupported;
            }else if(wire_leaf_assignment(reader.kind,writer.kind)!=true)return Status::Unsupported;
            const auto count=structure?reader.members.size():1;
            const auto max=(std::numeric_limits<std::size_t>::max)();
            if(count>(max-sizeof(State))/sizeof(Step))return Status::LimitExceeded;
            st=budget.charge(count,count,sizeof(State)+count*sizeof(Step));if(st!=Status::Ok)return st;
            auto next=std::make_shared<State>();
            next->target=target;next->source=source;next->steps.reserve(count);
            if(!structure){
                next->steps.push_back(step(reader,{},std::nullopt,std::nullopt,TryConstruct::Discard,false));
            }else{
                st=structure_steps(target,source,to,from,r,w,false,writer_encoding.has_value(),budget,next->steps);
                if(st!=Status::Ok)return st;
            }
            out.state_=std::move(next);return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }

Status NativeConversionPlan::structure_steps(const ValueLayout& target,const ValueLayout& source,
        const WireSchema& to,const WireSchema& from,std::uint32_t r,std::uint32_t w,
        bool nested,bool writer_receive,OperationBudget& budget,std::vector<Step>& out) {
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
    for(std::size_t i=0;i<reader.members.size();++i){
        const auto& rm=reader.members[i];
        if(rm.external || (nested && rm.key))return Status::Unsupported;
        LayoutAddress ra{},wa{};
        // NativeSchema는 동일 layout node 번호를 보존한다. 기존 MemberId 역색인을
        // 재사용하여 MUTABLE의 선언 순서 차이와 non-serialized 슬롯을 구별한다.
        st=target.resolve_structure_member(r,rm.id,budget,ra);if(st!=Status::Ok)return st;
        auto child=rm.child;
        st=resolve(to,child,budget);if(st!=Status::Ok)return st;
        const auto& leaf=(*to.nodes())[child];
        st=source.resolve_structure_member(w,rm.id,budget,wa);
        if(st==Status::NotFound){
            if(rm.key || (rm.must_understand && !rm.optional))return Status::Unsupported;
            if(nested && (!writer_receive || !rm.optional || rm.must_understand ||
                          !is_primitive(leaf.kind)))return Status::Unsupported;
            auto missing=step(leaf,rm.id,ra,std::nullopt,rm.try_construct,false);
            missing.optional=rm.optional;
            if(leaf.kind==Kind::Structure && rm.optional){
                // 양의 wire 진화 근거가 있는 reader-only 필드는 자식을 물질화하지 않는다.
                missing.action=Action::Structure;
                missing.optional=true;
                missing.target_node=child;
            }else{
                if(!wire_leaf_kind(leaf.kind))return Status::Unsupported;
                missing.action=Action::DefaultMissing;
            }
            out.push_back(std::move(missing));
            continue;
        }
        if(st!=Status::Ok)return st;
        LayoutMemberDeclaration declared;
        st=source.structure_member_declaration(wa,budget,declared);if(st!=Status::Ok)return st;
        const auto& wm=std::get<StructSpec>(declared.owner.spec()).members.at(declared.index);
        if(wm.non_serialized || wm.optional!=rm.optional || wm.external)return Status::Unsupported;
        auto source_child=(*source.nodes())[wa.node].slots[wa.slot].child;
        st=resolve(from,source_child,budget);if(st!=Status::Ok)return st;
        const auto& writer_leaf=(*from.nodes())[source_child];
        if(leaf.kind==Kind::Structure && writer_leaf.kind==Kind::Structure){
            // optional 여부가 동일한 인라인 자식 한 단계만 재귀적으로 연결한다.
            if(nested || rm.key || wm.key)return Status::Unsupported;
            auto item=step(leaf,rm.id,ra,wa,rm.try_construct,false);
            item.action=Action::Structure;
            item.optional=rm.optional;
            item.target_node=child;item.source_node=source_child;
            st=structure_steps(target,source,to,from,child,source_child,true,writer_receive,budget,item.children);
            if(st!=Status::Ok)return st;
            out.push_back(std::move(item));
            continue;
        }
        if(wire_leaf_assignment(leaf.kind,writer_leaf.kind)!=true)return Status::Unsupported;
        auto item=step(leaf,rm.id,ra,wa,rm.try_construct,rm.key||wm.key);
        if(nested){
            if(item.key)return Status::Unsupported;
            if(item.action==Action::CheckStringLength){
                if(WireAssignability::all_lengths_fit(leaf,writer_leaf)==true)item.action=Action::Copy;
                // 좁은 reader의 길이 조건은 writer 전체 exact decode 이후에 검사한다.
                else if(!writer_receive || item.on_failure==TryConstruct::UseDefault)return Status::Unsupported;
            }
        }
        item.optional=rm.optional;
        out.push_back(std::move(item));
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
        st=target.begin_write(plan.target(),stage,budget);if(st!=Status::Ok)return st;
        try{
            const auto restore_default=[&](const NativeConversionPlan::Step& item)->Status {
                if(!item.member || item.key)return Status::Unsupported;
                ValueSelector selector;
                const auto debit=budget.charge(1,1,sizeof(decltype(selector.path)::value_type));
                if(debit!=Status::Ok)return debit;
                selector.path.emplace_back(MemberSelector{*item.member});
                return stage.clear(ClearMode::Value,selector,budget);
            };
            for(const auto& step:*plan.steps()){
                if(step.action==NativeConversionPlan::Action::Structure){
                    st=copy_structure_child(step,read,stage,budget);if(st!=Status::Ok)return st;
                    continue;
                }
                if(step.action==NativeConversionPlan::Action::DefaultMissing){
                    st=restore_default(step);if(st!=Status::Ok)return st;
                    continue;
                }
                if(step.optional){
                    if(!step.source)return Status::Error;
                    bool present=false;
                    st=read.slot_present(1,*step.source,present,budget);
                    if(st!=Status::Ok)return st;
                    if(!present){
                        st=restore_default(step);if(st!=Status::Ok)return st;
                        continue;
                    }
                }
                ValueInput value{};
                st=step.source?read.read_slot(1,*step.source,value,budget):read.read_root_value(value,budget);
                if(st!=Status::Ok)return st;
                if(value.kind!=step.kind)return Status::Error;
                bool use_default=false;
                st=apply_conversion_text_policy(step,value,budget,use_default);if(st!=Status::Ok)return st;
                if(use_default){
                    st=restore_default(step);if(st!=Status::Ok)return st;
                    continue;
                }
                st=step.target?stage.write_slot(1,*step.target,value,budget):stage.write_root_value(value,budget);
                if(st!=Status::Ok)return st;
            }
            // 같은 target allocator/stage에서 전체 검증과 단일 발행을 기존 경로로 수행한다.
            return stage.commit_checked(budget);
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }

} // namespace dds::xtypes::detail
