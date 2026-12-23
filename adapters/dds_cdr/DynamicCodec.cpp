#include "AggregateSize.hpp"
#include "DynamicCodec.hpp"
#include "CanonicalKeyProjection.hpp"

namespace dds::xtypes::detail {

namespace {
MutableForm mutable_member_form(const WirePlan::Entry& child,bool force_sized) noexcept {
    return !force_sized && child.leaf && !child.leaf.text()?MutableForm::Compact:MutableForm::Sized;
}

// 실측은 실행 cap과 실제 presence를, 최대 증명은 선언 최대와 present를 사용한다.
template<class Body>
Status size_field(cdr::CdrSizeCalculator& size,const WirePlan& plan,bool mut,
                  const WirePlan::Member& m,bool present,std::size_t cap,Body body) {
    const auto version=plan.profile().version;
    if(mut){
        if(!present)return Status::Ok;
        const auto& child=plan.entry(m.child);
        return size_parameter(size,version,true,m.id,child.leaf.width(),mutable_member_form(child,false),body);
    }
    if(!m.optional)return body(size);
    if(version==cdr::CdrVersion::XCDR2){
        if(!size.optional_xcdr2())return Status::LimitExceeded;
        return present?body(size):Status::Ok;
    }
    cdr::CdrSizeCalculator local(version,cap);
    if(present){
        const auto st=body(local);if(st!=Status::Ok)return st;
        if(!local.size())return Status::Unsupported;
    }
    if(local.size()>(std::numeric_limits<std::uint32_t>::max)())return Status::LimitExceeded;
    return size.parameter_header(m.id,static_cast<std::uint32_t>(local.size())) && size.bytes(local.size())?
        Status::Ok:Status::LimitExceeded;
}

bool size_collection_prefix(cdr::CdrSizeCalculator& size,WirePlan::Entry::CollectionForm form,std::size_t& start) {
    if(form.delimited && !size.dheader())return false;
    start=size.size();
    return !form.counted || size.scalar(4);
}
} // namespace

// Native/schema 경로의 state allocation, budget debit 및 atomic publish는 한 곳에 둔다.
Status WirePlan::compile(const SerializationIR& ir,BarePrimitiveProfile profile,
                         cdr::Xcdr2MapProfile map_profile,OperationBudget& budget,WirePlan& out) noexcept {
    if(!ir || !valid_profile(profile,map_profile))return Status::InvalidArgument;
    if(ir.layout()){
        const auto admission=admit_sample_profile(ir.layout(),profile,budget);
        if(admission!=Status::Ok)return admission;
    }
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
    // NativeData의 owning child/slot을 사용한다. external은 포인터 ABI를 전송하지 않는다.
    // 실제 트리는 native 인스턴스 및 동일 Graph 실행 깊이/예산으로 제한한다.
    // TryConstruct는 reader 변환 정책이다. 정확한 writer decode는 원 선언을 검증한다.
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
                    mu=m.must_understand || m.key;
                } else {
                    const auto& m=std::get<UnionSpec>(owner).branches.at(site.index);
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
                if(!node.discriminator)
                    return Status::Unsupported;
                std::uint32_t child=0;status=resolve(*node.discriminator,child);if(status!=Status::Ok) return status;
                entry.discriminator=child;
            }
        } else if(op->op==SerializationIR::Op::Array || op->op==SerializationIR::Op::Sequence ||
                  op->op==SerializationIR::Op::Map) {
            status=compile_collection(ir,l.nodes,node.kind,node.element,node.key,node.bound,profile,entry);
            if(status!=Status::Ok)return status;
            if(const auto* map=std::get_if<MapSpec>(&spec)){
                if(map->key_flags.try_construct!=TryConstruct::Discard)
                    return Status::Unsupported;
            }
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
        if(op->op==SerializationIR::Op::Bitset)return Status::Unsupported;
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
                if(m.optional)
                    return Status::Unsupported;
                // 의미 순번은 실제 주소가 아니다. LayoutAddress는 항상 비어 있다.
                st=append_member(ir,entry,{},m.id,m.child,m.optional,m.must_understand || m.key,m.reachable);
                if(st!=Status::Ok)return st;
            }
        }else if(node.kind==Kind::Array || node.kind==Kind::Sequence || node.kind==Kind::Map){
            const auto known=[](const WireCollectionFlags& f){return f.external.has_value() && f.try_construct.has_value();};
            const auto valid=[](const WireCollectionFlags& f){return f.try_construct==TryConstruct::Discard;};
            if(!known(node.element_flags) || (node.kind==Kind::Map && !known(node.key_flags)))
                return Status::InsufficientInformation;
            if((!schema.has_native_graph_evidence() && !valid(node.element_flags)) ||
               (node.kind==Kind::Map && (node.key_flags.try_construct!=TryConstruct::Discard ||
                 (!schema.has_native_graph_evidence() && !valid(node.key_flags)))))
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
    if(mut && !e.mutable_union_zero)return Status::Unsupported;
    auto st=size_parameter(size,plan_.profile().version,mut,0,disc.leaf.width(),MutableForm::Compact,
        [&](auto& body){return node(body,*e.discriminator,depth+1);});
    if(st!=Status::Ok)return st;

    if(e.discriminator_only)return Status::Ok;
    auto largest=size;
    bool reachable=false;
    for(const auto& branch:e.members){
        st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
        if(!branch.reachable)continue;
        reachable=true;
        // 각 도달 가능 branch를 동일한 discriminator 끝/원점에서 비교한다.
        // no-active는 여기서 끝나므로 어느 branch보다 커질 수 없다.
        auto candidate=size;
        st=size_parameter(candidate,plan_.profile().version,mut,branch.id,0,MutableForm::Sized,
            [&](auto& body){return node(body,branch.child,depth+1);});
        if(st!=Status::Ok)return st;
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
    const auto form=e.collection_form(plan_.profile().version,plan_.map_profile());
    std::size_t start=0;
    if(!size_collection_prefix(size,form,start))return Status::LimitExceeded;
    // 각 서로 다른 key와 반복 가능한 최대 value는 독립적으로 선택된다.
    for(std::uint64_t i=0;i<count;++i){
        auto st=node(size,*e.key,depth+1);if(st!=Status::Ok)return st;
        st=node(size,*e.element,depth+1);if(st!=Status::Ok)return st;
    }
    return check_extent(size,start,form.delimited);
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
        const auto form=e.collection_form(plan_.profile().version,plan_.map_profile());
        std::size_t start=0;
        if(!size_collection_prefix(size,form,start))return Status::LimitExceeded;
        // 정렬 후의 끝 오프셋은 입력 오프셋에 대해 단조 증가한다.
        // 증명된 원소 최대를 선언 개수만큼 반복하면 실제로 달성되며,
        // 각 방문의 예산과 지원 여부는 하위 증명에서 그대로 검사한다.
        for(std::size_t i=0;i<count;++i){
            st=node(size,*e.element,depth+1);if(st!=Status::Ok)return st;
        }
        return check_extent(size,start,form.delimited);
    }
    if(e.kind==Kind::Map)return map(size,index,e,depth);
    if(e.kind==Kind::Array){
        const auto& child=plan_.entry(*e.element);
        if(e.primitive_collection)return size.array(e.extent,child.leaf.width())?Status::Ok:Status::LimitExceeded;
        const auto form=e.collection_form(plan_.profile().version,plan_.map_profile());
        std::size_t start=0;
        if(!size_collection_prefix(size,form,start))return Status::LimitExceeded;
        for(std::size_t i=0;i<e.extent;++i){st=node(size,*e.element,depth+1);if(st!=Status::Ok)return st;}
        return check_extent(size,start,form.delimited);
    }
    if(e.kind!=Kind::Structure && e.kind!=Kind::Union)return Status::Unsupported;
    AggregateFrame frame(plan_.profile().version,e.extensibility);
    if(!frame.begin(size))return Status::LimitExceeded;
    if(e.kind==Kind::Union){
        st=union_members(size,e,depth);if(st!=Status::Ok)return st;
    }else for(const auto& m:e.members){
        // present의 끝 오프셋이 absent보다 앞서지 않으므로 present로 최대를 증명한다.
        st=size_field(size,plan_,frame.mut,m,true,(std::numeric_limits<std::size_t>::max)(),
            [&](auto& body){return node(body,m.child,depth+1);});
        if(st!=Status::Ok)return st;
    }
    return frame.finish(size);
}

