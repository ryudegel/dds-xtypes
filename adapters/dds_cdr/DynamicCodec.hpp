#pragma once
#include "StaticScalarCodec.hpp"
#include <dds/xtypes/detail/NativeData.hpp>
#include <dds/xtypes/detail/SerializationIR.hpp>
#include <dds/cdr/CdrSizeCalculator.h>
#include <dds/cdr/ValueCodec.h>
#include <dds/cdr/AggregateCodec.h>
#include <dds/cdr/CollectionCodec.h>
#include <dds/cdr/Xcdr2Codec.h>
#include <algorithm>
#include <array>
#include <limits>
#include <new>
#include <vector>

namespace dds::xtypes::detail {
/**
 * @brief 내부 실행 검증용 bare XCDR1/XCDR2 profile.
 * @note 전체 ValidatedProfile/IR/WirePlan 및 DDS TypeSupport의 대체물이 아니다.
 *       일반 wire admission 완료 전 public PSM/endpoint에 노출하지 않는다.
 */
struct BarePrimitiveProfile {
    cdr::Endianness endian;
    std::size_t max_bytes,max_elements;
    cdr::CdrVersion version=cdr::CdrVersion::XCDR2;
};

class PrimitiveWirePlan final {
public:
    // 기존 layout의 root/element alias를 해소하고 지원되는 정확한 형식만 허용한다.
    static Status compile(const ValueLayout& layout,BarePrimitiveProfile profile,
                          OperationBudget& budget,PrimitiveWirePlan& out) noexcept {
        if(!layout) return Status::InvalidArgument;
        return compile_node(layout,layout.root(),profile,budget,out);
    }
private:
    friend class FinalAggregatePlan;
    friend class WirePlan;
    friend class CanonicalKeyProjection;
    // 같은 immutable layout 내 leaf에 대한 실행 trait. aggregate 경로에서도 재사용한다.
    static Status compile_node(const ValueLayout& layout,std::uint32_t node,BarePrimitiveProfile profile,
                               OperationBudget& budget,PrimitiveWirePlan& out) noexcept {
        if(!layout || !profile.max_bytes ||
           (profile.endian!=cdr::Endianness::BIG && profile.endian!=cdr::Endianness::LITTLE) ||
           (profile.version!=cdr::CdrVersion::XCDR1 && profile.version!=cdr::CdrVersion::XCDR2))
            return Status::InvalidArgument;
        const auto& nodes=*layout.nodes();
        const auto resolve=[&](std::uint32_t& i) noexcept {
            for(;;) {
                const auto status=budget.charge(1,1,0);
                if(status!=Status::Ok) return status;
                if(i>=nodes.size()) return Status::Error;
                if(!nodes[i].related) return Status::Ok;
                i=*nodes[i].related;
            }
        };
        auto status=resolve(node);
        if(status!=Status::Ok) return status;
        PrimitiveWirePlan next;
        next.layout_=layout;next.profile_=profile;
        next.root_=nodes[node].kind;next.element_=next.root_;
        if(next.collection()) {
            const auto& root=nodes[node];
            if(root.bound>(std::numeric_limits<std::size_t>::max)()) return Status::LimitExceeded;
            if(next.root_==Kind::Array) {
                if(!root.bound) return Status::InvalidArgument;
                next.extent_=static_cast<std::size_t>(root.bound);
                if(next.extent_>profile.max_elements) return Status::LimitExceeded;
                next.limit_=next.extent_;
            } else {
                next.limit_=(std::min)(profile.max_elements,
                    static_cast<std::size_t>((std::numeric_limits<std::uint32_t>::max)()));
                next.limit_=static_cast<std::size_t>(bounded_collection_limit(root.bound,next.limit_));
            }
            if(!root.element) return Status::Error;
            node=*root.element;status=resolve(node);
            if(status!=Status::Ok) return status;
            next.element_=nodes[node].kind;
        }
        return finish_traits(next,nodes[node].bound,out);
    }
    // Schema-only leaf에는 native 저장 권한이 없다. 기존 leaf trait/size 규칙만 공유한다.
    static Status compile_schema_leaf(const WireSchemaNode& node,BarePrimitiveProfile profile,
                                      PrimitiveWirePlan& out) noexcept {
        PrimitiveWirePlan next;
        next.profile_=profile;next.root_=node.kind;next.element_=node.kind;
        if(next.collection() || node.kind==Kind::Map || node.kind==Kind::Structure ||
           node.kind==Kind::Union || node.kind==Kind::Alias || node.kind==Kind::Bitset)
            return Status::Unsupported;
        if(next.text() && !node.bound)return Status::InsufficientInformation;
        return finish_traits(next,next.text()?*node.bound:node.bit_bound.value_or(0),out);
    }
    static Status finish_traits(PrimitiveWirePlan& next,std::uint64_t bound,PrimitiveWirePlan& out) noexcept {
        const auto profile=next.profile_;
        // 원소 kind의 native 폭을 실제 선언/플랫폼 검증과 일치시킨다.
        // enum/bitmask collection은 nonprimitive framing 검증 전에는 허용하지 않는다.
        if(next.text()) {
            // String8 bound는 NUL 제외 octet, String16 bound는 UTF-16 code unit.
            // 별도 wire byte cap 외에 profile.max_elements로 text unit을 제한한다.
            const auto wire_limit=next.element_==Kind::String8?
                static_cast<std::size_t>((std::numeric_limits<std::uint32_t>::max)()-1):
                static_cast<std::size_t>((std::numeric_limits<std::uint32_t>::max)()/2);
            next.limit_=(std::min)(profile.max_elements,wire_limit);
            if(bound) next.limit_=(std::min)(next.limit_,static_cast<std::size_t>(bound));
            next.width_=next.element_==Kind::String8?1:2;
        } else if(next.element_==Kind::Enum || next.element_==Kind::Bitmask) {
            // XTypes 1.3 §7.4.1.1.3 Tables 32–33 apply to XCDR1 as well.
            // Narrow collection path must not bypass enum validation or bitmask normalization.
            if(next.collection()) return Status::Unsupported;
            if(!bound || bound>(next.element_==Kind::Enum?32u:64u)) return Status::InvalidArgument;
            next.bit_bound_=static_cast<unsigned>(bound);
            next.width_=bound<=8?1:bound<=16?2:bound<=32?4:8;
        } else {
            next.width_=FixedScalarStorage::width(TypeSpec{PrimitiveSpec{next.element_}});
            if(!next.width_) return Status::Unsupported;
        }
        std::size_t minimum=0;
        const auto status=next.measure(next.sequence() || next.text()?0:next.collection()?next.extent_:1,minimum);
        if(status!=Status::Ok) return status;
        out=std::move(next);return Status::Ok;
    }
public:
    explicit operator bool() const noexcept {return width_!=0;}
    bool collection() const noexcept {return root_==Kind::Array || root_==Kind::Sequence;}
    bool sequence() const noexcept {return root_==Kind::Sequence;}
    bool text() const noexcept {return root_==Kind::String8 || root_==Kind::String16;}
    Kind element() const noexcept {return element_;}
    std::size_t width() const noexcept {return width_;}
    unsigned bit_bound() const noexcept {return bit_bound_;}
    std::size_t extent() const noexcept {return extent_;}
    std::size_t limit() const noexcept {return limit_;}
    ValueLayout layout() const noexcept {return layout_;}
    BarePrimitiveProfile profile() const noexcept {return profile_;}

