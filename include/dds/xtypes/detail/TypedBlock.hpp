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
    // Registry 재할당은 같은 owner의 vector 소유권만 이동한다.
    TypedBlock(TypedBlock&&) noexcept=default;
    TypedBlock& operator=(TypedBlock&&)=delete;

    Kind element_kind() const noexcept { return kind_; }
    std::size_t size() const noexcept {
        return visit_values<std::size_t>([](const auto& values){return values.size();});
    }

    // 고정 배열만 최초 전체 extent를 생성하고 Sequence는 빈 값으로 시작한다.
    Status initialize(OperationBudget& budget) noexcept {
        return fixed_?resize_impl(limit_,budget):Status::Ok;
    }
    // 명시 원소 append: 기본값이 Unknown이어도 실제 입력만 검증한다.
    // 고정 배열은 확장하지 않으며 실패 시 기존 값/길이를 유지한다.
    Status append(Kind kind,const ScalarValue& input,OperationBudget& budget) noexcept {
        if(fixed_) return Status::Unsupported;
        if(size()>=limit_) return Status::LimitExceeded;
        FixedScalarValue value;
        const auto valid=FixedScalarStorage::prepare(resolved_.spec(),kind,input,budget,value);
        if(valid!=Status::Ok) return valid;
        try {
            return visit_values<Status>([&](auto& values) {
                using T=typename std::decay_t<decltype(values)>::value_type;
                if(values.size()==values.max_size()) return Status::LimitExceeded;
                const auto debit=charge_elements(1,values.size()==values.capacity()?values.size():0,budget);
                if(debit!=Status::Ok) return debit;
                values.push_back(stored<T>(value));return Status::Ok;
            });
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }
    // 고정 배열은 extent를 보존하고 각 원소를 clear default로 복원한다.
    // sequence 전체 clear는 길이 0. 단일 index clear는 현재 extent를 보존한다.
    Status clear_values(OperationBudget& budget) noexcept {
        if(!fixed_) return resize(0,budget);
        FixedScalarValue value;
        const auto status=FixedScalarStorage::clear_value(declared_,resolved_.spec(),budget,value);
        if(status!=Status::Ok) return status;
        const auto debit=charge_elements(size(),0,budget);
        if(debit!=Status::Ok) return debit;
        visit_values<void>([&](auto& values) {
            using T=typename std::decay_t<decltype(values)>::value_type;
            std::fill(values.begin(),values.end(),stored<T>(value));
        });
        return Status::Ok;
    }
    Status clear_element(std::uint64_t index,OperationBudget& budget) noexcept {
        if(index>=size()) return Status::NotFound;
        FixedScalarValue value;
        const auto status=FixedScalarStorage::clear_value(declared_,resolved_.spec(),budget,value);
        if(status!=Status::Ok) return status;
        visit_values<void>([&](auto& values) {
            using T=typename std::decay_t<decltype(values)>::value_type;
            values[static_cast<std::size_t>(index)]=stored<T>(value);
        });
        return Status::Ok;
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
    friend class ConstBoundAccess;
    friend class StagedWrite;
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

    // ConstBoundAccess가 동일 authority를 독점 pin한 상태에서만 호출한다.
    // typed vector의 실제 객체를 빌리므로 native alignment/holder width가 보존된다.
    // count=0이면 nullptr로 정확히 한 번 호출한다. 외부 pointer escape는 금지한다.
    Status with_block(BulkRequest request,void* context,ReadBlockFn read,
                      OperationBudget& budget) const noexcept {
        if (!read || request.kind!=kind_) return Status::InvalidArgument;
        const auto checked=validate_bulk_request(request,size(),request.count,budget);
        if (checked!=Status::Ok) return checked;
        if (request.count>(std::numeric_limits<std::size_t>::max)()/width())
            return Status::BudgetExceeded;
        return visit_values<Status>([&](const auto& values) {
            using T=typename std::decay_t<decltype(values)>::value_type;
            if (sizeof(T)!=width()) return Status::Unsupported;
            const auto* data=request.count?
                values.data()+static_cast<std::size_t>(request.start):nullptr;
            if (data && reinterpret_cast<std::uintptr_t>(data)%alignof(T)!=0)
                return Status::Error;
            // 접근 범위 자체의 작업량을 사전 차감. callback 내부 codec 작업은 추가 차감한다.
            const auto charged=budget.charge(1,request.count,request.count*sizeof(T));
            if (charged!=Status::Ok) return charged;
            return read(context,data,request.count,budget);
        });
    }

    // 미발행 후보에서만 호출. callback의 부분 쓰기는 stage poison으로 격리한다.
    Status fill_block(BulkRequest request,void* context,FillBlockFn fill,OperationBudget& budget) noexcept {
        if(!fill || request.kind!=kind_) return Status::InvalidArgument;
        const auto checked=validate_bulk_request(request,size(),request.count,budget);
        if(checked!=Status::Ok) return checked;
        if(request.count>(std::numeric_limits<std::size_t>::max)()/width()) return Status::BudgetExceeded;
        const auto charged=budget.charge(1,request.count,request.count*width());
        if(charged!=Status::Ok) return charged;
        return visit_values<Status>([&](auto& values) {
            using T=typename std::decay_t<decltype(values)>::value_type;
            if(sizeof(T)!=width()) return Status::Unsupported;
            auto* data=request.count?values.data()+static_cast<std::size_t>(request.start):nullptr;
            if(data && reinterpret_cast<std::uintptr_t>(data)%alignof(T)!=0) return Status::Error;
            const auto status=fill(context,data,request.count,budget);
            if(status!=Status::Ok) return status;
            // callback은 미발행 typed vector에 직접 기록했다. 같은 범위를
            // raw write로 다시 검사/복사하지 않고 공통 native domain 검사만 수행.
            return validate_block_domain<T>(reinterpret_cast<const std::uint8_t*>(data),
                request.count,budget,false);
        });
    }

    // Native typed block byte copy: endian 변환/정렬 패딩/encapsulation을 수행하지 않는다.
    // uint8_t view는 정렬되지 않아도 되며, typed 접근이 필요한 값은 memcpy로 지역 객체에 복사한다.
    Status read_block(BulkRequest request,MutableByteView output,BulkResult& result,
                      OperationBudget& budget) const noexcept {
        if (request.kind!=kind_) return Status::InvalidArgument;
        const auto checked=validate_bulk_request(request,size(),output.size/width(),budget);
        if (checked!=Status::Ok) return checked;
        const auto bytes=request.count*width(); // capacity/width 검사 완료
        if (output.size && !output.data) return Status::InvalidArgument;
        if (byte_ranges_overlap(output.data,bytes,&result,sizeof(result)) ||
            byte_ranges_overlap(output.data,bytes,&budget,sizeof(budget))) return Status::InvalidArgument;
        return visit_values<Status>([&](const auto& values) {
            using T=typename std::decay_t<decltype(values)>::value_type;
            if (sizeof(T)!=width()) return Status::Unsupported;
            if (byte_ranges_overlap(output.data,bytes,values.data(),values.size()*sizeof(T)) ||
                byte_ranges_overlap(&result,sizeof(result),values.data(),values.size()*sizeof(T)))
                return Status::InvalidArgument;
            const auto charged=budget.charge(1,request.count,bytes);
            if (charged!=Status::Ok) return charged;
            if (bytes) std::memcpy(output.data,values.data()+static_cast<std::size_t>(request.start),bytes);
            result={request.count,request.count};
            return Status::Ok;
        });
    }

    // 전체 입력의 도메인을 검사하기 전에 단 하나의 원소도 변경하지 않는다.
    // 일반 fixed integers/IEEE float의 native bits는 그대로 보존한다.
    // Boolean/Char16/Enum/Bitmask는 추가 검사 후 memmove 한 번으로 발행한다.
    Status write_block(BulkRequest request,ByteView input,OperationBudget& budget) noexcept {
        if (request.kind!=kind_) return Status::InvalidArgument;
        const auto checked=validate_bulk_request(request,size(),input.size/width(),budget);
        if (checked!=Status::Ok) return checked;
        const auto bytes=request.count*width();
        if (input.size!=bytes || (bytes && !input.data) ||
            byte_ranges_overlap(input.data,bytes,&budget,sizeof(budget)))
            return Status::InvalidArgument;
        return visit_values<Status>([&](auto& values) {
            using T=typename std::decay_t<decltype(values)>::value_type;
            if (sizeof(T)!=width()) return Status::Unsupported;
            const auto status=validate_block_domain<T>(input.data,request.count,budget,true);
            if(status!=Status::Ok) return status;
            // raw write는 외부 입력의 전체 검증 후에만 변경하며 overlap도 허용한다.
            if(bytes) std::memmove(values.data()+static_cast<std::size_t>(request.start),input.data,bytes);
            return Status::Ok;
        });
    }

    // raw write와 trusted fill의 공통 native domain 검사.
    // range/holder/overflow 검사는 각 진입점에서 완료한다. fill에는 복사 비용이 없다.
    // Core의 wire 검증만으로 enum literal, Char16, Boolean bulk, Bitmask의
    // native domain을 증명할 수 없으므로 이 검사를 생략하지 않는다.
    template<class T>
    Status validate_block_domain(const std::uint8_t* input,std::size_t count,
                                 OperationBudget& budget,bool copying) const noexcept {
        const auto* enumeration=std::get_if<EnumSpec>(&resolved_.spec());
        const bool scan=kind_==Kind::Boolean || kind_==Kind::Char16 ||
            kind_==Kind::Enum || kind_==Kind::Bitmask;
        if(!scan && !copying) return Status::Ok;
        const auto bytes=count*sizeof(T);
        const auto max=(std::numeric_limits<std::size_t>::max)();
        const auto per_element=enumeration?enumeration->literals.size():std::size_t{1};
        if(scan && ((copying && bytes>max/2) || per_element==max ||
            count>(max-1)/(1+per_element))) return Status::BudgetExceeded;
        const auto charged=budget.charge(scan?1+count*(1+per_element):1,
            count,scan && copying?bytes*2:bytes);
        if(charged!=Status::Ok) return charged;
        if(!count) return Status::Ok;
        try {
            if(kind_==Kind::Boolean) require_boolean_octets(input,count);
            else if(scan) {
                for(std::size_t i=0;i<count;++i) {
                    T value{};
                    std::memcpy(&value,input+i*sizeof(T),sizeof(T));
                    if constexpr(std::is_integral_v<T>) {
                        if(kind_==Kind::Char16) {
                            const auto unit=static_cast<std::uint64_t>(value);
                            if(unit>=0xd800u && unit<=0xdfffu) return Status::InvalidArgument;
                        } else if(enumeration) {
                            const auto v=static_cast<std::int64_t>(value);
                            bool found=false;
                            for(const auto& literal:enumeration->literals)
                                if(literal.value==v) {found=true;break;}
                            if(!found) return Status::InvalidArgument;
                        } else if(kind_==Kind::Bitmask) {
                            const auto bound=std::get<BitmaskSpec>(resolved_.spec()).bound;
                            if(bound==0 || bound>64 ||
                               (bound<64 && (static_cast<std::uint64_t>(value)>>bound)!=0))
                                return Status::InvalidArgument;
                        }
                    } else return Status::Error;
                }
            }
            return Status::Ok;
        } catch(const std::invalid_argument&) {return Status::InvalidArgument;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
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
                        const auto valid=FixedScalarStorage::prepare(resolved_.spec(),input.kind,input.scalar,budget,checked);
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
    Status prepare_decode_extent(std::size_t count,OperationBudget& budget) noexcept {
        if(size()!=0) return Status::Precondition;
        if(count>limit_ || (fixed_ && count!=limit_)) return Status::LimitExceeded;
        return visit_values<Status>([&](auto& values) {
            if(count>values.max_size()) return Status::LimitExceeded;
            const auto charged=charge_elements(count,0,budget);
            if(charged!=Status::Ok) return charged;
            try {
                values.resize(count);
                return Status::Ok;
            } catch(const std::length_error&) {return Status::LimitExceeded;}
              catch(const std::bad_alloc&) {return Status::NoMemory;}
              catch(...) {return Status::Error;}
        });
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
