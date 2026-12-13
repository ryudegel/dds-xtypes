#pragma once
#include <dds/xtypes/detail/NativeData.hpp>
#include <dds/cdr/CdrSizeCalculator.h>
#include <dds/cdr/ValueCodec.h>
#include <algorithm>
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
        if(!layout || !profile.max_bytes ||
           (profile.endian!=cdr::Endianness::BIG && profile.endian!=cdr::Endianness::LITTLE) ||
           (profile.version!=cdr::CdrVersion::XCDR1 && profile.version!=cdr::CdrVersion::XCDR2))
            return Status::InvalidArgument;
        const auto& nodes=*layout.nodes();
        auto node=layout.root();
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
                if(root.bound) next.limit_=(std::min)(next.limit_,static_cast<std::size_t>(root.bound));
            }
            if(!root.element) return Status::Error;
            node=*root.element;status=resolve(node);
            if(status!=Status::Ok) return status;
            next.element_=nodes[node].kind;
        }
        // 원소 kind의 native 폭을 실제 선언/플랫폼 검증과 일치시킨다.
        // enum/bitmask collection은 nonprimitive framing 검증 전에는 허용하지 않는다.
        if(next.element_==Kind::Enum || next.element_==Kind::Bitmask) {
            if(next.collection() || profile.version!=cdr::CdrVersion::XCDR2) return Status::Unsupported;
            const auto bound=nodes[node].bound;
            if(!bound || bound>(next.element_==Kind::Enum?32u:64u)) return Status::InvalidArgument;
            next.bit_bound_=static_cast<unsigned>(bound);
            next.width_=bound<=8?1:bound<=16?2:bound<=32?4:8;
        } else {
            next.width_=FixedScalarStorage::width(TypeSpec{PrimitiveSpec{next.element_}});
            if(!next.width_) return Status::Unsupported;
        }
        std::size_t minimum=0;
        status=next.measure(next.sequence()?0:next.collection()?next.extent_:1,minimum);
        if(status!=Status::Ok) return status;
        out=std::move(next);return Status::Ok;
    }
    explicit operator bool() const noexcept {return bool(layout_);}
    bool collection() const noexcept {return root_==Kind::Array || root_==Kind::Sequence;}
    bool sequence() const noexcept {return root_==Kind::Sequence;}
    Kind element() const noexcept {return element_;}
    std::size_t width() const noexcept {return width_;}
    unsigned bit_bound() const noexcept {return bit_bound_;}
    std::size_t extent() const noexcept {return extent_;}
    std::size_t limit() const noexcept {return limit_;}
    ValueLayout layout() const noexcept {return layout_;}
    BarePrimitiveProfile profile() const noexcept {return profile_;}

    // Core의 alignment/size 연산을 재사용. 실패 시 out 보존.
    Status measure(std::size_t count,std::size_t& out) const noexcept {
        if(!layout_) return Status::Precondition;
        if((collection() && count>limit_) ||
           (root_==Kind::Array && count!=extent_) || (!collection() && count!=1))
            return Status::LimitExceeded;
        try {
            cdr::CdrSizeCalculator size(profile_.version,profile_.max_bytes);
            const bool ok=sequence()?size.sequence(count,width()):
                collection()?size.array(count,width()):size.scalar(width());
            if(!ok) return Status::LimitExceeded;
            out=size.size();return Status::Ok;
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
        return buffer.write_scalar(&x,sizeof(x));
    }
    template<class T,class V>
    static bool get(cdr::CdrBuffer& buffer,ScalarValue& value) {
        T x{};
        if(!buffer.read_scalar(&x,sizeof(x))) return false;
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
        case Kind::Enum:{std::int32_t x=0;if(!cdr::ValueCodec::read_enum(b,x,plan.bit_bound())) return false;v.scalar=std::int64_t{x};return true;}
        case Kind::Bitmask:{std::uint64_t x=0;if(!cdr::ValueCodec::read_bitmask(b,x,plan.bit_bound())) return false;v.scalar=x;return true;}
        default:return false;
        }
    }
};

