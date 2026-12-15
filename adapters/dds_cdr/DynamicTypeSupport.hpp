#pragma once
#include "DynamicCodec.hpp"
#include "ScalarPrint.hpp"
#include <dds/cdr/Encapsulation.h>
#include <dds/xtypes/detail/BindingDataReference.hpp>
#include <cstring>

namespace dds::xtypes::detail {
/**
 * @brief 현재 DYN 실행 범위의 내부 DynamicTypeSupport composition.
 * @note SUP_COMMON TypeSupport vtable/등록/TypeIdentifier/KeyHash는 아직 미완.
 *       TX와 하나의 명시 bare RX profile을 독립 prebind한다.
 */
// 고정 Core의 실제 four-octet framing 명칭을 명시한다. RTPS 2.5와
// standalone XCDR ENC_HEADER를 동일한 것으로 간주하지 않는다.
enum class SampleFraming { CoreTable60,CoreTable39FourOctet,Rtps25,StandaloneXcdr };
struct DynamicSupportOptions {
    BarePrimitiveProfile tx;
    std::optional<BarePrimitiveProfile> rx;
    DataAccessLimits limits;
    // 기존 제한된 실행 경로와 명시 graph profile을 구분한다.
    bool graph=false;
    cdr::Xcdr2MapProfile tx_map=cdr::Xcdr2MapProfile::XTYPES_1_3_PRINTED;
    cdr::Xcdr2MapProfile rx_map=cdr::Xcdr2MapProfile::XTYPES_1_3_PRINTED;
    std::optional<SampleFraming> tx_frame={},rx_frame={};
};
class DynamicTypeSupport final {
public:
    static Status create(const TypeRef& type,const DynamicSupportOptions& options,
                         OperationBudget& budget,DynamicTypeSupport& out) noexcept {
        ValueLayout layout;auto status=ValueLayout::compile(type,budget,layout);
        return status==Status::Ok?create(layout,options,budget,out):status;
    }
    static Status create(const ValueLayout& layout,const DynamicSupportOptions& options,
                         OperationBudget& budget,DynamicTypeSupport& out) noexcept {
        DynamicTypeSupport next;next.layout_=layout;next.options_=options;
        Status status=Status::Error;
        if((options.tx_frame && !frame_context(*options.tx_frame)) ||
           (options.rx_frame && (!options.rx || !frame_context(*options.rx_frame))))return Status::Unsupported;
        // 명시 root kind dispatch. 지원 실패를 다른 profile로 fallback하지 않는다.
        if(options.graph) {
            WirePlan plan;
            status=WirePlan::compile(layout,options.tx,options.tx_map,budget,plan);if(status!=Status::Ok) return status;
            next.tx_encoding_=encoding(plan.entry(plan.root()).extensibility,options.tx.version);
            status=DynamicEncoder::bind(plan,layout,budget,next.encoder_);if(status!=Status::Ok) return status;
            if(options.rx) {
                WirePlan rx;
                // TX/RX plan은 source IR을 공유하되 표현과 decode admission은 따로 검증한다.
                status=WirePlan::compile(plan.ir(),*options.rx,options.rx_map,budget,rx);if(status!=Status::Ok) return status;
                next.rx_encoding_=encoding(rx.entry(rx.root()).extensibility,options.rx->version);
                status=PrimitiveDynamicSupport::bind_decoder(rx,layout,options.rx,options.rx_map,budget,next.decoder_);
                if(status!=Status::Ok) return status;
            }
        } else if(FinalAggregatePlan::is_structure(layout)) {
            FinalAggregatePlan plan;
            status=FinalAggregatePlan::compile(layout,options.tx,budget,plan);
            if(status!=Status::Ok) return status;
            status=DynamicEncoder::bind(plan,layout,budget,next.encoder_);
            if(status!=Status::Ok) return status;
            if(options.rx) {
                FinalAggregatePlan rx;
                status=FinalAggregatePlan::compile(layout,*options.rx,budget,rx);
                if(status!=Status::Ok) return status;
                status=PrimitiveDynamicSupport::bind_decoder(rx,layout,options.rx,budget,next.decoder_);
                if(status!=Status::Ok) return status;
            }
        } else {
            PrimitiveWirePlan plan;
            status=PrimitiveWirePlan::compile(layout,options.tx,budget,plan);
            if(status!=Status::Ok) return status;
            status=DynamicEncoder::bind(plan,layout,budget,next.encoder_);
            if(status!=Status::Ok) return status;
            if(options.rx) {
                PrimitiveWirePlan rx;
                status=PrimitiveWirePlan::compile(layout,*options.rx,budget,rx);
                if(status!=Status::Ok) return status;
                status=PrimitiveDynamicSupport::bind_decoder(rx,layout,options.rx,budget,next.decoder_);
                if(status!=Status::Ok) return status;
            }
        }
        out=std::move(next);return Status::Ok;
    }
    explicit operator bool() const noexcept {return bool(layout_);}
    ValueLayout layout() const noexcept {return layout_;}
    SerializationIR semantic_ir() const noexcept {return encoder_.semantic_ir();}
    Status create_sample(OperationBudget& budget,NativeData& out) const noexcept {
        return layout_?NativeData::create(layout_,{},options_.limits,budget,out):Status::Precondition;
    }
    Status create_sample(OperationBudget& budget,BindingDataReference& out) const noexcept {
        NativeData next;auto status=create_sample(budget,next);
        return status==Status::Ok?BindingDataReference::make_root(std::move(next),budget,out):status;
    }
    // 이미 PSM에서 생성한 표본의 immutable layout을 재사용한다.
    static Status bind(const BindingDataReference& ref,const DynamicSupportOptions& options,
                       OperationBudget& budget,DynamicTypeSupport& out) noexcept {
        const auto* root=std::get_if<BindingDataReference::Root>(&ref.owner_);
        if(!root || !**root) return Status::Precondition;
        TypeRef type;
        const auto status=ref.view_type(type);
        if(status!=Status::Ok) return status;
        return create((*root)->layout(),options,budget,out);
    }
    Status maximum_size(OperationBudget& budget,GraphSizeBound& out) const noexcept {
        return encoder_.maximum_size(budget,out);
    }
    Status size(const NativeData& data,OperationBudget& budget,std::size_t& out) const noexcept {
        return encoder_.size(data,budget,out);
    }
    // root 스칼라·문자열 및 검토된 typed collection을 CDR 인코딩 없이 진단한다.
    Status print_data(const NativeData& data,std::size_t max_chars,OperationBudget& budget,
                      std::string& out) const noexcept {
        if(!layout_)return Status::Precondition;
        ConstBoundAccess access;
        auto st=data.bind_read(layout_,access);if(st!=Status::Ok)return st;
        const auto& nodes=*layout_.nodes();
        auto root=layout_.root();
        st=resolve_print_node(nodes,root,budget);if(st!=Status::Ok)return st;
        const auto& shape=nodes[root];
        if(shape.kind==Kind::Array || shape.kind==Kind::Sequence){
            Kind element=Kind::None;
            st=diagnostic_collection_kind(nodes,shape,budget,element);if(st!=Status::Ok)return st;
            return print_collection(access,element,max_chars,budget,out);
        }
        if(shape.kind==Kind::Structure)return print_structure(access,root,max_chars,budget,out);
        ValueInput value{};
        st=access.read_root_value(value,budget);if(st!=Status::Ok)return st;
        std::string candidate;
        st=append_checked_field(value,shape.kind,candidate,max_chars,budget);
        if(st==Status::Ok)out.swap(candidate);
        return st;
    }
private:
    static Status resolve_print_node(const std::vector<LayoutNode>& nodes,std::uint32_t& index,
                                     OperationBudget& budget) noexcept {
        while(nodes[index].related){
            const auto charged=budget.charge(1,0,0);
            if(charged!=Status::Ok)return charged;
            index=*nodes[index].related;
        }
        return Status::Ok;
    }