// 실제 표본의 graph size 및 canonical key 실행은 기존 wire archive가 소유한다.
Status GraphSizer::measure(std::size_t& out) {
        if(!plan_.layout())return Status::Precondition;
        cdr::CdrSizeCalculator size(plan_.profile().version,plan_.profile().max_bytes);
        auto st=node(size,plan_.root(),1,1);if(st==Status::Ok)out=size.size();return st;}

Status GraphSizer::member(cdr::CdrSizeCalculator& size,const WirePlan::Member& m,std::uint64_t parent,std::size_t depth) {
        if(!m.address.layout_id)return Status::Precondition;
        const auto& child=plan_.entry(m.child);
        if(child.leaf) {
            if(child.leaf.text()) {
                std::size_t units=0;
                const auto st=access_.slot_text_units(parent,m.address,child.leaf.element(),units,budget_);
                return st==Status::Ok?child.leaf.advance_size(size,units):st;
            }
            ValueInput v{};auto st=access_.read_slot(parent,m.address,v,budget_);
            return st==Status::Ok?scalar(size,child,v):st;
        }
        std::optional<std::uint64_t> id;
        auto st=access_.resolve_child(parent,m.address,id,budget_);
        return st!=Status::Ok?st:!id?Status::NotFound:node(size,m.child,*id,depth);
    }

