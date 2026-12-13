#pragma once
#include "DynamicCodec.hpp"
#include <dds/xtypes/detail/BindingDataReference.hpp>
#include <cstring>

namespace dds::xtypes::detail {
/**
 * @brief 현재 DYN 실행 범위의 내부 DynamicTypeSupport composition.
 * @note SUP_COMMON TypeSupport vtable/등록/TypeIdentifier/KeyHash는 아직 미완.
 *       TX와 하나의 명시 bare RX profile을 독립 prebind한다.
 */
struct DynamicSupportOptions {
    BarePrimitiveProfile tx;
    std::optional<BarePrimitiveProfile> rx;
    DataAccessLimits limits;
    // 기존 제한된 실행 경로와 명시 graph profile을 구분한다.
    bool graph=false;
    cdr::Xcdr2MapProfile tx_map=cdr::Xcdr2MapProfile::XTYPES_1_3_PRINTED;
    cdr::Xcdr2MapProfile rx_map=cdr::Xcdr2MapProfile::XTYPES_1_3_PRINTED;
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
        // 명시 root kind dispatch. 지원 실패를 다른 profile로 fallback하지 않는다.
        if(options.graph) {
            WirePlan plan;
            status=WirePlan::compile(layout,options.tx,options.tx_map,budget,plan);if(status!=Status::Ok) return status;
            status=DynamicEncoder::bind(plan,layout,budget,next.encoder_);if(status!=Status::Ok) return status;
            if(options.rx) {
                WirePlan rx;
                status=WirePlan::compile(layout,*options.rx,options.rx_map,budget,rx);if(status!=Status::Ok) return status;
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
    Status size(const NativeData& data,OperationBudget& budget,std::size_t& out) const noexcept {
        return encoder_.size(data,budget,out);
    }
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
        std::vector<std::uint8_t> next;
        auto status=serialize(data,budget,next);
        if(status!=Status::Ok) return status;
        if(next.size()>output.size) return Status::LimitExceeded;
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
private:
    ValueLayout layout_;
    DynamicSupportOptions options_{{cdr::Endianness::LITTLE,0,0},{},{0,0,0,0}};
    DynamicEncoder encoder_;
    DynamicDecoder decoder_;
};
} // namespace dds::xtypes::detail
