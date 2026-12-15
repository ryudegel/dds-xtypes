#pragma once
#include "DynamicTypeSupport.hpp"
#include "CanonicalKeyProjection.hpp"
#include <dds/xtypes/detail/NativeConversion.hpp>
#include <dds/xtypes/detail/TypeSupport.hpp>
#include <dds/xtypes/detail/TypeRegistry.hpp>

namespace dds::xtypes::detail {

// 공통 실행 인터페이스를 기존 DynamicTypeSupport의 동일 layout/codec 계획에 연결한다.
class DynamicExecutionTypeSupport final : public TypeSupport {
    // 이름과 local binding identity를 유지하되 실행 설정의 소유자는 execution 하나다.
    struct State {std::string name;DynamicTypeSupport execution;};
public:
    static Status create(std::string_view name,const TypeRef& type,const DynamicSupportOptions& options,
                         OperationBudget& budget,std::shared_ptr<const DynamicExecutionTypeSupport>& out) noexcept {
        if(name.empty()) return Status::InvalidArgument;
        DynamicTypeSupport execution;
        auto status=DynamicTypeSupport::create(type,options,budget,execution);
        if(status!=Status::Ok) return status;
        return make_bound(name,std::move(execution),budget,out);
    }

    static Status bind(std::string_view name,const BindingDataReference& data,const DynamicSupportOptions& options,
                       OperationBudget& budget,std::shared_ptr<const DynamicExecutionTypeSupport>& out,
                       OwnedSample& sample) noexcept {
        if(name.empty()) return Status::InvalidArgument;
        const auto* root=std::get_if<BindingDataReference::Root>(&data.owner_);
        if(!root || !*root) return Status::Precondition;
        DynamicTypeSupport execution;
        auto status=DynamicTypeSupport::bind(data,options,budget,execution);
        if(status!=Status::Ok) return status;
        std::shared_ptr<const DynamicExecutionTypeSupport> support;
        status=make_bound(name,std::move(execution),budget,support);
        if(status!=Status::Ok) return status;
        OwnedSample candidate;
        // 동일 DAT root의 소유 공유다. 별도 표본을 복제하거나 loan을 root로 승격하지 않는다.
        status=support->adopt_owned(*root,candidate);
        if(status!=Status::Ok) return status;
        sample=std::move(candidate);
        out=std::move(support);
        return Status::Ok;
    }

    std::string_view get_type_name() const noexcept override {return state_->name;}
    Status create_data(OperationBudget& budget,OwnedSample& out) const noexcept override {
        NativeData candidate;
        const auto status=state_->execution.create_sample(budget,candidate);
        if(status!=Status::Ok) return status;
        const auto work=budget.charge(1,1,sizeof(NativeData));
        if(work!=Status::Ok) return work;
        try {return adopt_owned(std::make_shared<NativeData>(std::move(candidate)),out);}
        catch(const std::bad_alloc&) {return Status::NoMemory;}
        catch(...) {return Status::Error;}
    }

    Status get(const ConstSampleRef& sample,const ValueSelector& selector,OperationBudget& budget,
               ValueInput& out) const noexcept {
        const auto pin=lock_sample(sample);
        const auto* native=static_cast<const NativeData*>(pin.get());
        return native?native->read(selector,out,budget):Status::Precondition;
    }
    Status set(const SampleRef& sample,const ValueSelector& selector,const ValueInput& input,
               OperationBudget& budget) const noexcept {
        const auto pin=lock_sample(sample);
        auto* native=static_cast<NativeData*>(pin.get());
        // 실제 selector·kind·권한 검증 및 변경은 기존 DAT storage에 위임한다.
        return native?native->write(selector,input,budget):Status::Precondition;
    }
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
    Status serialized_size(const ConstSampleRef& sample,OperationBudget& budget,std::size_t& out) const noexcept override {
        const auto pin=lock_sample(sample);
        const auto* native=static_cast<const NativeData*>(pin.get());
        if(!native) return Status::Precondition;
        return state_->execution.options_.tx_frame?state_->execution.framed_size(*native,budget,out)
                                       :state_->execution.size(*native,budget,out);
    }
    // 실제 송신 profile과 같은 framing을 선택하고 기존 graph proof의 Exact/Unknown/Unbounded를 보존한다.
    // 불완전한 profile이나 실패 예산은 caller result에 발행하지 않는다.
    Status maximum_serialized_size(OperationBudget& budget,GraphSizeBound& out) const noexcept {
        return state_->execution.options_.tx_frame?state_->execution.framed_maximum_size(budget,out)
                                       :state_->execution.maximum_size(budget,out);
    }
    // KeyHolder의 immutable projection은 한 번 준비하고 여러 표본에서 재사용한다.
    // DDS-XTypes 1.3 §7.6.8 canonical PLAIN_CDR2 BE 규칙은 TX/RX profile과 별개다.
    // byte_limit은 실행 scratch cap이지 선언 schema maximum을 제한하는 값이 아니다.
    Status bind_key_hash(std::size_t byte_limit,OperationBudget& budget,BoundKeyHash& out) const noexcept {
        const auto layout=state_->execution.layout();
        CanonicalKeyProjection projection;
        const auto ir=state_->execution.semantic_ir();
        auto st=ir?CanonicalKeyProjection::lower(ir,byte_limit,budget,projection):
            CanonicalKeyProjection::lower(layout,byte_limit,budget,projection);
        if(st!=Status::Ok)return st;
        return BoundKeyHash::bind(projection,layout,budget,out);
    }

