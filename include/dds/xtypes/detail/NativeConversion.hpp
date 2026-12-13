#pragma once

#include "NativeConversionPlan.hpp"
#include "NativeData.hpp"

namespace dds::xtypes::detail {

class NativeConversion final {
public:
    static Status execute(const NativeConversionPlan& plan,NativeData& target,const NativeData& source,
                          OperationBudget& budget) noexcept {
        if(!plan || &target==&source)return Status::InvalidArgument;
        ConstBoundAccess read;
        auto st=source.bind_read(plan.source(),read);if(st!=Status::Ok)return st;
        StagedWrite stage;
        st=target.begin_write(plan.target(),stage,budget);if(st!=Status::Ok)return st;
        try{
            for(const auto& step:*plan.steps()){
                ValueInput value{};
                st=step.source?read.read_slot(1,*step.source,value,budget):read.read_root_value(value,budget);
                if(st!=Status::Ok)return st;
                if(value.kind!=step.kind)return Status::Error;
                if(step.action==NativeConversionPlan::Action::CheckStringLength && step.target_bound && *step.target_bound){
                    const auto count=value.kind==Kind::String8?std::get<std::string>(value.scalar).size():
                        std::get<std::u16string>(value.scalar).size();
                    if(count>*step.target_bound){
                        // 데이터의 알려진 길이 위반에만 owner의 정책을 적용한다.
                        // 키, 예산, 할당, 바인딩 실패는 값으로 대체할 수 없다.
                        if(step.key || step.on_failure==TryConstruct::Discard)return Status::LimitExceeded;
                        if(step.on_failure==TryConstruct::UseDefault){
                            if(!step.member)return Status::Unsupported;
                            ValueSelector selector;
                            st=budget.charge(1,1,sizeof(decltype(selector.path)::value_type));
                            if(st!=Status::Ok)return st;
                            selector.path.emplace_back(MemberSelector{*step.member});
                            st=stage.clear(ClearMode::Value,selector,budget);if(st!=Status::Ok)return st;
                            continue;
                        }
                        if(step.on_failure!=TryConstruct::Trim)return Status::Unsupported;
                        st=budget.charge(4,0,0);if(st!=Status::Ok)return st;
                        trim(value,*step.target_bound);
                    }
                }
                st=step.target?stage.write_slot(1,*step.target,value,budget):stage.write_root_value(value,budget);
                if(st!=Status::Ok)return st;
            }
            // 같은 target allocator/stage에서 전체 검증과 단일 발행을 기존 경로로 수행한다.
            return stage.commit_checked(budget);
        }catch(const std::bad_alloc&){return Status::NoMemory;}
         catch(const std::length_error&){return Status::LimitExceeded;}
         catch(...){return Status::Error;}
    }

private:
    static void trim(ValueInput& value,std::size_t count) {
        if(value.kind==Kind::String8){
            auto& text=std::get<std::string>(value.scalar);
            // 이미 유효화한 UTF에서 뒤쪽 continuation을 자르지 않는다.
            while(count && (static_cast<unsigned char>(text[count])&0xc0u)==0x80u)--count;
            text.resize(count);
        }else{
            auto& text=std::get<std::u16string>(value.scalar);
            if(count && text[count]>=0xdc00u && text[count]<=0xdfffu)--count;
            text.resize(count);
        }
    }
};

} // namespace dds::xtypes::detail
