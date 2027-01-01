// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "DynamicCodec.hpp"
#include "ScalarPrint.hpp"
#include "CanonicalKeyProjection.hpp"
#include <dds/xtypes/detail/NativeConversion.hpp>
#include <dds/xtypes/detail/TypeSupport.hpp>
#include <dds/xtypes/detail/TypeRegistry.hpp>
#include <dds/cdr/Encapsulation.h>
#include <dds/xtypes/detail/BindingDataReference.hpp>
#include <cstring>
#include <type_traits>
#include <utility>

namespace dds::xtypes::detail {
/**
 * @brief 공통 DynamicTypeSupport 실행 및 기존 PSM bare API.
 * @note TX와 하나의 명시 RX profile을 독립 prebind한다. 이름 없는 PSM handle은
 *       native codec만 제공하며 등록/OwnedSample binding identity를 발행하지 않는다.
 */
struct DynamicSupportOptions {
    BarePrimitiveProfile tx;
    std::optional<BarePrimitiveProfile> rx;
    DataAccessLimits limits;
    // 기존 제한된 실행 경로와 명시 graph profile을 구분한다.
    bool graph=false;
    cdr::Xcdr2MapProfile tx_map=cdr::Xcdr2MapProfile::XTYPES_1_3_PRINTED;
    cdr::Xcdr2MapProfile rx_map=cdr::Xcdr2MapProfile::XTYPES_1_3_PRINTED;
    std::optional<SampleFraming> tx_frame={},rx_frame={};
    // Optional canonical scratch cap, independent of the sample TX profile.
    std::size_t key_hash_byte_limit=0;
};

class SizeProof final {
    friend class DynamicTypeSupport;
    SerializationIR ir_;
    ValidatedProfile profile_;
    SampleSizeBound maximum_;
public:
    SizeProof() noexcept=default;
    explicit operator bool() const noexcept {return bool(ir_) && bool(profile_);}
    SerializationIR ir() const noexcept {return ir_;}
    ValidatedProfile profile() const noexcept {return profile_;}
    SampleSizeBound maximum() const noexcept {return maximum_;}
};

class DynamicTypeSupport final : public TypeSupport {
    struct State {
        std::string name;
        cdr::Encoding tx_encoding_=cdr::Encoding::PLAIN,rx_encoding_=cdr::Encoding::PLAIN;
        ValueLayout layout_;
        DynamicSupportOptions options_{{cdr::Endianness::LITTLE,0,0},{},{0,0,0,0}};
        DynamicEncoder encoder_;
        BoundKeyHash key_;
        DynamicDecoder decoder_;
    };
public:
    // Explicit writer layout and reader layout. No TX profile or type-name
    // fallback is used to infer how incoming bytes should be decoded.
    class DecodePolicy;
    class ReceivePlan final {
        friend class DecodePolicy;
        Status decode_body(ByteView,NativeData&,OperationBudget&) const noexcept;
    public:
        static Status bind(const ValueLayout& writer,const ValueLayout& reader,
                           const DynamicSupportOptions& receive,OperationBudget& budget,ReceivePlan& out) noexcept;
        Status decode_exact(ByteView input,NativeData& target,OperationBudget& budget) const noexcept;
    private:
        ValueLayout writer_,reader_;
        DataAccessLimits scratch_limits_{};
        BarePrimitiveProfile rx_{};
        std::optional<cdr::WireContext> context_;
        cdr::Encoding encoding_=cdr::Encoding::PLAIN;
        DynamicDecoder decoder_;
        NativeConversionPlan conversion_;
    };

    // One caller-owned plan per matched writer/reader. The reader binding
    // fixes the limits, map policy, representation and framing. No sample,
    // mutable scratch or per-call budget is retained across decodes.
    // Publish after preparation. Concurrent reads require separate samples
    // and budgets. Synchronize replacement and destruction with all readers.
    class MatchedReceive final {
        friend class DynamicTypeSupport;
        std::weak_ptr<const State> binding_;
        std::uint64_t writer_id_=0;
        ReceivePlan plan_;
    };

