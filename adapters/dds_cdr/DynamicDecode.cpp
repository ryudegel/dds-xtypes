// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include "DynamicCodec.hpp"
#include <cstring>

namespace dds::xtypes::detail {

// Only used by an exclusive exact read. No pointer survives this call and
// neither a field nor a collection changes until the complete body is valid.
struct GraphReader::Patch {
    using Field=NativeData::AggregateValueSlots::Field;
    struct Scalar {
        Field* dst;
        union {FixedScalarValue value;};
        Scalar() noexcept {} // Construct only entries actually used.
    };
    static_assert(std::is_trivially_destructible_v<FixedScalarValue>);
    struct Text { Field* dst; Field next; };
    struct Block { void* dst; std::size_t offset,bytes; };
    NativeData::PayloadState& payload;
    std::array<Scalar,384> scalars;
    std::array<Text,2> strings;
    std::array<Block,8> blocks;
    alignas(float) std::uint8_t bytes[256];
    std::size_t ns=0,nt=0,nb=0,used=0;
    explicit Patch(NativeData::PayloadState& p):payload(p){}
    void publish() noexcept {
        static_assert(std::is_nothrow_move_constructible_v<NativeData::FieldValue>);
        for(std::size_t i=0;i<ns;++i)
            scalars[i].dst->value.emplace(std::in_place_type<FixedScalarValue>,scalars[i].value);
        for(std::size_t i=0;i<nt;++i)
            strings[i].dst->value.emplace(std::move(*strings[i].next.value));
        for(std::size_t i=0;i<nb;++i){
            const auto& block=blocks[i];
            std::memcpy(block.dst,bytes+block.offset,block.bytes);
        }
    }
};

Status GraphReader::read_existing(cdr::CdrBuffer& b,NativeData& target){
    auto& owner=target.state_;
    if(!NativeData::available(owner))return Status::Precondition;
    auto& payload=*owner->payload;
    if(payload.layout.identity()!=plan_.layout().identity())return Status::InvalidArgument;
    if(owner->revision==(std::numeric_limits<std::uint64_t>::max)())return Status::LimitExceeded;
    Patch patch(payload);
    patch_=&patch;
    const auto st=read(b);
    patch_=nullptr;
    if(st!=Status::Ok)return st;
    if(b.remaining()!=0)return Status::Malformed;
    patch.publish();
    ++owner->revision;
    return Status::Ok;
}

Status GraphReader::patch_members(cdr::CdrBuffer& b,const WirePlan::Entry& e,
                                  std::uint64_t id,std::size_t depth){
    auto& p=*patch_;
    auto* record=NativeData::record_at(p.payload,id);
    if(!record || record->aggregate.fields.size()!=e.members.size())return Status::Unsupported;
    for(const auto& m:e.members){
        auto& field=record->aggregate.fields[m.address.slot];
        const auto& child=plan_.entry(m.child);
        if(!child.leaf){
            const auto debit=budget_.charge(1,1,0);
            if(debit!=Status::Ok)return debit;
            if(!field.value)return Status::Unsupported;
            const auto* ref=std::get_if<NativeData::ChildInstance>(&*field.value);
            if(!ref)return Status::Unsupported;
            const auto* sub=NativeData::record_at(p.payload,ref->id);
            if(!sub || ref->id<=id || sub->parent_id!=id || sub->node!=field.resolved_node)return Status::Error;
            const auto st=node(b,m.child,ref->id,depth+1);
            if(st!=Status::Ok)return st;
            continue;
        }
        if(child.leaf.text()){
            if(p.nt==p.strings.size())return Status::Unsupported;
            auto& item=p.strings[p.nt++];
            item.dst=&field;
            item.next.resolved_node=field.resolved_node;
            ValueInput v{};
            auto st=scalar(b,child,v);
            if(st==Status::Ok)st=budget_.charge(1,1,sizeof(Patch::Text));
            if(st==Status::Ok)st=NativeData::write_field_value(p.payload,item.next,
                record->aggregate.fields.get_allocator(),v.kind,v.scalar,budget_);
            if(st!=Status::Ok)return rx_status(st);
            continue;
        }
        if(p.ns==p.scalars.size())return Status::Unsupported;
        auto& pending=p.scalars[p.ns++];
        pending.dst=&field;
        auto* value=::new(static_cast<void*>(&pending.value)) FixedScalarValue();
        if(e.packed_width){
            Status st=Status::Malformed;
            m.native.apply([&](auto wire,auto carrier){
                if(!ReviewedStaticScalar<decltype(wire)>::read(b,wire))return false;
                st=budget_.charge(2,2,sizeof(wire)+sizeof(Patch::Scalar));
                if(st!=Status::Ok)return false;
                *value=static_cast<decltype(carrier)>(wire);
                return true;
            });
            if(st!=Status::Ok)return st;
        }else{
            ValueInput v{};
            auto st=scalar(b,child,v);
            if(st==Status::Ok)st=budget_.charge(1,1,sizeof(Patch::Scalar));
            if(st==Status::Ok)st=FixedScalarStorage::prepare(NativeData::field_spec(p.payload,field),
                                                            v.kind,v.scalar,budget_,*value);
            if(st!=Status::Ok)return rx_status(st);
        }
    }
    if(b.version()==cdr::CdrVersion::XCDR2 && e.extensibility==cdr::Extensibility::APPENDABLE &&
       b.remaining())return Status::Malformed;
    return Status::Ok;
}

Status GraphReader::patch_array(cdr::CdrBuffer& b,std::uint64_t id,const PrimitiveWirePlan& leaf,
                                std::size_t count){
    auto& p=*patch_;
    auto* block=NativeData::block_at(p.payload,id);
    if(!block || block->element_kind()!=leaf.element() || block->size()!=count ||
       !count || p.nb==p.blocks.size())return Status::Unsupported;
    auto prepare=[&](auto tag){
        using T=decltype(tag);
        auto* values=std::get_if<TypedBlock::Values<T>>(&block->values_);
        if(!values || count>(sizeof(p.bytes)-p.used)/sizeof(T))return Status::Unsupported;
        const auto bytes=count*sizeof(T);
        auto st=block->charge_elements(count,0,budget_);
        if(st==Status::Ok)st=budget_.charge(1,count,bytes);
        if(st!=Status::Ok)return st;
        if(!cdr::ValueCodec::read_primitive_array(b,p.bytes+p.used,count,sizeof(T)))return Status::Malformed;
        p.blocks[p.nb++]={values->data(),p.used,bytes};
        p.used+=bytes;
        return Status::Ok;
    };
    if(leaf.element()==Kind::Byte)return prepare(std::uint8_t{});
    if(leaf.element()==Kind::Float32)return prepare(float{});
    return Status::Unsupported;
}

// Graph reader and decoder share the original wire plan and DAT stage.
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
        const auto& entry=c.self.plan_.entry(c.node);
        if(c.self.patch_){
            c.status=c.self.patch_members(b,entry,c.instance,c.depth);
            return c.status==Status::Ok;
        }
        if(entry.packed_width){
            // The plan proved all slots required, dense and unrestricted.
            // Keep Core's scalar alignment, Boolean check and enclosing guards.
            auto& budget=c.self.budget_;
            c.status=c.self.stage_.decode_fixed_record(c.instance,entry.members.front().address,
                entry.members.size(),budget,[&](std::size_t i,FixedScalarValue& out){
                    const auto& slot=entry.members[i].native;
                    Status result=Status::Malformed;
                    slot.apply([&](auto wire,auto carrier){
                        if(!ReviewedStaticScalar<decltype(wire)>::read(b,wire))return false;
                        // Preserve write_slot and FixedScalarStorage debits in order.
                        result=budget.charge(1,1,0);
                        if(result==Status::Ok)result=budget.charge(1,1,sizeof(wire));
                        if(result!=Status::Ok)return false;
                        out=static_cast<decltype(carrier)>(wire);
                        return true;
                    });
                    return result;
                });
            return c.status==Status::Ok;
        }
        for(const auto& m:entry.members) {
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
            c.status=self.patch_?
                NativeData::lookup_collection_child(self.patch_->payload,c.instance,index,id,self.budget_):
                self.stage_.collection_child(c.instance,index,id,self.budget_);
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
        // Core는 모든 callback 성공 후 count를 공개한다. 비기본형은 할당 전에 경계를 확인한다.
        const auto form=e.collection_form(b.version(),plan_.map_profile());
        if(form.delimited) {
            std::size_t end=0;if(!cdr::Xcdr2Codec::read_delimited(b,end)) return Status::Malformed;
            if(e.kind==Kind::Sequence && form.counted && !e.primitive_collection &&
               end-b.position()==4 && b.remaining()>=4 &&
               b.input_data()[b.position()]==0 && b.input_data()[b.position()+1]==0 &&
               b.input_data()[b.position()+2]==0 && b.input_data()[b.position()+3]==0){
                // Zero has the same representation in both byte orders.
                // Keep malformed and zero-width element cases on the generic path.
                std::uint32_t n;
                if(!b.read_scalar(&n,4) || b.position()!=end || n)return Status::Malformed;
                const auto debit=budget_.charge(1,0,0);
                if(debit!=Status::Ok)return debit;
                if(!b.consume_elements(0) || !probe.commit(true))return Status::Malformed;
                out=0;
                return Status::Ok;
            }
            limit.emplace(b,end);if(!limit->valid()) return Status::Malformed;
        }
        std::size_t count=e.extent;
        if(form.counted) {
            std::uint32_t n=0;if(!b.read_scalar(&n,4)) return Status::Malformed;
            count=n;
        }
        if(count>e.limit) return Status::LimitExceeded;
        if(min && count>b.remaining()/min) return Status::Malformed;
        const auto debit=budget_.charge(1,0,0);if(debit!=Status::Ok) return debit;
        // An empty sequence has no element callbacks. Consume its validated
        // prefix once, requiring an exact XCDR2 extent even for zero elements.
        if(!count && e.kind==Kind::Sequence && !e.primitive_collection){
            if((form.delimited && b.remaining()!=0) || !b.consume_elements(0))return Status::Malformed;
            limit.reset();
            if(!probe.commit(true))return Status::Malformed;
        }else if(e.primitive_collection && !probe.commit(true)) return Status::Malformed;
        out=count;return Status::Ok;
    }

Status GraphReader::node(cdr::CdrBuffer& b,std::uint32_t index,std::uint64_t instance,std::size_t depth) {
        if(depth>graph_stack_limit || depth>budget_.remaining().depth) return Status::BudgetExceeded;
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
            if(e.extensibility==cdr::Extensibility::FINAL){
                cdr::CdrBuffer::ReadTransaction tx(b);
                ok=b.depth_valid() && tx.commit(structure_body(b,&context));
            }else ok=e.extensibility==cdr::Extensibility::MUTABLE?mutable_structure(b,context):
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
            if(patch_){
                if(e.primitive_collection)return patch_array(b,instance,plan_.entry(*e.element).leaf,count);
                const auto* record=NativeData::record_at(patch_->payload,instance);
                if(!record || !record->elements || record->elements->size()!=count)return Status::Unsupported;
            }else{
                status=stage_.prepare_collection(instance,count,budget_);
                if(status!=Status::Ok)return rx_status(status);
            }
            if(e.primitive_collection) {
                // collection_extent가 primitive count를 이미 소비했다.
                // 이후 실패는 미발행 stage 폐기 및 상위 Core transaction이 처리한다.
                const auto& leaf=plan_.entry(*e.element).leaf;
                return rx_status(PrimitiveBlockCodec::read_collection(b,stage_,instance,count,leaf,budget_));
            }
            if(!count && e.kind==Kind::Sequence)return Status::Ok;
            std::size_t read=0;
            ok=cdr::CollectionCodec::read(b,e.kind==Kind::Array?cdr::CollectionKind::ARRAY:cdr::CollectionKind::SEQUENCE,
                e.primitive_collection,e.extent,e.limit,element_body,&context,read,plan_.map_profile(),min);
            if(ok && read!=count) return Status::Malformed;
        } else return Status::Unsupported;
        return ok?Status::Ok:context.status==Status::Ok?Status::Malformed:context.status;
    }