    // Core의 alignment/size 연산을 재사용. 실패 시 out 보존.
    Status measure(std::size_t count,std::size_t& out) const noexcept {
        if(!*this) return Status::Precondition;
        try {
            cdr::CdrSizeCalculator size(profile_.version,profile_.max_bytes);
            const auto status=advance_size(size,count);
            if(status==Status::Ok) out=size.size();
            return status;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }
    // aggregate 내부에서 앞 멤버까지 누적된 CDR offset을 유지한다.
    Status advance_size(cdr::CdrSizeCalculator& size,std::size_t count) const noexcept {
        if(!*this) return Status::Precondition;
        if(((collection() || text()) && count>limit_) ||
           (root_==Kind::Array && count!=extent_) || (!collection() && !text() && count!=1))
            return Status::LimitExceeded;
        try {
            const bool ok=text()?(root_==Kind::String8?size.string(count):size.wstring(count)):
                sequence()?size.sequence(count,width()):
                collection()?size.array(count,width()):size.scalar(width());
            if(!ok) return Status::LimitExceeded;
            return Status::Ok;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }
private:
    ValueLayout layout_;
    BarePrimitiveProfile profile_{cdr::Endianness::LITTLE,0,0};
    Kind root_=Kind::None,element_=Kind::None;
    std::size_t extent_=0,limit_=0,width_=0;
    unsigned bit_bound_=0;
};

// 동일 Core scalar API에 전달하는 exact-width 변환. NativeData는 이미 값 범위를
// 검증했다. RX는 지역 값에 읽고 StagedWrite의 선언 도메인 검증을 다시 거친다.
struct PrimitiveScalarCodec final {
    template<class T,class V>
    static bool put(cdr::CdrBuffer& buffer,const ScalarValue& value) {
        const auto x=static_cast<T>(std::get<V>(value));
        return ReviewedStaticScalar<T>::write(buffer,x);
    }
    template<class T,class V>
    static bool get(cdr::CdrBuffer& buffer,ScalarValue& value) {
        T x{};
        if(!ReviewedStaticScalar<T>::read(buffer,x))return false;
        value=static_cast<V>(x);return true;
    }
    static bool write(cdr::CdrBuffer& b,const PrimitiveWirePlan& plan,const ValueInput& v) {
        if(v.kind!=plan.element()) return false;
        switch(v.kind) {
        case Kind::Boolean:return cdr::ValueCodec::write_bool(b,std::get<bool>(v.scalar));
        case Kind::Int8:return put<std::int8_t,std::int64_t>(b,v.scalar);
        case Kind::Int16:return put<std::int16_t,std::int64_t>(b,v.scalar);
        case Kind::Int32:return put<std::int32_t,std::int64_t>(b,v.scalar);
        case Kind::Int64:return put<std::int64_t,std::int64_t>(b,v.scalar);
        case Kind::Byte:case Kind::UInt8:case Kind::Char8:return put<std::uint8_t,std::uint64_t>(b,v.scalar);
        case Kind::UInt16:case Kind::Char16:return put<std::uint16_t,std::uint64_t>(b,v.scalar);
        case Kind::UInt32:return put<std::uint32_t,std::uint64_t>(b,v.scalar);
        case Kind::UInt64:return put<std::uint64_t,std::uint64_t>(b,v.scalar);
        case Kind::Float32:return put<float,float>(b,v.scalar);
        case Kind::Float64:return put<double,double>(b,v.scalar);
        case Kind::Float128:return cdr::ValueCodec::write_float128(b,std::get<Binary128>(v.scalar).bits);
        case Kind::String8:return cdr::ValueCodec::write_string(b,std::get<std::string>(v.scalar),plan.limit());
        case Kind::String16:return cdr::ValueCodec::write_wstring(b,std::get<std::u16string>(v.scalar),plan.limit());
        case Kind::Enum:return cdr::ValueCodec::write_enum(b,static_cast<std::int32_t>(std::get<std::int64_t>(v.scalar)),plan.bit_bound());
        case Kind::Bitmask:return cdr::ValueCodec::write_bitmask(b,std::get<std::uint64_t>(v.scalar),plan.bit_bound());
        default:return false;
        }
    }
    static bool read(cdr::CdrBuffer& b,const PrimitiveWirePlan& plan,ValueInput& v) {
        v.kind=plan.element();
        switch(v.kind) {
        case Kind::Boolean:{bool x=false;if(!cdr::ValueCodec::read_bool(b,x)) return false;v.scalar=x;return true;}
        case Kind::Int8:return get<std::int8_t,std::int64_t>(b,v.scalar);
        case Kind::Int16:return get<std::int16_t,std::int64_t>(b,v.scalar);
        case Kind::Int32:return get<std::int32_t,std::int64_t>(b,v.scalar);
        case Kind::Int64:return get<std::int64_t,std::int64_t>(b,v.scalar);
        case Kind::Byte:case Kind::UInt8:case Kind::Char8:return get<std::uint8_t,std::uint64_t>(b,v.scalar);
        case Kind::UInt16:case Kind::Char16:return get<std::uint16_t,std::uint64_t>(b,v.scalar);
        case Kind::UInt32:return get<std::uint32_t,std::uint64_t>(b,v.scalar);
        case Kind::UInt64:return get<std::uint64_t,std::uint64_t>(b,v.scalar);
        case Kind::Float32:return get<float,float>(b,v.scalar);
        case Kind::Float64:return get<double,double>(b,v.scalar);
        case Kind::Float128:{Binary128 x{};if(!cdr::ValueCodec::read_float128(b,x.bits)) return false;v.scalar=x;return true;}
        case Kind::String8:{auto& x=v.scalar.emplace<std::string>();return cdr::ValueCodec::read_string(b,x,plan.limit());}
        case Kind::String16:{auto& x=v.scalar.emplace<std::u16string>();return cdr::ValueCodec::read_wstring(b,x,plan.limit());}
        case Kind::Enum:{std::int32_t x=0;if(!cdr::ValueCodec::read_enum(b,x,plan.bit_bound())) return false;v.scalar=std::int64_t{x};return true;}
        case Kind::Bitmask:{std::uint64_t x=0;if(!cdr::ValueCodec::read_bitmask(b,x,plan.bit_bound())) return false;v.scalar=x;return true;}
        default:return false;
        }
    }
    // Flat/graph aggregate는 같은 Core prefix probe와 scratch debit을 재사용한다.
    static Status read_budgeted(cdr::CdrBuffer& b,const PrimitiveWirePlan& plan,
                                ValueInput& out,OperationBudget& budget) {
        if(!plan) return Status::Error;
        if(plan.text()) {
            std::uint32_t bytes=0;
            {
                cdr::CdrBuffer::ReadTransaction probe(b);
                if(!b.read_scalar(&bytes,4) || bytes>b.remaining()) return Status::Malformed;
            }
            const auto debit=budget.charge(bytes,bytes,bytes);
            if(debit!=Status::Ok) return debit;
        }
        return read(b,plan,out)?Status::Ok:Status::Malformed;
    }
};

/**
 * @brief FINAL structure의 현재 지원 leaf 실행 계획.
 * @note 별도 TypeArena를 만들지 않는다. 원본 declaration 순서와 layout 주소만
 *       유지하며 compile 시 미지원 shape/flag를 거부한다.
 *       optional/non-serialized/external 및 non-FINAL은 별도 wire 계약이 필요하다.
 *       전체 IR/recursive instruction table 이전의 제한된 내부 계획이다.
 */
class FinalAggregatePlan final {
public:
    struct Leaf {
        std::vector<LayoutAddress> path;
        PrimitiveWirePlan plan;
    };
    static bool is_structure(const ValueLayout& layout) noexcept {
        return layout && layout.state_->nodes[layout.state_->resolved_root].kind==Kind::Structure;
    }
    static Status compile(const ValueLayout& layout,BarePrimitiveProfile profile,
                          OperationBudget& budget,FinalAggregatePlan& out) noexcept {
        if(!is_structure(layout)) return Status::Unsupported;
        try {
            const auto& l=*layout.state_;
            auto status=budget.charge(1,1,sizeof(State));
            if(status!=Status::Ok) return status;
            auto state=std::make_shared<State>();
            state->layout=layout;state->profile=profile;
            struct Frame {std::uint32_t node;std::size_t next;};
            std::vector<Frame> frames;
            std::vector<LayoutAddress> path;
            const auto enter=[&](std::uint32_t node)->Status {
                if(frames.size()>=budget.remaining().depth) return Status::BudgetExceeded;
                const auto& spec=std::get<StructSpec>(l.model.arena()->at(l.model_nodes[node]));
                if(spec.ext!=AggregateExt::Final || l.nodes[node].slots.empty()) return Status::Unsupported;
                const auto debit=budget.charge(1,1,sizeof(Frame));
                if(debit!=Status::Ok) return debit;
                frames.push_back({node,0});return Status::Ok;
            };
            status=enter(l.resolved_root);if(status!=Status::Ok) return status;
            while(!frames.empty()) {
                const auto node=frames.back().node;
                const auto& slots=l.nodes[node].slots;
                if(frames.back().next==slots.size()){
                    frames.pop_back();if(!frames.empty()) path.pop_back();continue;
                }
                const auto slot=frames.back().next++;
                status=budget.charge(1,1,sizeof(LayoutAddress));
                if(status!=Status::Ok) return status;
                const auto& site=l.member_sites[node][slot];
                const auto& owner=std::get<StructSpec>(l.model.arena()->at(site.owner));
                const auto& member=owner.members[site.index];
                // 실제 선언 flag의 안전한 subset만 승인한다.
                if(owner.ext!=AggregateExt::Final || member.optional || member.non_serialized ||
                   member.external || member.try_construct!=TryConstruct::Discard)
                    return Status::Unsupported;
                path.push_back({layout.identity(),node,static_cast<std::uint32_t>(slot)});
                state->depth=(std::max)(state->depth,path.size());
                auto child=slots[slot].child;
                while(l.nodes[child].related) {
                    status=budget.charge(1,0,0);if(status!=Status::Ok) return status;
                    child=*l.nodes[child].related;
                }
                if(l.nodes[child].kind==Kind::Structure){
                    status=enter(child);if(status!=Status::Ok) return status;
                    continue;
                }
                PrimitiveWirePlan leaf;
                status=PrimitiveWirePlan::compile_node(layout,child,profile,budget,leaf);
                if(status!=Status::Ok) return status;
                const auto max=(std::numeric_limits<std::size_t>::max)();
                if(leaf.collection()) {
                    if(path.size()==max) return Status::BudgetExceeded;
                    state->depth=(std::max)(state->depth,path.size()+1);
                }
                if(state->depth>budget.remaining().depth) return Status::BudgetExceeded;
                if(path.size()>(max-sizeof(Leaf))/sizeof(LayoutAddress)) return Status::BudgetExceeded;
                status=budget.charge(path.size(),1,sizeof(Leaf)+path.size()*sizeof(LayoutAddress));
                if(status!=Status::Ok) return status;
                state->leaves.push_back({path,std::move(leaf)});
                path.pop_back();
            }
            if(state->leaves.empty()) return Status::Unsupported;
            cdr::CdrSizeCalculator minimum(profile.version,profile.max_bytes);
            for(const auto& leaf:state->leaves) {
                status=budget.charge(1,1,0);if(status!=Status::Ok) return status;
                const auto& p=leaf.plan;
                status=p.advance_size(minimum,p.sequence()||p.text()?0:p.collection()?p.extent():1);
                if(status!=Status::Ok) return status;
            }
            FinalAggregatePlan next;next.state_=std::move(state);out=std::move(next);
            return Status::Ok;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(...) {return Status::Error;}
    }
    explicit operator bool() const noexcept {return bool(state_);}
    ValueLayout layout() const noexcept {return state_->layout;}
    BarePrimitiveProfile profile() const noexcept {return state_->profile;}
    std::size_t depth() const noexcept {return state_->depth;}
private:
    friend class DynamicEncoder;
    friend class DynamicDecoder;
    const std::vector<Leaf>& leaves() const & noexcept {return state_->leaves;}
    const std::vector<Leaf>& leaves() const &&=delete;

    // 경로가 같은 immutable layout에 속하며 값 인스턴스 ID를 매번 해석한다.
    static Status read_parent(const ConstBoundAccess& access,const Leaf& leaf,
                              std::uint64_t& id,OperationBudget& budget) noexcept {
        id=1;
        for(std::size_t i=0;i+1<leaf.path.size();++i) {
            std::optional<std::uint64_t> child;
            const auto status=access.resolve_child(id,leaf.path[i],child,budget);
            if(status!=Status::Ok) return status;
            if(!child) return Status::Error;
            id=*child;
        }
        return Status::Ok;
    }
    static Status write_parent(StagedWrite& stage,const Leaf& leaf,std::uint64_t& id,
                               OperationBudget& budget) noexcept {
        id=1;
        for(std::size_t i=0;i+1<leaf.path.size();++i) {
            std::uint64_t child=0;
            const auto status=stage.prepare_child(id,leaf.path[i],child,budget);
            if(status!=Status::Ok) return status;
            id=child;
        }
        return Status::Ok;
    }
private:
    struct State {ValueLayout layout;BarePrimitiveProfile profile;std::size_t depth=0;std::vector<Leaf> leaves;};
    std::shared_ptr<const State> state_;
};

/**
 * @brief 불변 ValueLayout에 대한 공유 wire 실행 계획.
 * @note 원본 Arena/선언 순서/slot 주소를 유지한다. 재귀 타입도 노드별로
 *       한 번만 컴파일하며 값의 runtime depth는 별도 검사한다.
 *       이 단계는 명시 graph 실행 경로의 계획이며 기존 primitive fast path를 보존한다.
 */
class WirePlan final {
public:
    struct Member {
        LayoutAddress address{};
        MemberId id=0;
        std::uint32_t child=0;
        bool optional=false,must_understand=false,reachable=true;
    };
    struct Entry {
        Kind kind=Kind::None;
        PrimitiveWirePlan leaf;
        cdr::Extensibility extensibility=cdr::Extensibility::FINAL;
        std::vector<Member> members;
        std::vector<MemberId> required;
        std::optional<std::uint32_t> element,key,discriminator;
        std::size_t extent=0,limit=0;
        bool primitive_collection=false;
        bool mutable_union_zero=false;
    };
    // profile은 명시 입력이며 map compatibility를 바이트로 추측하지 않는다.
    static Status compile(const ValueLayout& layout,BarePrimitiveProfile profile,
                          cdr::Xcdr2MapProfile map_profile,OperationBudget& budget,WirePlan& out) noexcept {
        if(!layout || !valid_profile(profile,map_profile))return Status::InvalidArgument;
        SerializationIR ir;
        const auto status=SerializationIR::lower_native(layout,budget,ir);
        return status==Status::Ok?compile(ir,profile,map_profile,budget,out):status;
    }
    // TX와 RX는 같은 의미 IR을 공유하면서 Core representation/cap은 독립 유지한다.
    static Status compile(const SerializationIR& ir,BarePrimitiveProfile profile,
                          cdr::Xcdr2MapProfile map_profile,OperationBudget& budget,WirePlan& out) noexcept {
        if(!ir || !valid_profile(profile,map_profile))return Status::InvalidArgument;
        try {
            const auto layout=ir.layout();
            // Schema-only plan은 wire trait만 보유하고 native 주소를 만들지 않는다.
            if(!layout)return compile_schema(ir,profile,map_profile,budget,out);
            const auto& l=*layout.state_;
            const auto count=ir.entry_count(),max=(std::numeric_limits<std::size_t>::max)();
            if(count>(max-sizeof(State))/sizeof(Entry)) return Status::BudgetExceeded;
            auto status=budget.charge(count,count,sizeof(State)+count*sizeof(Entry));
            if(status!=Status::Ok) return status;
            auto state=std::make_shared<State>();
            state->ir=ir;state->profile=profile;state->map_profile=map_profile;
            state->entries.resize(count);
            const auto resolve=[&](std::uint32_t id,std::uint32_t& result)->Status {
                const auto edge=ir.entry(id);if(!edge)return Status::Error;
                result=edge->resolved;return Status::Ok;
            };
            const auto ext=[](AggregateExt v) {
                return v==AggregateExt::Final?cdr::Extensibility::FINAL:
                    v==AggregateExt::Appendable?cdr::Extensibility::APPENDABLE:cdr::Extensibility::MUTABLE;
            };
            for(std::size_t i=0;i<count;++i) {
                auto& entry=state->entries[i];const auto& node=l.nodes[i];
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
                    if(node.slots.size()>max/sizeof(Member)) return Status::BudgetExceeded;
                    status=budget.charge(node.slots.size(),node.slots.size(),node.slots.size()*sizeof(Member));
                    if(status!=Status::Ok) return status;
                    entry.members.reserve(node.slots.size());
                    if(st && entry.extensibility==cdr::Extensibility::MUTABLE) {
                        status=budget.charge(node.slots.size(),0,node.slots.size()*sizeof(MemberId));
                        if(status!=Status::Ok) return status;
                        entry.required.reserve(node.slots.size());
                    }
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
                        std::uint32_t child=0;
                        status=resolve(slot.child,child);if(status!=Status::Ok) return status;
                        entry.members.push_back({{layout.identity(),static_cast<std::uint32_t>(i),
                            static_cast<std::uint32_t>(j)},slot.member,child,slot.optional,mu,reachable});
                        if(st && entry.extensibility==cdr::Extensibility::MUTABLE && !slot.optional)
                            entry.required.push_back(slot.member);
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
            WirePlan next;next.state_=std::move(state);out=std::move(next);return Status::Ok;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(...) {return Status::Error;}
    }
    explicit operator bool() const noexcept {return bool(state_);}
    SerializationIR ir() const noexcept {return state_?state_->ir:SerializationIR{};}
    ValueLayout layout() const noexcept {return ir().layout();}
    BarePrimitiveProfile profile() const noexcept {return state_->profile;}
    cdr::Xcdr2MapProfile map_profile() const noexcept {return state_->map_profile;}
    std::uint32_t root() const noexcept {return state_->ir.root();}
    const Entry& entry(std::uint32_t node) const {return state_->entries.at(node);}
    std::size_t entry_count() const noexcept {return state_?state_->entries.size():0;}
    // 선언 bound만 조회한다. 실행 cap 및 unknown을 0으로 바꾸지 않는다.
    std::optional<std::uint64_t> declared_bound(std::uint32_t index) const noexcept {
        if(!state_ || index>=entry_count())return std::nullopt;
        const auto native=layout();
        if(native)return (*native.nodes())[index].bound;
        const auto schema=state_->ir.schema();
        if(!schema)return std::nullopt;
        const auto& node=(*schema.nodes())[index];
        if(node.bound)return *node.bound;
        return std::nullopt;
    }
    // 실행 미지원 shape는 sample 처리 이전 binding에서 거부한다.
    Status admit_execution(OperationBudget& budget) const noexcept {
        if(!state_) return Status::Precondition;
        for(const auto& e:state_->entries) {
            const auto debit=budget.charge(1,1,0);if(debit!=Status::Ok) return debit;
            if(e.kind==Kind::Alias || e.leaf || e.kind==Kind::Array || e.kind==Kind::Sequence) continue;
            if(e.kind==Kind::Map) {
                if(!e.key || !e.element) return Status::Error;
                switch(entry(*e.key).kind) {
                case Kind::Int8:case Kind::UInt8:case Kind::Int16:case Kind::UInt16:
                case Kind::Int32:case Kind::UInt32:case Kind::Int64:case Kind::UInt64:
                case Kind::String8:case Kind::String16:break;
                default:return Status::Unsupported;
                }
                continue;
            }
            if(e.kind!=Kind::Structure && e.kind!=Kind::Union) return Status::Unsupported;
            if(e.kind==Kind::Union && e.extensibility==cdr::Extensibility::MUTABLE && !e.mutable_union_zero)
                return Status::Unsupported;
            for(const auto& m:e.members) {
                const auto work=budget.charge(1,1,0);if(work!=Status::Ok) return work;
                if(e.extensibility==cdr::Extensibility::MUTABLE &&
                   (m.id>=0x0fffffffu || (e.kind==Kind::Union && m.id==0))) return Status::Unsupported;
            }
        }
        return Status::Ok;
    }
private:
    // Native/schema의 collection wire trait 계산은 같은 경로를 사용한다.
    template<class Nodes>
    static Status compile_collection(const SerializationIR& ir,const Nodes& nodes,Kind kind,
                      std::optional<std::uint32_t> element,std::optional<std::uint32_t> key,
                      std::uint64_t bound,BarePrimitiveProfile profile,Entry& entry) noexcept {
        if(!element || bound>(std::numeric_limits<std::size_t>::max)())return Status::LimitExceeded;
        const auto child=ir.entry(*element);if(!child)return Status::Error;
        entry.element=child->resolved;
        entry.primitive_collection=is_primitive(nodes[*entry.element].kind);
        if(kind==Kind::Array){
            entry.extent=static_cast<std::size_t>(bound);entry.limit=entry.extent;
            if(entry.extent>profile.max_elements)return Status::LimitExceeded;
        }else{
            entry.limit=(std::min)(profile.max_elements,static_cast<std::size_t>((std::numeric_limits<std::uint32_t>::max)()));
            entry.limit=static_cast<std::size_t>(bounded_collection_limit(bound,entry.limit));
        }
        if(kind==Kind::Map){
            if(!key)return Status::Error;
            const auto k=ir.entry(*key);if(!k)return Status::Error;
            entry.key=k->resolved;entry.primitive_collection=entry.primitive_collection && is_primitive(nodes[*entry.key].kind);
        }
        return Status::Ok;
    }
    // Schema-only alias/leaf/collection compile. Aggregate는 선언 의미와
    // native binding 분리 이행 전까지 미지원으로 유지한다.
    static Status compile_schema(const SerializationIR& ir,BarePrimitiveProfile profile,
                                 cdr::Xcdr2MapProfile map_profile,OperationBudget& budget,WirePlan& out) {
        const auto schema=ir.schema();
        const auto* nodes=schema.nodes();
        if(!nodes || nodes->size()!=ir.entry_count())return Status::InvalidArgument;
        const auto count=nodes->size(),max=(std::numeric_limits<std::size_t>::max)();
        if(count>(max-sizeof(State))/sizeof(Entry))return Status::BudgetExceeded;
        auto st=budget.charge(count,count,sizeof(State)+count*sizeof(Entry));if(st!=Status::Ok)return st;
        auto state=std::make_shared<State>();
        state->ir=ir;state->profile=profile;state->map_profile=map_profile;state->entries.resize(count);
        for(std::size_t i=0;i<count;++i){
            auto& entry=state->entries[i];const auto& node=(*nodes)[i];entry.kind=node.kind;
            const auto op=ir.entry(static_cast<std::uint32_t>(i));if(!op)return Status::Error;
            if(op->op==SerializationIR::Op::Alias)continue;
            st=budget.charge(1,1,0);if(st!=Status::Ok)return st;
            if(node.kind==Kind::Array || node.kind==Kind::Sequence || node.kind==Kind::Map){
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
        WirePlan next;next.state_=std::move(state);out=std::move(next);return Status::Ok;
    }
    static bool valid_profile(BarePrimitiveProfile profile,cdr::Xcdr2MapProfile map_profile) noexcept {
        return profile.max_bytes &&
            (profile.version==cdr::CdrVersion::XCDR1 || profile.version==cdr::CdrVersion::XCDR2) &&
            (profile.endian==cdr::Endianness::BIG || profile.endian==cdr::Endianness::LITTLE) &&
            (map_profile==cdr::Xcdr2MapProfile::XTYPES_1_3_PRINTED || map_profile==cdr::Xcdr2MapProfile::COUNTED);
    }
    struct State {
        SerializationIR ir;
        BarePrimitiveProfile profile{};
        cdr::Xcdr2MapProfile map_profile=cdr::Xcdr2MapProfile::XTYPES_1_3_PRINTED;
        std::vector<Entry> entries;
    };
    std::shared_ptr<const State> state_;
};

/**
 * @brief graph 계획의 실제 값 쓰기. 모든 alignment/framing은 Core API로 수행.
 * @note Core의 동기 callback에서만 호출되고 NativeData는 동일 revision read binding을 유지한다.
 *       C++ stack 안전 상한과 operation depth를 동시에 검사한다.
 */
// primitive contiguous block의 공통 Core 연결. graph와 기존 narrow 경로가
// 같은 callback을 사용하며 enum/bitmask의 의미 검사를 raw array로 우회하지 않는다.
struct PrimitiveBlockCodec final {
    struct WriteContext {cdr::CdrBuffer* buffer;Kind kind;std::size_t width,limit;bool sequence;};
    struct ReadContext {cdr::CdrBuffer* buffer;Kind kind;std::size_t width;};
    static Status write(void* opaque,const void* data,std::size_t count,OperationBudget& budget) noexcept {
        auto& c=*static_cast<WriteContext*>(opaque);
        try {
            if(c.kind==Kind::Float128) {
                const auto debit=budget.charge(count,count,0);if(debit!=Status::Ok) return debit;
                if(c.sequence) {
                    if(count>c.limit || count>(std::numeric_limits<std::uint32_t>::max)()) return Status::LimitExceeded;
                    const auto n=static_cast<std::uint32_t>(count);
                    if(!c.buffer->write_scalar(&n,4)) return Status::Error;
                }
                const auto* values=static_cast<const Binary128*>(data);
                for(std::size_t i=0;i<count;++i)
                    if(!cdr::ValueCodec::write_float128(*c.buffer,values[i].bits)) return Status::Error;
                return Status::Ok;
            }
            return (c.sequence?cdr::ValueCodec::write_primitive_sequence(*c.buffer,data,count,c.width,c.limit):
                cdr::ValueCodec::write_primitive_array(*c.buffer,data,count,c.width))?Status::Ok:Status::Error;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(...) {return Status::Error;}
    }
    static Status read(void* opaque,void* target,std::size_t count,OperationBudget& budget) noexcept {
        auto& c=*static_cast<ReadContext*>(opaque);
        try {
            if(c.kind==Kind::Float128) {
                const auto debit=budget.charge(count,count,0);if(debit!=Status::Ok) return debit;
                auto* values=static_cast<Binary128*>(target);
                for(std::size_t i=0;i<count;++i)
                    if(!cdr::ValueCodec::read_float128(*c.buffer,values[i].bits)) return Status::Malformed;
                return Status::Ok;
            }
            return cdr::ValueCodec::read_primitive_array(*c.buffer,target,count,c.width)?Status::Ok:Status::Malformed;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(...) {return Status::Error;}
    }
};

// 동일 WirePlan의 실제 값 크기 계산. 바이트 버퍼 생성 없이 Core size 규칙을
// 사용한다. XCDR1 member-local origin과 XCDR2 framing을 독립적으로 유지한다.
// 유한 최대와 구조적 비유한성을 각각 증명한다. 실행 cap, wire 필드의 표현
// 한계, proof budget은 선언 bound와 구분하며 불충분한 경우 Unknown을 유지한다.
struct GraphSizeBound {
    enum class Knowledge {Unknown,Exact,Unbounded};
    Knowledge knowledge=Knowledge::Unknown;
    std::size_t bytes=0;
};
class GraphMaximum final {
public:
    static Status prove(const WirePlan& plan,OperationBudget& budget,GraphSizeBound& out) noexcept {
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
private:
    GraphMaximum(const WirePlan& p,OperationBudget& b):plan_(p),budget_(b){}
    bool v1()const noexcept{return plan_.profile().version==cdr::CdrVersion::XCDR1;}
    Status recursive_growth(bool& result) {
        // XCDR1 PLAIN의 1개 필수 필드 구조체와 nonprimitive sequence로
        // 구성된 루트 순환만 인정한다. count=0으로 유한하게 끝낼 수 있고,
        // count=1인 반복마다 양의 바이트가 증가한다. 누적 길이 필드가 없다.
        if(!v1())return Status::Ok;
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
    Status union_members(cdr::CdrSizeCalculator& size,const WirePlan::Entry& e,std::size_t depth) {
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
    Status map(cdr::CdrSizeCalculator& size,std::uint32_t index,const WirePlan::Entry& e,std::size_t depth) {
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
    Status node(cdr::CdrSizeCalculator& size,std::uint32_t index,std::size_t depth) {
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
    const WirePlan& plan_;OperationBudget& budget_;
    std::array<std::uint32_t,32> path_{};
};

class GraphSizer final {
public:
    GraphSizer(const WirePlan& plan,const ConstBoundAccess& access,OperationBudget& budget) noexcept
        :plan_(plan),access_(access),budget_(budget){}
    Status measure(std::size_t& out) {cdr::CdrSizeCalculator size(plan_.profile().version,plan_.profile().max_bytes);
        auto st=node(size,plan_.root(),1,1);if(st==Status::Ok)out=size.size();return st;}
    Status member(cdr::CdrSizeCalculator& size,const WirePlan::Member& m,std::uint64_t parent,std::size_t depth) {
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
private:
    bool v1() const noexcept{return plan_.profile().version==cdr::CdrVersion::XCDR1;}
    static Status result(bool ok) noexcept{return ok?Status::Ok:Status::LimitExceeded;}
    static bool length_ok(std::size_t n) noexcept{return n<=(std::numeric_limits<std::uint32_t>::max)();}
    Status scalar(cdr::CdrSizeCalculator& size,const WirePlan::Entry& e,const ValueInput& v) {
        if(v.kind!=e.leaf.element())return Status::Error;
        std::size_t n=1;
        if(e.leaf.text())n=v.kind==Kind::String8?std::get<std::string>(v.scalar).size():std::get<std::u16string>(v.scalar).size();
        return e.leaf.advance_size(size,n);
    }
    Status parameter(cdr::CdrSizeCalculator& size,const WirePlan::Member& m,std::uint64_t id,std::size_t depth,bool force_sized) {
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
    Status optional(cdr::CdrSizeCalculator& size,const WirePlan::Member& m,std::uint64_t id,std::size_t depth,bool present) {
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
    Status aggregate(cdr::CdrSizeCalculator& size,const WirePlan::Entry& e,std::uint64_t id,std::size_t depth) {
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
    Status node(cdr::CdrSizeCalculator& size,std::uint32_t index,std::uint64_t id,std::size_t depth) {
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
    const WirePlan& plan_;const ConstBoundAccess& access_;OperationBudget& budget_;
};

class GraphWriter final {
public:
    GraphWriter(const WirePlan& plan,const ConstBoundAccess& access,OperationBudget& budget) noexcept
        : plan_(plan),access_(access),budget_(budget) {}
    Status write(cdr::CdrBuffer& b) {return node(b,plan_.root(),1,1);}
private:
    struct Context {
        GraphWriter& self;std::uint32_t node;std::uint64_t instance;std::size_t depth;
        Status status=Status::Ok;
    };
    static constexpr std::size_t stack_limit=32;
    static cdr::CollectionKind collection_kind(Kind k) noexcept {
        return k==Kind::Array?cdr::CollectionKind::ARRAY:k==Kind::Sequence?cdr::CollectionKind::SEQUENCE:cdr::CollectionKind::MAP;
    }
    // scalar는 existing leaf codec의 값 도메인/endianness를 공유한다.
    Status scalar(cdr::CdrBuffer& b,const WirePlan::Entry& entry,const ValueInput& value) {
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
    Status member(cdr::CdrBuffer& b,const WirePlan::Member& m,std::uint64_t parent,std::size_t depth) {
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
    struct MemberContext {Context& aggregate;const WirePlan::Member& member;};
    static bool member_body(cdr::CdrBuffer& b,void* opaque) {
        auto& m=*static_cast<MemberContext*>(opaque);auto& c=m.aggregate;
        c.status=c.self.member(b,m.member,c.instance,c.depth+1);
        return c.status==Status::Ok;
    }
    // XCDR1 optional header는 member-local size를 먼저 구하고 Core가 직접 쓴다.
    bool optional(cdr::CdrBuffer& b,Context& c,const WirePlan::Member& m) {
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
    // MUTABLE optional 부재는 member 자체를 생략한다. fixed scalar는 compact
    // Core 경로, variable/compound는 sized header를 사용한다.
    static bool mutable_body(cdr::CdrBuffer& b,void* opaque) {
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
    static bool structure_body(cdr::CdrBuffer& b,void* opaque) {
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
    // Map의 실제 삽입 순서에서 key/value 쌍을 얻는다. 정렬 인덱스는
    // 검색/equality 전용이며 일반 sample wire 순서를 변경하지 않는다.
    static bool map_body(cdr::CdrBuffer& b,std::size_t index,void* opaque) {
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
    static bool element_body(cdr::CdrBuffer& b,std::size_t index,void* opaque) {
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
    // discriminator와 선택 branch는 동일 bound revision에서 읽는다.
    struct UnionContext {Context& aggregate;const WirePlan::Member* branch=nullptr;ValueInput discriminator{};};
    static bool discriminator_body(cdr::CdrBuffer& b,void* opaque) {
        auto& u=*static_cast<UnionContext*>(opaque);auto& c=u.aggregate;
        c.status=c.self.scalar(b,c.self.plan_.entry(*c.self.plan_.entry(c.node).discriminator),u.discriminator);
        return c.status==Status::Ok;
    }
    static bool union_branch_body(cdr::CdrBuffer& b,void* opaque) {
        auto& u=*static_cast<UnionContext*>(opaque);auto& c=u.aggregate;
        if(!u.branch) return true;
        c.status=c.self.member(b,*u.branch,c.instance,c.depth+1);return c.status==Status::Ok;
    }
    static bool union_body(cdr::CdrBuffer& b,void* opaque) {
        return discriminator_body(b,opaque) && union_branch_body(b,opaque);
    }
    static bool union_selector(void* opaque,std::uint32_t& id,cdr::BodyCodec& branch) {
        auto& u=*static_cast<UnionContext*>(opaque);
        id=u.branch?u.branch->id:0;branch=u.branch?union_branch_body:nullptr;return true;
    }
    bool write_union(cdr::CdrBuffer& b,Context& c) {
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
    // record ID는 실제 compound에서만 전달한다. scalar member/element는 위 access 사용.
    Status node(cdr::CdrBuffer& b,std::uint32_t index,std::uint64_t instance,std::size_t depth) {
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
    const WirePlan& plan_;const ConstBoundAccess& access_;OperationBudget& budget_;
};

class DynamicEncoder final {
public:
    /** @brief 동일 layout의 제한된 TX plan을 연결한다. */
    static Status bind(const PrimitiveWirePlan& plan,const ValueLayout& layout,
                       OperationBudget& budget,DynamicEncoder& out) noexcept {
        if(!plan || !layout || plan.layout().identity()!=layout.identity()) return Status::InvalidArgument;
        const auto debit=budget.charge(1,1,0);
        if(debit!=Status::Ok) return debit;
        out.graph_={};out.aggregate_={};out.plan_=plan;return Status::Ok;
    }
    static Status bind(const FinalAggregatePlan& plan,const ValueLayout& layout,
                       OperationBudget& budget,DynamicEncoder& out) noexcept {
        if(!plan || !layout || plan.layout().identity()!=layout.identity()) return Status::InvalidArgument;
        const auto status=budget.charge(1,1,0);if(status!=Status::Ok) return status;
        out.graph_={};out.plan_={};out.aggregate_=plan;return Status::Ok;
    }
    // 명시 graph 경로만 선택. 기존 primitive/flat FINAL overload의 의미는 유지.
    static Status bind(const WirePlan& plan,const ValueLayout& layout,
                       OperationBudget& budget,DynamicEncoder& out) noexcept {
        if(!plan || !layout || plan.layout().identity()!=layout.identity()) return Status::InvalidArgument;
        const auto status=budget.charge(1,1,0);if(status!=Status::Ok) return status;
        const auto admitted=plan.admit_execution(budget);if(admitted!=Status::Ok) return admitted;
        out.plan_={};out.aggregate_={};out.graph_=plan;return Status::Ok;
    }
    // 이미 발행된 graph IR을 다른 semantic projection이 재사용할 수 있다.
    SerializationIR semantic_ir() const noexcept {return graph_.ir();}
    Status maximum_size(OperationBudget& budget,GraphSizeBound& out) const noexcept {
        if(!graph_)return Status::Unsupported;
        return GraphMaximum::prove(graph_,budget,out);
    }
    Status size(const NativeData& data,OperationBudget& budget,std::size_t& out) const noexcept {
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
    /**
     * @brief native block에서 Core로 직접 인코딩 후 owning output에 발행.
     * @note 실패 시 기존 output 유지. Core/output 메모리는 owner cap 외부이며
     *       logical work budget과 max_bytes로 제한한다.
     */
    Status encode_atomic(const NativeData& data,OperationBudget& budget,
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
private:
    // Core output은 owner quota 외부. max_bytes와 사전 잔여 budget에서
    // 제한한 buffer cap 내에서만 작성하고 실제 출력 비용을 발행 전에 차감한다.
    Status encode_graph(const NativeData& data,OperationBudget& budget,std::vector<std::uint8_t>& out) const noexcept {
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
    using EncodeContext=PrimitiveBlockCodec::WriteContext;
    static Status encode_block(void* opaque,const void* data,std::size_t count,OperationBudget& budget) noexcept {
        return PrimitiveBlockCodec::write(opaque,data,count,budget);
    }
    Status bind_sample(const NativeData& data,ConstBoundAccess& access,std::size_t& count,
                       OperationBudget& budget,ValueInput* captured_text=nullptr) const noexcept {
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
    // 동일 leaf 순서로 크기와 실제 쓰기를 수행한다. nested aggregate에는
    // 새로운 alignment origin을 설정하지 않는다 (FINAL PLAIN).
    Status aggregate_size(const NativeData& data,OperationBudget& budget,std::size_t& out) const noexcept {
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
    Status encode_aggregate(const NativeData& data,OperationBudget& budget,std::vector<std::uint8_t>& out) const noexcept {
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
    PrimitiveWirePlan plan_;
    FinalAggregatePlan aggregate_;
    WirePlan graph_;
};

/**
 * @brief graph exact RX 본문 실행. Core가 모든 framing/byte 처리를 담당한다.
 * @note count probe는 Core read transaction으로 복원한다. 실제 collection read가
 *       다시 검증하며, NativeData는 미발행 stage에만 변경한다.
 */
class GraphReader final {
public:
    GraphReader(const WirePlan& plan,StagedWrite& stage,OperationBudget& budget) noexcept
        :plan_(plan),stage_(stage),budget_(budget) {}
    Status read(cdr::CdrBuffer& b) {return node(b,plan_.root(),1,1);}
private:
    struct Context {GraphReader& self;std::uint32_t node;std::uint64_t instance;std::size_t depth;Status status=Status::Ok;};
    static constexpr std::size_t stack_limit=32;
    // Unicode 입력은 Core가 검사하되 길이에 대한 scratch 작업량을 먼저 제한한다.
    Status scalar(cdr::CdrBuffer& b,const WirePlan::Entry& e,ValueInput& out) {
        return PrimitiveScalarCodec::read_budgeted(b,e.leaf,out,budget_);
    }
    static Status rx_status(Status s) noexcept {return s==Status::InvalidArgument?Status::Malformed:s;}
    Status member(cdr::CdrBuffer& b,const WirePlan::Member& m,std::uint64_t parent,std::size_t depth) {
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
    struct MemberContext {Context& aggregate;const WirePlan::Member& member;};
    static bool member_body(cdr::CdrBuffer& b,void* opaque) {
        auto& m=*static_cast<MemberContext*>(opaque);auto& c=m.aggregate;
        c.status=c.self.member(b,m.member,c.instance,c.depth+1);
        return c.status==Status::Ok;
    }
    bool optional(cdr::CdrBuffer& b,Context& c,const WirePlan::Member& m) {
        bool present=false;MemberContext context{c,m};
        const bool ok=b.version()==cdr::CdrVersion::XCDR2?
            cdr::AggregateCodec::read_optional(b,present,member_body,&context):
            cdr::AggregateCodec::read_optional_xcdr1(b,m.id,present,member_body,&context);
        if(!ok) return false;
        // absent는 이전 target 값이나 default로 대체하지 않는다.
        if(!present) c.status=stage_.clear_optional(c.instance,m.address,budget_);
        return c.status==Status::Ok;
    }
    // Core가 duplicate ID, unknown MU, 정확한 member extent 및 sentinel을 검사한다.
    // known required ID 목록은 불변 plan에 저장된다.
    static cdr::MemberResult mutable_member(cdr::CdrBuffer& b,std::uint32_t id,void* opaque) {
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
    bool mutable_structure(cdr::CdrBuffer& b,Context& c) {
        const auto& e=plan_.entry(c.node);
        // 이전 sample의 optional이 새 parameter list의 누락 멤버로 남지 않게 한다.
        for(const auto& m:e.members) if(m.optional) {
            c.status=stage_.clear_optional(c.instance,m.address,budget_);
            if(c.status!=Status::Ok) return false;
        }
        return cdr::AggregateCodec::read_mutable(b,mutable_member,&c,e.required.data(),e.required.size());
    }
    static bool structure_body(cdr::CdrBuffer& b,void* opaque) {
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
    // Core는 printed/count framing을 이미 선택했다. 각 key는 stage에서
    // 유일성을 검증하며 중복 입력으로 이전 값을 덮어쓰지 않는다.
    static bool map_body(cdr::CdrBuffer& b,std::size_t,void* opaque) {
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
    static bool element_body(cdr::CdrBuffer& b,std::size_t index,void* opaque) {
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
    // 실제 discriminator 도메인 검증 및 branch 선택은 NativeData의
    // immutable UnionCases를 재사용한다. WirePlan에 별도 case 모델을 만들지 않는다.
    struct UnionContext {Context& aggregate;const WirePlan::Member* branch=nullptr;};
    static bool discriminator_body(cdr::CdrBuffer& b,void* opaque) {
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
    static bool union_branch_body(cdr::CdrBuffer& b,void* opaque) {
        auto& u=*static_cast<UnionContext*>(opaque);auto& c=u.aggregate;
        if(!u.branch) return true;
        c.status=c.self.member(b,*u.branch,c.instance,c.depth+1);return c.status==Status::Ok;
    }
    static bool union_body(cdr::CdrBuffer& b,void* opaque) {
        auto& u=*static_cast<UnionContext*>(opaque);auto& c=u.aggregate;
        if(!discriminator_body(b,opaque) || !union_branch_body(b,opaque)) return false;
        if(b.version()==cdr::CdrVersion::XCDR2 &&
           c.self.plan_.entry(c.node).extensibility==cdr::Extensibility::APPENDABLE && b.remaining()) {
            c.status=Status::Malformed;return false;
        }
        return true;
    }
    static bool union_selector(void* opaque,std::uint32_t& id,cdr::BodyCodec& branch) {
        auto& u=*static_cast<UnionContext*>(opaque);
        id=u.branch?u.branch->id:0;branch=u.branch?union_branch_body:nullptr;return true;
    }
    bool read_union(cdr::CdrBuffer& b,Context& c) {
        const auto& e=plan_.entry(c.node);UnionContext u{c};
        if(e.extensibility==cdr::Extensibility::MUTABLE)
            return cdr::AggregateCodec::read_mutable_union(b,discriminator_body,union_selector,&u);
        return cdr::AggregateCodec::read(b,e.extensibility,union_body,&u);
    }
    // 최소 원소 바이트는 inter-element padding을 제외한 보수적 하한.
    static std::size_t minimum_leaf(const WirePlan::Entry& e) noexcept {
        return !e.leaf?0:e.leaf.text()?4:e.leaf.width();
    }
    // primitive block은 count를 여기서 소비하고 Core raw array로 이어진다.
    // nonprimitive은 CollectionCodec이 framing/count를 소유하므로 probe rollback 유지.
    Status collection_extent(cdr::CdrBuffer& b,const WirePlan::Entry& e,std::size_t min,std::size_t& out) {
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
    Status node(cdr::CdrBuffer& b,std::uint32_t index,std::uint64_t instance,std::size_t depth) {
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
    const WirePlan& plan_;StagedWrite& stage_;OperationBudget& budget_;
};

class PrimitiveDynamicSupport;
/**
 * @brief 내부 전용 exact bare XCDR1/XCDR2 decoder.
 * @note 독립 RX 명시 승인으로만 연결. 모든 extent/domain 검증 후에만 private seal/commit.
 */
class DynamicDecoder final {
public:
    Status decode_exact(ByteView input,NativeData& target,OperationBudget& budget) const noexcept {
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
    // Prefix는 명시된 exact writer schema를 사용한다. 전체 concatenated
    // input에 cap을 적용하므로 caller는 유효한 읽기 범위를 제공해야 한다.
    // zero-byte sample은 progress를 보장하지 못해 prefix에서 거부한다.
    Status decode_bare_prefix(ByteView input,NativeData& target,OperationBudget& budget,std::size_t& consumed) const noexcept {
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
private:
    friend class PrimitiveDynamicSupport;
    // RX admission은 별도 support에서만 가능. 입력의 전체 extent 검증 후 seal/commit.
    Status decode_graph(ByteView input,NativeData& target,OperationBudget& budget,std::size_t* consumed) const noexcept {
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
    using DecodeContext=PrimitiveBlockCodec::ReadContext;
    static Status decode_block(void* opaque,void* target,std::size_t count,OperationBudget& budget) noexcept {
        return PrimitiveBlockCodec::read(opaque,target,count,budget);
    }
    // Core가 모든 wire read를 담당한다. 길이 preflight 후에만 collection
    // candidate를 확장하고, 전체 aggregate의 마지막 byte까지 검사한 후 발행.
    Status decode_aggregate(ByteView input,NativeData& target,OperationBudget& budget) const noexcept {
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
    PrimitiveWirePlan plan_;
    FinalAggregatePlan aggregate_;
    WirePlan graph_;
};

// 내부 fixture와 후속 facade의 연결 경계. TX profile만으로 RX를 자동 활성화하지 않는다.
class PrimitiveDynamicSupport final {
public:
    static Status bind_decoder(const WirePlan& writer,const ValueLayout& reader,
                               const std::optional<BarePrimitiveProfile>& allowed_rx,
                               cdr::Xcdr2MapProfile allowed_map,OperationBudget& budget,DynamicDecoder& out) noexcept {
        if(!writer || !reader || writer.layout().identity()!=reader.identity()) return Status::InvalidArgument;
        if(!allowed_rx) return Status::Unsupported;
        const auto p=writer.profile();
        if(p.endian!=allowed_rx->endian || p.version!=allowed_rx->version ||
           p.max_bytes>allowed_rx->max_bytes || p.max_elements>allowed_rx->max_elements ||
           writer.map_profile()!=allowed_map) return Status::Unsupported;
        const auto status=writer.admit_execution(budget);if(status!=Status::Ok) return status;
        out.plan_={};out.aggregate_={};out.graph_=writer;return Status::Ok;
    }
    static Status bind_decoder(const PrimitiveWirePlan& writer,const ValueLayout& reader,
                               const std::optional<BarePrimitiveProfile>& allowed_rx,
                               OperationBudget& budget,DynamicDecoder& out) noexcept {
        if(!writer || !reader || writer.layout().identity()!=reader.identity())
            return Status::InvalidArgument;
        if(!allowed_rx) return Status::Unsupported;
        const auto p=writer.profile();
        if(p.endian!=allowed_rx->endian || p.version!=allowed_rx->version || p.max_bytes>allowed_rx->max_bytes ||
           p.max_elements>allowed_rx->max_elements) return Status::Unsupported;
        const auto debit=budget.charge(1,1,0);
        if(debit!=Status::Ok) return debit;
        out.graph_={};out.aggregate_={};out.plan_=writer;return Status::Ok;
    }
    static Status bind_decoder(const FinalAggregatePlan& writer,const ValueLayout& reader,
                               const std::optional<BarePrimitiveProfile>& allowed_rx,
                               OperationBudget& budget,DynamicDecoder& out) noexcept {
        if(!writer || !reader || writer.layout().identity()!=reader.identity()) return Status::InvalidArgument;
        if(!allowed_rx) return Status::Unsupported;
        const auto p=writer.profile();
        if(p.endian!=allowed_rx->endian || p.version!=allowed_rx->version || p.max_bytes>allowed_rx->max_bytes ||
           p.max_elements>allowed_rx->max_elements) return Status::Unsupported;
        const auto debit=budget.charge(1,1,0);if(debit!=Status::Ok) return debit;
        out.graph_={};out.plan_={};out.aggregate_=writer;return Status::Ok;
    }
};
} // namespace dds::xtypes::detail