    struct ReceiveProfile {
        BarePrimitiveProfile body;
        cdr::Xcdr2MapProfile map=cdr::Xcdr2MapProfile::XTYPES_1_3_PRINTED;
    };
    // One explicit framing edition per writer. Empty lists disable that path.
    class DecodePolicy final {
        struct Entry {ReceivePlan plan; cdr::Xcdr2MapProfile map;};
        std::vector<Entry> bare_,framed_;
    public:
        static Status bind(const ValueLayout& writer,const ValueLayout& reader,const DataAccessLimits& limits,
                           const std::vector<ReceiveProfile>& bare,const std::vector<ReceiveProfile>& framed,
                           SampleFraming framing,OperationBudget& budget,DecodePolicy& out) noexcept;
        Status validate_decode_policy(const ValidatedProfile&) const noexcept;
        Status decode_bare_exact(ByteView,const ReceiveProfile&,NativeData&,OperationBudget&) const noexcept;
        Status decode_framed_exact(ByteView,NativeData&,OperationBudget&) const noexcept;
    };

    DynamicTypeSupport() noexcept=default;
    using TypeSupport::serialize_into;

    static Status create(const TypeRef& type,const DynamicSupportOptions& options,
                         OperationBudget& budget,DynamicTypeSupport& out) noexcept;
    static Status create(const ValueLayout& layout,const DynamicSupportOptions& options,
                         OperationBudget& budget,DynamicTypeSupport& out) noexcept;
    static Status create(std::string_view name,const TypeRef& type,const DynamicSupportOptions& options,
                         OperationBudget& budget,std::shared_ptr<const DynamicTypeSupport>& out) noexcept;
    static Status bind(std::string_view name,const BindingDataReference& data,const DynamicSupportOptions& options,
                       OperationBudget& budget,std::shared_ptr<const DynamicTypeSupport>& out,
                       OwnedSample& sample) noexcept;
    explicit operator bool() const noexcept {return bool(state_);}
    ValueLayout layout() const noexcept;
    SerializationIR semantic_ir() const noexcept;
    Status create_sample(OperationBudget& budget,NativeData& out) const noexcept;
    Status create_sample(OperationBudget& budget,BindingDataReference& out) const noexcept;
    // 이미 PSM에서 생성한 표본의 immutable layout을 재사용한다.
    static Status bind(const BindingDataReference& ref,const DynamicSupportOptions& options,
                       OperationBudget& budget,DynamicTypeSupport& out) noexcept;
    Status maximum_size(OperationBudget& budget,GraphSizeBound& out) const noexcept;
    Status size(const NativeData& data,OperationBudget& budget,std::size_t& out) const noexcept;
    // root 스칼라·문자열 및 검토된 typed collection을 CDR 인코딩 없이 진단한다.
    using TypeSupport::print_data;
    Status print_data(const NativeData& data,std::size_t max_chars,OperationBudget& budget,
                      std::string& out) const noexcept;
private:
    static Status resolve_print_node(const std::vector<LayoutNode>& nodes,std::uint32_t& index,
                                     OperationBudget& budget) noexcept;

    // root에서 한 후보만 만들고 중첩은 bound access와 후보를 공유한다.
    Status print_structure(const ConstBoundAccess& access,std::uint32_t node,std::size_t max_chars,
                           OperationBudget& budget,std::string& out) const noexcept;

    // 선언 slot과 실제 child instance를 함께 추적한다. 호출자 depth와 고정 stack 한도를 적용한다.
    Status append_structure(const ConstBoundAccess& access,std::uint64_t instance,std::uint32_t node,
                            std::size_t depth,std::size_t max_chars,OperationBudget& budget,
                            std::string& candidate) const noexcept;

    // root text와 같은 UTF·escape를 구조체의 단일 후보에 붙인다.
    static Status append_checked_field(const ValueInput& value,Kind kind,std::string& candidate,
                                       std::size_t max_chars,OperationBudget& budget) noexcept;

    static bool diagnostic_signed(Kind kind) noexcept;

    static bool diagnostic_number(Kind kind) noexcept;

    // 선언 Kind가 정한 canonical DAT 대안만 locale-independent formatter에 전달한다.
    static Status append_checked_element(const ValueInput& value,Kind kind,std::string& candidate,
                                         std::size_t max_chars,OperationBudget& budget) noexcept;

    static Status diagnostic_collection_kind(const std::vector<LayoutNode>& nodes,const LayoutNode& collection,
                                             OperationBudget& budget,Kind& out) noexcept;