Status DynamicDecoder::decode_exact(ByteView input,NativeData& target,OperationBudget& budget) const noexcept {
    return decode_sample(input,target,budget,nullptr);
}

Status DynamicDecoder::decode_bare_prefix(ByteView input,NativeData& target,OperationBudget& budget,std::size_t& consumed) const noexcept {
        if(!execution_.graph())return Status::Unsupported;
        // consumed가 borrowed input/target/budget 자체와 겹치면 publish하지 않는다.
        const auto a=reinterpret_cast<std::uintptr_t>(&consumed);
        const auto overlaps=[&](const void* data,std::size_t n)noexcept {
            const auto b=reinterpret_cast<std::uintptr_t>(data);
            return n && (a>=b?a-b<n:b-a<sizeof(consumed));
        };
        if(overlaps(input.data,input.size) || overlaps(&target,sizeof(target)) || overlaps(&budget,sizeof(budget)))
            return Status::InvalidArgument;
        return decode_sample(input,target,budget,&consumed);
    }

// 세 경로의 Core 예약과 stage 발행은 한 번만 수행한다. prefix는 graph 전용이다.
Status DynamicDecoder::decode_sample(ByteView input,NativeData& target,OperationBudget& budget,
                                     std::size_t* consumed) const noexcept {
    const auto* graph=execution_.graph();
    const auto* flat=execution_.flat();
    const auto* root=execution_.root_leaf();
    if(!graph && !flat && !root)return Status::Precondition;
    if(flat && flat->depth()>budget.remaining().depth)return Status::BudgetExceeded;
    const auto profile=graph?graph->profile():flat?flat->profile():root->profile();
    if(input.size>profile.max_bytes)return Status::LimitExceeded;
    if(!graph && (!input.data || !input.size))return Status::Malformed;
    if(!input.data && input.size)return Status::InvalidArgument;

    const auto remaining=budget.remaining();
    const CoreDecodeAllowance allowance{graph?(std::min)(remaining.steps/4,remaining.items/4):0,
                                        input.size,graph?128u:8u};
    auto status=reserve_core_decode(budget,allowance,input.size);
    if(status!=Status::Ok)return status;
    // This body is exactly N octets. No delimiter, padding or per-value failure.
    // Prefix decoding keeps its existing consumption and framing contract.
    if(graph && !consumed && graph->state_->octet_extent){
        if(input.size!=graph->state_->octet_extent)return Status::Malformed;
        if(remaining.depth<2)return Status::BudgetExceeded;
        status=budget.charge(3,2,0);
        if(status!=Status::Ok)return status;
        status=target.commit_octet_array(graph->layout(),input,budget);
        if(status!=Status::Unsupported)return status;
    }
    // Dense FINAL Int32 has no invalid bit patterns or padding. Copy to
    // aligned storage before the atomic commit, including for borrowed input.
    if(graph && graph->bulk_int32() && cdr::ValueCodec::native_order(profile.endian)){
        const auto& plan=*graph->state_;
        const auto count=plan.entries[graph->root()].members.size();
        const auto bytes=plan.fixed_bytes;
        if(!remaining.depth)return Status::BudgetExceeded;
        if(!count || count>WirePlan::bulk_int32_limit || bytes!=count*sizeof(std::int32_t))
            return Status::Error;
        if(input.size<bytes || (!consumed && input.size!=bytes))return Status::Malformed;
        status=budget.charge(1+count,1+count,count*(sizeof(ValueInput)+sizeof(FixedScalarValue)));
        if(status!=Status::Ok)return status;
        std::int32_t words[WirePlan::bulk_int32_limit];
        std::memcpy(words,input.data,bytes);
        status=target.commit_native_scalars(graph->layout(),words,count,plan.scalar_bytes,budget);
        if(status==Status::Ok && consumed)*consumed=bytes;
        return status;
    }
    if(graph && graph->state_->native_root){
        const auto& plan=*graph->state_;
        const auto& members=plan.entries[graph->root()].members;
        const auto count=members.size();
        const auto bytes=plan.fixed_bytes;
        if(!remaining.depth)return Status::BudgetExceeded;
        if(input.size<bytes || (!consumed && input.size!=bytes))return Status::Malformed;
        status=budget.charge(1+count,1+count,count*(sizeof(ValueInput)+sizeof(FixedScalarValue)));
        if(status!=Status::Ok)return status;
        const auto decode=[&](auto capacity){
            FixedScalarValue pending[decltype(capacity)::value];
            for(std::size_t i=0;i<count;++i){
                const auto& slot=members[i].native;
                if(!slot.apply([&](auto wire,auto carrier){
                    const auto v=cdr::ValueCodec::read_native_at<decltype(wire)>(input.data,bytes,slot.offset);
                    if(!v)return false;
                    pending[i]=static_cast<decltype(carrier)>(*v);
                    return true;
                }))return Status::Malformed;
            }
            return target.commit_native_scalars(graph->layout(),pending,count,plan.scalar_bytes,budget);
        };
        status=count<=NativeData::inline_decode_fields?
            decode(std::integral_constant<std::size_t,NativeData::inline_decode_fields>{}):
            decode(std::integral_constant<std::size_t,WirePlan::native_limit>{});
        if(status==Status::Ok && consumed)*consumed=bytes;
        return status;
    }
    try {
        cdr::CdrBuffer buffer(profile.version,profile.endian,profile.max_bytes);
        if(!buffer.configure_decode_budgets(allowance.callback_elements,allowance.bulk_bytes,allowance.guard_depth) ||
           !buffer.set_string_validation(cdr::StringValidation::Strict))return Status::Error;
        if(!buffer.borrow_input(input.data,input.size))return Status::Malformed;
        if(graph && graph->fixed_root_bytes() &&
           (graph->bulk_int32() || graph->entry(graph->root()).members.size()<=NativeData::inline_decode_fields)){
            const auto& members=graph->entry(graph->root()).members;
            const auto bytes=graph->fixed_root_bytes();
            if(!remaining.depth)return Status::BudgetExceeded;
            if(input.size<bytes || (!consumed && input.size!=bytes))return Status::Malformed;
            status=budget.charge(1+members.size(),1+members.size(),
                                 members.size()*(sizeof(ValueInput)+sizeof(FixedScalarValue)));
            if(status!=Status::Ok)return status;
            if(graph->bulk_int32()){
                std::int32_t words[WirePlan::bulk_int32_limit];
                if(!cdr::ValueCodec::read_primitive_array(buffer,words,members.size(),sizeof(words[0])) ||
                   buffer.position()!=bytes)return Status::Malformed;
                status=target.commit_native_scalars(graph->layout(),words,members.size(),graph->state_->scalar_bytes,budget);
                if(status==Status::Ok && consumed)*consumed=bytes;
                return status;
            }
            ValueInput values[NativeData::inline_decode_fields];
            for(std::size_t i=0;i<members.size();++i){
                status=PrimitiveScalarCodec::read_budgeted(buffer,graph->entry(members[i].child).leaf,values[i],budget);
                if(status!=Status::Ok)return status;
            }
            if(buffer.position()!=bytes)return Status::Malformed;
            status=target.commit_decoded_scalars(graph->layout(),values,members.size(),budget);
            if(status==Status::Ok && consumed)*consumed=bytes;
            return status;
        }
        StagedWrite stage;
        if(graph && !consumed && graph->state_->patchable){
            GraphReader reader(*graph,stage,budget);
            status=reader.read_existing(buffer,target);
            if(status!=Status::Unsupported)return status;
            // Root aggregate transaction has rolled back the cursor and Core budgets.
            if(buffer.position()!=0)return Status::Error;
        }
        if(!root){
            status=target.begin_decode(graph?graph->layout():flat->layout(),stage,budget);
            if(status!=Status::Ok)return status;
        }
        if(graph){
            GraphReader reader(*graph,stage,budget);
            status=reader.read(buffer);
        }else status=read_leaves(buffer,input.size,target,stage,budget);
        if(status!=Status::Ok)return status;
        const auto used=buffer.position();
        if(consumed?used==0:buffer.remaining()!=0)return Status::Malformed;
        status=stage.seal_verified_decode(budget);
        if(status!=Status::Ok)return status;
        status=stage.commit();
        if(status==Status::Ok && consumed)*consumed=used;
        return status;
    } catch(const std::bad_alloc&) {return Status::NoMemory;}
      catch(const std::length_error&) {return Status::LimitExceeded;}
      catch(...) {return Status::Error;}
}