class DynamicEncoder final {
public:
    /** @brief 동일 layout의 제한된 TX plan을 연결한다. */
    static Status bind(const PrimitiveWirePlan& plan,const ValueLayout& layout,
                       OperationBudget& budget,DynamicEncoder& out) noexcept {
        if(!plan || !layout || plan.layout().identity()!=layout.identity()) return Status::InvalidArgument;
        const auto debit=budget.charge(1,1,0);
        if(debit!=Status::Ok) return debit;
        out.plan_=plan;return Status::Ok;
    }
    Status size(const NativeData& data,OperationBudget& budget,std::size_t& out) const noexcept {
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
        ConstBoundAccess access;std::size_t count=0,bytes=0;
        auto status=bind_sample(data,access,count,budget);
        if(status!=Status::Ok) return status;
        status=plan_.measure(count,bytes);
        if(status!=Status::Ok) return status;
        if(bytes>(std::numeric_limits<std::size_t>::max)()/2) return Status::BudgetExceeded;
        status=budget.charge(1,count,2*bytes);
        if(status!=Status::Ok) return status;
        try {
            cdr::CdrBuffer buffer(plan_.profile().version,plan_.profile().endian,plan_.profile().max_bytes);
            if(!buffer.reserve_output(bytes)) return Status::LimitExceeded;
            if(plan_.collection()) {
                EncodeContext context{&buffer,&plan_};
                status=access.with_collection_block(1,{0,count,plan_.element()},&context,encode_block,budget);
                if(status!=Status::Ok) return status;
            } else {
                ValueInput value{};
                status=access.read_root_value(value,budget);
                if(status!=Status::Ok) return status;
                if(value.kind!=plan_.element()) return Status::Error;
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
    struct EncodeContext {cdr::CdrBuffer* buffer;const PrimitiveWirePlan* plan;};
    static Status encode_block(void* opaque,const void* data,std::size_t count,OperationBudget& budget) noexcept {
        auto& c=*static_cast<EncodeContext*>(opaque);
        try {
            // Binary128 wrapper 배열을 std::array 배열로 reinterpret하지 않는다.
            // 각 canonical bits를 Core 전용 함수에 전달하여 endian을 정확히 처리한다.
            if(c.plan->element()==Kind::Float128) {
                const auto debit=budget.charge(count,count,0);
                if(debit!=Status::Ok) return debit;
                if(c.plan->sequence()) {
                    const auto n=static_cast<std::uint32_t>(count);
                    if(!c.buffer->write_scalar(&n,sizeof(n))) return Status::Error;
                }
                const auto* values=static_cast<const Binary128*>(data);
                for(std::size_t i=0;i<count;++i)
                    if(!cdr::ValueCodec::write_float128(*c.buffer,values[i].bits)) return Status::Error;
                return Status::Ok;
            }
            // TypedBlock의 exact native holder를 Core에 직접 전달한다.
            const bool ok=c.plan->sequence()?
                cdr::ValueCodec::write_primitive_sequence(*c.buffer,data,count,c.plan->width(),c.plan->limit()):
                cdr::ValueCodec::write_primitive_array(*c.buffer,data,count,c.plan->width());
            return ok?Status::Ok:Status::Error;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(...) {return Status::Error;}
    }
    Status bind_sample(const NativeData& data,ConstBoundAccess& access,std::size_t& count,
                       OperationBudget& budget) const noexcept {
        if(!plan_) return Status::Precondition;
        auto status=data.bind_read(plan_.layout(),access);
        if(status!=Status::Ok) return status;
        status=budget.charge(1,0,0);
        if(status!=Status::Ok) return status;
        if(plan_.collection()) return access.collection_count(1,count,budget);
        count=1;return Status::Ok;
    }
    PrimitiveWirePlan plan_;
};

class PrimitiveDynamicSupport;
/**
 * @brief 내부 전용 exact bare XCDR1/XCDR2 decoder.
 * @note 독립 RX 명시 승인으로만 연결. 모든 extent/domain 검증 후에만 private seal/commit.
 */
class DynamicDecoder final {
public:
    Status decode_exact(ByteView input,NativeData& target,OperationBudget& budget) const noexcept {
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
            if(!buffer.borrow_input(input.data,input.size)) return Status::Malformed;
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
            status=target.begin_decode(plan_.layout(),stage,budget);
            if(status!=Status::Ok) return status;
            if(plan_.collection()) {
                status=stage.prepare_collection(1,count,budget);
                if(status!=Status::Ok) return status;
                DecodeContext context{&buffer,plan_.width(),plan_.element()};
                status=stage.fill_collection_block(1,{0,count,plan_.element()},&context,decode_block,budget);
                if(status==Status::InvalidArgument) return Status::Malformed;
                if(status!=Status::Ok) return status;
            } else {
                ValueInput value{};
                if(!PrimitiveScalarCodec::read(buffer,plan_,value)) return Status::Malformed;
                status=stage.write_root_value(value,budget);
                if(status==Status::InvalidArgument) return Status::Malformed;
                if(status!=Status::Ok) return status;
            }
            if(buffer.remaining()!=0) return Status::Malformed;
            status=stage.seal_verified_decode();
            if(status!=Status::Ok) return status;
            return stage.commit();
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(...) {return Status::Error;}
    }
private:
    friend class PrimitiveDynamicSupport;
    struct DecodeContext {cdr::CdrBuffer* buffer;std::size_t width;Kind kind;};
    static Status decode_block(void* opaque,void* target,std::size_t count,OperationBudget& budget) noexcept {
        auto& c=*static_cast<DecodeContext*>(opaque);
        try {
            if(c.kind==Kind::Float128) {
                const auto debit=budget.charge(count,count,0);
                if(debit!=Status::Ok) return debit;
                auto* values=static_cast<Binary128*>(target);
                for(std::size_t i=0;i<count;++i)
                    if(!cdr::ValueCodec::read_float128(*c.buffer,values[i].bits)) return Status::Malformed;
                return Status::Ok;
            }
            return cdr::ValueCodec::read_primitive_array(*c.buffer,target,count,c.width)?
                Status::Ok:Status::Malformed;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }
    PrimitiveWirePlan plan_;
};

// 내부 fixture와 후속 facade의 연결 경계. TX profile만으로 RX를 자동 활성화하지 않는다.
class PrimitiveDynamicSupport final {
public:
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
        out.plan_=writer;return Status::Ok;
    }
};
} // namespace dds::xtypes::detail