    static Status print_collection(const ConstBoundAccess& access,Kind kind,std::size_t max_chars,
                                   OperationBudget& budget,std::string& out) noexcept;

    static Status append_collection(const ConstBoundAccess& access,std::uint64_t instance,Kind kind,
                                    std::size_t max_chars,OperationBudget& budget,std::string& candidate,
                                    bool depth_entered=false) noexcept;

public:
    Status serialize(const NativeData& data,OperationBudget& budget,std::vector<std::uint8_t>& out) const noexcept;
    Status serialize(const BindingDataReference& ref,OperationBudget& budget,std::vector<std::uint8_t>& out) const noexcept;
    // 전체 결과를 검증하고 caller span에 복사하므로 실패 시 span은 불변.
    // span은 written, budget 및 sample 객체와 겹치면 안 된다. 중첩 시 아무것도 쓰지 않는다.
    Status serialize_into(const NativeData& data,MutableByteView output,OperationBudget& budget,
                          std::size_t& written) const noexcept;
    Status deserialize_bare_exact(ByteView input,const BarePrimitiveProfile& rx,NativeData& target,
                                  OperationBudget& budget) const noexcept;
    Status deserialize_bare_exact(ByteView input,const BarePrimitiveProfile& rx,BindingDataReference& ref,
                                  OperationBudget& budget) const noexcept;
    // 현재 Core는 external write buffer가 없으므로 span 경로는 atomic copy이다.
    Status deserialize_bare_prefix(ByteView input,const BarePrimitiveProfile& rx,NativeData& target,
                                   OperationBudget& budget,std::size_t& consumed) const noexcept;
    // 실제 framed 크기는 Core의 encapsulation/RTPS 종료 규칙으로 계산한다.
    Status framed_size(const NativeData& data,OperationBudget& budget,std::size_t& out) const noexcept;
    Status framed_maximum_size(OperationBudget& budget,GraphSizeBound& out) const noexcept;
    // 프레이밍 profile은 create에서 별도 승인한다. raw body 재사용으로
    // 정렬 원점은 body 시작 그대로 유지되고 출력 실패 시 caller 값 불변.
    Status serialize_framed(const NativeData& data,OperationBudget& budget,std::vector<std::uint8_t>& out) const noexcept;
    Status serialize_framed(const BindingDataReference& ref,OperationBudget& budget,
                            std::vector<std::uint8_t>& out) const noexcept;
    // 외부 transport가 확정한 frame extent만 사용한다. header 값으로
    // 임의의 다음 sample 경계를 추정하지 않는다.
    Status deserialize_framed_prefix(ByteView input,std::size_t frame_bytes,NativeData& target,
                                     OperationBudget& budget,std::size_t& consumed) const noexcept;
    Status deserialize_framed_exact(ByteView input,NativeData& target,OperationBudget& budget) const noexcept;
    Status deserialize_framed_exact(ByteView input,BindingDataReference& ref,OperationBudget& budget) const noexcept;
private:
    Status decode_frame(ByteView,cdr::WireContext,NativeData&,OperationBudget&) const noexcept;
    static std::optional<cdr::WireContext> frame_context(SampleFraming f) noexcept;
    static cdr::Encoding encoding(cdr::Extensibility ext,cdr::CdrVersion version) noexcept;

public:
    Status is_keyed(bool& out) const noexcept override;
    std::string_view get_type_name() const noexcept override;
    Status create_data(OperationBudget& budget,OwnedSample& out) const noexcept override;

    Status get(const ConstSampleRef& sample,const ValueSelector& selector,OperationBudget& budget,
               ValueInput& out) const noexcept;
    Status set(const SampleRef& sample,const ValueSelector& selector,const ValueInput& input,
               OperationBudget& budget) const noexcept;
    // typed root text를 같은 binding의 DAT에서 읽고 owning 후보만 외부에 발행한다.
    template<class Char>
    Status get_text(const ConstSampleRef& sample,OperationBudget& budget,
                    std::basic_string<Char>& out) const noexcept {
        static_assert(std::is_same_v<Char,char> || std::is_same_v<Char,char16_t>);
        ValueInput value{};
        const auto status=get(sample,{},budget,value);
        if(status!=Status::Ok)return status;
        constexpr auto kind=std::is_same_v<Char,char>?Kind::String8:Kind::String16;
        if(value.kind!=kind)return Status::InvalidArgument;
        auto* text=std::get_if<std::basic_string<Char>>(&value.scalar);
        if(!text)return Status::Error;
        out.swap(*text);
        return Status::Ok;
    }

