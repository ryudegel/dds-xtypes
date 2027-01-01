// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "FixedScalarStorage.hpp"
#include "BulkAccess.hpp"
#include "CanonicalBoolean.hpp"
#include <cstring>
#include <algorithm>
#include "SampleStorageAllocator.hpp"
#include <cstddef>
#include <cstdint>
#include <exception>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace dds::xtypes::detail {

/**
 * @brief NativeData 내부의 정확한 폭을 갖는 연속 고정 스칼라 저장 블록.
 * @note Boolean은 canonical uint8_t, Char8/16은 unsigned code unit,
 *       Enum/Bitmask는 선언 holder 폭, Float128은 canonical 16-byte bits로 저장한다.
 *       각 원소는 variant가 아니라 하나의 선택된 typed vector에 저장된다.
 *       기존 allocator를 재사용하며 별도 legacy ReadLease 권한은 만들지 않는다.
 */
class TypedBlock final {
    template<class T> using Values=std::vector<T,SampleStorageAllocator<T>>;
public:
    using BooleanValues=Values<std::uint8_t>;
    using Int32Values=Values<std::int32_t>;

    TypedBlock(TypeRef declared,TypeRef resolved,bool fixed,std::uint64_t limit,
               const SampleStorageAllocator<std::byte>& account);
    TypedBlock(const TypedBlock&)=delete;
    TypedBlock& operator=(const TypedBlock&)=delete;
    // Registry 재할당은 같은 owner의 vector 소유권만 이동한다.
    TypedBlock(TypedBlock&&) noexcept=default;
    TypedBlock& operator=(TypedBlock&&)=delete;

    Kind element_kind() const noexcept { return kind_; }
    std::size_t size() const noexcept {
        return visit_values<std::size_t>([](const auto& values){return values.size();});
    }

    // 고정 배열만 최초 전체 extent를 생성하고 Sequence는 빈 값으로 시작한다.
    Status initialize(OperationBudget& budget) noexcept;
    // 명시 원소 append: 기본값이 Unknown이어도 실제 입력만 검증한다.
    // 고정 배열은 확장하지 않으며 실패 시 기존 값/길이를 유지한다.
    Status append(Kind kind,const ScalarValue& input,OperationBudget& budget) noexcept;
    // 고정 배열은 extent를 보존하고 각 원소를 clear default로 복원한다.
    // sequence 전체 clear는 길이 0. 단일 index clear는 현재 extent를 보존한다.
    Status clear_values(OperationBudget& budget) noexcept;
    Status clear_element(std::uint64_t index,OperationBudget& budget) noexcept;
    // 가변 sequence의 PSM clear_value에서만 원소 제거와 이동을 수행한다.
    Status erase_element(std::uint64_t index,OperationBudget& budget) noexcept;
    Status resize(std::uint64_t count,OperationBudget& budget) noexcept;

    // 선언 도메인 검증을 완료한 뒤 정확한 holder로 변환한다.
    Status write(std::uint64_t index,Kind kind,const ScalarValue& input,OperationBudget& budget) noexcept;

    Status read(std::uint64_t index,ScalarValue& out,OperationBudget& budget) const noexcept;

    // 미발행 새 블록에만 복제한다. 중간 variant 원소 목록을 생성하지 않는다.
    Status clone_from(const TypedBlock& source,OperationBudget& budget) noexcept;

private:
    friend class NativeData;
    friend class ConstBoundAccess;
    friend class StagedWrite;
    friend class GraphReader;
    Status reset_values(OperationBudget& budget,bool declaration_defaults) noexcept;
    static_assert(sizeof(Binary128)==16 && std::is_trivially_copyable_v<Binary128>,
                  "binary128 block requires 16 canonical octets");

    template<class T>
    void activate(const SampleStorageAllocator<std::byte>& owner);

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
    ScalarValue value_at(std::size_t pos) const noexcept;
    std::size_t width() const noexcept { return FixedScalarStorage::width(resolved_.spec()); }
    Status charge_elements(std::size_t count,std::size_t relocation,OperationBudget& budget) const noexcept;

    // ConstBoundAccess가 동일 authority를 독점 pin한 상태에서만 호출한다.
    // typed vector의 실제 객체를 빌리므로 native alignment/holder width가 보존된다.
    // count=0이면 nullptr로 정확히 한 번 호출한다. 외부 pointer escape는 금지한다.
    Status with_block(BulkRequest request,void* context,ReadBlockFn read,
                      OperationBudget& budget) const noexcept;

    // 미발행 후보에서만 호출. callback의 부분 쓰기는 stage poison으로 격리한다.
    Status fill_block(BulkRequest request,void* context,FillBlockFn fill,OperationBudget& budget) noexcept;

    // Native typed block byte copy: endian 변환/정렬 패딩/encapsulation을 수행하지 않는다.
    // uint8_t view는 정렬되지 않아도 되며, typed 접근이 필요한 값은 memcpy로 지역 객체에 복사한다.
    Status read_block(BulkRequest request,MutableByteView output,BulkResult& result,
                      OperationBudget& budget) const noexcept;

