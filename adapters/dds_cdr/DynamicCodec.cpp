#include "DynamicCodec.hpp"
#include "CanonicalKeyProjection.hpp"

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

Status GraphSizer::parameter(cdr::CdrSizeCalculator& size,const WirePlan::Member& m,std::uint64_t id,std::size_t depth,bool force_sized) {
        const auto& child=plan_.entry(m.child);
        const bool fixed=!force_sized && child.leaf && !child.leaf.text();
        if(! (fixed?(v1()?size.parameter_header(m.id,static_cast<std::uint32_t>(child.leaf.width())):
                   size.compact_emheader(static_cast<std::uint32_t>(child.leaf.width()))):size.sized_member_header(m.id)))
            return Status::LimitExceeded;
        const auto start=size.size();
        Status st=Status::Error;
        if(v1()){cdr::CdrSizeCalculator::ScopedOrigin origin(size);st=member(size,m,id,depth);}
        else st=member(size,m,id,depth);
        return st!=Status::Ok?st:result(length_ok(size.size()-start));
    }

Status GraphSizer::optional(cdr::CdrSizeCalculator& size,const WirePlan::Member& m,std::uint64_t id,std::size_t depth,bool present) {
        if(!v1()){
            if(!size.optional_xcdr2())return Status::LimitExceeded;
            return present?member(size,m,id,depth):Status::Ok;
        }
        cdr::CdrSizeCalculator local(plan_.profile().version,plan_.profile().max_bytes);
        if(present){auto st=member(local,m,id,depth);if(st!=Status::Ok)return st;
            if(!local.size())return Status::Unsupported;}
        if(!length_ok(local.size()))return Status::LimitExceeded;
        return result(size.parameter_header(m.id,static_cast<std::uint32_t>(local.size())) && size.bytes(local.size()));
    }