    // 동기 view를 DAT allocator에 바로 복사한다. 중간 std::string/ValueInput 사본을 만들지 않는다.
    template<class Char>
    Status set_text(const SampleRef& sample,std::basic_string_view<Char> input,
                    OperationBudget& budget) const noexcept {
        const auto pin=lock_sample(sample);
        auto* native=static_cast<NativeData*>(pin.get());
        return native?native->write_root_text(input,budget):Status::Precondition;
    }
    Status serialized_size(const ConstSampleRef& sample,OperationBudget& budget,std::size_t& out) const noexcept override;
    // 실제 송신 profile과 같은 framing을 선택하고 기존 graph proof의 Exact/Unknown/Unbounded를 보존한다.
    // 불완전한 profile이나 실패 예산은 caller result에 발행하지 않는다.
    // Store only a weak reference. A call pins the caller's shared object.
    Status borrow_sample(const std::shared_ptr<const NativeData>& sample,ConstSampleRef& out) const noexcept {
        if(!sample || !*sample || sample->layout().identity()!=layout().identity())return Status::Precondition;
        return borrow_shared(sample,out);
    }
    Status borrow_sample(const std::shared_ptr<NativeData>& sample,SampleRef& out) const noexcept {
        if(!sample || !*sample || sample->layout().identity()!=layout().identity())return Status::Precondition;
        return borrow_shared(sample,out);
    }
    Status borrow_sample(const std::shared_ptr<NativeData>& sample,ConstSampleRef& out) const noexcept {
        const std::shared_ptr<const NativeData> owner=sample;
        return borrow_sample(owner,out);
    }
    Status borrow_sample(std::shared_ptr<NativeData>&&,ConstSampleRef&) const=delete;
    Status borrow_sample(const NativeData&&,ConstSampleRef&) const=delete;
    Status borrow_sample(NativeData&&,SampleRef&) const=delete;
    Status borrow_sample(const std::shared_ptr<const NativeData>&&,ConstSampleRef&) const=delete;
    Status borrow_sample(std::shared_ptr<NativeData>&&,SampleRef&) const=delete;

    Status get_profile(ValidatedProfile& out) const noexcept override;
    TypeRef type() const noexcept {return layout().model_type();}
    ValidatedProfile profile() const noexcept {
        ValidatedProfile result;
        (void)get_profile(result);
        return result;
    }
    Status get_receive_profile(ValidatedProfile& out) const noexcept;
    Status prove_size(OperationBudget& budget,SizeProof& out) const noexcept;
    Status get_serialized_sample_max_size(OperationBudget& budget,SampleSizeBound& out) const noexcept override {
        return maximum_serialized_size(budget,out);
    }
    Status maximum_serialized_size(OperationBudget& budget,GraphSizeBound& out) const noexcept;
    // KeyHolder의 immutable projection은 한 번 준비하고 여러 표본에서 재사용한다.
    // DDS-XTypes 1.3 §7.6.8 canonical PLAIN_CDR2 BE 규칙은 TX/RX profile과 별개다.
    // byte_limit은 실행 scratch cap이지 선언 schema maximum을 제한하는 값이 아니다.
    Status get_key_hash(const ConstSampleRef&,OperationBudget&,KeyHash&) const noexcept override;
    Status bind_key_hash(std::size_t byte_limit,OperationBudget& budget,BoundKeyHash& out) const noexcept;

    // 같은 support의 소유 표본 및 같은 layout에 prebind된 key만 실행한다.
    // 실패 시 기존 hash 출력은 보존한다.
    Status calculate_key_hash(const BoundKeyHash& binding,const ConstSampleRef& sample,
                              OperationBudget& budget,KeyHash& out) const noexcept;

