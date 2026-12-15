#pragma once
#include "DynamicCodec.hpp"
#include <dds/xtypes/detail/KeyHash.hpp>
#include <array>

namespace dds::xtypes::detail {
// §7.6.8의 canonical KeyHash projection. 원본 immutable layout의 slot만 참조한다.
class CanonicalKeyProjection final {
public:
    // 선택된 원본 slot과 실제 해소 child node를 함께 보존한다.
    struct Entry {MemberId id;LayoutAddress address;PrimitiveWirePlan leaf;std::size_t depth,max_units;std::uint32_t child_node;};
    // canonical PLAIN_CDR2 BE + MemberId 오름차순. root keyless는 별도 상태.
    static Status lower(const ValueLayout& layout,std::size_t byte_limit,OperationBudget& budget,
                        CanonicalKeyProjection& out) noexcept {
        if(!layout || !byte_limit)return Status::InvalidArgument;
        SerializationIR ir;
        const auto st=SerializationIR::lower_native(layout,budget,ir);
        return st==Status::Ok?lower(ir,byte_limit,budget,out):st;
    }
    // 이미 TX/RX에서 lowering한 동일 native IR을 재사용한다. schema-only
    // 의미 projection은 별도 bind 계약 확정 전 주소를 발행하지 않는다.
    static Status lower(const SerializationIR& ir,std::size_t byte_limit,OperationBudget& budget,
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
    explicit operator bool()const noexcept{return bool(state_);}
    bool keyless()const noexcept{return state_ && state_->entries.empty();}
    std::size_t maximum_size()const noexcept{return state_?state_->maximum:0;}
    ValueLayout layout()const noexcept{return state_?state_->layout:ValueLayout{};}
private:
    friend class BoundKeyHash;
    struct State {
        ValueLayout layout;
        std::vector<Entry> entries;
        std::size_t maximum=0,byte_limit=0;
        bool variable=false;
    };
    static constexpr std::size_t max_depth=32;
    struct BudgetFailure{};
    static Status append_structure(const SerializationIR& ir,std::uint32_t node,std::size_t depth,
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
    bool uses_md5()const noexcept{return projection_ && key_hash_uses_md5(maximum_size());}
    // 원래 불변 layout과 같은 실행 binding인지 확인한다. 타입 이름/hash만으로 대체하지 않는다.
    bool matches_layout(const ValueLayout& layout)const noexcept {
        return projection_ && layout && projection_.layout().identity()==layout.identity();
    }
    Status calculate(const NativeData& sample,OperationBudget& budget,KeyHash& out)const noexcept {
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
private:
    template<class Visitor>
    static Status visit(const CanonicalKeyProjection::State& projection,const ConstBoundAccess& access,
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
    CanonicalKeyProjection projection_;
};
}
