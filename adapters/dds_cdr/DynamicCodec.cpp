// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include "AggregateSize.hpp"
#include <cstring>
#include "NativeSequence.hpp"
#include "DynamicCodec.hpp"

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
        // Bind only complete, dense roots. A missing local-only slot, optional,
        // collection or non-primitive keeps the existing graph execution.
        if(layout){
            // The scalar slot offsets are independent of the enclosing cursor
            // when fields are ordered widest first. Bind each element once.
            if(cdr::ValueCodec::native_order(profile.endian)){
                for(std::size_t i=0;i<count;++i){
                    auto& item=state->entries[i];
                    if(i==ir.root() && item.extensibility==cdr::Extensibility::FINAL)continue;
                    const auto fields=item.members.size();
                    if(item.kind!=Kind::Structure || item.extensibility==cdr::Extensibility::MUTABLE ||
                       !fields || fields>native_limit || fields!=layout.nodes()->at(i).slots.size())continue;
                    status=budget.charge(fields,0,0);
                    if(status!=Status::Ok)return status;
                    std::size_t width=0,previous=8,slot=0;
                    for(auto& m:item.members){
                        const auto& child=state->entries.at(m.child);
                        if(!m.reachable || !m.address.layout_id || m.optional || m.address.slot!=slot || !is_primitive(child.kind) ||
                           !child.leaf || child.leaf.text() || child.leaf.collection())break;
                        const auto w=child.leaf.width();
                        if(!w || w>previous)break;
                        m.native.kind=child.leaf.element();
                        if(!m.native.apply([](auto,auto){return true;}))break;
                        m.native.offset=static_cast<std::uint8_t>(width);
                        if(!slot)item.first_width=static_cast<std::uint8_t>(w);
                        width+=w;
                        previous=w;
                        ++slot;
                    }
                    if(slot==fields)item.body_width=static_cast<std::uint16_t>(width);
                }
                // Only FINAL sequence elements may bypass aggregate framing on RX/TX.
                for(const auto& seq:state->entries){
                    if(seq.kind!=Kind::Sequence || seq.primitive_collection || !seq.element)continue;
                    auto& item=state->entries.at(*seq.element);
                    if(item.extensibility==cdr::Extensibility::FINAL)item.packed_width=item.body_width;
                }
            }
            auto& root=state->entries.at(ir.root());
            const auto count_fields=root.members.size();
            // A complete required graph may replace values without replacing identities.
            // Unsupported member kinds and changes of shape retain normal staging.
            state->patchable=root.kind==Kind::Structure && count_fields!=0;
            for(std::size_t i=0;i<count && state->patchable;++i){
                const auto& e=state->entries[i];
                if(layout.nodes()->at(i).related)continue;
                if(e.kind==Kind::Structure){
                    if(e.extensibility==cdr::Extensibility::MUTABLE ||
                       e.members.size()!=layout.nodes()->at(i).slots.size()){state->patchable=false;break;}
                    for(const auto& m:e.members){
                        if(m.optional || !m.reachable){state->patchable=false;break;}
                    }
                }else if(e.kind==Kind::Array || e.kind==Kind::Sequence){
                    const auto& elem=state->entries.at(*e.element);
                    if(e.primitive_collection){
                        if(e.kind!=Kind::Array || (elem.kind!=Kind::Byte && elem.kind!=Kind::Float32))
                            state->patchable=false;
                    }else if(elem.kind!=Kind::Structure)state->patchable=false;
                }else if(!e.leaf || (!e.leaf.text() && !is_primitive(e.kind)))state->patchable=false;
            }
            if(root.kind==Kind::Structure && root.extensibility==cdr::Extensibility::FINAL &&
               count_fields && count_fields==layout.nodes()->at(ir.root()).slots.size()){
                status=budget.charge(count_fields,0,0);
                if(status!=Status::Ok)return status;
                cdr::CdrSizeCalculator size(profile.version,profile.max_bytes);
                if(count_fields==1 && root.members.front().address.slot==0 && !root.members.front().optional){
                    const auto& array=state->entries.at(root.members.front().child);
                    if(array.kind==Kind::Array && array.element && array.primitive_collection &&
                       state->entries.at(*array.element).kind==Kind::Byte)
                        state->octet_extent=array.extent;
                }
                std::size_t slot=0;
                bool all_int32=count_fields<=bulk_int32_limit;
                bool native=count_fields<=native_limit && cdr::ValueCodec::native_order(profile.endian);
                for(auto& m:root.members){
                    const auto& child=state->entries.at(m.child);
                    if(m.optional || m.address.slot!=slot || !is_primitive(child.kind) ||
                       !child.leaf || child.leaf.text() || child.leaf.collection() ||
                       child.leaf.advance_size(size,1)!=Status::Ok)break;
                    all_int32=all_int32 && child.leaf.element()==Kind::Int32;
                    if(native){
                        auto& field=m.native;
                        field.kind=child.leaf.element();
                        native=field.apply([](auto,auto){return true;});
                        if(native)field.offset=static_cast<std::uint8_t>(size.size()-child.leaf.width());
                    }
                    state->scalar_bytes+=child.leaf.width();
                    ++slot;
                }
                if(slot==count_fields){
                    state->fixed_bytes=size.size();
                    state->bulk_int32=all_int32;
                    // Preserve the contiguous array loop for larger Int32 batches.
                    state->native_root=native && (!all_int32 || count_fields<=8);
                }
            }
        }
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
            if(is_primitive(child.kind))
                return access_.visit_fixed_slot(parent,m.address,child.leaf.element(),budget_,
                    [&](const FixedScalarValue&){return child.leaf.advance_size(size,1);});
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
        // A failed combined debit leaves the budget intact. Use the usual
        // per-member path in that case to preserve partial failure accounting.
        if(e.body_width && budget_.charge(2*e.members.size(),2*e.members.size(),e.body_width)==Status::Ok){
            // In an atomic encode the writer checks each required value on
            // the same bound revision before publication. Standalone size()
            // and optional XCDR1 measurement still perform the full walk.
            if(!followed_by_write_){
                const auto status=access_.visit_fixed_record(e.members.size(),
                    [](std::size_t,const FixedScalarValue&){return true;},id);
                if(status!=Status::Ok)return status;
            }
            if(!NativeSequence::measure(size,plan_.profile().version,1,e.first_width,e.body_width))
                return Status::LimitExceeded;
            return frame.finish(size);
        }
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
            // For atomic output the writer checks every required field on
            // the same revision. Preserve partial debits on a tight budget.
            if(followed_by_write_ && !frame.mut && !m.optional && m.address.layout_id){
                const auto& child=plan_.entry(m.child);
                if(child.leaf && is_primitive(child.kind) && !child.leaf.text() &&
                   budget_.charge(2,2,child.leaf.width())==Status::Ok){
                    const auto st=child.leaf.advance_size(size,1);
                    if(st!=Status::Ok)return st;
                    continue;
                }
                // Presence, child resolution, node entry and collection count.
                if(child.kind==Kind::Array && child.primitive_collection &&
                   child.extent<=child.limit && length_ok(child.extent) &&
                   depth<graph_stack_limit && depth<budget_.remaining().depth &&
                   budget_.charge(4,3,0)==Status::Ok){
                    const auto width=plan_.entry(*child.element).leaf.width();
                    if(!size.array(child.extent,width))return Status::LimitExceeded;
                    continue;
                }
            }
            bool present=false;auto st=access_.slot_present(id,m.address,present,budget_);if(st!=Status::Ok)return st;
            if(!present && !m.optional)return Status::Error;
            st=size_field(size,plan_,frame.mut,m,present,plan_.profile().max_bytes,
                [&](auto& body){return member(body,m,id,depth+1);});
            if(st!=Status::Ok)return st;
        }
        return frame.finish(size);
    }