    Status serialize(const ConstSampleRef& sample,OperationBudget& budget,
                     std::vector<std::uint8_t>& out) const noexcept override;
    Status data_to_string(const ConstSampleRef& sample,std::size_t max_chars,OperationBudget& budget,
                          std::string& out) const noexcept override;
    // Opt-in for named reader bindings. Preparation pays the normal bind
    // budget once; each decode still pays the full per-sample work.
    Status prepare_receive_from(const ValueLayout& writer,OperationBudget& budget,
            MatchedReceive& out) const noexcept {
        if(!writer)return Status::InvalidArgument;
        if(!state_ || state_->name.empty())return Status::Precondition;
        if(!state_->options_.rx)return Status::Unsupported;
        MatchedReceive next;
        next.binding_=state_;
        next.writer_id_=writer.identity();
        if(next.writer_id_!=state_->layout_.identity()){
            const auto st=ReceivePlan::bind(writer,state_->layout_,state_->options_,budget,next.plan_);
            if(st!=Status::Ok)return st;
        }
        static_assert(std::is_nothrow_move_assignable_v<MatchedReceive>);
        out=std::move(next);
        return Status::Ok;
    }

    Status deserialize_matched(const MatchedReceive& match,const ValueLayout& writer,
            ByteView bytes,const SampleRef& sample,OperationBudget& budget) const noexcept {
        if(!writer)return Status::InvalidArgument;
        // Separate equal-looking bindings may have different policy or limits.
        if(!state_ || match.writer_id_!=writer.identity() ||
           !owner_matches(state_,match.binding_.lock()))return Status::Precondition;
        if(writer.identity()==state_->layout_.identity())return deserialize(bytes,sample,budget);
        const auto pin=lock_sample(sample);
        auto* native=static_cast<NativeData*>(pin.get());
        return native?match.plan_.decode_exact(bytes,*native,budget):Status::Precondition;
    }

    Status deserialize_from(const ValueLayout& writer,ByteView bytes,const SampleRef& sample,
                            OperationBudget& budget) const noexcept;
    Status deserialize(ByteView bytes,const SampleRef& sample,OperationBudget& budget) const noexcept override;
    static Status register_support_batch(TypeRegistry& registry,
            const std::vector<RegistrationRequest>& requests,
            const std::vector<std::shared_ptr<const DynamicTypeSupport>>& supports,
            OperationBudget& budget,std::vector<RegistrationToken>& out) noexcept;
    static Status register_execution(TypeRegistry& registry,std::string_view name,
            const OrdinaryRegistrationEvidence& evidence,std::shared_ptr<const DynamicTypeSupport> support,
            OperationBudget& budget,RegistrationToken& out) noexcept;
    Status copy_data(const ConstSampleRef& source,const SampleRef& target,OperationBudget& budget) const noexcept override;

    Status convert_from(const DynamicTypeSupport& source_support,const ConstSampleRef& source,
                        const SampleRef& target,OperationBudget& budget) const noexcept;
private:
    friend class CollectionTypeSupportConversion;
    friend class ScalarTypeSupportConversion;
    friend class StructureTypeSupportConversion;
    Status bound_profile(bool receive,ValidatedProfile& out) const noexcept;
    bool graph_enabled() const noexcept;
    // PSM owner는 호출 내내 안정되어야 한다. root만 빌리고 loan 승격/추가 refcount는 없다.
    static const std::shared_ptr<NativeData>* owning_root(const BindingDataReference& ref) noexcept;
    static Status bind_graph_receive(const ValueLayout& writer,const DynamicSupportOptions& options,
            const WirePlan* prepared_tx,OperationBudget& budget,DynamicDecoder& decoder,cdr::Encoding& expected) noexcept;
    static Status prepare(const ValueLayout& layout,const DynamicSupportOptions& options,
                          OperationBudget& budget,State& next) noexcept;
    static Status make_state(std::string_view name,const ValueLayout& layout,const DynamicSupportOptions& options,
                             OperationBudget& budget,std::shared_ptr<const State>& out) noexcept;
    static Status make_bound(std::string_view name,const ValueLayout& layout,const DynamicSupportOptions& options,
                             OperationBudget& budget,std::shared_ptr<const DynamicTypeSupport>& out) noexcept;
    explicit DynamicTypeSupport(std::shared_ptr<const State> state) noexcept;
    // bare PSM handle에는 공통 표본/등록 권한을 부여하지 않는다.
    std::shared_ptr<const void> binding_identity() const noexcept override;
    std::shared_ptr<const State> state_;
};
// 기존 내부/설치 소비자의 소스 호환용 이름. 별도 실행 클래스나 상태가 아니다.
using DynamicExecutionTypeSupport=DynamicTypeSupport;
} // namespace dds::xtypes::detail