Status DynamicDecoder::read_leaves(cdr::CdrBuffer& buffer,std::size_t input_size,NativeData& target,
                                   StagedWrite& stage,OperationBudget& budget) const {
    return execution_.visit_leaves([&](const PrimitiveWirePlan& p,const FinalAggregatePlan::Leaf* field){
        std::uint64_t parent=1;
        Status st=Status::Ok;
        if(field){
            st=FinalAggregatePlan::write_parent(stage,*field,parent,budget);
            if(st!=Status::Ok)return st;
        }
        std::size_t count=p.collection()?p.extent():1;
        if(p.sequence()){
            std::uint32_t n=0;
            if(!buffer.read_scalar(&n,sizeof(n)))return Status::Malformed;
            count=n;
        }
        // 루트는 전체 길이를, FINAL 멤버는 현재 원점에서 남은 범위를 할당 전에 확인한다.
        if(!field && !p.text()){
            std::size_t exact=0;
            st=p.measure(count,exact);
            if(st!=Status::Ok)return st;
            if(exact!=input_size)return Status::Malformed;
        }
        if(p.collection()){
            std::uint64_t id=1;
            if(field){
                if(count>p.limit())return Status::LimitExceeded;
                cdr::CdrSizeCalculator extent(p.profile().version,input_size);
                if(!extent.bytes(buffer.position()) || !extent.array(count,p.width()))return Status::Malformed;
                st=stage.prepare_child(parent,field->path.back(),id,budget);
                if(st!=Status::Ok)return st;
                st=stage.prepare_collection(id,count,budget);
            }else st=target.begin_decode_collection(p.layout(),count,stage,budget);
            if(st!=Status::Ok)return st;
            st=PrimitiveBlockCodec::read_collection(buffer,stage,id,count,p,budget);
        }else{
            ValueInput value{};
            if(!field){
                if(p.text()){
                    st=budget.charge(input_size,input_size,input_size);
                    if(st!=Status::Ok)return st;
                }
                if(!PrimitiveScalarCodec::read(buffer,p,value) || buffer.remaining())return Status::Malformed;
                return target.begin_decode_leaf(p.layout(),value,stage,budget);
            }
            st=PrimitiveScalarCodec::read_budgeted(buffer,p,value,budget);
            if(st!=Status::Ok)return st;
            st=stage.write_slot(parent,field->path.back(),value,budget);
        }
        return st==Status::InvalidArgument?Status::Malformed:st;
    });
}

} // namespace dds::xtypes::detail
