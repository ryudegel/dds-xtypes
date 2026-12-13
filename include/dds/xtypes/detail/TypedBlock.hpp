#pragma once
#include "FixedScalarStorage.hpp"
#include "TypedCollectionReadStorage.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <variant>

namespace dds::xtypes::detail {

/**
 * @brief 공통 NativeData 내부의 정확한 폭을 가진 연속 primitive 저장 블록.
 * @note 첫 구현 범위는 Boolean(0/1 octet) 및 Int32이다.
 *       기존 typed collection 벡터/allocator를 사용하되 별도 ReadLease 권한은 만들지 않는다.
 *       NativeData가 모든 접근과 수명을 통제하며 raw pointer를 외부에 발행하지 않는다.
 */
class TypedBlock final {
public:
    using BooleanValues=TypedCollectionValues<std::uint8_t>;
    using Int32Values=TypedCollectionValues<std::int32_t>;

    TypedBlock(TypeRef declared,TypeRef resolved,bool fixed,std::uint64_t limit,
               const SampleStorageAllocator<std::byte>& account)
        : declared_(std::move(declared)),resolved_(std::move(resolved)),
          kind_(binding_kind(resolved_.spec())),fixed_(fixed),limit_(limit) {
        if (kind_==Kind::Boolean) values_.emplace<BooleanValues>(SampleStorageAllocator<std::uint8_t>(account));
        else if (kind_==Kind::Int32) values_.emplace<Int32Values>(SampleStorageAllocator<std::int32_t>(account));
        else throw std::invalid_argument("unsupported typed block");
    }
    TypedBlock(const TypedBlock&)=delete;
    TypedBlock& operator=(const TypedBlock&)=delete;

    Kind element_kind() const noexcept { return kind_; }
    std::size_t size() const noexcept {
        return kind_==Kind::Boolean?std::get<BooleanValues>(values_).size():std::get<Int32Values>(values_).size();
    }

    // 고정 배열만 최초에 전체 extent를 생성한다. Sequence는 비어 있는 값으로 시작한다.
    Status initialize(OperationBudget& budget) noexcept {
        return fixed_?resize_impl(limit_,budget):Status::Ok;
    }
    Status resize(std::uint64_t count,OperationBudget& budget) noexcept {
        if (fixed_) return Status::Unsupported;
        return resize_impl(count,budget);
    }

    // 정확한 원소 종류와 범위를 검증하고 성공 시 trivial 값을 대입한다.
    Status write(std::uint64_t index,Kind kind,const ScalarValue& input,OperationBudget& budget) noexcept {
        if (index>=size()) return Status::NotFound;
        FixedScalarValue candidate;
        const auto valid=FixedScalarStorage::prepare(resolved_.spec(),kind,input,budget,candidate);
        if (valid!=Status::Ok) return valid;
        const auto pos=static_cast<std::size_t>(index);
        if (kind_==Kind::Boolean)
            std::get<BooleanValues>(values_)[pos]=static_cast<std::uint8_t>(std::get<bool>(candidate));
        else
            std::get<Int32Values>(values_)[pos]=static_cast<std::int32_t>(std::get<std::int64_t>(candidate));
        return Status::Ok;
    }

    Status read(std::uint64_t index,ScalarValue& out,OperationBudget& budget) const noexcept {
        if (index>=size()) return Status::NotFound;
        const auto charged=budget.charge(1,1,width());
        if (charged!=Status::Ok) return charged;
        out=value_at(static_cast<std::size_t>(index));
        return Status::Ok;
    }