Status GraphSizer::scalar(cdr::CdrSizeCalculator& size,const WirePlan::Entry& e,const ValueInput& v) {
        if(v.kind!=e.leaf.element())return Status::Error;
        std::size_t n=1;
        if(e.leaf.text())n=v.kind==Kind::String8?std::get<std::string>(v.scalar).size():std::get<std::u16string>(v.scalar).size();
        return e.leaf.advance_size(size,n);
    }


Status GraphSizer::aggregate(cdr::CdrSizeCalculator& size,const WirePlan::Entry& e,std::uint64_t id,std::size_t depth) {
        AggregateFrame frame(plan_.profile().version,e.extensibility);
        if(!frame.begin(size))return Status::LimitExceeded;
        if(e.kind==Kind::Union){
            ValueInput v{};auto st=access_.union_discriminator(id,v,budget_);if(st!=Status::Ok)return st;
            const auto& disc=plan_.entry(*e.discriminator);
            st=size_parameter(size,plan_.profile().version,frame.mut,0,disc.leaf.width(),MutableForm::Compact,
                [&](auto& body){return scalar(body,disc,v);});
            if(st!=Status::Ok)return st;
            if(e.discriminator_only)return frame.finish(size);
            std::optional<MemberId> active;st=access_.union_active_member(id,active,budget_);if(st!=Status::Ok)return st;
            if(active){
                bool found=false;
                for(const auto& m:e.members){
                    st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
                    if(m.id!=*active)continue;
                    found=true;
                    st=size_parameter(size,plan_.profile().version,frame.mut,m.id,0,MutableForm::Sized,
                        [&](auto& body){return member(body,m,id,depth+1);});
                    if(st!=Status::Ok)return st;
                    break;
                }
                if(!found)return Status::Error;
            }
        }else for(const auto& m:e.members){
            bool present=false;auto st=access_.slot_present(id,m.address,present,budget_);if(st!=Status::Ok)return st;
            if(!present && !m.optional)return Status::Error;
            st=size_field(size,plan_,frame.mut,m,present,plan_.profile().max_bytes,
                [&](auto& body){return member(body,m,id,depth+1);});
            if(st!=Status::Ok)return st;
        }
        return frame.finish(size);
    }