    // root에서 한 후보만 만들고 중첩은 bound access와 후보를 공유한다.
    Status print_structure(const ConstBoundAccess& access,std::uint32_t node,std::size_t max_chars,
                           OperationBudget& budget,std::string& out) const noexcept {
        std::uint64_t instance=0;
        auto st=access.root_instance(instance);if(st!=Status::Ok)return st;
        std::string candidate;
        st=append_structure(access,instance,node,1,max_chars,budget,candidate);
        if(st==Status::Ok)out.swap(candidate);
        return st;
    }

    // 선언 slot과 실제 child instance를 함께 추적한다. 호출자 depth와 고정 stack 한도를 적용한다.
    Status append_structure(const ConstBoundAccess& access,std::uint64_t instance,std::uint32_t node,
                            std::size_t depth,std::size_t max_chars,OperationBudget& budget,
                            std::string& candidate) const noexcept {
        if(depth>32)return Status::BudgetExceeded;
        DepthGuard guard(budget);
        if(guard.status()!=Status::Ok)return guard.status();
        auto st=append_diagnostic_text(candidate,"{",max_chars,budget);
        if(st!=Status::Ok)return st;
        const auto& nodes=*layout_.nodes();
        bool first=true;
        for(const auto& field:nodes[node].slots){
            auto child=field.child;
            st=resolve_print_node(nodes,child,budget);if(st!=Status::Ok)return st;
            const auto& child_shape=nodes[child];
            const auto kind=child_shape.kind;
            const bool collection=kind==Kind::Array || kind==Kind::Sequence;
            Kind collection_kind=Kind::None;
            if(collection){
                st=diagnostic_collection_kind(nodes,child_shape,budget,collection_kind);
                if(st!=Status::Ok)return st;
            }else if(!diagnostic_integral(kind) && kind!=Kind::String8 &&
                     kind!=Kind::String16 && kind!=Kind::Structure)return Status::Unsupported;
            const LayoutAddress address{layout_.identity(),node,field.slot};
            bool present=true;
            if(field.optional){
                st=access.slot_present(instance,address,present,budget);
                if(st!=Status::Ok)return st;
            }
            st=append_member_label(candidate,field.member,first,max_chars,budget);
            if(st!=Status::Ok)return st;
            first=false;
            if(!present)st=append_diagnostic_text(candidate,"null",max_chars,budget,1);
            else if(kind==Kind::Structure || collection){
                std::optional<ConstBoundAccess::ChildLocation> child_instance;
                st=access.resolve_child_location(instance,address,child_instance,budget);
                if(st!=Status::Ok)return st;
                if(!child_instance)return Status::Error;
                if(collection){
                    if(depth>=32)return Status::BudgetExceeded;
                    DepthGuard nested(budget);
                    if(nested.status()!=Status::Ok)return nested.status();
                    st=append_collection(access,child_instance->instance,collection_kind,max_chars,budget,candidate);
                }else{
                    if(child_instance->node!=child)return Status::Error;
                    st=append_structure(access,child_instance->instance,child_instance->node,depth+1,max_chars,budget,candidate);
                }
            }else{
                ValueInput value{};
                st=access.read_slot(instance,address,value,budget);
                if(st!=Status::Ok)return st;
                st=append_checked_field(value,kind,candidate,max_chars,budget);
            }
            if(st!=Status::Ok)return st;
        }
        return append_diagnostic_text(candidate,"}",max_chars,budget);
    }

