#pragma once
#include "FixedScalarStorage.hpp"
#include "TypedCollectionReadStorage.hpp"
#include <cstddef>
#include <cstdint>
#include <exception>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <variant>

namespace dds::xtypes::detail {

/**
 * @brief NativeData 내부의 정확한 폭을 갖는 연속 고정 스칼라 저장 블록.
 * @note Boolean은 canonical uint8_t, Char8/16은 unsigned code unit,
 *       Enum/Bitmask는 선언 holder 폭, Float128은 canonical 16-byte bits로 저장한다.
 *       각 원소는 variant가 아니라 하나의 선택된 typed vector에 저장된다.
 *       기존 allocator를 재사용하며 별도 legacy ReadLease 권한은 만들지 않는다.
 */
class TypedBlock final {
    template<class T> using Values=TypedCollectionValues<T>;
public:
    using BooleanValues=Values<std::uint8_t>;
    using Int32Values=Values<std::int32_t>;

    TypedBlock(TypeRef declared,TypeRef resolved,bool fixed,std::uint64_t limit,
               const SampleStorageAllocator<std::byte>& account)
        : declared_(std::move(declared)),resolved_(std::move(resolved)),
          kind_(binding_kind(resolved_.spec())),fixed_(fixed),limit_(limit) {
        const auto bytes=FixedScalarStorage::width(resolved_.spec());
        if (!bytes) throw std::invalid_argument("unsupported typed block");
        // Kind에 맞는 vector 하나만 생성한다. 동일 native 폭의 의미는 kind_가 구별한다.
        switch (kind_) {
        case Kind::Boolean: case Kind::Byte: case Kind::UInt8: case Kind::Char8:
            activate<std::uint8_t>(account); break;
        case Kind::Int8: activate<std::int8_t>(account); break;
        case Kind::Int16: activate<std::int16_t>(account); break;
        case Kind::UInt16: case Kind::Char16: activate<std::uint16_t>(account); break;
        case Kind::Int32: activate<std::int32_t>(account); break;
        case Kind::UInt32: activate<std::uint32_t>(account); break;
        case Kind::Int64: activate<std::int64_t>(account); break;
        case Kind::UInt64: activate<std::uint64_t>(account); break;
        case Kind::Float32: activate<float>(account); break;
        case Kind::Float64: activate<double>(account); break;
        case Kind::Float128: activate<Binary128>(account); break;
        case Kind::Enum:
            if (bytes==1) activate<std::int8_t>(account);
            else if (bytes==2) activate<std::int16_t>(account);
            else activate<std::int32_t>(account);
            break;
        case Kind::Bitmask:
            if (bytes==1) activate<std::uint8_t>(account);
            else if (bytes==2) activate<std::uint16_t>(account);
            else if (bytes==4) activate<std::uint32_t>(account);
            else activate<std::uint64_t>(account);
            break;
        default: throw std::invalid_argument("unsupported typed block");
        }
    }
    TypedBlock(const TypedBlock&)=delete;
    TypedBlock& operator=(const TypedBlock&)=delete;

    Kind element_kind() const noexcept { return kind_; }
    std::size_t size() const noexcept {
        return visit_values<std::size_t>([](const auto& values){return values.size();});
    }

    // 고정 배열만 최초 전체 extent를 생성하고 Sequence는 빈 값으로 시작한다.
    Status initialize(OperationBudget& budget) noexcept {
        return fixed_?resize_impl(limit_,budget):Status::Ok;
    }
    Status resize(std::uint64_t count,OperationBudget& budget) noexcept {
        if (fixed_) return Status::Unsupported;
        return resize_impl(count,budget);
    }

    // 선언 도메인 검증을 완료한 뒤 정확한 holder로 변환한다.
    Status write(std::uint64_t index,Kind kind,const ScalarValue& input,OperationBudget& budget) noexcept {
        if (index>=size()) return Status::NotFound;
        FixedScalarValue candidate;
        const auto valid=FixedScalarStorage::prepare(resolved_.spec(),kind,input,budget,candidate);
        if (valid!=Status::Ok) return valid;
        visit_values<void>([&](auto& values) {
            using T=typename std::decay_t<decltype(values)>::value_type;
            values[static_cast<std::size_t>(index)]=stored<T>(candidate);
        });
        return Status::Ok;
    }

    Status read(std::uint64_t index,ScalarValue& out,OperationBudget& budget) const noexcept {
        if (index>=size()) return Status::NotFound;
        const auto charged=budget.charge(1,1,width());
        if (charged!=Status::Ok) return charged;
        out=value_at(static_cast<std::size_t>(index));
        return Status::Ok;
    }

    // 미발행 새 블록에만 복제한다. 중간 variant 원소 목록을 생성하지 않는다.
    Status clone_from(const TypedBlock& source,OperationBudget& budget) noexcept {
        if (this==&source || !declared_.same_snapshot(source.declared_) || fixed_!=source.fixed_ ||
            limit_!=source.limit_ || size()!=0 || values_.index()!=source.values_.index())
            return Status::Precondition;
        const auto count=source.size();
        if (count>limit_ || (fixed_ && count!=limit_)) return Status::Error;
        const auto debit=charge_elements(count,0,budget);
        if (debit!=Status::Ok) return debit;
        try {
            visit_values<void>([&](auto& values) {
                using V=std::decay_t<decltype(values)>;
                const auto& old=std::get<V>(source.values_);
                values.assign(old.begin(),old.end());
            });
            return Status::Ok;
        } catch (const std::length_error&) { return Status::LimitExceeded; }
          catch (const std::bad_alloc&) { return Status::NoMemory; }
          catch (...) { return Status::Error; }
    }

private:
    friend class NativeData;
    static_assert(sizeof(Binary128)==16 && std::is_trivially_copyable_v<Binary128>,
                  "binary128 block requires 16 canonical octets");