Status GraphSizer::node(cdr::CdrSizeCalculator& size,std::uint32_t index,std::uint64_t id,std::size_t depth) {
        if(depth>32 || depth>budget_.remaining().depth)return Status::BudgetExceeded;
        auto st=budget_.charge(1,1,0);if(st!=Status::Ok)return st;
        const auto& e=plan_.entry(index);
        if(e.leaf){
            if(e.leaf.text()) {
                std::size_t units=0;st=access_.root_text_units(e.leaf.element(),units,budget_);
                return st==Status::Ok?e.leaf.advance_size(size,units):st;
            }
            ValueInput v{};st=access_.read_root_value(v,budget_);
            return st==Status::Ok?scalar(size,e,v):st;
        }
        if(e.kind==Kind::Structure || e.kind==Kind::Union)return aggregate(size,e,id,depth);
        if(e.kind!=Kind::Array && e.kind!=Kind::Sequence && e.kind!=Kind::Map)return Status::Unsupported;
        std::size_t count=0;st=access_.collection_count(id,count,budget_);if(st!=Status::Ok)return st;
        if(count>e.limit || !length_ok(count) || (e.kind==Kind::Array && count!=e.extent))return Status::LimitExceeded;
        const auto& child=plan_.entry(*e.element);
        if(e.primitive_collection && e.kind!=Kind::Map)
            return result(e.kind==Kind::Array?size.array(count,child.leaf.width()):size.sequence(count,child.leaf.width()));
        const auto form=e.collection_form(plan_.profile().version,plan_.map_profile());
        std::size_t start=0;
        if(!size_collection_prefix(size,form,start))return Status::LimitExceeded;
        for(std::size_t i=0;i<count;++i){
            st=budget_.charge(1,1,0);if(st!=Status::Ok)return st;
            std::uint64_t instance=0;
            if(e.kind==Kind::Map) {
                const auto& key=plan_.entry(*e.key).leaf;
                if(!key) return Status::Error;
                std::size_t nk=0,nv=0;
                st=access_.map_measure_entry(id,i,key.element(),
                    child.leaf?std::optional<Kind>{child.leaf.element()}:std::nullopt,
                    nk,nv,instance,budget_);
                if(st!=Status::Ok)return st;
                st=key.advance_size(size,nk);if(st!=Status::Ok)return st;
                st=child.leaf?child.leaf.advance_size(size,nv):node(size,*e.element,instance,depth+1);
            } else if(child.leaf && child.leaf.text()) {
                std::size_t units=0;
                st=access_.collection_text_units(id,i,child.leaf.element(),units,budget_);
                if(st==Status::Ok)st=child.leaf.advance_size(size,units);
            } else if(child.leaf) {
                ValueInput value{};
                st=access_.collection_value(id,i,value,budget_);
                if(st==Status::Ok)st=scalar(size,child,value);
            } else {
                st=access_.collection_child(id,i,instance,budget_);
                if(st==Status::Ok)st=node(size,*e.element,instance,depth+1);
            }
            if(st!=Status::Ok)return st;
        }
        return check_extent(size,start,form.delimited);
    }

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
            auto next=std::make_shared<State>();next->layout=layout;next->byte_limit=byte_limit;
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
                p.unbounded?std::nullopt:std::optional<std::size_t>{p.maximum},p.byte_limit);
            out=next;return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }

// Graph read/write callbacks와 실제 encode/decode execution을 같은 CPP에 유지한다.
Status GraphWriter::write(cdr::CdrBuffer& b) {
        return plan_.layout()?node(b,plan_.root(),1,1):Status::Precondition;
    }

Status GraphWriter::scalar(cdr::CdrBuffer& b,const WirePlan::Entry& entry,const ValueInput& value) {
        if(!entry.leaf) return Status::Error;
        if(entry.leaf.text()) {
            const auto n=value.kind==Kind::String8?std::get<std::string>(value.scalar).size():
                std::get<std::u16string>(value.scalar).size();
            if(n>entry.leaf.limit()) return Status::LimitExceeded;
            if(n>(std::numeric_limits<std::size_t>::max)()/entry.leaf.width()) return Status::BudgetExceeded;
            const auto debit=budget_.charge(n,n,n*entry.leaf.width());if(debit!=Status::Ok) return debit;
        }
        return PrimitiveScalarCodec::write(b,entry.leaf,value)?Status::Ok:Status::Error;
    }