    // 전체 입력의 도메인을 검사하기 전에 단 하나의 원소도 변경하지 않는다.
    // 일반 fixed integers/IEEE float의 native bits는 그대로 보존한다.
    // Boolean/Char16/Enum/Bitmask는 추가 검사 후 memmove 한 번으로 발행한다.
    Status write_block(BulkRequest request,ByteView input,OperationBudget& budget) noexcept;

    // raw write와 trusted fill의 공통 native domain 검사.
    // range/holder/overflow 검사는 각 진입점에서 완료한다. fill에는 복사 비용이 없다.
    // Core의 wire 검증만으로 enum literal, Char16, Boolean bulk, Bitmask의
    // native domain을 증명할 수 없으므로 이 검사를 생략하지 않는다.
    template<class T>
    Status validate_block_domain(const std::uint8_t* input,std::size_t count,
                                 OperationBudget& budget,bool copying) const noexcept;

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
                    const auto valid=FixedScalarStorage::prepare_resolved(resolved_,input.kind,input.scalar,budget,value);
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

    /**
     * @brief 미발행 컬렉션을 정렬된 명시 인덱스와 선언 기본값으로 구성한다.
     * @param entries 중복 없는 명시 원소 수 (0보다 큼)
     * @param get 동기 내부 접근자; index 및 유효한 ValueInput 포인터 제공
     * @param budget 최상위 생성 호출의 누적 작업량
     * @note 배열은 선언 extent, 시퀀스는 최대 인덱스+1. 누락 원소가 있을 때만
     *       alias 기본값을 구한다. 완전 명시 배열은 Unknown default에 의존하지 않는다.
     *       정확한 도메인 검증 후 같은 owner의 typed 후보만 교체한다.
     */
    template<class Get>
    Status initialize_indexed(std::size_t entries,Get&& get,OperationBudget& budget) noexcept {
        if(!entries || size()!=0) return Status::Precondition;
        const auto last=get(entries-1).index;
        if(last>=limit_) return Status::LimitExceeded;
        const auto extent=fixed_?limit_:last+1;
        const auto max=(std::numeric_limits<std::size_t>::max)();
        if(extent>max || entries>extent) return Status::LimitExceeded;
        const auto count=static_cast<std::size_t>(extent);
        const auto debit=charge_elements(count,0,budget);
        if(debit!=Status::Ok) return debit;
        try {
            // 중복 및 순서 방어를 후보 생성 전에 끝낸다.
            const auto scan=budget.charge(entries,entries,0);
            if(scan!=Status::Ok) return scan;
            for(std::size_t i=0;i<entries;++i) {
                if(!get(i).value || get(i).index>=extent ||
                   (i && get(i-1).index>=get(i).index)) return Status::InvalidArgument;
            }
            FixedScalarValue fallback;
            if(entries<count) {
                const auto valid=FixedScalarStorage::default_value(declared_,resolved_.spec(),budget,fallback);
                if(valid!=Status::Ok) return valid;
            }
            return visit_values<Status>([&](auto& values) {
                using V=std::decay_t<decltype(values)>;
                using T=typename V::value_type;
                if(count>values.max_size()) return Status::LimitExceeded;
                V candidate(values.get_allocator());
                candidate.reserve(count);
                std::size_t pos=0;
                for(std::size_t i=0;i<count;++i) {
                    if(pos<entries && get(pos).index==i) {
                        const auto& input=*get(pos++).value;
                        FixedScalarValue checked;
                        const auto valid=FixedScalarStorage::prepare_resolved(resolved_,input.kind,input.scalar,budget,checked);
                        if(valid!=Status::Ok) return valid;
                        candidate.push_back(stored<T>(checked));
                    } else candidate.push_back(stored<T>(fallback));
                }
                if(pos!=entries) return Status::Error;
                values.swap(candidate);return Status::Ok;
            });
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

    // 신뢰된 exact root decoder의 미발행 신규 후보만 사용한다.
    // 모든 원소가 wire에서 채워질 예정이므로 선언 기본값이나 기존 값을 읽지 않는다.
    // C++17 vector는 객체 수명 및 정렬을 위해 value-initialize한다(무초기화 저장 아님).
    Status prepare_decode_extent(std::size_t count,OperationBudget& budget) noexcept;

    Status resize_impl(std::uint64_t count,OperationBudget& budget) noexcept;

    TypeRef declared_,resolved_;
    Kind kind_;
    bool fixed_;
    std::uint64_t limit_;
    std::variant<std::monostate,Values<std::int8_t>,Values<std::uint8_t>,
        Values<std::int16_t>,Values<std::uint16_t>,Values<std::int32_t>,Values<std::uint32_t>,
        Values<std::int64_t>,Values<std::uint64_t>,Values<float>,Values<double>,Values<Binary128>> values_;
};
} // namespace dds::xtypes::detail
