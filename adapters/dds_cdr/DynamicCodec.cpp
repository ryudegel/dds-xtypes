#include "DynamicCodec.hpp"

namespace dds::xtypes::detail {

// Native/schema 경로의 state allocation, budget debit 및 atomic publish는 한 곳에 둔다.
Status WirePlan::compile(const SerializationIR& ir,BarePrimitiveProfile profile,
                         cdr::Xcdr2MapProfile map_profile,OperationBudget& budget,WirePlan& out) noexcept {
    if(!ir || !valid_profile(profile,map_profile))return Status::InvalidArgument;
    try {
        const auto count=ir.entry_count(),max=(std::numeric_limits<std::size_t>::max)();
        if(count>(max-sizeof(State))/sizeof(Entry))return Status::BudgetExceeded;
        auto status=budget.charge(count,count,sizeof(State)+count*sizeof(Entry));
        if(status!=Status::Ok)return status;
        auto state=std::make_shared<State>();
        state->ir=ir;state->profile=profile;state->map_profile=map_profile;
        state->entries.resize(count);
        const auto layout=ir.layout();
        status=layout?compile_native(ir,layout,profile,budget,state->entries):
                      compile_schema(ir,profile,budget,state->entries);
        if(status!=Status::Ok)return status;
        WirePlan next;next.state_=std::move(state);out=std::move(next);return Status::Ok;
    } catch(const std::bad_alloc&) {return Status::NoMemory;}
      catch(const std::length_error&) {return Status::LimitExceeded;}
      catch(...) {return Status::Error;}
}

// Native와 schema-only aggregate가 동일한 member vector와 budget 규칙을 사용한다.
Status WirePlan::reserve_members(Entry& entry,std::size_t count,bool required,OperationBudget& budget) {
    const auto max=(std::numeric_limits<std::size_t>::max)();
    if(count>max/sizeof(Member))return Status::BudgetExceeded;
    auto st=budget.charge(count,count,count*sizeof(Member));
    if(st!=Status::Ok)return st;
    entry.members.reserve(count);
    if(required){
        st=budget.charge(count,0,count*sizeof(MemberId));
        if(st!=Status::Ok)return st;
        entry.required.reserve(count);
    }
    return Status::Ok;
}

Status WirePlan::append_member(const SerializationIR& ir,Entry& entry,LayoutAddress address,
                               MemberId id,std::uint32_t source_child,bool optional,bool mu,bool reachable) {
    const auto child=ir.entry(source_child);
    if(!child)return Status::Error;
    entry.members.push_back({address,id,child->resolved,optional,mu,reachable});
    if(entry.kind==Kind::Structure && entry.extensibility==cdr::Extensibility::MUTABLE && !optional)
        entry.required.push_back(id);
    return Status::Ok;
}

Status WirePlan::compile_native(const SerializationIR& ir,const ValueLayout& layout,
                                BarePrimitiveProfile profile,OperationBudget& budget,
                                std::vector<Entry>& entries) {
    const auto& l=*layout.state_;
    const auto count=entries.size();
    if(l.nodes.size()!=count)return Status::Error;
    auto status=Status::Ok;
    const auto resolve=[&](std::uint32_t id,std::uint32_t& result)->Status {
        const auto edge=ir.entry(id);if(!edge)return Status::Error;
        result=edge->resolved;return Status::Ok;
    };
    const auto ext=[](AggregateExt v) {
        return v==AggregateExt::Final?cdr::Extensibility::FINAL:
            v==AggregateExt::Appendable?cdr::Extensibility::APPENDABLE:cdr::Extensibility::MUTABLE;
    };
    for(std::size_t i=0;i<count;++i) {
        auto& entry=entries[i];const auto& node=l.nodes[i];
        const auto op=ir.entry(static_cast<std::uint32_t>(i));
        if(!op)return Status::Error;
        entry.kind=node.kind;
        if(op->op==SerializationIR::Op::Alias)continue;
        // Bitset의 native 저장 비트와 Annex B holder는 sample wire 형식의
        // 근거가 아니다. XCDR1/2 holder·alignment 계약 확인 전 plan을 발행하지 않는다.
        if(op->op==SerializationIR::Op::Bitset)return Status::Unsupported;
        const auto& spec=l.model.arena()->at(l.model_nodes[i]);
        if(op->op==SerializationIR::Op::Structure || op->op==SerializationIR::Op::Union) {
            const auto* st=std::get_if<StructSpec>(&spec);
            const auto* un=std::get_if<UnionSpec>(&spec);
            if(!st && !un) return Status::Error;
            entry.extensibility=ext(st?st->ext:un->ext);
            status=reserve_members(entry,node.slots.size(),
                st && entry.extensibility==cdr::Extensibility::MUTABLE,budget);
            if(status!=Status::Ok)return status;
            for(std::size_t j=0;j<node.slots.size();++j) {
                const auto& slot=node.slots[j];const auto& site=l.member_sites[i][j];
                const auto& owner=l.model.arena()->at(site.owner);
                bool mu=false,reachable=true;
                if(st) {
                    const auto& m=std::get<StructSpec>(owner).members.at(site.index);
                    if(m.non_serialized) continue;
                    if(m.external || m.try_construct!=TryConstruct::Discard) return Status::Unsupported;
                    mu=m.must_understand || m.key;
                } else {
                    const auto& m=std::get<UnionSpec>(owner).branches.at(site.index);
                    if(m.external || m.try_construct!=TryConstruct::Discard) return Status::Unsupported;
                    mu=m.must_understand;
                    // base-first case table의 명시 라벨과 남은 domain을 사용한다.
                    reachable=!m.cases.labels.empty() ||
                        (m.cases.is_default && l.model.arena()->union_default_reachable(l.model_nodes[i]));
                }
                status=append_member(ir,entry,{layout.identity(),static_cast<std::uint32_t>(i),
                    static_cast<std::uint32_t>(j)},slot.member,slot.child,slot.optional,mu,reachable);
                if(status!=Status::Ok)return status;
            }
            if(un) {
                entry.mutable_union_zero=un->id_policy==UnionIdPolicy::ReserveZero;
                if(!node.discriminator || un->discriminator_try_construct!=TryConstruct::Discard)
                    return Status::Unsupported;
                std::uint32_t child=0;status=resolve(*node.discriminator,child);if(status!=Status::Ok) return status;
                entry.discriminator=child;
            }
        } else if(op->op==SerializationIR::Op::Array || op->op==SerializationIR::Op::Sequence ||
                  op->op==SerializationIR::Op::Map) {
            status=compile_collection(ir,l.nodes,node.kind,node.element,node.key,node.bound,profile,entry);
            if(status!=Status::Ok)return status;
            const auto valid=[](const CollectionFlags& f){return !f.external && f.try_construct==TryConstruct::Discard;};
            if(const auto* a=std::get_if<ArraySpec>(&spec)) {if(!valid(a->element_flags)) return Status::Unsupported;}
            if(const auto* a=std::get_if<SequenceSpec>(&spec)) {if(!valid(a->element_flags)) return Status::Unsupported;}
            if(const auto* a=std::get_if<MapSpec>(&spec)) {if(!valid(a->key_flags)||!valid(a->element_flags)) return Status::Unsupported;}
        } else {
            // 스칼라의 실제 폭·문자열 bound는 기존 leaf plan과 동일 경로에서 검증.
            status=PrimitiveWirePlan::compile_node(layout,static_cast<std::uint32_t>(i),profile,budget,entry.leaf);
            if(status!=Status::Ok) return status;
        }
    }
    return Status::Ok;
}

Status WirePlan::compile_schema(const SerializationIR& ir,BarePrimitiveProfile profile,
                                OperationBudget& budget,std::vector<Entry>& entries) {
    const auto schema=ir.schema();
    const auto* nodes=schema.nodes();
    if(!nodes || nodes->size()!=entries.size())return Status::InvalidArgument;
    const auto count=nodes->size();
    auto st=Status::Ok;
    for(std::size_t i=0;i<count;++i){
        auto& entry=entries[i];const auto& node=(*nodes)[i];entry.kind=node.kind;
        const auto op=ir.entry(static_cast<std::uint32_t>(i));if(!op)return Status::Error;
        if(op->op==SerializationIR::Op::Alias)continue;
        st=budget.charge(1,1,0);if(st!=Status::Ok)return st;
        if(node.kind==Kind::Structure){
            // 검증된 native projection의 base-first 순서와 직렬화 대상만 사용한다.
            // 원격 TypeObject의 정규 순서/상속 및 선택적 필드의 정확한 최대는
            // 별도의 의미 증거가 확정되기 전까지 확대하지 않는다.
            if(!schema.has_native_graph_evidence())return Status::InsufficientInformation;
            if(node.extensibility!=WireAggregateExt::Final)return Status::Unsupported;
            entry.extensibility=cdr::Extensibility::FINAL;
            st=reserve_members(entry,node.members.size(),false,budget);
            if(st!=Status::Ok)return st;
            for(const auto& m:node.members){
                if(!m.source_declaration_index)return Status::InsufficientInformation;
                if(m.optional || m.external || m.try_construct!=TryConstruct::Discard)
                    return Status::Unsupported;
                // 의미 순번은 실제 주소가 아니다. LayoutAddress는 항상 비어 있다.
                st=append_member(ir,entry,{},m.id,m.child,m.optional,m.must_understand || m.key,m.reachable);
                if(st!=Status::Ok)return st;
            }
        }else if(node.kind==Kind::Array || node.kind==Kind::Sequence || node.kind==Kind::Map){
            const auto known=[](const WireCollectionFlags& f){return f.external.has_value() && f.try_construct.has_value();};
            const auto valid=[](const WireCollectionFlags& f){return f.external==false && f.try_construct==TryConstruct::Discard;};
            if(!known(node.element_flags) || (node.kind==Kind::Map && !known(node.key_flags)))
                return Status::InsufficientInformation;
            if(!valid(node.element_flags) || (node.kind==Kind::Map && !valid(node.key_flags)))
                return Status::Unsupported;
            std::uint64_t bound=1;
            if(node.kind==Kind::Array){
                st=budget.charge(node.dimensions.size(),0,0);if(st!=Status::Ok)return st;
                try{bound=checked_array_extent(node.dimensions);}
                catch(const std::overflow_error&){return Status::LimitExceeded;}
                catch(const std::invalid_argument&){return Status::Malformed;}
            }else{
                if(!node.bound)return Status::InsufficientInformation;
                bound=*node.bound;
            }
            st=compile_collection(ir,*nodes,node.kind,node.element,node.key,bound,profile,entry);
        }else st=PrimitiveWirePlan::compile_schema_leaf(node,profile,entry.leaf);
        if(st!=Status::Ok)return st;
    }
    return Status::Ok;
}

Status GraphMaximum::prove(const WirePlan& plan,OperationBudget& budget,GraphSizeBound& out) noexcept {
    if(!plan)return Status::InvalidArgument;
    try {
        cdr::CdrSizeCalculator size(plan.profile().version,(std::numeric_limits<std::size_t>::max)());
        GraphMaximum proof(plan,budget);
        bool grows_without_limit=false;
        auto st=proof.recursive_growth(grows_without_limit);
        if(st!=Status::Ok)return st;
        if(grows_without_limit){out={GraphSizeBound::Knowledge::Unbounded,0};return Status::Ok;}
        st=proof.node(size,plan.root(),1);
        if(st==Status::Unsupported){out={};return Status::Ok;}
        if(st==Status::Ok)out={GraphSizeBound::Knowledge::Exact,size.size()};
        return st;
    }catch(const std::bad_alloc&){return Status::NoMemory;}
     catch(...){return Status::Error;}
}

Status GraphMaximum::recursive_growth(bool& result) {
    // XCDR1 PLAIN의 1개 필수 필드 구조체와 nonprimitive sequence로
    // 구성된 루트 순환만 인정한다. count=0으로 유한하게 끝낼 수 있고,
    // count=1인 반복마다 양의 바이트가 증가한다. 누적 길이 필드가 없다.
    if(!v1())return Status::Ok;
    // 공개 graph shape validation만으로는 재귀 선언의 constructibility를
    // 증명하지 못한다. 기존 native evidence가 있는 경로만 Unbounded 증명.
    if(!plan_.layout() && !plan_.ir().schema().has_native_graph_evidence())return Status::Ok;
    const auto root=plan_.root();
    auto index=root;
    bool saw_sequence=false;
    for(std::size_t i=0;i<plan_.entry_count();++i){
        const auto st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
        const auto& e=plan_.entry(index);
        if(e.kind==Kind::Sequence && !e.primitive_collection && e.element){
            saw_sequence=true;index=*e.element;
        }else if(e.kind==Kind::Structure && e.extensibility!=cdr::Extensibility::MUTABLE &&
                 e.members.size()==1 && !e.members.front().optional){
            index=e.members.front().child;
        }else return Status::Ok;
        if(index==root){result=saw_sequence;return Status::Ok;}
    }
    return Status::Ok;
}

Status GraphMaximum::union_members(cdr::CdrSizeCalculator& size,const WirePlan::Entry& e,std::size_t depth) {
    if(!e.discriminator)return Status::Error;
    const auto& disc=plan_.entry(*e.discriminator);
    if(!disc.leaf || disc.leaf.text())return Status::Unsupported;
    const bool mut=e.extensibility==cdr::Extensibility::MUTABLE;
    if(mut){
        if(!e.mutable_union_zero)return Status::Unsupported;
        const auto width=static_cast<std::uint32_t>(disc.leaf.width());
        if(!(v1()?size.parameter_header(0,width):size.compact_emheader(width)))return Status::LimitExceeded;
    }
    Status st=Status::Error;
    if(mut && v1()){cdr::CdrSizeCalculator::ScopedOrigin origin(size);st=node(size,*e.discriminator,depth+1);}
    else st=node(size,*e.discriminator,depth+1);
    if(st!=Status::Ok)return st;

    auto largest=size;
    bool reachable=false;
    for(const auto& branch:e.members){
        st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
        if(!branch.reachable)continue;
        reachable=true;
        // 각 도달 가능 branch를 동일한 discriminator 끝/원점에서 비교한다.
        // no-active는 여기서 끝나므로 어느 branch보다 커질 수 없다.
        auto candidate=size;
        if(mut && !candidate.sized_member_header(branch.id))return Status::LimitExceeded;
        const auto body=candidate.size();
        if(mut && v1()){cdr::CdrSizeCalculator::ScopedOrigin origin(candidate);st=node(candidate,branch.child,depth+1);}
        else st=node(candidate,branch.child,depth+1);
        if(st!=Status::Ok)return st;
        if(mut && candidate.size()-body>(std::numeric_limits<std::uint32_t>::max)())return Status::LimitExceeded;
        if(candidate.size()>largest.size())largest=candidate;
    }
    if(!reachable)return Status::Unsupported;
    size=largest;
    return Status::Ok;
}

Status GraphMaximum::map(cdr::CdrSizeCalculator& size,std::uint32_t index,const WirePlan::Entry& e,std::size_t depth) {
    if(!e.key || !e.element)return Status::Error;
    const auto declared=plan_.declared_bound(index);
    if(!declared || !*declared)return Status::Unsupported;
    auto count=*declared;
    const auto& key=plan_.entry(*e.key);
    if(!key.leaf)return Status::Unsupported;
    switch(key.kind){
    case Kind::Int8:case Kind::UInt8:count=(std::min)(count,std::uint64_t{256});break;
    case Kind::Int16:case Kind::UInt16:count=(std::min)(count,std::uint64_t{65536});break;
    case Kind::Int32:case Kind::UInt32:case Kind::Int64:case Kind::UInt64:break;
    case Kind::String8:case Kind::String16:{
        // 각 위치의 62개 알파벳·숫자 선택으로 동일한 최대 길이의
        // 서로 다른 유효 UTF 키를 만들 수 있을 때만 증명한다.
        const auto key_bound=plan_.declared_bound(*e.key);
        if(count>(std::numeric_limits<std::uint32_t>::max)() || !key_bound || !*key_bound)return Status::Unsupported;
        std::uint64_t distinct=1;
        for(std::uint64_t i=0;i<*key_bound && distinct<count;++i)distinct*=62;
        if(distinct<count)return Status::Unsupported;
        break;
    }
    default:return Status::Unsupported;
    }
    if(count>(std::numeric_limits<std::uint32_t>::max)())return Status::Unsupported;
    const bool delimited=!v1() && !e.primitive_collection;
    if(delimited && !size.dheader())return Status::LimitExceeded;
    const auto start=size.size();
    const bool printed=delimited && plan_.map_profile()==cdr::Xcdr2MapProfile::XTYPES_1_3_PRINTED;
    if(!printed && !size.scalar(4))return Status::LimitExceeded;
    // 각 서로 다른 key와 반복 가능한 최대 value는 독립적으로 선택된다.
    for(std::uint64_t i=0;i<count;++i){
        auto st=node(size,*e.key,depth+1);if(st!=Status::Ok)return st;
        st=node(size,*e.element,depth+1);if(st!=Status::Ok)return st;
    }
    return delimited && size.size()-start>(std::numeric_limits<std::uint32_t>::max)()?
        Status::LimitExceeded:Status::Ok;
}

Status GraphMaximum::node(cdr::CdrSizeCalculator& size,std::uint32_t index,std::size_t depth) {
    if(depth>path_.size() || depth>budget_.remaining().depth)return Status::BudgetExceeded;
    auto st=budget_.charge(depth,1,0);if(st!=Status::Ok)return st;
    const auto end=path_.begin()+(depth-1);
    // 구조적 증명에 해당하지 않는 순환은 depth/overflow를 Unbounded로 바꾸지 않는다.
    if(std::find(path_.begin(),end,index)!=end)return Status::Unsupported;
    *end=index;
    const auto& e=plan_.entry(index);
    if(e.leaf && !e.leaf.text())
        return size.scalar(e.leaf.width())?Status::Ok:Status::LimitExceeded;
    if(e.leaf.text() || e.kind==Kind::Sequence){
        // 동일 semantic plan의 선언 bound만 사용한다. 실행 cap과 Unknown은 구분한다.
        const auto declared=plan_.declared_bound(index);
        if(!declared || !*declared)return Status::Unsupported;
        const auto bound=*declared;
        const auto wire_limit=(std::numeric_limits<std::uint32_t>::max)();
        if(bound>(std::numeric_limits<std::size_t>::max)())return Status::LimitExceeded;
        const auto count=static_cast<std::size_t>(bound);
        if(e.leaf.text()){
            // ASCII/단일 UTF-16 code unit의 반복으로 선언 최대 길이에 도달 가능.
            // Core string은 NUL 포함, wstring은 UTF-16 바이트 길이 필드를 계산한다.
            const bool wide=e.leaf.element()==Kind::String16;
            if(bound>(wide?wire_limit/2u:wire_limit-1u))return Status::Unsupported;
            return (wide?size.wstring(count):size.string(count))?Status::Ok:Status::LimitExceeded;
        }
        // 실행 cap 대신 선언 count로 계산한다. XCDR2 nonprimitive는
        // DHEADER 안에 count와 각 원소를 쓰고, XCDR1은 count부터 쓴다.
        if(bound>wire_limit)return Status::Unsupported;
        if(!e.element)return Status::Error;
        const auto& child=plan_.entry(*e.element);
        if(e.primitive_collection){
            if(!child.leaf || child.leaf.text())return Status::Error;
            return size.sequence(count,child.leaf.width())?Status::Ok:Status::LimitExceeded;
        }
        if(!v1() && !size.dheader())return Status::LimitExceeded;
        const auto start=size.size();
        if(!size.scalar(4))return Status::LimitExceeded;
        // 정렬 후의 끝 오프셋은 입력 오프셋에 대해 단조 증가한다.
        // 증명된 원소 최대를 선언 개수만큼 반복하면 실제로 달성되며,
        // 각 방문의 예산과 지원 여부는 하위 증명에서 그대로 검사한다.
        for(std::size_t i=0;i<count;++i){
            st=node(size,*e.element,depth+1);if(st!=Status::Ok)return st;
        }
        return !v1() && size.size()-start>wire_limit?Status::LimitExceeded:Status::Ok;
    }
    if(e.kind==Kind::Map)return map(size,index,e,depth);
    if(e.kind==Kind::Array){
        const auto& child=plan_.entry(*e.element);
        if(e.primitive_collection)return size.array(e.extent,child.leaf.width())?Status::Ok:Status::LimitExceeded;
        if(!v1() && !size.dheader())return Status::LimitExceeded;
        const auto start=size.size();
        for(std::size_t i=0;i<e.extent;++i){st=node(size,*e.element,depth+1);if(st!=Status::Ok)return st;}
        return !v1() && size.size()-start>(std::numeric_limits<std::uint32_t>::max)()?Status::LimitExceeded:Status::Ok;
    }
    if(e.kind!=Kind::Structure && e.kind!=Kind::Union)return Status::Unsupported;
    const bool mut=e.extensibility==cdr::Extensibility::MUTABLE;
    if(!v1() && e.extensibility!=cdr::Extensibility::FINAL && !size.dheader())return Status::LimitExceeded;
    const auto start=size.size();
    if(e.kind==Kind::Union){
        st=union_members(size,e,depth);if(st!=Status::Ok)return st;
    }else for(const auto& m:e.members){
        // MUTABLE의 optional 부재는 생략된다. 발행 가능한 present의
        // 끝 오프셋이 앞서므로 일반 mutable 멤버 경로로 최대를 증명한다.
        if(m.optional && !mut){
            if(v1()){
                // XCDR1 PLAIN optional의 payload는 독립 원점이다.
                // 길이 증가로 Core의 parameter header가 줄어들지 않는다.
                cdr::CdrSizeCalculator local(plan_.profile().version,(std::numeric_limits<std::size_t>::max)());
                st=node(local,m.child,depth+1);if(st!=Status::Ok)return st;
                if(!local.size())return Status::Unsupported;
                if(local.size()>(std::numeric_limits<std::uint32_t>::max)())return Status::LimitExceeded;
                if(!size.parameter_header(m.id,static_cast<std::uint32_t>(local.size())) ||
                   !size.bytes(local.size()))return Status::LimitExceeded;
            }else{
                // XCDR2 PLAIN/DELIMITED는 동일 presence byte 뒤 present body를 붙인다.
                if(!size.optional_xcdr2())return Status::LimitExceeded;
                st=node(size,m.child,depth+1);if(st!=Status::Ok)return st;
            }
            continue;
        }
        const auto& child=plan_.entry(m.child);
        if(mut){
            const bool fixed=child.leaf && !child.leaf.text();
            if(!(fixed?(v1()?size.parameter_header(m.id,static_cast<std::uint32_t>(child.leaf.width())):
                    size.compact_emheader(static_cast<std::uint32_t>(child.leaf.width()))):size.sized_member_header(m.id)))
                return Status::LimitExceeded;
        }
        const auto body=size.size();
        if(mut && v1()){cdr::CdrSizeCalculator::ScopedOrigin origin(size);st=node(size,m.child,depth+1);}
        else st=node(size,m.child,depth+1);
        if(st!=Status::Ok)return st;
        if(mut && size.size()-body>(std::numeric_limits<std::uint32_t>::max)())return Status::LimitExceeded;
    }
    if(mut && v1() && !size.sentinel())return Status::LimitExceeded;
    return !v1() && e.extensibility!=cdr::Extensibility::FINAL &&
        size.size()-start>(std::numeric_limits<std::uint32_t>::max)()?Status::LimitExceeded:Status::Ok;
}

} // namespace dds::xtypes::detail