Status GraphSizer::aggregate(cdr::CdrSizeCalculator& size,const WirePlan::Entry& e,std::uint64_t id,std::size_t depth) {
        const bool mut=e.extensibility==cdr::Extensibility::MUTABLE;
        const bool delimited=!v1() && e.extensibility!=cdr::Extensibility::FINAL;
        if(delimited && !size.dheader())return Status::LimitExceeded;
        const auto start=size.size();
        if(e.kind==Kind::Union){
            ValueInput v{};auto st=access_.union_discriminator(id,v,budget_);if(st!=Status::Ok)return st;
            const auto& disc=plan_.entry(*e.discriminator);
            if(mut && !(v1()?size.parameter_header(0,static_cast<std::uint32_t>(disc.leaf.width())):
                        size.compact_emheader(static_cast<std::uint32_t>(disc.leaf.width()))))return Status::LimitExceeded;
            if(mut && v1()){cdr::CdrSizeCalculator::ScopedOrigin origin(size);st=scalar(size,disc,v);}
            else st=scalar(size,disc,v);
            if(st!=Status::Ok)return st;
            std::optional<MemberId> active;st=access_.union_active_member(id,active,budget_);if(st!=Status::Ok)return st;
            if(active){bool found=false;for(const auto& m:e.members){
                st=budget_.charge(1,0,0);if(st!=Status::Ok)return st;
                if(m.id==*active){found=true;st=mut?parameter(size,m,id,depth+1,true):member(size,m,id,depth+1);if(st!=Status::Ok)return st;break;}}
                if(!found)return Status::Error;}
        }else for(const auto& m:e.members){
            bool present=false;auto st=access_.slot_present(id,m.address,present,budget_);if(st!=Status::Ok)return st;
            if(!present && !m.optional)return Status::Error;
            if(mut){if(!present)continue;st=parameter(size,m,id,depth+1,false);}
            else st=m.optional?optional(size,m,id,depth+1,present):member(size,m,id,depth+1);
            if(st!=Status::Ok)return st;
        }
        if(mut && v1() && !size.sentinel())return Status::LimitExceeded;
        return result(!delimited || length_ok(size.size()-start));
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
        const bool delimited=!v1() && !e.primitive_collection;
        if(delimited && !size.dheader())return Status::LimitExceeded;
        const auto start=size.size();
        const bool printed=delimited && e.kind==Kind::Map && plan_.map_profile()==cdr::Xcdr2MapProfile::XTYPES_1_3_PRINTED;
        if(e.kind!=Kind::Array && !printed && !size.scalar(4))return Status::LimitExceeded;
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
        return result(!delimited || length_ok(size.size()-start));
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
            st=append_structure(ir,ir.root(),0,budget,*next);if(st!=Status::Ok)return st;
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

Status CanonicalKeyProjection::append_structure(const SerializationIR& ir,std::uint32_t node,std::size_t depth,
                                   OperationBudget& budget,State& state) {
        if(depth>=max_depth || depth>=budget.remaining().depth)return Status::BudgetExceeded;
        const auto& l=*state.layout.state_;
        if(l.nodes[node].kind!=Kind::Structure)return Status::Unsupported;
        const auto& spec=std::get<StructSpec>(l.model.arena()->at(l.model_nodes[node]));
        // ValueLayout already supplies flattened base-first slots and original
        // declaration sites. Preserve the legacy fixed-scalar inherited root
        // projection; broader inherited/nested key semantics remain deferred.
        if(spec.base && depth)return Status::Unsupported;
        const bool inherited_root=bool(spec.base);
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
            if(m.optional || m.non_serialized || m.external || m.try_construct!=TryConstruct::Discard)
                return Status::Unsupported;
            const auto edge=ir.entry(slot.child);if(!edge)return Status::Error;
            const auto child=edge->resolved;
            const auto kind=l.nodes[child].kind;
            if(inherited_root && kind!=Kind::Boolean && kind!=Kind::Int32)return Status::Unsupported;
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
                }else if(!is_primitive(kind))return Status::Unsupported;
                const BarePrimitiveProfile profile{cdr::Endianness::BIG,
                    (std::numeric_limits<std::size_t>::max)(),max_units,cdr::CdrVersion::XCDR2};
                st=PrimitiveWirePlan::compile_node(state.layout,child,profile,budget,leaf);if(st!=Status::Ok)return st;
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
            }else{
                ValueInput value{};
                auto st=access.read_slot(parent[e.depth],e.address,value,budget);if(st!=Status::Ok)return st;
                st=visitor(e,value);if(st!=Status::Ok)return st;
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
            if(p.variable){
                // 같은 immutable read binding의 실제 길이를 먼저 잰 뒤 정확한
                // scratch만 예약한다. 작은 값은 큰 schema에서도 cap 안에 들어갈 수 있다.
                cdr::CdrSizeCalculator size(cdr::CdrVersion::XCDR2,p.byte_limit);
                st=visit(p,access,budget,[&](const auto& e,const ValueInput& value){
                    const auto units=!e.leaf.text()?std::size_t{1}:
                        e.leaf.element()==Kind::String8?std::get<std::string>(value.scalar).size():
                                                       std::get<std::u16string>(value.scalar).size();
                    return e.leaf.advance_size(size,units);
                });
                if(st!=Status::Ok)return st;
                measured=size.size();
            }
            if(measured>p.byte_limit)return Status::LimitExceeded;
            if(measured>p.maximum)return Status::Error;
            st=budget.charge(1,0,measured);if(st!=Status::Ok)return st;
            cdr::CdrBuffer buffer(cdr::CdrVersion::XCDR2,cdr::Endianness::BIG,measured);
            if(!buffer.reserve_output(measured))return Status::LimitExceeded;
            st=visit(p,access,budget,[&](const auto& e,const ValueInput& value){
                return PrimitiveScalarCodec::write(buffer,e.leaf,value)?Status::Ok:Status::Error;
            });
            if(st!=Status::Ok)return st;
            const auto actual=buffer.input_size();
            if(actual!=measured)return Status::Error;
            st=budget.charge(1,0,actual);if(st!=Status::Ok)return st;
            const auto* bytes=reinterpret_cast<const char*>(buffer.input_data());
            // 모드는 schema 최대, digest/padding의 입력은 이 표본의 실제 bytes다.
            const auto next=finish_key_hash(std::string_view(bytes,actual),p.maximum,p.byte_limit);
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
            const bool ok=child.leaf && !child.leaf.text()?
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
                PrimitiveBlockCodec::WriteContext block{&b,leaf.element(),leaf.width(),e.limit,e.kind==Kind::Sequence};
                return access_.with_collection_block(instance,{0,count,leaf.element()},&block,PrimitiveBlockCodec::write,budget_);
            }
            ok=cdr::CollectionCodec::write(b,collection_kind(e.kind),e.primitive_collection,count,e.limit,
                                          e.kind==Kind::Map?map_body:element_body,&context,plan_.map_profile());
        } else return Status::Unsupported;
        return ok?Status::Ok:context.status==Status::Ok?Status::Error:context.status;
    }

Status DynamicEncoder::size(const NativeData& data,OperationBudget& budget,std::size_t& out) const noexcept {
        if(graph_) {
            try {ConstBoundAccess access;auto st=data.bind_read(graph_.layout(),access);
                if(st!=Status::Ok)return st;
                return GraphSizer(graph_,access,budget).measure(out);
            } catch(const std::bad_alloc&) {return Status::NoMemory;}
              catch(...) {return Status::Error;}
        }
        if(aggregate_) return aggregate_size(data,budget,out);
        ConstBoundAccess access;std::size_t count=0;
        const auto status=bind_sample(data,access,count,budget);
        return status==Status::Ok?plan_.measure(count,out):status;
    }