Status GraphSizer::node(cdr::CdrSizeCalculator& size,std::uint32_t index,std::uint64_t id,std::size_t depth) {
        if(depth>graph_stack_limit || depth>budget_.remaining().depth)return Status::BudgetExceeded;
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
        if(e.kind==Kind::Sequence && child.packed_width){
            if(count && (depth>=graph_stack_limit || depth>=budget_.remaining().depth))
                return Status::BudgetExceeded;
            const auto fields=child.members.size();
            // Element, child lookup, node, then presence + read per field.
            const auto work=3+2*fields;
            const auto left=budget_.remaining();
            // A count and a fixed stride determine the entire wire extent.
            // Bound each product before combining debits. Retain per-row
            // accounting if the budget could run out partway through.
            if(followed_by_write_ && count<=left.steps/work && count<=left.items/work &&
               count<=left.bytes/child.packed_width){
                st=budget_.charge(count*work,count*work,count*child.packed_width);
                if(st!=Status::Ok)return st;
            }else for(std::size_t i=0;i<count;++i){
                st=budget_.charge(work,work,child.packed_width);
                if(st!=Status::Ok)return st;
                st=access_.visit_fixed_element(id,i,*e.element,fields,
                    [](std::size_t,const FixedScalarValue&){return true;});
                if(st!=Status::Ok)return st;
            }
            if(!NativeSequence::measure(size,plan_.profile().version,count,child.first_width,
                                        child.packed_width))return Status::LimitExceeded;
            return check_extent(size,start,form.delimited);
        }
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

// Graph write callbacks share the dynamic sample encoder.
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
            if(!child.leaf.text() && is_primitive(child.kind))
                return access_.visit_fixed_slot(parent,m.address,child.leaf.element(),budget_,
                    [&](const FixedScalarValue& value){
                        return PrimitiveScalarCodec::write_fixed(b,child.leaf,value)?Status::Ok:Status::Error;
                    });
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
        if(e.body_width && c.self.budget_.charge(e.members.size(),e.members.size(),e.body_width)==Status::Ok){
            const auto fields=e.members.size();
            c.status=c.self.access_.visit_fixed_record(fields,[&](std::size_t i,const FixedScalarValue& value){
                const auto& leaf=c.self.plan_.entry(e.members[i].child).leaf;
                return PrimitiveScalarCodec::write_fixed(b,leaf,value);
            },c.instance);
            return c.status==Status::Ok;
        }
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
        if(depth>graph_stack_limit || depth>budget_.remaining().depth) return Status::BudgetExceeded;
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
            if(e.extensibility==cdr::Extensibility::FINAL){
                cdr::CdrBuffer::WriteTransaction tx(b);
                ok=tx.valid() && tx.commit(structure_body(b,&context));
            }else if(e.extensibility==cdr::Extensibility::APPENDABLE &&
                     b.version()==cdr::CdrVersion::XCDR2 &&
                     (e.body_width || (depth==1 && measured_>=4 &&
                       measured_-4<=(std::numeric_limits<std::uint32_t>::max)()))){
                // The root size includes its delimiter. A dense nested body
                // starts at a four-byte boundary and has no inner padding.
                const auto n=static_cast<std::uint32_t>(e.body_width?e.body_width:measured_-4);
                cdr::CdrBuffer::WriteTransaction tx(b);
                if(!tx.valid() || !b.write_scalar(&n,4))return Status::Error;
                const auto start=b.input_size();
                ok=tx.commit(structure_body(b,&context) && b.input_size()-start==n);
            }else ok=cdr::AggregateCodec::write(b,e.extensibility,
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
            const auto& item=plan_.entry(*e.element);
            if(e.kind==Kind::Sequence && item.packed_width){
                if(count && (depth>=graph_stack_limit || depth>=budget_.remaining().depth))
                    return Status::BudgetExceeded;
                const auto fields=item.members.size();
                const auto work=3+fields; // element, child lookup, node and reads
                ok=NativeSequence::write(b,count,item.first_width,item.packed_width,
                    [&](std::size_t i,std::uint8_t* dst){
                        context.status=budget_.charge(work,work,item.packed_width);
                        if(context.status!=Status::Ok)return false;
                        context.status=access_.visit_fixed_element(instance,i,*e.element,fields,
                            [&](std::size_t j,const FixedScalarValue& value){
                                const auto& slot=item.members[j].native;
                                return slot.apply([&](auto wire,auto carrier){
                                    const auto* v=std::get_if<decltype(carrier)>(&value);
                                    return v && cdr::ValueCodec::write_native_at(
                                        dst,item.packed_width,slot.offset,static_cast<decltype(wire)>(*v));
                                });
                            });
                        return context.status==Status::Ok;
                    });
            }else ok=cdr::CollectionCodec::write(b,collection_kind(e.kind),e.primitive_collection,count,e.limit,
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
        if(graph && graph->fixed_root_bytes()){
            if(!budget.remaining().depth)return Status::BudgetExceeded;
            // Same logical debit as root + presence and scalar access per field.
            const auto work=1+2*graph->entry(graph->root()).members.size();
            st=budget.charge(work,work,graph->state_->scalar_bytes);
            if(st==Status::Ok)out=graph->fixed_root_bytes();
            return st;
        }
        if(graph)return GraphSizer(*graph,access,budget,captured_text!=nullptr).measure(out);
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

Status DynamicEncoder::framed_extent(cdr::CdrVersion version,cdr::WireContext context,
                                std::size_t body,std::size_t limit,std::size_t& out) noexcept {
        cdr::CdrSizeCalculator size(version,limit);
        if(!size.encapsulation() || !size.bytes(body) ||
           (context==cdr::WireContext::RTPS && !size.finish_rtps_encapsulation()))
            return Status::LimitExceeded;
        out=size.size();return Status::Ok;
    }

Status DynamicEncoder::encode_atomic(const NativeData& data,OperationBudget& budget,
                                     std::vector<std::uint8_t>& out) const noexcept {
    return encode_sample(data,budget,out,nullptr,cdr::Encoding::PLAIN);
}

Status DynamicEncoder::encode_sample(const NativeData& data,OperationBudget& budget,
                                     std::vector<std::uint8_t>& out,const cdr::WireContext* context,
                                     cdr::Encoding encoding) const noexcept {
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
        // A contiguous FINAL Int32 body in host order can be assembled
        // without TLS or a CDR buffer. The plan already excludes optional
        // fields. Preserve the same charges and publish only on success.
        if(!context && graph && graph->bulk_int32() && cdr::ValueCodec::native_order(profile.endian)){
            const auto fields=graph->entry(graph->root()).members.size();
            if(fields>WirePlan::bulk_int32_limit || bytes!=fields*sizeof(std::int32_t))return Status::Error;
            status=budget.charge(1+fields,1+fields,graph->state_->scalar_bytes);
            if(status!=Status::Ok)return status;
            std::int32_t words[WirePlan::bulk_int32_limit];
            status=access.visit_fixed_record(fields,[&](std::size_t i,const FixedScalarValue& value){
                const auto* scalar=std::get_if<std::int64_t>(&value);
                if(!scalar)return false;
                words[i]=static_cast<std::int32_t>(*scalar);
                return true;
            });
            if(status!=Status::Ok)return status;
            status=budget.charge(1,0,2*bytes);
            if(status!=Status::Ok)return status;
            out.resize(bytes);
            if(bytes)std::memcpy(out.data(),words,bytes);
            return Status::Ok;
        }
        // Borrow empty storage only. Never modify the caller's previous bytes
        // until validation, framing and all budget debits have succeeded.
        constexpr std::size_t cache_limit=64*1024;
        static thread_local std::vector<std::uint8_t> spare;
        if(!context && graph && graph->state_->native_root){
            const auto& plan=*graph->state_;
            const auto& members=plan.entries[graph->root()].members;
            const auto fields=members.size();
            status=budget.charge(1+fields,1+fields,plan.scalar_bytes);
            if(status!=Status::Ok)return status;
            // The temporary owns all bytes, including zero padding. Keep
            // the caller's previous output intact until the last debit.
            std::vector<std::uint8_t> next;
            if(bytes<=cache_limit)next.swap(spare);
            next.resize(bytes);
            status=access.visit_fixed_record(fields,[&](std::size_t i,const FixedScalarValue& value){
                const auto& slot=members[i].native;
                return slot.apply([&](auto wire,auto carrier){
                    return cdr::ValueCodec::write_native_at(next.data(),bytes,slot.offset,
                        static_cast<decltype(wire)>(std::get<decltype(carrier)>(value)));
                });
            });
            if(status!=Status::Ok)return status;
            status=budget.charge(1,0,2*bytes);
            if(status==Status::Ok){
                out.swap(next);
                if(next.capacity()<=cache_limit){
                    next.clear();
                    spare.swap(next);
                }
            }
            return status;
        }
        cdr::CdrBuffer buffer(profile.version,profile.endian,profile.max_bytes);
        if(!buffer.set_string_validation(cdr::StringValidation::Strict))return Status::Error;
        std::size_t extent=bytes;
        if(context){
            status=framed_extent(profile.version,*context,bytes,profile.max_bytes,extent);
            if(status!=Status::Ok)return status;
        }
        // A FINAL root containing just octet[N] needs no conversion. Reuse
        // live output elements only for exact-size repeats. The regular path
        // handles first use, RTPS tail padding and tight failure budgets.
        const auto left=budget.remaining();
        if(graph && bytes && graph->state_->octet_extent==bytes && out.size()==extent &&
           extent-bytes==(context?4u:0u) && left.depth>=2 &&
           left.steps>=(context?8u:7u) && left.items>=3 && bytes<=left.items-3 &&
           left.bytes>= (context?extent:0) && bytes<=(left.bytes-(context?extent:0))/3){
            if(context){
                // Core owns the identifier and options. No tail padding here.
                if(!buffer.exchange_output(spare) ||
                   !cdr::write_encapsulation(buffer,encoding,*context) ||
                   (*context==cdr::WireContext::RTPS && !cdr::finish_rtps_encapsulation(buffer)) ||
                   buffer.input_size()!=4)return Status::Error;
            }
            const auto& member=graph->entry(graph->root()).members.front();
            std::optional<std::uint64_t> id;
            status=budget.charge(1,1,0);
            if(status==Status::Ok)status=access.resolve_child(1,member.address,id,budget);
            if(status!=Status::Ok)return status;
            if(!id)return Status::NotFound;
            status=budget.charge(1,1,0);
            if(status==Status::Ok)status=access.collection_count(*id,count,budget);
            if(status!=Status::Ok)return status;
            if(count!=bytes)return Status::LimitExceeded;
            status=budget.charge(1,0,2*bytes);
            if(status==Status::Ok && context)status=budget.charge(1,0,extent);
            if(status!=Status::Ok)return status;
            // read_collection_block checks bounds, overlap and its own debit
            // before copying. Only infallible header publication follows.
            BulkResult result{};
            status=access.read_collection_block(*id,{0,bytes,Kind::Byte},
                {out.data()+(extent-bytes),bytes},result,budget);
            if(status!=Status::Ok)return status;
            if(context){
                std::memcpy(out.data(),buffer.input_data(),4);
                (void)buffer.exchange_output(spare);
                spare.clear();
            }
            return Status::Ok;
        }
        if(extent<=cache_limit && spare.capacity() && !buffer.exchange_output(spare))
            return Status::Error;
        if(!buffer.reserve_output(extent))return Status::LimitExceeded;
        // Core sets the body origin after the header, including XCDR1 8-byte alignment.
        if(context && !cdr::write_encapsulation(buffer,encoding,*context))return Status::Error;
        const auto origin=buffer.input_size();
        if(graph && graph->fixed_root_bytes()){
            // FINAL has no delimiter or optional markers. The same WirePlan
            // and layout were bound in measure_bound. Charge one node and
            // one scalar read per member before traversing the root once.
            const auto& members=graph->entry(graph->root()).members;
            const auto work=1+members.size();
            status=budget.charge(work,work,graph->state_->scalar_bytes);
            if(status!=Status::Ok)return status;
            if(graph->bulk_int32()){
                std::int32_t words[WirePlan::bulk_int32_limit];
                status=access.visit_fixed_record(members.size(),[&](std::size_t i,const FixedScalarValue& value){
                    words[i]=static_cast<std::int32_t>(std::get<std::int64_t>(value));
                    return true;
                });
                if(status==Status::Ok && !cdr::ValueCodec::write_primitive_array(
                       buffer,words,members.size(),sizeof(words[0])))return Status::Error;
            }else{
                status=access.visit_fixed_record(members.size(),[&](std::size_t i,const FixedScalarValue& value){
                    const auto& leaf=graph->entry(members[i].child).leaf;
                    return PrimitiveScalarCodec::write_fixed(buffer,leaf,value);
                });
            }
        }else if(graph){
            GraphWriter writer(*graph,access,budget,bytes);
            status=writer.write(buffer);
        }else status=write_leaves(buffer,access,count,bytes,text_value,budget);
        if(status!=Status::Ok)return status;
        if(buffer.input_size()<origin || buffer.input_size()-origin!=bytes)return Status::Error;
        if(graph){
            status=budget.charge(1,0,2*bytes);
            if(status!=Status::Ok)return status;
        }
        if(context){
            // Keep the existing logical frame charge before publishing any bytes.
            status=budget.charge(1,0,extent);
            if(status!=Status::Ok)return status;
            if(*context==cdr::WireContext::RTPS && !cdr::finish_rtps_encapsulation(buffer))
                return Status::Error;
            if(buffer.input_size()!=extent)return Status::Error;
        }
        const bool retain=out.capacity() && out.capacity()<=cache_limit;
        if(!buffer.exchange_output(out))return Status::Error;
        // exchange_output cleared the old elements. Cache retention is optional.
        if(retain)(void)buffer.exchange_output(spare);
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