Status GraphWriter::member(cdr::CdrBuffer& b,const WirePlan::Member& m,std::uint64_t parent,std::size_t depth) {
        const auto& child=plan_.entry(m.child);
        if(child.leaf) {
            ValueInput value{};
            const auto status=access_.read_slot(parent,m.address,value,budget_);
            return status==Status::Ok?scalar(b,child,value):status;
        }
        std::optional<std::uint64_t> id;
        const auto status=access_.resolve_child(parent,m.address,id,budget_);
        if(status!=Status::Ok) return status;
        return id?node(b,m.child,*id,depth):Status::NotFound;
    }

bool GraphWriter::member_body(cdr::CdrBuffer& b,void* opaque) {
        auto& m=*static_cast<MemberContext*>(opaque);auto& c=m.aggregate;
        c.status=c.self.member(b,m.member,c.instance,c.depth+1);
        return c.status==Status::Ok;
    }

bool GraphWriter::optional(cdr::CdrBuffer& b,Context& c,const WirePlan::Member& m) {
        bool present=false;
        c.status=access_.slot_present(c.instance,m.address,present,budget_);
        if(c.status!=Status::Ok) return false;
        MemberContext context{c,m};
        if(b.version()==cdr::CdrVersion::XCDR2)
            return cdr::AggregateCodec::write_optional(b,present,member_body,&context);
        if(!present) return cdr::AggregateCodec::write_optional_xcdr1(b,m.id,false,0,nullptr,nullptr,m.must_understand);
        cdr::CdrSizeCalculator local(plan_.profile().version,plan_.profile().max_bytes);
        GraphSizer sizing(plan_,access_,budget_);
        c.status=sizing.member(local,m,c.instance,c.depth+1);
        if(c.status!=Status::Ok)return false;
        if(!local.size() || local.size()>(std::numeric_limits<std::uint32_t>::max)()){
            c.status=Status::Unsupported;return false;}
        return cdr::AggregateCodec::write_optional_xcdr1(b,m.id,true,static_cast<std::uint32_t>(local.size()),
            member_body,&context,m.must_understand);
    }

bool GraphWriter::mutable_body(cdr::CdrBuffer& b,void* opaque) {
        auto& c=*static_cast<Context*>(opaque);auto& self=c.self;
        for(const auto& m:self.plan_.entry(c.node).members) {
            bool present=false;
            c.status=self.access_.slot_present(c.instance,m.address,present,self.budget_);
            if(c.status!=Status::Ok) return false;
            if(!present) {
                if(m.optional) continue;
                c.status=Status::Error;return false;
            }
            MemberContext context{c,m};
            const auto& child=self.plan_.entry(m.child);
            const bool ok=mutable_member_form(child,false)==MutableForm::Compact?
                cdr::AggregateCodec::write_mutable_member_compact(b,m.id,m.must_understand,
                    static_cast<std::uint32_t>(child.leaf.width()),member_body,&context):
                cdr::AggregateCodec::write_mutable_member_sized(b,m.id,m.must_understand,member_body,&context);
            if(!ok) return false;
        }
        return b.version()!=cdr::CdrVersion::XCDR1 || cdr::Xcdr1Codec::write_sentinel(b);
    }

bool GraphWriter::structure_body(cdr::CdrBuffer& b,void* opaque) {
        auto& c=*static_cast<Context*>(opaque);
        const auto& e=c.self.plan_.entry(c.node);
        for(const auto& m:e.members) {
            if(m.optional) {
                if(!c.self.optional(b,c,m)) return false;
                continue;
            }
            c.status=c.self.member(b,m,c.instance,c.depth+1);
            if(c.status!=Status::Ok) return false;
        }
        return true;
    }

bool GraphWriter::map_body(cdr::CdrBuffer& b,std::size_t index,void* opaque) {
        auto& c=*static_cast<Context*>(opaque);auto& self=c.self;
        const auto& e=self.plan_.entry(c.node);const auto& child=self.plan_.entry(*e.element);
        c.status=self.budget_.charge(1,1,0);if(c.status!=Status::Ok) return false;
        MapKey key{};ValueInput value{};std::uint64_t id=0;
        c.status=child.leaf?self.access_.map_scalar_entry(c.instance,index,key,value,self.budget_):
            self.access_.map_entry(c.instance,index,key,id,self.budget_);
        if(c.status!=Status::Ok) return false;
        c.status=self.scalar(b,self.plan_.entry(*e.key),{key.kind,std::move(key.value)});
        if(c.status!=Status::Ok) return false;
        c.status=child.leaf?self.scalar(b,child,value):self.node(b,*e.element,id,c.depth+1);
        return c.status==Status::Ok;
    }

