// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "StaticScalarCodec.hpp"
#include "SampleProfile.hpp"
#include <dds/xtypes/detail/NativeData.hpp>
#include <dds/xtypes/detail/SerializationIR.hpp>
#include <dds/xtypes/detail/TypeSupport.hpp>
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
#include <variant>
#include <type_traits>

namespace dds::xtypes::detail {

// Enforce declaration and module restrictions on the sample root only.
// Member codecs and canonical KeyHash are not independent sample roots.
inline Status admit_sample_profile(const ValueLayout& layout,const BarePrimitiveProfile& profile,
                                   OperationBudget& budget) noexcept {
    if(!layout || !profile.valid())
        return Status::InvalidArgument;
    const auto type=layout.model_type();
    const auto metadata=type.metadata();
    if(!metadata || !metadata->parts().usage)return Status::Ok;
    const auto required=profile.version==cdr::CdrVersion::XCDR1?RepresentationId::Xcdr1:RepresentationId::Xcdr2;
    auto id=type.node();
    const auto& usage=*metadata->parts().usage;
    for(;;){
        const auto debit=budget.charge(1,0,0);
        if(debit!=Status::Ok)return debit;
        if(!(usage.at(id).representations.effective() & representation_bit(required)))return Status::Unsupported;
        const auto* alias=std::get_if<AliasSpec>(&type.arena()->at(id));
        if(!alias)return Status::Ok;
        id=alias->base;
    }
}

class PrimitiveWirePlan final {
public:
    // 기존 layout의 root/element alias를 해소하고 지원되는 정확한 형식만 허용한다.
    static Status compile(const ValueLayout& layout,BarePrimitiveProfile profile,
                          OperationBudget& budget,PrimitiveWirePlan& out) noexcept {
        const auto admission=admit_sample_profile(layout,profile,budget);
        if(admission!=Status::Ok)return admission;
        return compile_node(layout,layout.root(),profile,budget,out);
    }
private:
    friend class FinalAggregatePlan;
    friend class WirePlan;
    friend class CanonicalKeyProjection;
    // 같은 immutable layout 내 leaf에 대한 실행 trait. aggregate 경로에서도 재사용한다.
    static Status compile_node(const ValueLayout& layout,std::uint32_t node,BarePrimitiveProfile profile,
                               OperationBudget& budget,PrimitiveWirePlan& out) noexcept {
        if(!layout || !profile.valid())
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
        next.profile_=profile;next.root_=node.kind;next.element_=node.kind;next.schema_leaf_=true;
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
    // Native plan의 moved-from handle은 기존과 같이 비어 있다. Schema leaf만
    // layout 없이 유효한 값 타입의 wire trait을 보유한다.
    explicit operator bool() const noexcept {return bool(layout_) || schema_leaf_;}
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
    bool schema_leaf_=false;
};

// 동일 Core scalar API에 전달하는 exact-width 변환. NativeData는 이미 값 범위를
// 검증했다. RX는 지역 값에 읽고 StagedWrite의 선언 도메인 검증을 다시 거친다.
struct PrimitiveScalarCodec final {
    template<class T,class V,class Variant>
    static bool put(cdr::CdrBuffer& buffer,const Variant& value) {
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
        if(v.kind==Kind::String8)
            return cdr::ValueCodec::write_string(b,std::get<std::string>(v.scalar),plan.limit());
        if(v.kind==Kind::String16)
            return cdr::ValueCodec::write_wstring(b,std::get<std::u16string>(v.scalar),plan.limit());
        return write_fixed(b,plan,v.scalar);
    }
    // The fixed root already owns a validated scalar. Use the same wire
    // dispatch for both variants without widening it into a ValueInput.
    template<class Variant>
    static bool write_fixed(cdr::CdrBuffer& b,const PrimitiveWirePlan& plan,const Variant& scalar) {
        switch(plan.element()) {
        case Kind::Boolean:return cdr::ValueCodec::write_bool(b,std::get<bool>(scalar));
        case Kind::Int8:return put<std::int8_t,std::int64_t>(b,scalar);
        case Kind::Int16:return put<std::int16_t,std::int64_t>(b,scalar);
        case Kind::Int32:return put<std::int32_t,std::int64_t>(b,scalar);
        case Kind::Int64:return put<std::int64_t,std::int64_t>(b,scalar);
        case Kind::Byte:case Kind::UInt8:case Kind::Char8:return put<std::uint8_t,std::uint64_t>(b,scalar);
        case Kind::UInt16:case Kind::Char16:return put<std::uint16_t,std::uint64_t>(b,scalar);
        case Kind::UInt32:return put<std::uint32_t,std::uint64_t>(b,scalar);
        case Kind::UInt64:return put<std::uint64_t,std::uint64_t>(b,scalar);
        case Kind::Float32:return put<float,float>(b,scalar);
        case Kind::Float64:return put<double,double>(b,scalar);
        case Kind::Float128:return cdr::ValueCodec::write_float128(b,std::get<Binary128>(scalar).bits);
        case Kind::Enum:return cdr::ValueCodec::write_enum(b,static_cast<std::int32_t>(std::get<std::int64_t>(scalar)),plan.bit_bound());
        case Kind::Bitmask:return cdr::ValueCodec::write_bitmask(b,std::get<std::uint64_t>(scalar),plan.bit_bound());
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
        const auto admission=admit_sample_profile(layout,profile,budget);
        if(admission!=Status::Ok)return admission;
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
    friend class SampleExecutionPlan;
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
    // At most 32 fields of at most eight bytes. The last offset fits in
    // one byte even with XCDR1 padding. Core computes all positions.
    static constexpr std::size_t native_limit=32;
    struct NativeSlot {
        Kind kind=Kind::None;
        std::uint8_t offset=0;

        // The same wire and storage types drive admission, reads and writes.
        template<class F>
        bool apply(F action) const {
            switch(kind){
            case Kind::Boolean:return action(bool{},bool{});
            case Kind::Int8:return action(std::int8_t{},std::int64_t{});
            case Kind::Byte:case Kind::Char8:case Kind::UInt8:return action(std::uint8_t{},std::uint64_t{});
            case Kind::Int16:return action(std::int16_t{},std::int64_t{});
            case Kind::UInt16:return action(std::uint16_t{},std::uint64_t{});
            case Kind::Int32:return action(std::int32_t{},std::int64_t{});
            case Kind::UInt32:return action(std::uint32_t{},std::uint64_t{});
            case Kind::Int64:return action(std::int64_t{},std::int64_t{});
            case Kind::UInt64:return action(std::uint64_t{},std::uint64_t{});
            case Kind::Float32:return action(float{},float{});
            case Kind::Float64:return action(double{},double{});
            default:return false; // Unicode, binary128 and constrained domains use the checked path.
            }
        }
    };
    struct Member {
        LayoutAddress address{};
        MemberId id=0;
        std::uint32_t child=0;
        bool optional=false,must_understand=false,reachable=true;
        NativeSlot native{};
    };
    struct Entry {
        Kind kind=Kind::None;
        PrimitiveWirePlan leaf;
        cdr::Extensibility extensibility=cdr::Extensibility::FINAL;
        std::vector<Member> members;
        std::vector<MemberId> required;
        std::optional<std::uint32_t> element,key,discriminator;
        std::size_t extent=0,limit=0;
        // Nonzero only for a dense, required FINAL element with no internal gaps.
        std::uint16_t packed_width=0;
        // TX only. APPENDABLE delimiters remain part of aggregate framing.
        std::uint16_t body_width=0;
        std::uint8_t first_width=0;
        bool primitive_collection=false;
        bool mutable_union_zero=false;
        bool discriminator_only=false;
        struct CollectionForm {bool delimited,counted;};
        CollectionForm collection_form(cdr::CdrVersion version,cdr::Xcdr2MapProfile profile) const noexcept {
            const bool delimited=version==cdr::CdrVersion::XCDR2 && !primitive_collection;
            const bool printed=delimited && kind==Kind::Map && profile==cdr::Xcdr2MapProfile::XTYPES_1_3_PRINTED;
            return {delimited,kind!=Kind::Array && !printed};
        }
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
                          cdr::Xcdr2MapProfile map_profile,OperationBudget& budget,WirePlan& out) noexcept;
    explicit operator bool() const noexcept {return bool(state_);}
    SerializationIR ir() const noexcept {return state_?state_->ir:SerializationIR{};}
    ValueLayout layout() const noexcept {return state_?state_->ir.layout():ValueLayout{};}
    // Bounded stack scratch. Consecutive Int32 members have no inter-field padding.
    static constexpr std::size_t bulk_int32_limit=128;
    bool bulk_int32() const noexcept {return state_->bulk_int32;}
    BarePrimitiveProfile profile() const noexcept {return state_->profile;}
    cdr::Xcdr2MapProfile map_profile() const noexcept {return state_->map_profile;}
    std::uint32_t root() const noexcept {return state_->ir.root();}
    // Nonzero only for a complete native FINAL root of required primitives.
    std::size_t fixed_root_bytes() const noexcept {return state_->fixed_bytes;}
    const Entry& entry(std::uint32_t node) const {return state_->entries.at(node);}
    std::size_t entry_count() const noexcept {return state_?state_->entries.size():0;}
    // 선언 bound만 조회한다. 실행 cap 및 unknown을 0으로 바꾸지 않는다.
    std::optional<std::uint64_t> declared_bound(std::uint32_t index) const noexcept {
        if(!state_ || index>=entry_count())return std::nullopt;
        const auto native=layout();
        const auto kind=entry(index).kind;
        if(kind==Kind::Array)return entry(index).extent;
        if(kind!=Kind::Sequence && kind!=Kind::Map && kind!=Kind::String8 && kind!=Kind::String16)
            return std::nullopt;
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
        // 의미 계획의 크기 증명은 허용하되 native 주소가 없는 실행 계획은 거부한다.
        if(!layout())return Status::Unsupported;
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
    friend class CanonicalKeyProjection;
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
    // Schema-only alias/leaf/collection 및 검증된 native FINAL struct의 의미 compile.
    // 원격 aggregate와 실제 native binding은 후속 계약 이행 범위다.
    static Status reserve_members(Entry&,std::size_t,bool,OperationBudget&);
    static Status append_member(const SerializationIR&,Entry&,LayoutAddress,MemberId,std::uint32_t,
                                bool,bool,bool);
    static Status compile_native(const SerializationIR&,const ValueLayout&,BarePrimitiveProfile,
                                 OperationBudget&,std::vector<Entry>&);
    static Status compile_schema(const SerializationIR&,BarePrimitiveProfile,
                                 OperationBudget&,std::vector<Entry>&);
    static bool valid_profile(BarePrimitiveProfile profile,cdr::Xcdr2MapProfile map_profile) noexcept {
        return profile.valid() &&
            (map_profile==cdr::Xcdr2MapProfile::XTYPES_1_3_PRINTED || map_profile==cdr::Xcdr2MapProfile::COUNTED);
    }
    struct State {
        SerializationIR ir;
        BarePrimitiveProfile profile{};
        cdr::Xcdr2MapProfile map_profile=cdr::Xcdr2MapProfile::XTYPES_1_3_PRINTED;
        std::vector<Entry> entries;
        std::size_t fixed_bytes=0,scalar_bytes=0;
        bool bulk_int32=false;
        bool native_root=false;
        bool patchable=false;
        std::size_t octet_extent=0;
    };
    friend class DynamicEncoder;
    friend class DynamicDecoder;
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
    // graph의 element leaf에는 collection bound와 sequence 여부가 없다.
    // 컨테이너 정책은 호출자가 전달하고 원소 종류와 폭은 같은 leaf에서 얻는다.
    static Status write_collection(cdr::CdrBuffer& buffer,const ConstBoundAccess& access,
            std::uint64_t instance,std::size_t count,const PrimitiveWirePlan& leaf,
            std::size_t limit,bool sequence,OperationBudget& budget) noexcept {
        WriteContext context{&buffer,leaf.element(),leaf.width(),limit,sequence};
        return access.with_collection_block(instance,{0,count,leaf.element()},&context,write,budget);
    }
    // count와 extent는 호출자가 먼저 확인한다. 여기서는 count를 다시 읽지 않는다.
    static Status read_collection(cdr::CdrBuffer& buffer,StagedWrite& stage,
            std::uint64_t instance,std::size_t count,const PrimitiveWirePlan& leaf,
            OperationBudget& budget) noexcept {
        ReadContext context{&buffer,leaf.element(),leaf.width()};
        return stage.fill_collection_block(instance,{0,count,leaf.element()},&context,read,budget);
    }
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
// GraphSizeBound is also the common TypeSupport maximum-size result.
// Common recursion ceiling for the C++ graph walkers. Each operation also
// observes the caller's remaining depth. This does not change the wire format.
inline constexpr std::size_t graph_stack_limit=32;
class GraphMaximum final {
public:
    static Status prove(const WirePlan& plan,OperationBudget& budget,GraphSizeBound& out) noexcept;
private:
    GraphMaximum(const WirePlan& p,OperationBudget& b):plan_(p),budget_(b){}
    bool v1()const noexcept{return plan_.profile().version==cdr::CdrVersion::XCDR1;}
    Status recursive_growth(bool& result);
    Status union_members(cdr::CdrSizeCalculator& size,const WirePlan::Entry& e,std::size_t depth);
    Status map(cdr::CdrSizeCalculator& size,std::uint32_t index,const WirePlan::Entry& e,std::size_t depth);
    Status node(cdr::CdrSizeCalculator& size,std::uint32_t index,std::size_t depth);
    const WirePlan& plan_;OperationBudget& budget_;
    std::array<std::uint32_t,graph_stack_limit> path_{};
};

class GraphSizer final {
public:
    GraphSizer(const WirePlan& plan,const ConstBoundAccess& access,OperationBudget& budget,
               bool followed_by_write=false) noexcept
        :plan_(plan),access_(access),budget_(budget),followed_by_write_(followed_by_write){}
    Status measure(std::size_t& out);
    Status member(cdr::CdrSizeCalculator& size,const WirePlan::Member& m,std::uint64_t parent,std::size_t depth);
private:
    static Status result(bool ok) noexcept{return ok?Status::Ok:Status::LimitExceeded;}
    static bool length_ok(std::size_t n) noexcept{return n<=(std::numeric_limits<std::uint32_t>::max)();}
    Status scalar(cdr::CdrSizeCalculator& size,const WirePlan::Entry& e,const ValueInput& v);
    Status aggregate(cdr::CdrSizeCalculator& size,const WirePlan::Entry& e,std::uint64_t id,std::size_t depth);
    Status node(cdr::CdrSizeCalculator& size,std::uint32_t index,std::uint64_t id,std::size_t depth);
    const WirePlan& plan_;const ConstBoundAccess& access_;OperationBudget& budget_;
    bool followed_by_write_;
};

class GraphWriter final {
public:
    GraphWriter(const WirePlan& plan,const ConstBoundAccess& access,OperationBudget& budget,
                std::size_t measured=0) noexcept
        : plan_(plan),access_(access),budget_(budget),measured_(measured) {}
    Status write(cdr::CdrBuffer& b);
private:
    struct Context {
        GraphWriter& self;std::uint32_t node;std::uint64_t instance;std::size_t depth;
        Status status=Status::Ok;
    };
    static cdr::CollectionKind collection_kind(Kind k) noexcept {
        return k==Kind::Array?cdr::CollectionKind::ARRAY:k==Kind::Sequence?cdr::CollectionKind::SEQUENCE:cdr::CollectionKind::MAP;
    }
    // scalar는 existing leaf codec의 값 도메인/endianness를 공유한다.
    Status scalar(cdr::CdrBuffer& b,const WirePlan::Entry& entry,const ValueInput& value);
    Status member(cdr::CdrBuffer& b,const WirePlan::Member& m,std::uint64_t parent,std::size_t depth);
    struct MemberContext {Context& aggregate;const WirePlan::Member& member;};
    static bool member_body(cdr::CdrBuffer& b,void* opaque);
    // XCDR1 optional header는 member-local size를 먼저 구하고 Core가 직접 쓴다.
    bool optional(cdr::CdrBuffer& b,Context& c,const WirePlan::Member& m);
    // MUTABLE optional 부재는 member 자체를 생략한다. fixed scalar는 compact
    // Core 경로, variable/compound는 sized header를 사용한다.
    static bool mutable_body(cdr::CdrBuffer& b,void* opaque);
    static bool structure_body(cdr::CdrBuffer& b,void* opaque);
    // Map의 실제 삽입 순서에서 key/value 쌍을 얻는다. 정렬 인덱스는
    // 검색/equality 전용이며 일반 sample wire 순서를 변경하지 않는다.
    static bool map_body(cdr::CdrBuffer& b,std::size_t index,void* opaque);
    static bool element_body(cdr::CdrBuffer& b,std::size_t index,void* opaque);
    // discriminator와 선택 branch는 동일 bound revision에서 읽는다.
    struct UnionContext {Context& aggregate;const WirePlan::Member* branch=nullptr;ValueInput discriminator{};};
    static bool discriminator_body(cdr::CdrBuffer& b,void* opaque);
    static bool union_branch_body(cdr::CdrBuffer& b,void* opaque);
    static bool union_body(cdr::CdrBuffer& b,void* opaque);
    static bool union_selector(void* opaque,std::uint32_t& id,cdr::BodyCodec& branch);
    bool write_union(cdr::CdrBuffer& b,Context& c);
    // record ID는 실제 compound에서만 전달한다. scalar member/element는 위 access 사용.
    Status node(cdr::CdrBuffer& b,std::uint32_t index,std::uint64_t instance,std::size_t depth);
    const WirePlan& plan_;const ConstBoundAccess& access_;OperationBudget& budget_;
    std::size_t measured_;
};

// 하나의 불변 실행 형태만 보관한다. 이동된 handle은 활성 대안과 무관하게 비어 있다.
class SampleExecutionPlan final {
    using Storage=std::variant<std::monostate,PrimitiveWirePlan,FinalAggregatePlan,WirePlan>;
    Storage storage_;
    template<class T> const T* active() const noexcept {
        const auto* p=std::get_if<T>(&storage_);
        return p && *p?p:nullptr;
    }
public:
    const WirePlan* graph() const noexcept {return active<WirePlan>();}
    const PrimitiveWirePlan* root_leaf() const noexcept {return active<PrimitiveWirePlan>();}
    const FinalAggregatePlan* flat() const noexcept {return active<FinalAggregatePlan>();}

private:
    friend class DynamicEncoder;
    friend class DynamicDecoder;
    friend class PrimitiveDynamicSupport;
    // 호출자는 RX profile과 map을 별도로 승인해야 한다. 실패한 바인딩은 기존 계획을 보존한다.
    template<class Plan>
    Status bind(const Plan& plan,const ValueLayout& layout,OperationBudget& budget,bool receive) noexcept {
        static_assert(std::is_nothrow_copy_constructible_v<Plan>);
        if(!plan || !layout || plan.layout().identity()!=layout.identity())return Status::InvalidArgument;
        if(!receive || !std::is_same_v<Plan,WirePlan>){
            const auto st=budget.charge(1,1,0);
            if(st!=Status::Ok)return st;
        }
        if constexpr(std::is_same_v<Plan,WirePlan>){
            const auto st=plan.admit_execution(budget);
            if(st!=Status::Ok)return st;
        }
        if(std::get_if<Plan>(&storage_)!=&plan)storage_.emplace<Plan>(plan);
        return Status::Ok;
    }

    // root는 주소 없는 leaf 한 개, FINAL은 컴파일된 선언 순서와 경로를 사용한다.
    template<class Visit>
    Status visit_leaves(Visit&& visit) const {
        if(const auto* root=root_leaf())return visit(*root,nullptr);
        const auto* fields=flat();
        if(!fields)return Status::Precondition;
        for(const auto& field:fields->leaves()){
            const auto st=visit(field.plan,&field);
            if(st!=Status::Ok)return st;
        }
        return Status::Ok;
    }
};

class DynamicEncoder final {
public:
    Status encode_direct(const NativeData& data,MutableByteView output,OperationBudget& budget,
                         std::size_t& written) const noexcept {
        return TypeSupport::serialize_into_checked(data,output,budget,written,
            [this](const NativeData& sample,OperationBudget& work,std::size_t& bytes) noexcept {
                return size(sample,work,bytes);
            },
            [this](const NativeData& sample,OperationBudget& work,std::vector<std::uint8_t>& bytes) noexcept {
                return encode_atomic(sample,work,bytes);
            });
    }
    static Status bind(const PrimitiveWirePlan& plan,const ValueLayout& layout,
                       OperationBudget& budget,DynamicEncoder& out) noexcept {
        return out.execution_.bind(plan,layout,budget,false);
    }
    static Status bind(const FinalAggregatePlan& plan,const ValueLayout& layout,
                       OperationBudget& budget,DynamicEncoder& out) noexcept {
        return out.execution_.bind(plan,layout,budget,false);
    }
    static Status bind(const WirePlan& plan,const ValueLayout& layout,
                       OperationBudget& budget,DynamicEncoder& out) noexcept {
        return out.execution_.bind(plan,layout,budget,false);
    }
    SerializationIR semantic_ir() const noexcept {
        const auto* graph=execution_.graph();
        return graph?graph->ir():SerializationIR{};
    }
    Status maximum_size(OperationBudget& budget,GraphSizeBound& out) const noexcept {
        const auto* graph=execution_.graph();
        return graph?GraphMaximum::prove(*graph,budget,out):Status::Unsupported;
    }
    Status size(const NativeData& data,OperationBudget& budget,std::size_t& out) const noexcept;
    /**
     * @brief native block에서 Core로 직접 인코딩 후 owning output에 발행.
     * @note 실패 시 기존 output 유지. Core/output 메모리는 owner cap 외부이며
     *       logical work budget과 max_bytes로 제한한다.
     */
    Status encode_atomic(const NativeData& data,OperationBudget& budget,
                         std::vector<std::uint8_t>& out) const noexcept;
private:
    friend class DynamicTypeSupport;
    static Status framed_extent(cdr::CdrVersion version,cdr::WireContext context,
                                std::size_t body,std::size_t limit,std::size_t& out) noexcept;
    Status encode_sample(const NativeData&,OperationBudget&,std::vector<std::uint8_t>&,
                         const cdr::WireContext*,cdr::Encoding) const noexcept;
    // Core output은 owner quota 외부. max_bytes와 사전 잔여 budget에서
    // 제한한 buffer cap 내에서만 작성하고 실제 출력 비용을 발행 전에 차감한다.
    Status measure_bound(const NativeData&,ConstBoundAccess&,std::size_t&,OperationBudget&,
                         std::size_t&,ValueInput*) const noexcept;
    Status write_leaves(cdr::CdrBuffer&,ConstBoundAccess&,std::size_t,std::size_t,
                        ValueInput&,OperationBudget&) const;
    SampleExecutionPlan execution_;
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
    Status read(cdr::CdrBuffer& b);
private:
    friend class DynamicDecoder;
    struct Patch;
    Patch* patch_=nullptr;
    Status read_existing(cdr::CdrBuffer&,NativeData&);
    Status patch_members(cdr::CdrBuffer&,const WirePlan::Entry&,std::uint64_t,std::size_t);
    Status patch_array(cdr::CdrBuffer&,std::uint64_t,const PrimitiveWirePlan&,std::size_t);
    struct Context {GraphReader& self;std::uint32_t node;std::uint64_t instance;std::size_t depth;Status status=Status::Ok;};
    // Unicode 입력은 Core가 검사하되 길이에 대한 scratch 작업량을 먼저 제한한다.
    Status scalar(cdr::CdrBuffer& b,const WirePlan::Entry& e,ValueInput& out);
    static Status rx_status(Status s) noexcept {return s==Status::InvalidArgument?Status::Malformed:s;}
    Status member(cdr::CdrBuffer& b,const WirePlan::Member& m,std::uint64_t parent,std::size_t depth);
    struct MemberContext {Context& aggregate;const WirePlan::Member& member;};
    static bool member_body(cdr::CdrBuffer& b,void* opaque);
    bool optional(cdr::CdrBuffer& b,Context& c,const WirePlan::Member& m);
    // Core가 duplicate ID, unknown MU, 정확한 member extent 및 sentinel을 검사한다.
    // known required ID 목록은 불변 plan에 저장된다.
    static cdr::MemberResult mutable_member(cdr::CdrBuffer& b,std::uint32_t id,void* opaque);
    bool mutable_structure(cdr::CdrBuffer& b,Context& c);
    static bool structure_body(cdr::CdrBuffer& b,void* opaque);
    // Core는 printed/count framing을 이미 선택했다. 각 key는 stage에서
    // 유일성을 검증하며 중복 입력으로 이전 값을 덮어쓰지 않는다.
    static bool map_body(cdr::CdrBuffer& b,std::size_t,void* opaque);
    static bool element_body(cdr::CdrBuffer& b,std::size_t index,void* opaque);
    // 실제 discriminator 도메인 검증 및 branch 선택은 NativeData의
    // immutable UnionCases를 재사용한다. WirePlan에 별도 case 모델을 만들지 않는다.
    struct UnionContext {Context& aggregate;const WirePlan::Member* branch=nullptr;};
    static bool discriminator_body(cdr::CdrBuffer& b,void* opaque);
    static bool union_branch_body(cdr::CdrBuffer& b,void* opaque);
    static bool union_body(cdr::CdrBuffer& b,void* opaque);
    static bool union_selector(void* opaque,std::uint32_t& id,cdr::BodyCodec& branch);
    bool read_union(cdr::CdrBuffer& b,Context& c);
    // 최소 원소 바이트는 inter-element padding을 제외한 보수적 하한.
    static std::size_t minimum_leaf(const WirePlan::Entry& e) noexcept {
        return !e.leaf?0:e.leaf.text()?4:e.leaf.width();
    }
    // primitive block은 count를 여기서 소비하고 Core raw array로 이어진다.
    // nonprimitive은 CollectionCodec이 framing/count를 소유하므로 probe rollback 유지.
    Status collection_extent(cdr::CdrBuffer& b,const WirePlan::Entry& e,std::size_t min,std::size_t& out);
    Status node(cdr::CdrBuffer& b,std::uint32_t index,std::uint64_t instance,std::size_t depth);
    const WirePlan& plan_;StagedWrite& stage_;OperationBudget& budget_;
};

class PrimitiveDynamicSupport;
/**
 * @brief 내부 전용 exact bare XCDR1/XCDR2 decoder.
 * @note 독립 RX 명시 승인으로만 연결. 모든 extent/domain 검증 후에만 private seal/commit.
 */
class DynamicDecoder final {
public:
    Status decode_exact(ByteView input,NativeData& target,OperationBudget& budget) const noexcept;
    // Prefix는 명시된 exact writer schema를 사용한다. 전체 concatenated
    // input에 cap을 적용하므로 caller는 유효한 읽기 범위를 제공해야 한다.
    // zero-byte sample은 progress를 보장하지 못해 prefix에서 거부한다.
    Status decode_bare_prefix(ByteView input,NativeData& target,OperationBudget& budget,std::size_t& consumed) const noexcept;
private:
    friend class PrimitiveDynamicSupport;
    // RX admission은 별도 support에서만 가능. 입력의 전체 extent 검증 후 seal/commit.
    Status decode_sample(ByteView input,NativeData& target,OperationBudget& budget,std::size_t* consumed) const noexcept;
    // Core가 모든 wire read를 담당한다. 길이 preflight 후에만 collection
    // candidate를 확장하고, 전체 aggregate의 마지막 byte까지 검사한 후 발행.
    Status read_leaves(cdr::CdrBuffer&,std::size_t,NativeData&,StagedWrite&,OperationBudget&) const;
    SampleExecutionPlan execution_;
};

// 내부 fixture와 후속 facade의 연결 경계. TX profile만으로 RX를 자동 활성화하지 않는다.
class PrimitiveDynamicSupport final {
public:
    static Status bind_decoder(const WirePlan& writer,const ValueLayout& reader,
                               const std::optional<BarePrimitiveProfile>& allowed_rx,
                               cdr::Xcdr2MapProfile allowed_map,OperationBudget& budget,DynamicDecoder& out) noexcept {
        const auto admitted=admit_receive(writer,reader,allowed_rx);
        if(admitted!=Status::Ok)return admitted;
        if(writer.map_profile()!=allowed_map)return Status::Unsupported;
        return out.execution_.bind(writer,reader,budget,true);
    }
    static Status bind_decoder(const PrimitiveWirePlan& writer,const ValueLayout& reader,
                               const std::optional<BarePrimitiveProfile>& allowed_rx,
                               OperationBudget& budget,DynamicDecoder& out) noexcept {
        const auto admitted=admit_receive(writer,reader,allowed_rx);
        if(admitted!=Status::Ok)return admitted;
        return out.execution_.bind(writer,reader,budget,true);
    }
    static Status bind_decoder(const FinalAggregatePlan& writer,const ValueLayout& reader,
                               const std::optional<BarePrimitiveProfile>& allowed_rx,
                               OperationBudget& budget,DynamicDecoder& out) noexcept {
        const auto admitted=admit_receive(writer,reader,allowed_rx);
        if(admitted!=Status::Ok)return admitted;
        return out.execution_.bind(writer,reader,budget,true);
    }
private:
    template<class Plan>
    static Status admit_receive(const Plan& writer,const ValueLayout& reader,
                                const std::optional<BarePrimitiveProfile>& allowed) noexcept {
        if(!writer || !reader || writer.layout().identity()!=reader.identity())return Status::InvalidArgument;
        if(!allowed)return Status::Unsupported;
        const auto p=writer.profile();
        if(!p.same_representation(*allowed) ||
           p.max_bytes>allowed->max_bytes || p.max_elements>allowed->max_elements)
            return Status::Unsupported;
        return Status::Ok;
    }
};
} // namespace dds::xtypes::detail
