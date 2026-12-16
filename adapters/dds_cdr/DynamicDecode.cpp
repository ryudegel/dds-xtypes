#include "DynamicCodec.hpp"

namespace dds::xtypes::detail {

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