    // 미발행 새 블록으로만 복제한다. 중간 variant 원소 목록을 생성하지 않는다.
    Status clone_from(const TypedBlock& source,OperationBudget& budget) noexcept {
        if (!declared_.same_snapshot(source.declared_) || fixed_!=source.fixed_ ||
            limit_!=source.limit_ || size()!=0) return Status::Precondition;
        const auto count=source.size();
        if (count>limit_ || (fixed_ && count!=limit_)) return Status::Error;
        const auto debit=charge_elements(count,0,budget);
        if (debit!=Status::Ok) return debit;
        try {
            if (kind_==Kind::Boolean) {
                const auto& old=std::get<BooleanValues>(source.values_);
                std::get<BooleanValues>(values_).assign(old.begin(),old.end());
            } else {
                const auto& old=std::get<Int32Values>(source.values_);
                std::get<Int32Values>(values_).assign(old.begin(),old.end());
            }
            return Status::Ok;
        } catch (const std::length_error&) { return Status::LimitExceeded; }
          catch (const std::bad_alloc&) { return Status::NoMemory; }
          catch (...) { return Status::Error; }
    }

private:
    friend class NativeData;
    // 검증/차감이 끝난 owning 결과의 구성에만 사용한다. 인덱스는 호출자가 검사한다.
    ScalarValue value_at(std::size_t pos) const noexcept {
        if (kind_==Kind::Boolean) return std::get<BooleanValues>(values_)[pos]!=0;
        return std::int64_t{std::get<Int32Values>(values_)[pos]};
    }
    std::size_t width() const noexcept { return kind_==Kind::Boolean?1:sizeof(std::int32_t); }
    Status charge_elements(std::size_t count,std::size_t relocation,OperationBudget& budget) const noexcept {
        const auto max=(std::numeric_limits<std::size_t>::max)();
        if (relocation>max-count) return Status::BudgetExceeded;
        const auto work=count+relocation;
        if (work==max || work>max/width()) return Status::BudgetExceeded;
        return budget.charge(1+work,work,work*width());
    }
    template<class Vector,class Value>
    Status grow(Vector& values,std::size_t count,Value initial,OperationBudget& budget) noexcept {
        if (count>values.max_size()) return Status::LimitExceeded;
        const auto old=values.size();
        // trivial vector resize의 strong guarantee를 사용한다. 재할당 시 기존 원소 이동도 차감.
        const auto charged=charge_elements(count-old,count>values.capacity()?old:0,budget);
        if (charged!=Status::Ok) return charged;
        try {
            values.resize(count,initial);
            return Status::Ok;
        } catch (const std::length_error&) { return Status::LimitExceeded; }
          catch (const std::bad_alloc&) { return Status::NoMemory; }
          catch (...) { return Status::Error; }
    }
    Status resize_impl(std::uint64_t count,OperationBudget& budget) noexcept {
        if (count>limit_ || count>(std::numeric_limits<std::size_t>::max)())
            return Status::LimitExceeded;
        const auto n=static_cast<std::size_t>(count),old=size();
        if (n<=old) {
            const auto charged=charge_elements(old-n,0,budget);
            if (charged!=Status::Ok) return charged;
            // primitive 축소는 추가 할당 및 실패 가능한 원소 소멸이 없다.
            if (kind_==Kind::Boolean) std::get<BooleanValues>(values_).resize(n);
            else std::get<Int32Values>(values_).resize(n);
            return Status::Ok;
        }
        // 새 원소에만 선언 alias 기본값을 적용한다. 기존 값은 보존한다.
        FixedScalarValue initial;
        const auto prepared=FixedScalarStorage::default_value(declared_,resolved_.spec(),budget,initial);
        if (prepared!=Status::Ok) return prepared;
        if (kind_==Kind::Boolean)
            return grow(std::get<BooleanValues>(values_),n,static_cast<std::uint8_t>(std::get<bool>(initial)),budget);
        return grow(std::get<Int32Values>(values_),n,static_cast<std::int32_t>(std::get<std::int64_t>(initial)),budget);
    }

    TypeRef declared_,resolved_;
    Kind kind_;
    bool fixed_;
    std::uint64_t limit_;
    std::variant<std::monostate,BooleanValues,Int32Values> values_;
};
} // namespace dds::xtypes::detail
