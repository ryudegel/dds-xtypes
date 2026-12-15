#include <dds/xtypes/detail/NativeConversionPlan.hpp>

namespace dds::xtypes::detail {

Status NativeConversionPlan::make(const ValueLayout& target,const ValueLayout& source,
                       OperationBudget& budget,NativeConversionPlan& out) noexcept {
        try{
            WireSchema to,from;
            auto st=NativeSchema::from_layout(target,budget,to);if(st!=Status::Ok)return st;
            st=NativeSchema::from_layout(source,budget,from);if(st!=Status::Ok)return st;
            WireAssignment verdict;
            st=WireAssignability::compare(to,from,budget,verdict);if(st!=Status::Ok)return st;
            if(verdict.verdict!=WireAssignmentVerdict::Assignable)return Status::Unsupported;
            auto r=to.root(),w=from.root();
            st=resolve(to,r,budget);if(st!=Status::Ok)return st;
            st=resolve(from,w,budget);if(st!=Status::Ok)return st;
            const auto& reader=(*to.nodes())[r];const auto& writer=(*from.nodes())[w];
            const bool structure=reader.kind==Kind::Structure;
            if(!structure && !wire_leaf_kind(reader.kind))return Status::Unsupported;
            const auto count=structure?reader.members.size():1;
            const auto max=(std::numeric_limits<std::size_t>::max)();
            if(count>(max-sizeof(State))/sizeof(Step))return Status::LimitExceeded;
            st=budget.charge(count,count,sizeof(State)+count*sizeof(Step));if(st!=Status::Ok)return st;
            auto next=std::make_shared<State>();
            next->target=target;next->source=source;next->steps.reserve(count);
            if(!structure){
                next->steps.push_back(step(reader,{},std::nullopt,std::nullopt,TryConstruct::Discard,false));
            }else for(std::size_t i=0;i<count;++i){
                const auto& rm=reader.members[i];const auto& wm=writer.members[i];
                if(rm.optional || wm.optional || rm.external || wm.external)return Status::Unsupported;
                auto child=rm.child;
                st=resolve(to,child,budget);if(st!=Status::Ok)return st;
                const auto& leaf=(*to.nodes())[child];
                if(!wire_leaf_kind(leaf.kind))return Status::Unsupported;
                LayoutAddress ra{},wa{};
                st=target.resolve_declared(rm.id,ra);if(st!=Status::Ok)return st;
                st=source.resolve_declared(wm.id,wa);if(st!=Status::Ok)return st;
                next->steps.push_back(step(leaf,rm.id,ra,wa,rm.try_construct,rm.key||wm.key));
            }
            out.state_=std::move(next);return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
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

} // namespace dds::xtypes::detail