    // root text와 같은 UTF·escape를 구조체의 단일 후보에 붙인다.
    static Status append_checked_field(const ValueInput& value,Kind kind,std::string& candidate,
                                       std::size_t max_chars,OperationBudget& budget) noexcept {
        if(value.kind!=kind)return Status::Error;
        if(kind==Kind::String8){
            const auto* text=std::get_if<std::string>(&value.scalar);
            return text?append_text_token(*text,candidate,max_chars,budget):Status::Error;
        }
        if(kind==Kind::String16){
            const auto* text=std::get_if<std::u16string>(&value.scalar);
            return text?append_text_token(*text,candidate,max_chars,budget):Status::Error;
        }
        return append_checked_element(value,kind,candidate,max_chars,budget);
    }

    static bool diagnostic_signed(Kind kind) noexcept {
        return kind==Kind::Int8 || kind==Kind::Int16 || kind==Kind::Int32 || kind==Kind::Int64;
    }

    static bool diagnostic_integral(Kind kind) noexcept {
        return kind==Kind::Boolean || diagnostic_signed(kind) || kind==Kind::UInt8 ||
            kind==Kind::UInt16 || kind==Kind::UInt32 || kind==Kind::UInt64;
    }

    // 선언 Kind가 정한 canonical DAT 대안만 locale-independent formatter에 전달한다.
    static Status append_checked_element(const ValueInput& value,Kind kind,std::string& candidate,
                                         std::size_t max_chars,OperationBudget& budget) noexcept {
        if(value.kind!=kind)return Status::Error;
        if(kind==Kind::Boolean){
            const auto* boolean=std::get_if<bool>(&value.scalar);
            return boolean?append_diagnostic_scalar(*boolean,candidate,max_chars,budget):Status::Error;
        }
        if(diagnostic_signed(kind)){
            const auto* number=std::get_if<std::int64_t>(&value.scalar);
            return number?append_diagnostic_scalar(*number,candidate,max_chars,budget):Status::Error;
        }
        if(!diagnostic_integral(kind))return Status::Unsupported;
        const auto* number=std::get_if<std::uint64_t>(&value.scalar);
        return number?append_diagnostic_scalar(*number,candidate,max_chars,budget):Status::Error;
    }