Status DynamicEncoder::encode_atomic(const NativeData& data,OperationBudget& budget,
                         std::vector<std::uint8_t>& out) const noexcept {
        if(graph_) return encode_graph(data,budget,out);
        if(aggregate_) return encode_aggregate(data,budget,out);
        ConstBoundAccess access;std::size_t count=0,bytes=0;
        ValueInput text_value{};
        auto status=bind_sample(data,access,count,budget,&text_value);
        if(status!=Status::Ok) return status;
        status=plan_.measure(count,bytes);
        if(status!=Status::Ok) return status;
        if(bytes>(std::numeric_limits<std::size_t>::max)()/2) return Status::BudgetExceeded;
        status=budget.charge(1,count,2*bytes);
        if(status!=Status::Ok) return status;
        try {
            cdr::CdrBuffer buffer(plan_.profile().version,plan_.profile().endian,plan_.profile().max_bytes);
            if(!buffer.set_string_validation(cdr::StringValidation::Strict)) return Status::Error;
            if(!buffer.reserve_output(bytes)) return Status::LimitExceeded;
            if(plan_.collection()) {
                EncodeContext context{&buffer,plan_.element(),plan_.width(),plan_.limit(),plan_.sequence()};
                status=access.with_collection_block(1,{0,count,plan_.element()},&context,encode_block,budget);
                if(status!=Status::Ok) return status;
            } else {
                ValueInput value{};
                if(plan_.text()) value=std::move(text_value);
                else {
                    status=access.read_root_value(value,budget);
                    if(status!=Status::Ok) return status;
                }
                if(value.kind!=plan_.element()) return Status::Error;
                if(plan_.text()) {
                    // Core Unicode 검사와 문자 복사 작업을 별도 차감한다.
                    status=budget.charge(count,count,bytes);
                    if(status!=Status::Ok) return status;
                }
                if(!PrimitiveScalarCodec::write(buffer,plan_,value)) return Status::Error;
            }
            if(buffer.input_size()!=bytes) return Status::Error;
            std::vector<std::uint8_t> next;
            if(!buffer.exchange_output(next)) return Status::Error;
            out.swap(next);return Status::Ok;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(...) {return Status::Error;}
    }

Status DynamicEncoder::encode_graph(const NativeData& data,OperationBudget& budget,std::vector<std::uint8_t>& out) const noexcept {
        ConstBoundAccess access;
        auto status=data.bind_read(graph_.layout(),access);if(status!=Status::Ok) return status;
        const auto profile=graph_.profile();
        try {
            std::size_t expected=0;
            status=GraphSizer(graph_,access,budget).measure(expected);if(status!=Status::Ok)return status;
            if(expected>budget.remaining().bytes/2)return Status::BudgetExceeded;
            cdr::CdrBuffer buffer(profile.version,profile.endian,profile.max_bytes);
            if(!buffer.reserve_output(expected))return Status::LimitExceeded;
            if(!buffer.set_string_validation(cdr::StringValidation::Strict)) return Status::Error;
            GraphWriter writer(graph_,access,budget);
            status=writer.write(buffer);if(status!=Status::Ok) return status;
            if(buffer.input_size()!=expected)return Status::Error;
            status=budget.charge(1,0,2*buffer.input_size());if(status!=Status::Ok) return status;
            std::vector<std::uint8_t> next;
            if(!buffer.exchange_output(next)) return Status::Error;
            out.swap(next);return Status::Ok;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(...) {return Status::Error;}
    }

Status DynamicEncoder::bind_sample(const NativeData& data,ConstBoundAccess& access,std::size_t& count,
                       OperationBudget& budget,ValueInput* captured_text) const noexcept {
        if(!plan_) return Status::Precondition;
        auto status=data.bind_read(plan_.layout(),access);
        if(status!=Status::Ok) return status;
        status=budget.charge(1,0,0);
        if(status!=Status::Ok) return status;
        if(plan_.collection()) return access.collection_count(1,count,budget);
        if(plan_.text()) {
            // size/serialize_into preflight에는 길이만 필요하다. 실제 encode에서는
            // 고정 Core의 std::basic_string API 때문에 owning export를 유지한다.
            if(!captured_text) return access.root_text_units(plan_.element(),count,budget);
            status=access.read_root_value(*captured_text,budget);
            if(status!=Status::Ok) return status;
            if(captured_text->kind!=plan_.element()) return Status::Error;
            count=plan_.element()==Kind::String8?std::get<std::string>(captured_text->scalar).size():
                std::get<std::u16string>(captured_text->scalar).size();
            return Status::Ok;
        }
        count=1;return Status::Ok;
    }

Status DynamicEncoder::aggregate_size(const NativeData& data,OperationBudget& budget,std::size_t& out) const noexcept {
        if(aggregate_.depth()>budget.remaining().depth) return Status::BudgetExceeded;
        ConstBoundAccess access;auto status=data.bind_read(aggregate_.layout(),access);
        if(status!=Status::Ok) return status;
        try {
            const auto profile=aggregate_.profile();
            cdr::CdrSizeCalculator size(profile.version,profile.max_bytes);
            for(const auto& leaf:aggregate_.leaves()) {
                std::uint64_t parent=0;
                status=FinalAggregatePlan::read_parent(access,leaf,parent,budget);
                if(status!=Status::Ok) return status;
                std::size_t count=1;
                const auto& p=leaf.plan;
                if(p.collection()) {
                    std::optional<std::uint64_t> id;
                    status=access.resolve_child(parent,leaf.path.back(),id,budget);
                    if(status!=Status::Ok) return status;
                    if(!id) return Status::Error;
                    status=access.collection_count(*id,count,budget);
                    if(status!=Status::Ok) return status;
                } else if(p.text()) {
                    status=access.slot_text_units(parent,leaf.path.back(),p.element(),count,budget);
                    if(status!=Status::Ok) return status;
                } else {
                    bool present=false;status=access.slot_present(parent,leaf.path.back(),present,budget);
                    if(status!=Status::Ok) return status;
                    if(!present) return Status::Error;
                }
                status=p.advance_size(size,count);if(status!=Status::Ok) return status;
            }
            out=size.size();return Status::Ok;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

Status DynamicEncoder::encode_aggregate(const NativeData& data,OperationBudget& budget,std::vector<std::uint8_t>& out) const noexcept {
        std::size_t bytes=0;auto status=aggregate_size(data,budget,bytes);
        if(status!=Status::Ok) return status;
        if(bytes>(std::numeric_limits<std::size_t>::max)()/2) return Status::BudgetExceeded;
        status=budget.charge(1,0,2*bytes);if(status!=Status::Ok) return status;
        ConstBoundAccess access;status=data.bind_read(aggregate_.layout(),access);
        if(status!=Status::Ok) return status;
        try {
            const auto profile=aggregate_.profile();
            cdr::CdrBuffer buffer(profile.version,profile.endian,profile.max_bytes);
            if(!buffer.set_string_validation(cdr::StringValidation::Strict)) return Status::Error;
            if(!buffer.reserve_output(bytes)) return Status::LimitExceeded;
            for(const auto& leaf:aggregate_.leaves()) {
                std::uint64_t parent=0;
                status=FinalAggregatePlan::read_parent(access,leaf,parent,budget);
                if(status!=Status::Ok) return status;
                const auto& p=leaf.plan;
                if(p.collection()) {
                    std::optional<std::uint64_t> id;
                    status=access.resolve_child(parent,leaf.path.back(),id,budget);
                    if(status!=Status::Ok) return status;
                    if(!id) return Status::Error;
                    std::size_t count=0;status=access.collection_count(*id,count,budget);
                    if(status!=Status::Ok) return status;
                    EncodeContext context{&buffer,p.element(),p.width(),p.limit(),p.sequence()};
                    status=access.with_collection_block(*id,{0,count,p.element()},&context,encode_block,budget);
                    if(status!=Status::Ok) return status;
                } else {
                    ValueInput value{};
                    status=access.read_slot(parent,leaf.path.back(),value,budget);
                    if(status!=Status::Ok) return status;
                    if(p.text()) {
                        const auto units=p.element()==Kind::String8?std::get<std::string>(value.scalar).size():
                            std::get<std::u16string>(value.scalar).size();
                        if(units>(std::numeric_limits<std::size_t>::max)()/p.width()) return Status::BudgetExceeded;
                        status=budget.charge(units,units,units*p.width());
                        if(status!=Status::Ok) return status;
                    }
                    if(!PrimitiveScalarCodec::write(buffer,p,value)) return Status::Error;
                }
            }
            if(buffer.input_size()!=bytes) return Status::Error;
            std::vector<std::uint8_t> next;
            if(!buffer.exchange_output(next)) return Status::Error;
            out.swap(next);return Status::Ok;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(...) {return Status::Error;}
    }

Status GraphReader::read(cdr::CdrBuffer& b) {
        return plan_.layout()?node(b,plan_.root(),1,1):Status::Precondition;
    }

Status GraphReader::scalar(cdr::CdrBuffer& b,const WirePlan::Entry& e,ValueInput& out) {
        return PrimitiveScalarCodec::read_budgeted(b,e.leaf,out,budget_);
    }

Status GraphReader::member(cdr::CdrBuffer& b,const WirePlan::Member& m,std::uint64_t parent,std::size_t depth) {
        const auto& child=plan_.entry(m.child);
        if(child.leaf) {
            ValueInput value{};
            const auto status=scalar(b,child,value);
            return status==Status::Ok?rx_status(stage_.write_slot(parent,m.address,value,budget_)):status;
        }
        std::uint64_t id=0;
        const auto status=stage_.prepare_child(parent,m.address,id,budget_);
        return status==Status::Ok?node(b,m.child,id,depth):status;
    }

bool GraphReader::member_body(cdr::CdrBuffer& b,void* opaque) {
        auto& m=*static_cast<MemberContext*>(opaque);auto& c=m.aggregate;
        c.status=c.self.member(b,m.member,c.instance,c.depth+1);
        return c.status==Status::Ok;
    }

bool GraphReader::optional(cdr::CdrBuffer& b,Context& c,const WirePlan::Member& m) {
        bool present=false;MemberContext context{c,m};
        const bool ok=b.version()==cdr::CdrVersion::XCDR2?
            cdr::AggregateCodec::read_optional(b,present,member_body,&context):
            cdr::AggregateCodec::read_optional_xcdr1(b,m.id,present,member_body,&context);
        if(!ok) return false;
        // absent는 이전 target 값이나 default로 대체하지 않는다.
        if(!present) c.status=stage_.clear_optional(c.instance,m.address,budget_);
        return c.status==Status::Ok;
    }

cdr::MemberResult GraphReader::mutable_member(cdr::CdrBuffer& b,std::uint32_t id,void* opaque) {
        auto& c=*static_cast<Context*>(opaque);auto& self=c.self;
        const auto& members=self.plan_.entry(c.node).members;
        for(const auto& m:members) {
            c.status=self.budget_.charge(1,0,0);
            if(c.status!=Status::Ok) return cdr::MemberResult::ERROR;
            if(m.id!=id) continue;
            c.status=self.member(b,m,c.instance,c.depth+1);
            return c.status==Status::Ok?cdr::MemberResult::HANDLED:cdr::MemberResult::ERROR;
        }
        return cdr::MemberResult::UNKNOWN;
    }

bool GraphReader::mutable_structure(cdr::CdrBuffer& b,Context& c) {
        const auto& e=plan_.entry(c.node);
        // 이전 sample의 optional이 새 parameter list의 누락 멤버로 남지 않게 한다.
        for(const auto& m:e.members) if(m.optional) {
            c.status=stage_.clear_optional(c.instance,m.address,budget_);
            if(c.status!=Status::Ok) return false;
        }
        return cdr::AggregateCodec::read_mutable(b,mutable_member,&c,e.required.data(),e.required.size());
    }

bool GraphReader::structure_body(cdr::CdrBuffer& b,void* opaque) {
        auto& c=*static_cast<Context*>(opaque);
        for(const auto& m:c.self.plan_.entry(c.node).members) {
            if(m.optional) {
                if(!c.self.optional(b,c,m)) return false;
                continue;
            }
            c.status=c.self.member(b,m,c.instance,c.depth+1);
            if(c.status!=Status::Ok) return false;
        }
        // 동일 writer schema exact RX에서는 Core APPENDABLE의 일반 tail skip을
        // 허용하지 않는다. 타입 진화는 별도 ConversionPlan의 책임이다.
        if(b.version()==cdr::CdrVersion::XCDR2 &&
           c.self.plan_.entry(c.node).extensibility==cdr::Extensibility::APPENDABLE &&
           b.remaining()!=0) {c.status=Status::Malformed;return false;}
        return true;
    }

bool GraphReader::map_body(cdr::CdrBuffer& b,std::size_t,void* opaque) {
        auto& c=*static_cast<Context*>(opaque);auto& self=c.self;
        const auto& e=self.plan_.entry(c.node);const auto& child=self.plan_.entry(*e.element);
        c.status=self.budget_.charge(1,1,0);if(c.status!=Status::Ok) return false;
        ValueInput key_value{};
        c.status=self.scalar(b,self.plan_.entry(*e.key),key_value);if(c.status!=Status::Ok) return false;
        MapKey key{key_value.kind,std::move(key_value.scalar)};
        if(child.leaf) {
            ValueInput value{};c.status=self.scalar(b,child,value);
            if(c.status==Status::Ok) c.status=rx_status(self.stage_.insert_map_scalar_for_decode(c.instance,key,value,self.budget_));
        } else {
            std::uint64_t id=0;
            c.status=rx_status(self.stage_.insert_map_child_for_decode(c.instance,key,id,self.budget_));
            if(c.status==Status::Ok) c.status=self.node(b,*e.element,id,c.depth+1);
        }
        return c.status==Status::Ok;
    }

bool GraphReader::element_body(cdr::CdrBuffer& b,std::size_t index,void* opaque) {
        auto& c=*static_cast<Context*>(opaque);auto& self=c.self;
        const auto& e=self.plan_.entry(c.node);const auto& child=self.plan_.entry(*e.element);
        c.status=self.budget_.charge(1,1,0);if(c.status!=Status::Ok) return false;
        if(child.leaf) {
            ValueInput value{};
            c.status=self.scalar(b,child,value);
            if(c.status==Status::Ok) c.status=rx_status(self.stage_.write_collection_value(c.instance,index,value,self.budget_));
        } else {
            std::uint64_t id=0;
            c.status=self.stage_.collection_child(c.instance,index,id,self.budget_);
            if(c.status==Status::Ok) c.status=self.node(b,*e.element,id,c.depth+1);
        }
        return c.status==Status::Ok;
    }

bool GraphReader::discriminator_body(cdr::CdrBuffer& b,void* opaque) {
        auto& u=*static_cast<UnionContext*>(opaque);auto& c=u.aggregate;auto& self=c.self;
        const auto& e=self.plan_.entry(c.node);
        ValueInput value{};
        c.status=self.scalar(b,self.plan_.entry(*e.discriminator),value);if(c.status!=Status::Ok) return false;
        std::optional<MemberId> active;
        c.status=rx_status(self.stage_.select_union_for_decode(c.instance,value,active,self.budget_));
        if(c.status!=Status::Ok) return false;
        u.branch=nullptr;
        if(active) {
            for(const auto& m:e.members) {
                c.status=self.budget_.charge(1,0,0);if(c.status!=Status::Ok) return false;
                if(m.id==*active) {u.branch=&m;break;}
            }
            if(!u.branch) {c.status=Status::Error;return false;}
        }
        return true;
    }

bool GraphReader::union_branch_body(cdr::CdrBuffer& b,void* opaque) {
        auto& u=*static_cast<UnionContext*>(opaque);auto& c=u.aggregate;
        if(!u.branch) return true;
        c.status=c.self.member(b,*u.branch,c.instance,c.depth+1);return c.status==Status::Ok;
    }

bool GraphReader::union_body(cdr::CdrBuffer& b,void* opaque) {
        auto& u=*static_cast<UnionContext*>(opaque);auto& c=u.aggregate;
        if(!discriminator_body(b,opaque) || !union_branch_body(b,opaque)) return false;
        if(b.version()==cdr::CdrVersion::XCDR2 &&
           c.self.plan_.entry(c.node).extensibility==cdr::Extensibility::APPENDABLE && b.remaining()) {
            c.status=Status::Malformed;return false;
        }
        return true;
    }

bool GraphReader::union_selector(void* opaque,std::uint32_t& id,cdr::BodyCodec& branch) {
        auto& u=*static_cast<UnionContext*>(opaque);
        id=u.branch?u.branch->id:0;branch=u.branch?union_branch_body:nullptr;return true;
    }

bool GraphReader::read_union(cdr::CdrBuffer& b,Context& c) {
        const auto& e=plan_.entry(c.node);UnionContext u{c};
        if(e.extensibility==cdr::Extensibility::MUTABLE)
            return cdr::AggregateCodec::read_mutable_union(b,discriminator_body,union_selector,&u);
        return cdr::AggregateCodec::read(b,e.extensibility,union_body,&u);
    }

Status GraphReader::collection_extent(cdr::CdrBuffer& b,const WirePlan::Entry& e,std::size_t min,std::size_t& out) {
        cdr::CdrBuffer::ReadTransaction probe(b);
        std::optional<cdr::CdrBuffer::ScopedReadLimit> limit;
        if(b.version()==cdr::CdrVersion::XCDR2 && !e.primitive_collection) {
            std::size_t end=0;if(!cdr::Xcdr2Codec::read_delimited(b,end)) return Status::Malformed;
            limit.emplace(b,end);if(!limit->valid()) return Status::Malformed;
        }
        std::size_t count=e.extent;
        if(e.kind==Kind::Sequence) {
            std::uint32_t n=0;if(!b.read_scalar(&n,4)) return Status::Malformed;
            count=n;
        }
        if(count>e.limit) return Status::LimitExceeded;
        if(min && count>b.remaining()/min) return Status::Malformed;
        const auto debit=budget_.charge(1,0,0);if(debit!=Status::Ok) return debit;
        if(e.primitive_collection && !probe.commit(true)) return Status::Malformed;
        out=count;return Status::Ok;
    }

Status GraphReader::node(cdr::CdrBuffer& b,std::uint32_t index,std::uint64_t instance,std::size_t depth) {
        if(depth>stack_limit || depth>budget_.remaining().depth) return Status::BudgetExceeded;
        const auto debit=budget_.charge(1,1,0);if(debit!=Status::Ok) return debit;
        const auto& e=plan_.entry(index);
        if(e.leaf) {
            if(instance!=1) return Status::Error;
            ValueInput value{};const auto status=scalar(b,e,value);
            return status==Status::Ok?rx_status(stage_.write_root_value(value,budget_)):status;
        }
        Context context{*this,index,instance,depth};
        bool ok=false;
        if(e.kind==Kind::Structure) {
            ok=e.extensibility==cdr::Extensibility::MUTABLE?mutable_structure(b,context):
                cdr::AggregateCodec::read(b,e.extensibility,structure_body,&context);
        } else if(e.kind==Kind::Union) {
            ok=read_union(b,context);
        } else if(e.kind==Kind::Map) {
            // map count는 Core에서 검증한다. printed는 DHEADER 경계까지 반복,
            // counted는 count와 min bytes를 검증한 뒤 콜백을 호출한다.
            auto status=stage_.reset_map_for_decode(instance,budget_);if(status!=Status::Ok) return status;
            const auto min=minimum_leaf(plan_.entry(*e.key))+minimum_leaf(plan_.entry(*e.element));
            std::size_t read=0;
            ok=cdr::CollectionCodec::read(b,cdr::CollectionKind::MAP,e.primitive_collection,
                0,e.limit,map_body,&context,read,plan_.map_profile(),min);
        } else if(e.kind==Kind::Array || e.kind==Kind::Sequence) {
            const auto min=minimum_leaf(plan_.entry(*e.element));
            std::size_t count=0;
            auto status=collection_extent(b,e,min,count);if(status!=Status::Ok) return status;
            status=stage_.prepare_collection(instance,count,budget_);if(status!=Status::Ok) return rx_status(status);
            if(e.primitive_collection) {
                // collection_extent가 primitive count를 이미 소비했다.
                // 이후 실패는 미발행 stage 폐기 및 상위 Core transaction이 처리한다.
                const auto& leaf=plan_.entry(*e.element).leaf;
                PrimitiveBlockCodec::ReadContext block{&b,leaf.element(),leaf.width()};
                return rx_status(stage_.fill_collection_block(instance,{0,count,leaf.element()},
                    &block,PrimitiveBlockCodec::read,budget_));
            }
            std::size_t read=0;
            ok=cdr::CollectionCodec::read(b,e.kind==Kind::Array?cdr::CollectionKind::ARRAY:cdr::CollectionKind::SEQUENCE,
                e.primitive_collection,e.extent,e.limit,element_body,&context,read,plan_.map_profile(),min);
            if(ok && read!=count) return Status::Malformed;
        } else return Status::Unsupported;
        return ok?Status::Ok:context.status==Status::Ok?Status::Malformed:context.status;
    }

Status DynamicDecoder::decode_exact(ByteView input,NativeData& target,OperationBudget& budget) const noexcept {
        if(graph_) return decode_graph(input,target,budget,nullptr);
        if(aggregate_) return decode_aggregate(input,target,budget);
        if(!plan_) return Status::Precondition;
        if(input.size>plan_.profile().max_bytes) return Status::LimitExceeded;
        if(!input.data || !input.size) return Status::Malformed;
        // Core split budget 예약은 시도 전에 한 번, 실패 시에도 환급하지 않는다.
        const CoreDecodeAllowance allowance{0,input.size,8};
        auto status=reserve_core_decode(budget,allowance,input.size);
        if(status!=Status::Ok) return status;
        try {
            cdr::CdrBuffer buffer(plan_.profile().version,plan_.profile().endian,plan_.profile().max_bytes);
            if(!buffer.configure_decode_budgets(allowance.callback_elements,allowance.bulk_bytes,allowance.guard_depth))
                return Status::Error;
            if(!buffer.set_string_validation(cdr::StringValidation::Strict)) return Status::Error;
            if(!buffer.borrow_input(input.data,input.size)) return Status::Malformed;
            if(plan_.text()) {
                // Core scratch는 owner 외부. Unicode/복사 상한을 사전에 예약한다.
                status=budget.charge(input.size,input.size,input.size);
                if(status!=Status::Ok) return status;
                ValueInput value{};
                if(!PrimitiveScalarCodec::read(buffer,plan_,value) || buffer.remaining()!=0)
                    return Status::Malformed;
                StagedWrite stage;
                // Core scratch는 아직 필요하지만 이전 native 문자열은 복제하지 않는다.
                status=target.begin_decode_leaf(plan_.layout(),value,stage,budget);
                if(status!=Status::Ok) return status;
                status=stage.seal_verified_decode(budget);
                return status==Status::Ok?stage.commit():status;
            }
            std::size_t count=plan_.collection()?plan_.extent():1;
            if(plan_.sequence()) {
                std::uint32_t n=0;
                if(!buffer.read_scalar(&n,sizeof(n))) return Status::Malformed;
                count=n;
            }
            std::size_t exact=0;
            status=plan_.measure(count,exact);
            if(status!=Status::Ok) return status;
            // count/bound/전체 extent를 후보 할당 전에 검증한다.
            if(exact!=input.size) return Status::Malformed;
            StagedWrite stage;
            // exact extent/count는 위에서 검증했다. primitive root 전체 교체는
            // 이전 원소를 복제하지 않고 같은 owner의 최종 extent 후보를 직접 만든다.
            if(plan_.collection()) {
                status=target.begin_decode_collection(plan_.layout(),count,stage,budget);
                if(status!=Status::Ok) return status;
                DecodeContext context{&buffer,plan_.element(),plan_.width()};
                status=stage.fill_collection_block(1,{0,count,plan_.element()},&context,decode_block,budget);
                if(status==Status::InvalidArgument) return Status::Malformed;
                if(status!=Status::Ok) return status;
            } else {
                ValueInput value{};
                if(!PrimitiveScalarCodec::read(buffer,plan_,value) || buffer.remaining()!=0) return Status::Malformed;
                status=target.begin_decode_leaf(plan_.layout(),value,stage,budget);
                if(status!=Status::Ok) return status;
            }
            if(buffer.remaining()!=0) return Status::Malformed;
            status=stage.seal_verified_decode(budget);
            if(status!=Status::Ok) return status;
            return stage.commit();
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(...) {return Status::Error;}
    }

Status DynamicDecoder::decode_bare_prefix(ByteView input,NativeData& target,OperationBudget& budget,std::size_t& consumed) const noexcept {
        if(!graph_)return Status::Unsupported;
        // consumed가 borrowed input/target/budget 자체와 겹치면 publish하지 않는다.
        const auto a=reinterpret_cast<std::uintptr_t>(&consumed);
        const auto overlaps=[&](const void* data,std::size_t n)noexcept {
            const auto b=reinterpret_cast<std::uintptr_t>(data);
            return n && (a>=b?a-b<n:b-a<sizeof(consumed));
        };
        if(overlaps(input.data,input.size) || overlaps(&target,sizeof(target)) || overlaps(&budget,sizeof(budget)))
            return Status::InvalidArgument;
        return decode_graph(input,target,budget,&consumed);
    }

Status DynamicDecoder::decode_graph(ByteView input,NativeData& target,OperationBudget& budget,std::size_t* consumed) const noexcept {
        const auto profile=graph_.profile();
        if(input.size>profile.max_bytes) return Status::LimitExceeded;
        if(!input.data && input.size) return Status::InvalidArgument;
        const auto remaining=budget.remaining();
        const CoreDecodeAllowance allowance{(std::min)(remaining.steps/4,remaining.items/4),input.size,128};
        auto status=reserve_core_decode(budget,allowance,input.size);if(status!=Status::Ok) return status;
        try {
            cdr::CdrBuffer buffer(profile.version,profile.endian,profile.max_bytes);
            if(!buffer.configure_decode_budgets(allowance.callback_elements,allowance.bulk_bytes,allowance.guard_depth) ||
               !buffer.set_string_validation(cdr::StringValidation::Strict)) return Status::Error;
            if(!buffer.borrow_input(input.data,input.size)) return Status::Malformed;
            StagedWrite stage;status=target.begin_decode(graph_.layout(),stage,budget);if(status!=Status::Ok) return status;
            GraphReader reader(graph_,stage,budget);
            status=reader.read(buffer);if(status!=Status::Ok) return status;
            const auto used=buffer.position();
            if(consumed?used==0:buffer.remaining()!=0) return Status::Malformed;
            status=stage.seal_verified_decode(budget);if(status!=Status::Ok)return status;
            status=stage.commit();if(status==Status::Ok && consumed)*consumed=used;
            return status;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(...) {return Status::Error;}
    }

Status DynamicDecoder::decode_aggregate(ByteView input,NativeData& target,OperationBudget& budget) const noexcept {
        const auto profile=aggregate_.profile();
        if(aggregate_.depth()>budget.remaining().depth) return Status::BudgetExceeded;
        if(input.size>profile.max_bytes) return Status::LimitExceeded;
        if(!input.data || !input.size) return Status::Malformed;
        const CoreDecodeAllowance allowance{0,input.size,8};
        auto status=reserve_core_decode(budget,allowance,input.size);
        if(status!=Status::Ok) return status;
        try {
            cdr::CdrBuffer buffer(profile.version,profile.endian,profile.max_bytes);
            if(!buffer.configure_decode_budgets(0,input.size,allowance.guard_depth) ||
               !buffer.set_string_validation(cdr::StringValidation::Strict)) return Status::Error;
            if(!buffer.borrow_input(input.data,input.size)) return Status::Malformed;
            StagedWrite stage;status=target.begin_decode(aggregate_.layout(),stage,budget);
            if(status!=Status::Ok) return status;
            for(const auto& leaf:aggregate_.leaves()) {
                std::uint64_t parent=0;
                status=FinalAggregatePlan::write_parent(stage,leaf,parent,budget);
                if(status!=Status::Ok) return status;
                const auto& p=leaf.plan;
                if(p.collection()) {
                    std::size_t count=p.extent();
                    if(p.sequence()) {
                        std::uint32_t n=0;
                        if(!buffer.read_scalar(&n,sizeof(n))) return Status::Malformed;
                        count=n;
                    }
                    if(count>p.limit()) return Status::LimitExceeded;
                    // 현재 absolute offset을 Core size calculator에 그대로 복원한다.
                    cdr::CdrSizeCalculator extent(profile.version,input.size);
                    if(!extent.bytes(buffer.position()) || !extent.array(count,p.width()))
                        return Status::Malformed;
                    std::uint64_t id=0;status=stage.prepare_child(parent,leaf.path.back(),id,budget);
                    if(status!=Status::Ok) return status;
                    status=stage.prepare_collection(id,count,budget);if(status!=Status::Ok) return status;
                    DecodeContext context{&buffer,p.element(),p.width()};
                    status=stage.fill_collection_block(id,{0,count,p.element()},&context,decode_block,budget);
                } else {
                    ValueInput value{};
                    status=PrimitiveScalarCodec::read_budgeted(buffer,p,value,budget);
                    if(status!=Status::Ok) return status;
                    status=stage.write_slot(parent,leaf.path.back(),value,budget);
                }
                if(status==Status::InvalidArgument) return Status::Malformed;
                if(status!=Status::Ok) return status;
            }
            if(buffer.remaining()!=0) return Status::Malformed;
            status=stage.seal_verified_decode(budget);
            return status==Status::Ok?stage.commit():status;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(...) {return Status::Error;}
    }

} // namespace dds::xtypes::detail