bool GraphWriter::element_body(cdr::CdrBuffer& b,std::size_t index,void* opaque) {
        auto& c=*static_cast<Context*>(opaque);
        auto& self=c.self;const auto& e=self.plan_.entry(c.node);
        const auto& child=self.plan_.entry(*e.element);
        c.status=self.budget_.charge(1,1,0);if(c.status!=Status::Ok) return false;
        if(child.leaf) {
            ValueInput value{};
            c.status=self.access_.collection_value(c.instance,index,value,self.budget_);
            if(c.status==Status::Ok) c.status=self.scalar(b,child,value);
        } else {
            std::uint64_t id=0;
            c.status=self.access_.collection_child(c.instance,index,id,self.budget_);
            if(c.status==Status::Ok) c.status=self.node(b,*e.element,id,c.depth+1);
        }
        return c.status==Status::Ok;
    }

bool GraphWriter::discriminator_body(cdr::CdrBuffer& b,void* opaque) {
        auto& u=*static_cast<UnionContext*>(opaque);auto& c=u.aggregate;
        c.status=c.self.scalar(b,c.self.plan_.entry(*c.self.plan_.entry(c.node).discriminator),u.discriminator);
        return c.status==Status::Ok;
    }

bool GraphWriter::union_branch_body(cdr::CdrBuffer& b,void* opaque) {
        auto& u=*static_cast<UnionContext*>(opaque);auto& c=u.aggregate;
        if(!u.branch) return true;
        c.status=c.self.member(b,*u.branch,c.instance,c.depth+1);return c.status==Status::Ok;
    }

bool GraphWriter::union_body(cdr::CdrBuffer& b,void* opaque) {
        return discriminator_body(b,opaque) && union_branch_body(b,opaque);
    }

bool GraphWriter::union_selector(void* opaque,std::uint32_t& id,cdr::BodyCodec& branch) {
        auto& u=*static_cast<UnionContext*>(opaque);
        id=u.branch?u.branch->id:0;branch=u.branch?union_branch_body:nullptr;return true;
    }

bool GraphWriter::write_union(cdr::CdrBuffer& b,Context& c) {
        const auto& e=plan_.entry(c.node);
        UnionContext u{c};
        c.status=access_.union_discriminator(c.instance,u.discriminator,budget_);
        if(c.status!=Status::Ok) return false;
        if(e.discriminator_only)return discriminator_body(b,&u);
        std::optional<MemberId> active;
        c.status=access_.union_active_member(c.instance,active,budget_);if(c.status!=Status::Ok) return false;
        if(active) {
            for(const auto& m:e.members) {
                c.status=budget_.charge(1,0,0);if(c.status!=Status::Ok) return false;
                if(m.id==*active) {u.branch=&m;break;}
            }
            if(!u.branch) {c.status=Status::Error;return false;}
        }
        if(e.extensibility==cdr::Extensibility::MUTABLE) {
            const auto width=plan_.entry(*e.discriminator).leaf.width();
            return cdr::AggregateCodec::write_mutable_union_sized(b,discriminator_body,
                static_cast<std::uint32_t>(width),union_selector,&u,u.branch && u.branch->must_understand);
        }
        return cdr::AggregateCodec::write(b,e.extensibility,union_body,&u);
    }

