#pragma once
#include "StaticScalarCodec.hpp"
#include <dds/xtypes/detail/TypeSupport.hpp>

namespace dds::xtypes::detail {

// 검토된 직접 scalar만 지원하며 DynamicData나 새 Core 인스턴스를 만들지 않는다.
template<class T> class StaticTypeSupport final : public TypeSupport {
    static_assert(ReviewedStaticScalar<T>::supported,"reviewed static scalar required");
    struct State {std::string name;StaticScalarProfile profile;};
public:
    static Status create(std::string_view name,StaticScalarProfile profile,OperationBudget& budget,
                         std::shared_ptr<const StaticTypeSupport>& out) noexcept {
        if(name.empty()) return Status::InvalidArgument;
        std::size_t size=0;
        auto status=StaticScalarCodec<T>::size(T{},profile,budget,size);
        if(status!=Status::Ok) return status;
        status=budget.charge(1,1,name.size());
        if(status!=Status::Ok) return status;
        try {
            auto state=std::make_shared<const State>(State{std::string(name),profile});
            auto candidate=std::shared_ptr<const StaticTypeSupport>(new StaticTypeSupport(std::move(state)));
            out=std::move(candidate);
            return Status::Ok;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(...) {return Status::Error;}
    }
    std::string_view get_type_name() const noexcept override {return state_->name;}
    Status create_data(OperationBudget& budget,OwnedSample& out) const noexcept override {
        const auto work=budget.charge(1,1,sizeof(T));
        if(work!=Status::Ok) return work;
        try {return adopt_owned(std::make_shared<T>(),out);}
        catch(const std::bad_alloc&) {return Status::NoMemory;}
        catch(...) {return Status::Error;}
    }
    Status get(const ConstSampleRef& sample,OperationBudget& budget,T& out) const noexcept {
        const auto pin=lock_sample(sample);
        const auto* value=static_cast<const T*>(pin.get());
        if(!value) return Status::Precondition;
        const auto status=budget.charge(1,1,sizeof(T));
        if(status==Status::Ok) out=*value;
        return status;
    }
    Status set(const SampleRef& sample,T input,OperationBudget& budget) const noexcept {
        const auto pin=lock_sample(sample);
        auto* value=static_cast<T*>(pin.get());
        if(!value) return Status::Precondition;
        const auto status=budget.charge(1,1,sizeof(T));
        // 검토된 scalar 대입에는 별도 실패 단계가 없으며 예산 실패 전 원본을 유지한다.
        if(status==Status::Ok) *value=input;
        return status;
    }
    Status serialized_size(const ConstSampleRef& sample,OperationBudget& budget,std::size_t& out) const noexcept override {
        const auto pin=lock_sample(sample);
        const auto* value=static_cast<const T*>(pin.get());
        return value?StaticScalarCodec<T>::size(*value,state_->profile,budget,out):Status::Precondition;
    }
    Status serialize(const ConstSampleRef& sample,OperationBudget& budget,
                     std::vector<std::uint8_t>& out) const noexcept override {
        const auto pin=lock_sample(sample);
        const auto* value=static_cast<const T*>(pin.get());
        return value?StaticScalarCodec<T>::encode_atomic(*value,state_->profile,budget,out):Status::Precondition;
    }
    Status deserialize(ByteView bytes,const SampleRef& sample,OperationBudget& budget) const noexcept override {
        const auto pin=lock_sample(sample);
        auto* value=static_cast<T*>(pin.get());
        return value?StaticScalarCodec<T>::decode_bare_exact(bytes,state_->profile,*value,budget):Status::Precondition;
    }
private:
    explicit StaticTypeSupport(std::shared_ptr<const State> state) noexcept:state_(std::move(state)) {}
    std::shared_ptr<const void> binding_identity() const noexcept override {return state_;}
    const std::shared_ptr<const State> state_;
};
} // namespace dds::xtypes::detail