    static Status diagnostic_collection_kind(const std::vector<LayoutNode>& nodes,const LayoutNode& collection,
                                             OperationBudget& budget,Kind& out) noexcept {
        if(!collection.element)return Status::Error;
        auto element=*collection.element;
        const auto st=resolve_print_node(nodes,element,budget);
        if(st!=Status::Ok)return st;
        const auto kind=nodes[element].kind;
        // DAT가 이미 검증하는 fixed-width 정수/Boolean holder의 배열 및 시퀀스만 출력한다.
        if(!diagnostic_integral(kind))return Status::Unsupported;
        out=kind;
        return Status::Ok;
    }

    static Status print_collection(const ConstBoundAccess& access,Kind kind,std::size_t max_chars,
                                   OperationBudget& budget,std::string& out) noexcept {
        std::uint64_t root=0;
        auto st=access.root_instance(root);if(st!=Status::Ok)return st;
        std::string candidate;
        st=append_collection(access,root,kind,max_chars,budget,candidate);
        if(st==Status::Ok)out.swap(candidate);
        return st;
    }

    static Status append_collection(const ConstBoundAccess& access,std::uint64_t instance,Kind kind,
                                    std::size_t max_chars,OperationBudget& budget,std::string& candidate) noexcept {
        std::size_t count=0;
        auto st=access.collection_count(instance,count,budget);if(st!=Status::Ok)return st;
        // 현재 child instance에 결속된 원소 단위로 읽고 새 collection snapshot은 만들지 않는다.
        return append_list_tokens(count,max_chars,budget,candidate,
            [&](std::size_t i,std::string& output) noexcept {
                ValueInput value{};
                const auto read=access.collection_value(instance,i,value,budget);
                if(read!=Status::Ok)return read;
                return append_checked_element(value,kind,output,max_chars,budget);
            });
    }

public:
    Status serialize(const NativeData& data,OperationBudget& budget,std::vector<std::uint8_t>& out) const noexcept {
        return encoder_.encode_atomic(data,budget,out);
    }
    Status serialize(const BindingDataReference& ref,OperationBudget& budget,std::vector<std::uint8_t>& out) const noexcept {
        const auto* root=std::get_if<BindingDataReference::Root>(&ref.owner_);
        return root?serialize(**root,budget,out):Status::Precondition;
    }
    // 전체 결과를 검증하고 caller span에 복사하므로 실패 시 span은 불변.
    // written은 span 및 budget과 별도 객체여야 한다.
    Status serialize_into(const NativeData& data,MutableByteView output,OperationBudget& budget,
                          std::size_t& written) const noexcept {
        written=0;
        if(output.size && !output.data) return Status::InvalidArgument;
        std::size_t expected=0;
        auto preflight=size(data,budget,expected);if(preflight!=Status::Ok)return preflight;
        if(expected>output.size)return Status::LimitExceeded;
        std::vector<std::uint8_t> next;
        auto status=serialize(data,budget,next);
        if(status!=Status::Ok) return status;
        if(next.size()!=expected) return Status::Error;
        status=budget.charge(1,0,next.size());
        if(status!=Status::Ok) return status;
        if(!next.empty()) std::memcpy(output.data,next.data(),next.size());
        written=next.size();return Status::Ok;
    }
    Status deserialize_bare_exact(ByteView input,const BarePrimitiveProfile& rx,NativeData& target,
                                  OperationBudget& budget) const noexcept {
        if(!layout_) return Status::Precondition;
        if(!options_.rx) return Status::Unsupported;
        const auto& p=*options_.rx;
        if(p.endian!=rx.endian || p.version!=rx.version || p.max_bytes!=rx.max_bytes ||
            p.max_elements!=rx.max_elements) return Status::Unsupported;
        return decoder_.decode_exact(input,target,budget);
    }
    Status deserialize_bare_exact(ByteView input,const BarePrimitiveProfile& rx,BindingDataReference& ref,
                                  OperationBudget& budget) const noexcept {
        auto* root=std::get_if<BindingDataReference::Root>(&ref.owner_);
        return root?deserialize_bare_exact(input,rx,**root,budget):Status::Precondition;
    }
    // 현재 Core는 external write buffer가 없으므로 span 경로는 atomic copy이다.
    Status deserialize_bare_prefix(ByteView input,const BarePrimitiveProfile& rx,NativeData& target,
                                   OperationBudget& budget,std::size_t& consumed) const noexcept {
        if(!layout_)return Status::Precondition;
        if(!options_.rx)return Status::Unsupported;
        const auto& p=*options_.rx;
        if(p.endian!=rx.endian || p.version!=rx.version || p.max_bytes!=rx.max_bytes ||
            p.max_elements!=rx.max_elements)return Status::Unsupported;
        return decoder_.decode_bare_prefix(input,target,budget,consumed);
    }
    // 실제 framed 크기는 Core의 encapsulation/RTPS 종료 규칙으로 계산한다.
    Status framed_size(const NativeData& data,OperationBudget& budget,std::size_t& out) const noexcept {
        if(!layout_)return Status::Precondition;
        if(!options_.tx_frame)return Status::Unsupported;
        const auto context=frame_context(*options_.tx_frame);
        if(!context)return Status::Unsupported;
        std::size_t body=0;
        const auto st=size(data,budget,body);
        return st==Status::Ok?framed_extent(options_.tx.version,*context,body,options_.tx.max_bytes,out):st;
    }
    Status framed_maximum_size(OperationBudget& budget,GraphSizeBound& out) const noexcept {
        if(!layout_)return Status::Precondition;
        if(!options_.tx_frame)return Status::Unsupported;
        const auto context=frame_context(*options_.tx_frame);
        if(!context)return Status::Unsupported;
        GraphSizeBound bound;
        auto st=maximum_size(budget,bound);if(st!=Status::Ok)return st;
        if(bound.knowledge==GraphSizeBound::Knowledge::Exact){
            // 정렬된 frame 끝은 bare size에 단조이므로 달성 가능한 최대를 옮긴다.
            st=framed_extent(options_.tx.version,*context,bound.bytes,
                (std::numeric_limits<std::size_t>::max)(),bound.bytes);
            if(st!=Status::Ok)return st;
        }
        out=bound;return Status::Ok;
    }
    // 프레이밍 profile은 create에서 별도 승인한다. raw body 재사용으로
    // 정렬 원점은 body 시작 그대로 유지되고 출력 실패 시 caller 값 불변.
    Status serialize_framed(const NativeData& data,OperationBudget& budget,std::vector<std::uint8_t>& out) const noexcept {
        if(!layout_)return Status::Precondition;
        if(!options_.tx_frame)return Status::Unsupported;
        const auto context=frame_context(*options_.tx_frame);if(!context)return Status::Unsupported;
        try {
            std::vector<std::uint8_t> body;auto st=serialize(data,budget,body);if(st!=Status::Ok)return st;
            const auto& profile=options_.tx;
            std::size_t n=0;
            st=framed_extent(profile.version,*context,body.size(),profile.max_bytes,n);
            if(st!=Status::Ok)return st;
            st=budget.charge(1,0,n);if(st!=Status::Ok)return st;
            cdr::CdrBuffer buffer(profile.version,profile.endian,profile.max_bytes);
            if(!buffer.reserve_output(n) || !cdr::write_encapsulation(buffer,tx_encoding_,*context) ||
               !buffer.write_bytes(body.data(),body.size()))return Status::Error;
            if(*context==cdr::WireContext::RTPS && !cdr::finish_rtps_encapsulation(buffer))return Status::Error;
            if(buffer.input_size()!=n)return Status::Error;
            std::vector<std::uint8_t> next;if(!buffer.exchange_output(next))return Status::Error;
            out.swap(next);return Status::Ok;
        }catch(const std::bad_alloc&){return Status::NoMemory;}catch(...){return Status::Error;}
    }
    // 외부 transport가 확정한 frame extent만 사용한다. header 값으로
    // 임의의 다음 sample 경계를 추정하지 않는다.
    Status deserialize_framed_prefix(ByteView input,std::size_t frame_bytes,NativeData& target,
                                     OperationBudget& budget,std::size_t& consumed) const noexcept {
        if(!layout_)return Status::Precondition;
        if(!options_.rx || !options_.rx_frame)return Status::Unsupported;
        const auto context=frame_context(*options_.rx_frame);if(!context)return Status::Unsupported;
        if(!input.data || frame_bytes<4 || frame_bytes>input.size)return Status::Malformed;
        const auto a=reinterpret_cast<std::uintptr_t>(&consumed);
        const auto overlaps=[&](const void* data,std::size_t n)noexcept {
            const auto b=reinterpret_cast<std::uintptr_t>(data);
            return n && (a>=b?a-b<n:b-a<sizeof(consumed));
        };
        if(overlaps(input.data,input.size) || overlaps(&target,sizeof(target)) || overlaps(&budget,sizeof(budget)))
            return Status::InvalidArgument;
        if(frame_bytes>options_.rx->max_bytes)return Status::LimitExceeded;
        auto st=budget.charge(1,0,4);if(st!=Status::Ok)return st;
        cdr::Encapsulation header;
        if(!cdr::inspect_encapsulation(input.data,frame_bytes,*context,header))return Status::Malformed;
        if(header.version!=options_.rx->version || header.endian!=options_.rx->endian ||
           header.encoding!=rx_encoding_)return Status::Unsupported;
        // Table 60의 RTPS profile은 padding=0 표기인 경우에도 전체가 4-byte 정렬이어야 한다.
        if(*context==cdr::WireContext::RTPS && frame_bytes%4)return Status::Malformed;
        for(std::size_t i=frame_bytes-header.padding;i<frame_bytes;++i)if(input.data[i]!=0)return Status::Malformed;
        const auto body_bytes=frame_bytes-4-header.padding;
        st=decoder_.decode_exact({input.data+4,body_bytes},target,budget);
        if(st==Status::Ok)consumed=frame_bytes;
        return st;
    }
    Status deserialize_framed_exact(ByteView input,NativeData& target,OperationBudget& budget) const noexcept {
        std::size_t consumed=0;return deserialize_framed_prefix(input,input.size,target,budget,consumed);
    }
private:
    static Status framed_extent(cdr::CdrVersion version,cdr::WireContext context,
                                std::size_t body,std::size_t limit,std::size_t& out) noexcept {
        cdr::CdrSizeCalculator size(version,limit);
        if(!size.encapsulation() || !size.bytes(body) ||
           (context==cdr::WireContext::RTPS && !size.finish_rtps_encapsulation()))
            return Status::LimitExceeded;
        out=size.size();return Status::Ok;
    }
    static std::optional<cdr::WireContext> frame_context(SampleFraming f) noexcept {
        if(f==SampleFraming::CoreTable60)return cdr::WireContext::RTPS;
        if(f==SampleFraming::CoreTable39FourOctet)return cdr::WireContext::XTYPES;
        return std::nullopt;
    }
    static cdr::Encoding encoding(cdr::Extensibility ext,cdr::CdrVersion version) noexcept {
        if(ext==cdr::Extensibility::MUTABLE)return cdr::Encoding::PARAMETER_LIST;
        if(ext==cdr::Extensibility::APPENDABLE && version==cdr::CdrVersion::XCDR2)return cdr::Encoding::DELIMITED;
        return cdr::Encoding::PLAIN;
    }
    // SUP_COMMON facade는 이미 검증된 실행 옵션만 참조한다. 별도 설정 사본은 두지 않는다.
    friend class DynamicExecutionTypeSupport;
    cdr::Encoding tx_encoding_=cdr::Encoding::PLAIN,rx_encoding_=cdr::Encoding::PLAIN;
    ValueLayout layout_;
    DynamicSupportOptions options_{{cdr::Endianness::LITTLE,0,0},{},{0,0,0,0}};
    DynamicEncoder encoder_;
    DynamicDecoder decoder_;
};
} // namespace dds::xtypes::detail