Status GraphWriter::node(cdr::CdrBuffer& b,std::uint32_t index,std::uint64_t instance,std::size_t depth) {
        if(depth>stack_limit || depth>budget_.remaining().depth) return Status::BudgetExceeded;
        const auto debit=budget_.charge(1,1,0);if(debit!=Status::Ok) return debit;
        const auto& e=plan_.entry(index);
        if(e.leaf) {
            if(instance!=1) return Status::Error;
            ValueInput value{};const auto status=access_.read_root_value(value,budget_);
            return status==Status::Ok?scalar(b,e,value):status;
        }
        Context context{*this,index,instance,depth};
        bool ok=false;
        if(e.kind==Kind::Structure) {
            ok=cdr::AggregateCodec::write(b,e.extensibility,
                e.extensibility==cdr::Extensibility::MUTABLE?mutable_body:structure_body,&context);
        } else if(e.kind==Kind::Union) {
            ok=write_union(b,context);
        } else if(e.kind==Kind::Array || e.kind==Kind::Sequence || e.kind==Kind::Map) {
            std::size_t count=0;
            auto status=access_.collection_count(instance,count,budget_);if(status!=Status::Ok) return status;
            if(count>e.limit || (e.kind==Kind::Array && count!=e.extent)) return Status::LimitExceeded;
            if(e.kind!=Kind::Map && e.primitive_collection) {
                const auto& leaf=plan_.entry(*e.element).leaf;
                return PrimitiveBlockCodec::write_collection(b,access_,instance,count,leaf,e.limit,
                                                             e.kind==Kind::Sequence,budget_);
            }
            ok=cdr::CollectionCodec::write(b,collection_kind(e.kind),e.primitive_collection,count,e.limit,
                                          e.kind==Kind::Map?map_body:element_body,&context,plan_.map_profile());
        } else return Status::Unsupported;
        return ok?Status::Ok:context.status==Status::Ok?Status::Error:context.status;
    }

Status DynamicEncoder::size(const NativeData& data,OperationBudget& budget,std::size_t& out) const noexcept {
    ConstBoundAccess access;
    std::size_t count=0;
    return measure_bound(data,access,count,budget,out,nullptr);
}

// 측정과 송신은 같은 revision을 읽는다. 크기 조회만 하는 경우 문자열을 복제하지 않는다.
Status DynamicEncoder::measure_bound(const NativeData& data,ConstBoundAccess& access,std::size_t& count,
                                     OperationBudget& budget,std::size_t& out,ValueInput* captured_text) const noexcept {
    const auto* graph=execution_.graph();
    const auto* flat=execution_.flat();
    const auto* root=execution_.root_leaf();
    if(!graph && !flat && !root)return Status::Precondition;
    if(flat && flat->depth()>budget.remaining().depth)return Status::BudgetExceeded;
    try {
        auto st=data.bind_read(graph?graph->layout():flat?flat->layout():root->layout(),access);
        if(st!=Status::Ok)return st;
        if(graph)return GraphSizer(*graph,access,budget).measure(out);
        const auto profile=flat?flat->profile():root->profile();
        cdr::CdrSizeCalculator size(profile.version,profile.max_bytes);
        st=execution_.visit_leaves([&](const PrimitiveWirePlan& p,const FinalAggregatePlan::Leaf* field){
            std::uint64_t parent=1;
            auto status=field?FinalAggregatePlan::read_parent(access,*field,parent,budget):budget.charge(1,0,0);
            if(status!=Status::Ok)return status;
            std::size_t units=1;
            if(p.collection()){
                std::optional<std::uint64_t> id{parent};
                if(field){
                    status=access.resolve_child(parent,field->path.back(),id,budget);
                    if(status!=Status::Ok)return status;
                    if(!id)return Status::Error;
                }
                status=access.collection_count(*id,units,budget);
            }else if(p.text()){
                if(field)status=access.slot_text_units(parent,field->path.back(),p.element(),units,budget);
                else if(!captured_text)status=access.root_text_units(p.element(),units,budget);
                else{
                    status=access.read_root_value(*captured_text,budget);
                    if(status!=Status::Ok)return status;
                    if(captured_text->kind!=p.element())return Status::Error;
                    units=p.element()==Kind::String8?std::get<std::string>(captured_text->scalar).size():
                        std::get<std::u16string>(captured_text->scalar).size();
                }
            }else if(field){
                bool present=false;
                status=access.slot_present(parent,field->path.back(),present,budget);
                if(status==Status::Ok && !present)return Status::Error;
            }
            if(status!=Status::Ok)return status;
            if(!field)count=units;
            return p.advance_size(size,units);
        });
        if(st==Status::Ok)out=size.size();
        return st;
    } catch(const std::bad_alloc&) {return Status::NoMemory;}
      catch(const std::length_error&) {return graph && captured_text?Status::LimitExceeded:Status::Error;}
      catch(...) {return Status::Error;}
}

