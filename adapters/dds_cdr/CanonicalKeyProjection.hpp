#pragma once
#include "DynamicCodec.hpp"
#include <dds/xtypes/detail/KeyHash.hpp>

namespace dds::xtypes::detail {
// 현재 증명된 flat fixed-scalar KeyHolder subset. 원본 layout과 declaration
// slot만 참조하며 새 Arena나 독립적인 TypeIdentifier를 만들지 않는다.
class CanonicalKeyProjection final {
public:
    struct Entry {MemberId id;LayoutAddress address;PrimitiveWirePlan leaf;};
    // canonical PLAIN_CDR2 BE + MemberId 오름차순. root keyless는 별도 상태.
    static Status lower(const ValueLayout& layout,std::size_t byte_limit,OperationBudget& budget,
                        CanonicalKeyProjection& out) noexcept {
        if(!layout || !byte_limit)return Status::InvalidArgument;
        try {
            const auto& l=*layout.state_;const auto root=l.resolved_root;
            if(l.nodes[root].kind!=Kind::Structure)return Status::Unsupported;
            const auto& spec=std::get<StructSpec>(l.model.arena()->at(l.model_nodes[root]));
            // inheritance/compound key projection은 별도 표준 proof 전 admission하지 않는다.
            if(spec.base)return Status::Unsupported;
            auto st=budget.charge(1,0,sizeof(State));if(st!=Status::Ok)return st;
            auto next=std::make_shared<State>();next->layout=layout;
            next->byte_limit=byte_limit;
            const auto& slots=l.nodes[root].slots;
            for(std::size_t i=0;i<slots.size();++i){
                st=budget.charge(1,1,0);if(st!=Status::Ok)return st;
                const auto& slot=slots[i];
                if(!slot.key)continue;
                const auto& site=l.member_sites[root][i];
                const auto& m=std::get<StructSpec>(l.model.arena()->at(site.owner)).members.at(site.index);
                if(m.optional || m.non_serialized || m.external || m.try_construct!=TryConstruct::Discard)
                    return Status::Unsupported;
                auto child=slot.child;
                while(l.nodes[child].related){st=budget.charge(1,0,0);if(st!=Status::Ok)return st;child=*l.nodes[child].related;}
                const auto kind=l.nodes[child].kind;
                // 첫 proof 범위는 고정 primitive. enum/bitmask, string, nested
                // key와 가변 collection은 legal canonical proof가 필요하다.
                if(!is_primitive(kind))return Status::Unsupported;
                PrimitiveWirePlan leaf;
                BarePrimitiveProfile profile{cdr::Endianness::BIG,byte_limit,1,cdr::CdrVersion::XCDR2};
                st=PrimitiveWirePlan::compile_node(layout,child,profile,budget,leaf);if(st!=Status::Ok)return st;
                st=budget.charge(1,0,sizeof(Entry));if(st!=Status::Ok)return st;
                next->entries.push_back({m.id,{layout.identity(),root,slot.slot},std::move(leaf)});
            }
            struct BudgetFailure{};
            try{
                std::sort(next->entries.begin(),next->entries.end(),[&](const Entry& a,const Entry& b){
                    if(budget.charge(1,0,0)!=Status::Ok)throw BudgetFailure{};
                    return a.id<b.id;
                });
            }catch(const BudgetFailure&){return Status::BudgetExceeded;}
            cdr::CdrSizeCalculator size(cdr::CdrVersion::XCDR2,(std::numeric_limits<std::size_t>::max)());
            for(const auto& e:next->entries){
                st=budget.charge(1,1,0);if(st!=Status::Ok)return st;
                if(!size.scalar(e.leaf.width()))return Status::LimitExceeded;
            }
            next->maximum=size.size();if(next->maximum>byte_limit)return Status::LimitExceeded;
            CanonicalKeyProjection value;value.state_=std::move(next);out=std::move(value);return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }
    explicit operator bool()const noexcept{return bool(state_);}
    bool keyless()const noexcept{return state_ && state_->entries.empty();}
    std::size_t maximum_size()const noexcept{return state_?state_->maximum:0;}
    ValueLayout layout()const noexcept{return state_?state_->layout:ValueLayout{};}
private:
    friend class BoundKeyHash;
    struct State {ValueLayout layout;std::vector<Entry> entries;std::size_t maximum=0,byte_limit=0;};
    std::shared_ptr<const State> state_;
};
// projection과 size proof는 immutable snapshot으로 함께 보유한다.
// caller가 hash mode/maximum을 임의 전달하는 경로를 제공하지 않는다.
class BoundKeyHash final {
public:
    static Status bind(const CanonicalKeyProjection& projection,const ValueLayout& layout,
                       OperationBudget& budget,BoundKeyHash& out) noexcept {
        if(!projection || !layout || projection.layout().identity()!=layout.identity())return Status::InvalidArgument;
        if(projection.keyless())return Status::Precondition;
        const auto st=budget.charge(1,0,0);if(st!=Status::Ok)return st;
        BoundKeyHash next;next.projection_=projection;out=std::move(next);return Status::Ok;
    }
    explicit operator bool()const noexcept{return bool(projection_);}
    std::size_t maximum_size()const noexcept{return projection_.maximum_size();}
    bool uses_md5()const noexcept{return projection_ && maximum_size()>16;}
    Status calculate(const NativeData& sample,OperationBudget& budget,KeyHash& out)const noexcept {
        if(!projection_)return Status::Precondition;
        try{
            const auto& p=*projection_.state_;
            ConstBoundAccess access;auto st=sample.bind_read(p.layout,access);if(st!=Status::Ok)return st;
            st=budget.charge(1,0,p.maximum);if(st!=Status::Ok)return st;
            cdr::CdrBuffer buffer(cdr::CdrVersion::XCDR2,cdr::Endianness::BIG,p.byte_limit);
            if(!buffer.reserve_output(p.maximum))return Status::LimitExceeded;
            for(const auto& e:p.entries){
                ValueInput v{};st=access.read_slot(1,e.address,v,budget);if(st!=Status::Ok)return st;
                if(!PrimitiveScalarCodec::write(buffer,e.leaf,v))return Status::Error;
            }
            if(buffer.input_size()!=p.maximum)return Status::Error;
            st=budget.charge(1,0,p.maximum);if(st!=Status::Ok)return st;
            const auto* bytes=reinterpret_cast<const char*>(buffer.input_data());
            const auto next=finish_key_hash(std::string_view(bytes,p.maximum),p.maximum,p.byte_limit);
            out=next;return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }
private:
    CanonicalKeyProjection projection_;
};
}