    // 같은 support의 소유 표본 및 같은 layout에 prebind된 key만 실행한다.
    // 실패 시 기존 hash 출력은 보존한다.
    Status calculate_key_hash(const BoundKeyHash& binding,const ConstSampleRef& sample,
                              OperationBudget& budget,KeyHash& out) const noexcept {
        const auto pin=lock_sample(sample);
        const auto* native=static_cast<const NativeData*>(pin.get());
        if(!native || !binding)return Status::Precondition;
        if(!binding.matches_layout(state_->execution.layout()))return Status::InvalidArgument;
        return binding.calculate(*native,budget,out);
    }

    Status serialize(const ConstSampleRef& sample,OperationBudget& budget,
                     std::vector<std::uint8_t>& out) const noexcept override {
        const auto pin=lock_sample(sample);
        const auto* native=static_cast<const NativeData*>(pin.get());
        if(!native) return Status::Precondition;
        return state_->execution.options_.tx_frame?state_->execution.serialize_framed(*native,budget,out)
                                       :state_->execution.serialize(*native,budget,out);
    }
    Status data_to_string(const ConstSampleRef& sample,std::size_t max_chars,OperationBudget& budget,
                          std::string& out) const noexcept override {
        const auto pin=lock_sample(sample);
        const auto* native=static_cast<const NativeData*>(pin.get());
        return native?state_->execution.print_data(*native,max_chars,budget,out):Status::Precondition;
    }
    Status deserialize(ByteView bytes,const SampleRef& sample,OperationBudget& budget) const noexcept override {
        const auto pin=lock_sample(sample);
        auto* native=static_cast<NativeData*>(pin.get());
        if(!native) return Status::Precondition;
        if(state_->execution.options_.rx_frame) return state_->execution.deserialize_framed_exact(bytes,*native,budget);
        if(!state_->execution.options_.rx) return Status::Unsupported;
        return state_->execution.deserialize_bare_exact(bytes,*state_->execution.options_.rx,*native,budget);
    }
    static Status register_execution(TypeRegistry& registry,std::string_view name,
            const OrdinaryRegistrationEvidence& evidence,std::shared_ptr<const DynamicExecutionTypeSupport> support,
            OperationBudget& budget,RegistrationToken& out) noexcept {
        // 타입 이름·root hash만으로 실행을 부여하지 않는다. 실행 계획이 같은 native snapshot에 묶여야 한다.
        if(!support || !support->state_->execution.layout().model_type().same_snapshot(evidence.native()))
            return Status::Precondition;
        return registry.register_verified(name,evidence,std::move(support),budget,out);
    }
    Status copy_data(const ConstSampleRef& source,const SampleRef& target,OperationBudget& budget) const noexcept override {
        const auto source_pin=lock_sample(source);
        const auto target_pin=lock_sample(target);
        const auto* input=static_cast<const NativeData*>(source_pin.get());
        auto* output=static_cast<NativeData*>(target_pin.get());
        return input && output?output->copy_same_layout(*input,budget):Status::Precondition;
    }

    Status convert_from(const DynamicExecutionTypeSupport& source_support,const ConstSampleRef& source,
                        const SampleRef& target,OperationBudget& budget) const noexcept {
        const auto source_pin=source_support.lock_sample(source);
        const auto target_pin=lock_sample(target);
        const auto* native_source=static_cast<const NativeData*>(source_pin.get());
        auto* native_target=static_cast<NativeData*>(target_pin.get());
        if(!native_source || !native_target) return Status::Precondition;
        if(native_source==native_target) return Status::InvalidArgument;
        NativeConversionPlan plan;
        const auto planned=NativeConversionPlan::make(state_->execution.layout(),source_support.state_->execution.layout(),
            budget,plan);
        if(planned!=Status::Ok) return planned;
        // 동일 stage의 정책 판정/검증/commit으로 완성 전 대상 표본을 변경하지 않는다.
        return NativeConversion::execute(plan,*native_target,*native_source,budget);
    }
private:
    friend class CollectionTypeSupportConversion;
    friend class ScalarTypeSupportConversion;
    friend class StructureTypeSupportConversion;

    // Static 변환의 graph admission은 같은 immutable execution 설정을 사용한다.
    bool graph_enabled() const noexcept {return state_->execution.options_.graph;}

    static Status make_bound(std::string_view name,DynamicTypeSupport execution,
                             OperationBudget& budget,std::shared_ptr<const DynamicExecutionTypeSupport>& out) noexcept {
        const auto status=budget.charge(1,1,name.size());
        if(status!=Status::Ok) return status;
        try {
            auto state=std::make_shared<const State>(State{std::string(name),std::move(execution)});
            auto candidate=std::shared_ptr<const DynamicExecutionTypeSupport>(new DynamicExecutionTypeSupport(std::move(state)));
            out=std::move(candidate);
            return Status::Ok;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(...) {return Status::Error;}
    }
    explicit DynamicExecutionTypeSupport(std::shared_ptr<const State> state) noexcept:state_(std::move(state)) {}
    std::shared_ptr<const void> binding_identity() const noexcept override {return state_;}
    const std::shared_ptr<const State> state_;
};
} // namespace dds::xtypes::detail