Status DynamicEncoder::encode_atomic(const NativeData& data,OperationBudget& budget,
                                     std::vector<std::uint8_t>& out) const noexcept {
    ConstBoundAccess access;
    std::size_t count=0,bytes=0;
    ValueInput text_value{};
    auto status=measure_bound(data,access,count,budget,bytes,&text_value);
    if(status!=Status::Ok)return status;
    const auto* graph=execution_.graph();
    const auto* flat=execution_.flat();
    const auto profile=graph?graph->profile():flat?flat->profile():execution_.root_leaf()->profile();
    // 기존 예산 계약 유지. graph는 사전 한도 확인 후 실제 쓰기 성공 시 차감한다.
    if(graph){
        if(bytes>budget.remaining().bytes/2)return Status::BudgetExceeded;
    }else{
        if(bytes>(std::numeric_limits<std::size_t>::max)()/2)return Status::BudgetExceeded;
        status=budget.charge(1,count,2*bytes);
        if(status!=Status::Ok)return status;
    }
    try {
        cdr::CdrBuffer buffer(profile.version,profile.endian,profile.max_bytes);
        if(!buffer.set_string_validation(cdr::StringValidation::Strict))return Status::Error;
        if(!buffer.reserve_output(bytes))return Status::LimitExceeded;
        if(graph){
            GraphWriter writer(*graph,access,budget);
            status=writer.write(buffer);
        }else status=write_leaves(buffer,access,count,bytes,text_value,budget);
        if(status!=Status::Ok)return status;
        if(buffer.input_size()!=bytes)return Status::Error;
        if(graph){
            status=budget.charge(1,0,2*bytes);
            if(status!=Status::Ok)return status;
        }
        std::vector<std::uint8_t> next;
        if(!buffer.exchange_output(next))return Status::Error;
        out.swap(next);
        return Status::Ok;
    } catch(const std::bad_alloc&) {return Status::NoMemory;}
      catch(const std::length_error&) {return Status::LimitExceeded;}
      catch(...) {return Status::Error;}
}

Status DynamicEncoder::write_leaves(cdr::CdrBuffer& buffer,ConstBoundAccess& access,
        std::size_t root_count,std::size_t bytes,ValueInput& captured,OperationBudget& budget) const {
    return execution_.visit_leaves([&](const PrimitiveWirePlan& p,const FinalAggregatePlan::Leaf* field){
        std::uint64_t parent=1;
        if(field){
            const auto st=FinalAggregatePlan::read_parent(access,*field,parent,budget);
            if(st!=Status::Ok)return st;
        }
        if(p.collection()){
            std::optional<std::uint64_t> id{parent};
            auto count=root_count;
            if(field){
                auto st=access.resolve_child(parent,field->path.back(),id,budget);
                if(st!=Status::Ok)return st;
                if(!id)return Status::Error;
                st=access.collection_count(*id,count,budget);
                if(st!=Status::Ok)return st;
            }
            return PrimitiveBlockCodec::write_collection(buffer,access,*id,count,p,p.limit(),p.sequence(),budget);
        }
        ValueInput value{};
        if(!field && p.text())value=std::move(captured);
        else{
            const auto st=field?access.read_slot(parent,field->path.back(),value,budget):
                                access.read_root_value(value,budget);
            if(st!=Status::Ok)return st;
        }
        if(value.kind!=p.element())return Status::Error;
        if(p.text()){
            const auto units=p.element()==Kind::String8?std::get<std::string>(value.scalar).size():
                std::get<std::u16string>(value.scalar).size();
            if(units>(std::numeric_limits<std::size_t>::max)()/p.width())return Status::BudgetExceeded;
            const auto st=budget.charge(units,units,field?units*p.width():bytes);
            if(st!=Status::Ok)return st;
        }
        return PrimitiveScalarCodec::write(buffer,p,value)?Status::Ok:Status::Error;
    });
}

} // namespace dds::xtypes::detail
