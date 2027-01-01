// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/TypedBlock.hpp>

namespace dds::xtypes::detail {

template<class T>
void TypedBlock::activate(const SampleStorageAllocator<std::byte>& owner) {
        values_.template emplace<Values<T>>(SampleStorageAllocator<T>(owner));
    }

template<class T>
Status TypedBlock::validate_block_domain(const std::uint8_t* input,std::size_t count,
                                 OperationBudget& budget,bool copying) const noexcept {
        const auto* enumeration=std::get_if<EnumSpec>(&resolved_.spec());
        const bool scan=kind_==Kind::Boolean || kind_==Kind::Char16 ||
            kind_==Kind::Enum || kind_==Kind::Bitmask;
        if(!scan && !copying) return Status::Ok;
        const auto max=(std::numeric_limits<std::size_t>::max)();
        if(count>max/sizeof(T))return Status::BudgetExceeded;
        const auto bytes=count*sizeof(T);
        const auto per_element=enumeration?binary_lookup_steps(enumeration->literals.size()):std::size_t{1};
        if(scan && ((copying && bytes>max/2) || per_element==max ||
            count>(max-1)/(1+per_element))) return Status::BudgetExceeded;
        const auto charged=budget.charge(scan?1+count*(1+per_element):1,
            count,scan && copying?bytes*2:bytes);
        if(charged!=Status::Ok) return charged;
        if(!count) return Status::Ok;
        try {
            if(kind_==Kind::Boolean) require_boolean_octets(input,count);
            else if(scan) {
                const auto* index=enumeration?&resolved_.arena()->enum_values(resolved_.node()):nullptr;
                for(std::size_t i=0;i<count;++i) {
                    T value{};
                    std::memcpy(&value,input+i*sizeof(T),sizeof(T));
                    if constexpr(std::is_integral_v<T>) {
                        if(kind_==Kind::Char16) {
                            const auto unit=static_cast<std::uint64_t>(value);
                            if(unit>=0xd800u && unit<=0xdfffu) return Status::InvalidArgument;
                        } else if(enumeration) {
                            const auto v=static_cast<std::int64_t>(value);
                            if(!std::binary_search(index->begin(),index->end(),v))return Status::InvalidArgument;
                        } else if(kind_==Kind::Bitmask) {
                            const auto bound=std::get<BitmaskSpec>(resolved_.spec()).bound;
                            if(!FixedScalarStorage::bitmask_value_fits(bound,static_cast<std::uint64_t>(value)))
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

TypedBlock::TypedBlock(TypeRef declared,TypeRef resolved,bool fixed,std::uint64_t limit,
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

Status TypedBlock::initialize(OperationBudget& budget) noexcept {
        return fixed_?resize_impl(limit_,budget):Status::Ok;
    }

Status TypedBlock::append(Kind kind,const ScalarValue& input,OperationBudget& budget) noexcept {
        if(fixed_) return Status::Unsupported;
        if(size()>=limit_) return Status::LimitExceeded;
        FixedScalarValue value;
        const auto valid=FixedScalarStorage::prepare_resolved(resolved_,kind,input,budget,value);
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

Status TypedBlock::clear_values(OperationBudget& budget) noexcept {
        return reset_values(budget,false);
    }

Status TypedBlock::reset_values(OperationBudget& budget,bool declaration_defaults) noexcept {
        if(!fixed_) return resize(0,budget);
        FixedScalarValue value;
        const auto status=declaration_defaults?
            FixedScalarStorage::default_value(declared_,resolved_.spec(),budget,value):
            FixedScalarStorage::clear_value(declared_,resolved_.spec(),budget,value);
        if(status!=Status::Ok) return status;
        const auto debit=charge_elements(size(),0,budget);
        if(debit!=Status::Ok) return debit;
        visit_values<void>([&](auto& values) {
            using T=typename std::decay_t<decltype(values)>::value_type;
            std::fill(values.begin(),values.end(),stored<T>(value));
        });
        return Status::Ok;
    }

Status TypedBlock::clear_element(std::uint64_t index,OperationBudget& budget) noexcept {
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

Status TypedBlock::erase_element(std::uint64_t index,OperationBudget& budget) noexcept {
        if(fixed_)return Status::Precondition;
        if(index>=size())return Status::NotFound;
        const auto st=budget.charge(size()-static_cast<std::size_t>(index),0,0);if(st!=Status::Ok)return st;
        visit_values<void>([&](auto& values){
            using Diff=typename std::decay_t<decltype(values)>::difference_type;
            values.erase(values.begin()+static_cast<Diff>(index));
        });
        return Status::Ok;
    }

Status TypedBlock::resize(std::uint64_t count,OperationBudget& budget) noexcept {
        if (fixed_) return Status::Unsupported;
        return resize_impl(count,budget);
    }

Status TypedBlock::write(std::uint64_t index,Kind kind,const ScalarValue& input,OperationBudget& budget) noexcept {
        if (index>=size()) return Status::NotFound;
        FixedScalarValue candidate;
        const auto valid=FixedScalarStorage::prepare_resolved(resolved_,kind,input,budget,candidate);
        if (valid!=Status::Ok) return valid;
        visit_values<void>([&](auto& values) {
            using T=typename std::decay_t<decltype(values)>::value_type;
            values[static_cast<std::size_t>(index)]=stored<T>(candidate);
        });
        return Status::Ok;
    }

Status TypedBlock::read(std::uint64_t index,ScalarValue& out,OperationBudget& budget) const noexcept {
        if (index>=size()) return Status::NotFound;
        const auto charged=budget.charge(1,1,width());
        if (charged!=Status::Ok) return charged;
        out=value_at(static_cast<std::size_t>(index));
        return Status::Ok;
    }

Status TypedBlock::clone_from(const TypedBlock& source,OperationBudget& budget) noexcept {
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

ScalarValue TypedBlock::value_at(std::size_t pos) const noexcept {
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

Status TypedBlock::charge_elements(std::size_t count,std::size_t relocation,OperationBudget& budget) const noexcept {
        const auto max=(std::numeric_limits<std::size_t>::max)();
        if (relocation>max-count) return Status::BudgetExceeded;
        const auto work=count+relocation;
        if (work==max || work>max/width()) return Status::BudgetExceeded;
        return budget.charge(1+work,work,work*width());
    }

Status TypedBlock::with_block(BulkRequest request,void* context,ReadBlockFn callback,
                      OperationBudget& budget) const noexcept {
        if (!callback || request.kind!=kind_) return Status::InvalidArgument;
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
            return callback(context,data,request.count,budget);
        });
    }

Status TypedBlock::fill_block(BulkRequest request,void* context,FillBlockFn fill,OperationBudget& budget) noexcept {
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

Status TypedBlock::read_block(BulkRequest request,MutableByteView output,BulkResult& result,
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

Status TypedBlock::write_block(BulkRequest request,ByteView input,OperationBudget& budget) noexcept {
        if (request.kind!=kind_) return Status::InvalidArgument;
        // Fixed octet arrays accept every bit pattern. Select the typed
        // storage once and keep the two original budget debits in order.
        if(kind_==Kind::Byte && fixed_ && !request.start && request.count==input.size){
            auto& bytes=std::get<Values<std::uint8_t>>(values_);
            const auto checked=validate_bulk_request(request,bytes.size(),input.size,budget);
            if(checked!=Status::Ok)return checked;
            if((input.size && !input.data) || byte_ranges_overlap(input.data,input.size,&budget,sizeof(budget)))
                return Status::InvalidArgument;
            const auto charged=budget.charge(1,input.size,input.size);
            if(charged!=Status::Ok)return charged;
            if(input.size)std::memmove(bytes.data(),input.data,input.size);
            return Status::Ok;
        }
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

Status TypedBlock::prepare_decode_extent(std::size_t count,OperationBudget& budget) noexcept {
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

Status TypedBlock::resize_impl(std::uint64_t count,OperationBudget& budget) noexcept {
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
                const auto fill=stored<T>(initial);
                if constexpr (std::is_same_v<T,std::uint8_t>) {
                    // A fresh, fixed zero-default block needs no repeated source
                    // value. Value-initialize the entire extent on its own account.
                    if (fixed_ && old==0 && fill==0) {
                        values.resize(n);
                        return Status::Ok;
                    }
                }
                values.resize(n,fill);
                return Status::Ok;
            });
        } catch (const std::length_error&) { return Status::LimitExceeded; }
          catch (const std::bad_alloc&) { return Status::NoMemory; }
          catch (...) { return Status::Error; }
    }

} // namespace dds::xtypes::detail