    template<class T>
    void activate(const SampleStorageAllocator<std::byte>& owner) {
        values_.template emplace<Values<T>>(SampleStorageAllocator<T>(owner));
    }

    // monostate는 생성 중에만 존재한다. 생성 실패한 블록은 외부로 발행하지 않는다.
    template<class R,class Fn>
    R visit_values(Fn&& fn) {
        return std::visit([&](auto& values)->R {
            if constexpr (std::is_same_v<std::decay_t<decltype(values)>,std::monostate>)
                std::terminate();
            else return fn(values);
        },values_);
    }
    template<class R,class Fn>
    R visit_values(Fn&& fn) const {
        return std::visit([&](const auto& values)->R {
            if constexpr (std::is_same_v<std::decay_t<decltype(values)>,std::monostate>)
                std::terminate();
            else return fn(values);
        },values_);
    }

    // prepare/default_value가 정확한 kind와 범위를 증명한 값에만 호출한다.
    template<class T>
    T stored(const FixedScalarValue& value) const noexcept {
        if constexpr (std::is_integral_v<T>) {
            if constexpr (std::is_signed_v<T>) return static_cast<T>(std::get<std::int64_t>(value));
            else {
                if (kind_==Kind::Boolean) return static_cast<T>(std::get<bool>(value));
                return static_cast<T>(std::get<std::uint64_t>(value));
            }
        } else return std::get<T>(value);
    }
    ScalarValue value_at(std::size_t pos) const noexcept {
        return visit_values<ScalarValue>([&](const auto& values)->ScalarValue {
            using T=typename std::decay_t<decltype(values)>::value_type;
            if constexpr (std::is_integral_v<T>) {
                if constexpr (std::is_signed_v<T>) return std::int64_t{values[pos]};
                else {
                    if (kind_==Kind::Boolean) return values[pos]!=0;
                    return std::uint64_t{values[pos]};
                }
            } else return values[pos];
        });
    }
    std::size_t width() const noexcept { return FixedScalarStorage::width(resolved_.spec()); }
    Status charge_elements(std::size_t count,std::size_t relocation,OperationBudget& budget) const noexcept {
        const auto max=(std::numeric_limits<std::size_t>::max)();
        if (relocation>max-count) return Status::BudgetExceeded;
        const auto work=count+relocation;
        if (work==max || work>max/width()) return Status::BudgetExceeded;
        return budget.charge(1+work,work,work*width());
    }

    // 전체 교체 후보를 동일 owner의 typed vector로 준비한다.
    // 개별 값 검증은 기존 검증기를 공유하고, 배열 전체 길이 및 sequence bound를 강제한다.
    // callback은 NativeData 내부의 동기식 입력 목록 접근자이며 외부에 공개하지 않는다.
    template<class Get>
    Status replace(std::size_t count,Get&& get,OperationBudget& budget) noexcept {
        if (count>limit_ || (fixed_ && count!=limit_)) return Status::LimitExceeded;
        const auto charged=charge_elements(count,0,budget);
        if (charged!=Status::Ok) return charged;
        try {
            return visit_values<Status>([&](auto& values) {
                using V=std::decay_t<decltype(values)>;
                using T=typename V::value_type;
                if (count>values.max_size()) return Status::LimitExceeded;
                V candidate(values.get_allocator());
                candidate.reserve(count);
                for (std::size_t i=0;i<count;++i) {
                    const auto& input=get(i);
                    FixedScalarValue value;
                    const auto valid=FixedScalarStorage::prepare(resolved_.spec(),input.kind,input.scalar,budget,value);
                    if (valid!=Status::Ok) return valid;
                    candidate.push_back(stored<T>(value));
                }
                // 동일 allocator로 모든 검증이 끝난 후보만 할당 없이 교체한다.
                values.swap(candidate);
                return Status::Ok;
            });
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
            visit_values<void>([&](auto& values){values.resize(n);});
            return Status::Ok;
        }
        // 새 원소에만 원본 alias 기본값을 적용한다.
        FixedScalarValue initial;
        const auto prepared=FixedScalarStorage::default_value(declared_,resolved_.spec(),budget,initial);
        if (prepared!=Status::Ok) return prepared;
        try {
            return visit_values<Status>([&](auto& values) {
                using T=typename std::decay_t<decltype(values)>::value_type;
                if (n>values.max_size()) return Status::LimitExceeded;
                const auto charged=charge_elements(n-old,n>values.capacity()?old:0,budget);
                if (charged!=Status::Ok) return charged;
                // trivial vector의 strong guarantee; 재할당 때 old+new를 같은 장부에 청구.
                values.resize(n,stored<T>(initial));
                return Status::Ok;
            });
        } catch (const std::length_error&) { return Status::LimitExceeded; }
          catch (const std::bad_alloc&) { return Status::NoMemory; }
          catch (...) { return Status::Error; }
    }

    TypeRef declared_,resolved_;
    Kind kind_;
    bool fixed_;
    std::uint64_t limit_;
    std::variant<std::monostate,Values<std::int8_t>,Values<std::uint8_t>,
        Values<std::int16_t>,Values<std::uint16_t>,Values<std::int32_t>,Values<std::uint32_t>,
        Values<std::int64_t>,Values<std::uint64_t>,Values<float>,Values<double>,Values<Binary128>> values_;
};
} // namespace dds::xtypes::detail
