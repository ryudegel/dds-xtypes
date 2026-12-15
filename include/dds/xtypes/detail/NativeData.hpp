#pragma once
#include "ValueLayout.hpp"
#include "ScalarValue.hpp"
#include "FixedScalarStorage.hpp"
#include "TypeView.hpp"
#include "TypedBlock.hpp"
#include <string>
#include <string_view>
#include "SampleStorageAllocator.hpp"
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <charconv>
#include <limits>
#include <memory>
#include <new>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace dds::xtypes::detail {

enum class AddressKind { Root, MemberSlot, CollectionIndex, MapEntry, UnionBranch, Discriminator };
// 표본 내부 주소이며 DDS instance handle과 다르다. epoch는 root revision으로 검증한다.
struct ValueAddress { std::uint64_t storage_id,instance_id; AddressKind kind; std::uint64_t selector,epoch; };
struct MemberSelector { MemberId id; };
struct IndexSelector { std::uint64_t index; };
struct MapKey { Kind kind; ScalarValue value; };
struct DiscriminatorSelector {};
using SelectorStep=std::variant<MemberSelector,IndexSelector,MapKey,DiscriminatorSelector>;
struct ValueSelector { std::vector<SelectorStep> path; };
struct ValueInput { Kind kind; ScalarValue scalar; };
enum class WriteIntentKind { Existing,OptionalCreate,Append,MapInsert,UnionSelect };
enum class ClearMode { Value,All,NonKey };
// 값 변경 권한 자체가 아니라 revision에 묶인 검증 가능한 쓰기 계획.
struct WriteIntent {
    WriteIntentKind kind;
    std::uint64_t storage_id,parent_instance_id,epoch;
    ValueSelector selector;
};
enum class MemberLookupMode { ExistingOnly,AllowInsertReservation };
// native handle은 public MemberId 단독으로 재사용할 수 없다. serial=0은 무저장 기존 handle.
struct DataMemberHandle { std::uint64_t storage_id,view_id,serial,epoch; MemberId public_id; };
struct RuntimeMemberInfo {
    DataMemberHandle handle;TypeRef declared_type;
    std::optional<MemberId> declaration_id;
    bool present,key,optional;
};
struct InitialValue { ValueSelector selector; ValueInput value; };
using InitialValues=std::vector<InitialValue>;
// native 확장: 위치와 MemberId를 혼동하지 않도록 일반 InitialValues와 분리한다.
struct BitfieldInitialValue {ValueSelector selector;std::uint32_t position;ValueInput value;};
using BitfieldInitialValues=std::vector<BitfieldInitialValue>;
struct DataAccessLimits { std::size_t max_live_instances,max_lookup_tokens,max_live_loans,max_storage_bytes; };
struct DataStorageUsage { std::size_t live_instances,lookup_tokens,live_loans,charged_bytes; };
enum class LoanMode { ReadOnly,ReadWrite };
enum class LoanPhase { Active,Suspended,Revoked,Returned };
struct LoanToken { std::uint64_t storage_id,view_id,parent_view_id,serial; };

class ConstBoundAccess;
class LoanLease;
class StagedWrite;
class DynamicDecoder;

/**
 * @brief 불변 ValueLayout과 실제 표본 값 및 접근 권한을 연결하는 root.
 * @note 현재 실행 가능한 저장 shape는 scalar/text, 고정 원소 typed collection 및 필수 중첩 Structure/collection이다.
 *       다른 collection/compound, loan 및 stage 실행은 후속 구현 대상이다.
 *       동일 authority의 읽기/쓰기/이동/소멸은 외부에서 직렬화해야 한다.
 */
class NativeData final {
public:
    NativeData() noexcept=default;
    NativeData(const NativeData&)=delete;
    NativeData& operator=(const NativeData&)=delete;
    // root 이동은 권한을 이전한다. 대상의 이전 권한은 회수한다.
    NativeData(NativeData&& other) noexcept : state_(std::move(other.state_)) {}
    NativeData& operator=(NativeData&& other) noexcept {
        if (this!=&other) { revoke(); state_=std::move(other.state_); }
        return *this;
    }
    ~NativeData() noexcept { revoke(); }

    /**
     * @brief 기본값 또는 명시 초기값으로 표본을 생성한다.
     * @param layout 검증된 불변 layout
     * @param initial 스칼라는 빈 selector의 단일 값, 구조체는 선언 MemberId 경로,
     *                컬렉션 원소는 IndexSelector, 복합 원소의 하위 멤버는 혼합 경로.
     * @note 시퀀스 초기 extent는 최대 명시 인덱스+1, 배열은 선언 extent 유지.
     *       누락 원소는 선언 기본값; 중복/잘못된 경로는 실패. 명시 하위 경로의 optional compound는 생성.
     * @param limits 소유자 자원 제한
     * @param budget 누적 작업량
     * @param out 성공 시에만 교체되는 root
     * @return 실패 시 기존 root와 접근 권한을 보존한다.
     */
    static Status create(const ValueLayout& layout,const InitialValues& initial,
                         DataAccessLimits limits,OperationBudget& budget,NativeData& out) noexcept {
        if (callback_busy(out.state_)) return Status::Precondition;
        if (!layout) return Status::InvalidArgument;
        const auto kind=layout.state_->nodes[layout.state_->resolved_root].kind;
        if (kind==Kind::Structure || kind==Kind::Array || kind==Kind::Sequence || kind==Kind::Map || kind==Kind::Union || kind==Kind::Bitset)
            return create_scalar(layout,nullptr,limits,budget,out,nullptr,&initial);
        if (initial.size()>1) return Status::InvalidArgument;
        if (!initial.empty() && !initial.front().selector.path.empty()) return Status::Unsupported;
        return create_scalar(layout,initial.empty()?nullptr:&initial.front().value,limits,budget,out);
    }

    // 기본 표본을 비공개 root로 만든 뒤 명시 bitfield 초기값을 모두 적용한다.
    // duplicate는 실제 instance/position으로 검증; 실패 시 기존 out 및 authority 보존.
    static Status create_with_bitfields(const ValueLayout& layout,const InitialValues& initial,
                                         const BitfieldInitialValues& bits,DataAccessLimits limits,
                                         OperationBudget& budget,NativeData& out) noexcept {
        if(live(out.state_) && !available(out.state_)) return Status::Precondition;
        NativeData candidate;
        auto status=create(layout,initial,limits,budget,candidate);
        if(status!=Status::Ok) return status;
        try {
            using Target=std::pair<std::uint64_t,std::uint32_t>;
            if(bits.size()>(std::numeric_limits<std::size_t>::max)()/sizeof(Target)) return Status::LimitExceeded;
            status=budget.charge(bits.size(),bits.size(),bits.size()*sizeof(Target));
            if(status!=Status::Ok) return status;
            auto& state=*candidate.state_;
            std::vector<Target,SampleStorageAllocator<Target>> seen{SampleStorageAllocator<Target>(state.account)};
            seen.reserve(bits.size());
            for(const auto& item:bits) {
                std::uint64_t id=0;std::uint32_t declared=0;
                status=locate_instance(*state.payload,item.selector,id,declared,budget,item.selector.path.size());
                if(status!=Status::Ok) return status;
                status=budget.charge(seen.size(),0,0);if(status!=Status::Ok) return status;
                const Target target{id,item.position};
                if(std::find(seen.begin(),seen.end(),target)!=seen.end()) return Status::InvalidArgument;
                status=write_bitfield_at(*state.payload,id,item.position,item.value,budget);
                if(status!=Status::Ok) return status;
                seen.push_back(target);
            }
            out=std::move(candidate);return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }
    // 빈 selector는 scalar 자체이며 합성 MemberId를 만들지 않는다.
    Status read(const ValueSelector& selector,ValueInput& out,OperationBudget& budget) const noexcept {
        if (!available(state_)) return Status::Precondition;
        if (!selector.path.empty()) {
            if(std::holds_alternative<MapKey>(selector.path.back()) || std::holds_alternative<DiscriminatorSelector>(selector.path.back()))
                return read_relative(*state_->payload,1,selector,out,budget);
            if(const auto* index=std::get_if<IndexSelector>(&selector.path.back())) {
                if(selector.path.size()>budget.remaining().depth) return Status::BudgetExceeded;
                std::uint64_t id=0;
                std::uint32_t declared=0;
                const auto found=locate_instance(*state_->payload,selector,id,declared,budget,selector.path.size()-1);
                if(found!=Status::Ok) return found;
                return read_collection_element(*state_->payload,id,index->index,out,budget);
            }
        }
        if (std::holds_alternative<InstanceRecord>(state_->payload->value)) {
            std::uint64_t instance=0;
            std::size_t slot=0;
            const auto found=locate_member(*state_->payload,selector,instance,slot,budget);
            if (found!=Status::Ok) return found;
            return read_field(*state_->payload,*record_at(*state_->payload,instance),slot,out,budget);
        }
        if (const auto* block=std::get_if<TypedBlock>(&state_->payload->value)) {
            const auto index=element_index(selector);
            if (!index) return selector.path.empty()?Status::Unsupported:Status::NotFound;
            ValueInput next{block->element_kind(),false};
            const auto status=block->read(*index,next.scalar,budget);
            if (status==Status::Ok) out=std::move(next);
            return status;
        }
        if (!selector.path.empty()) return Status::NotFound;
        return read_scalar(*state_,out,budget);
    }

    // 검증된 후보만 발행하며 실패 시 값과 revision을 변경하지 않는다.
    Status write(const ValueSelector& selector,const ValueInput& input,OperationBudget& budget) noexcept {
        if (!available(state_)) return Status::Precondition;
        if (state_->revision==(std::numeric_limits<std::uint64_t>::max)())
            return Status::LimitExceeded;
        Status status;
        const auto* index=selector.path.empty()?nullptr:std::get_if<IndexSelector>(&selector.path.back());
        if(!selector.path.empty() && std::holds_alternative<DiscriminatorSelector>(selector.path.back())) {
            if(selector.path.size()>budget.remaining().depth) return Status::BudgetExceeded;
            std::uint64_t id=0;std::uint32_t declared=0;
            const auto found=locate_instance(*state_->payload,selector,id,declared,budget,selector.path.size()-1);
            if(found!=Status::Ok) return found;
            return select_union_instance(*state_,id,input,budget);
        }
        if(!selector.path.empty() && std::holds_alternative<MapKey>(selector.path.back()))
            status=write_relative(*state_->payload,1,selector,input,budget);
        else if(index) {
            if(selector.path.size()>budget.remaining().depth) return Status::BudgetExceeded;
            std::uint64_t id=0;
            std::uint32_t declared=0;
            status=locate_instance(*state_->payload,selector,id,declared,budget,selector.path.size()-1);
            if(status==Status::Ok) status=write_collection_element(*state_->payload,id,index->index,input,budget);
        } else if (std::holds_alternative<InstanceRecord>(state_->payload->value)) {
            std::uint64_t instance=0;
            std::size_t slot=0;
            status=locate_member(*state_->payload,selector,instance,slot,budget);
            if (status==Status::Ok) status=write_field(*state_->payload,*record_at(*state_->payload,instance),slot,input,budget);
        } else if (auto* block=std::get_if<TypedBlock>(&state_->payload->value)) {
            const auto index=element_index(selector);
            if (!index) return selector.path.empty()?Status::Unsupported:Status::NotFound;
            status=block->write(*index,input.kind,input.scalar,budget);
        } else {
            if (!selector.path.empty()) return Status::NotFound;
            status=write_value(*state_->payload,input,budget);
        }
        if (status!=Status::Ok) return status;
        ++state_->revision;
        return Status::Ok;
    }

    // root text의 동기 view 입력을 같은 소유 계정의 checked 후보에 복사한다.
    // view를 보존하지 않으며 예산·문자 검증·revision 실패 시 현재 값을 유지한다.
    template<class Char>
    Status write_root_text(std::basic_string_view<Char> input,OperationBudget& budget) noexcept {
        static_assert(std::is_same_v<Char,char> || std::is_same_v<Char,char16_t>);
        if(!available(state_))return Status::Precondition;
        if(state_->revision==(std::numeric_limits<std::uint64_t>::max)())return Status::LimitExceeded;
        const auto status=write_text_value(*state_->payload,input,budget);
        if(status==Status::Ok)++state_->revision;
        return status;
    }

    // scalar root는 0, 현재 단일 collection root는 1을 instance ID로 사용한다.
    // 원소 selector와 instance ID는 DDS MemberId 및 DDS instance handle과 다르다.
    Status resolve_existing(const ValueSelector& selector,ValueAddress& out,
                            OperationBudget& budget) const noexcept {
        if (!available(state_)) return Status::Precondition;
        const auto* block=std::get_if<TypedBlock>(&state_->payload->value);
        const auto* record=std::get_if<InstanceRecord>(&state_->payload->value);
        auto instance=(block || record)?std::uint64_t{1}:std::uint64_t{0};
        auto kind=AddressKind::Root;
        std::uint64_t position=0;
        if (!selector.path.empty()) {
            if(std::holds_alternative<DiscriminatorSelector>(selector.path.back())) {
                if(selector.path.size()>budget.remaining().depth) return Status::BudgetExceeded;
                std::uint32_t declared=0;
                const auto status=locate_instance(*state_->payload,selector,instance,declared,budget,selector.path.size()-1);
                if(status!=Status::Ok) return status;
                const auto* target=record_at(*state_->payload,instance);
                if(!target || !target->choice || !target->choice->selected) return Status::NotFound;
                kind=AddressKind::Discriminator;
            } else if(const auto* key=std::get_if<MapKey>(&selector.path.back())) {
                if(selector.path.size()>budget.remaining().depth) return Status::BudgetExceeded;
                std::uint32_t declared=0;std::size_t entry=0;
                const auto found=locate_instance(*state_->payload,selector,instance,declared,budget,selector.path.size()-1);
                if(found!=Status::Ok) return found;
                const auto* target=record_at(*state_->payload,instance);
                if(!target) return Status::NotFound;
                const auto lookup=find_map_entry(*state_->payload,*target,*key,entry,budget);
                if(lookup!=Status::Ok) return lookup;
                kind=AddressKind::MapEntry;position=entry;
            } else if (const auto* index=std::get_if<IndexSelector>(&selector.path.back())) {
                if(selector.path.size()>budget.remaining().depth) return Status::BudgetExceeded;
                std::uint32_t declared=0;
                const auto status=locate_instance(*state_->payload,selector,instance,declared,budget,selector.path.size()-1);
                if(status!=Status::Ok) return status;
                const auto* parent=record_at(*state_->payload,instance);
                if(parent && parent->map) return Status::Unsupported;
                const auto count=collection_size(*state_->payload,instance);
                if(!count) return Status::Unsupported;
                if(index->index>=*count) return Status::NotFound;
                kind=AddressKind::CollectionIndex;
                position=index->index;
            } else if (record) {
                std::size_t slot=0;
                const auto found=locate_member(*state_->payload,selector,instance,slot,budget);
                if (found!=Status::Ok) return found;
                const auto* target=record_at(*state_->payload,instance);
                if (!target || !target->aggregate.fields[slot].value) return Status::NotFound;
                kind=target->choice?AddressKind::UnionBranch:AddressKind::MemberSlot;
                position=slot;
            } else {
                const auto index=element_index(selector);
                if (!block || !index || *index>=block->size()) return Status::NotFound;
                kind=AddressKind::CollectionIndex;
                position=*index;
            }
        }
        const auto charged=budget.charge(1,1,0);
        if (charged!=Status::Ok) return charged;
        out={state_->storage_id,instance,kind,position,state_->revision};
        return Status::Ok;
    }

    /**
     * @brief 현재 표본을 변경하지 않고 scalar 쓰기 의도를 해소한다.
     * @note append는 정확히 sequence 끝, map 삽입은 존재하지 않는 유효 key만.
     *       후보 selector 복제는 누적 budget을 차감한 후 발행한다.
     */
    Status resolve_for_write(const ValueSelector& selector,WriteIntent& out,
                             OperationBudget& budget) const noexcept {
        if(!available(state_)) return Status::Precondition;
        WriteIntentKind kind{};std::uint64_t parent=0;
        const auto status=classify_write(*state_->payload,selector,kind,parent,budget);
        if(status!=Status::Ok) return status;
        const auto debit=charge_selector_copy(selector,budget);
        if(debit!=Status::Ok) return debit;
        try {
            WriteIntent next{kind,state_->storage_id,parent,state_->revision,selector};
            out=std::move(next);return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }
    // 발행 직전 storage/revision/경로/의도를 모두 재검사한다.
    Status apply_write(const WriteIntent& intent,const ValueInput& input,OperationBudget& budget) noexcept {
        if(!available(state_)) return Status::Precondition;
        if(state_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        std::size_t slot=0;
        const auto checked=validate_intent(*state_,*state_->payload,intent,budget,slot);
        if(checked!=Status::Ok) return checked;
        if(intent.kind==WriteIntentKind::UnionSelect)
            return select_union_instance(*state_,intent.parent_instance_id,input,budget);
        const auto status=apply_scalar_intent(*state_->payload,intent,input,budget,slot);
        if(status==Status::Ok) ++state_->revision;
        return status;
    }

    // 기존 member handle과 명시 예약을 같은 storage/revision에서 검증한다.
    Status member_by_index(std::uint64_t index,MemberLookupMode mode,OperationBudget& budget,DataMemberHandle& out) noexcept {
        if(!available(state_)) return Status::Precondition;
        return member_index(*state_,1,0,index,mode,true,out,budget);
    }
    Status member_by_name(std::string_view name,MemberLookupMode mode,OperationBudget& budget,DataMemberHandle& out) noexcept {
        if(!available(state_)) return Status::Precondition;
        return member_name(*state_,1,0,name,mode,true,out,budget);
    }
    Status describe_member(const DataMemberHandle& handle,OperationBudget& budget,RuntimeMemberInfo& out) const noexcept {
        if(!available(state_)) return Status::Precondition;
        return describe_handle(*state_,1,0,handle,out,budget);
    }
    Status resolve_member(const DataMemberHandle& handle,OperationBudget& budget,ValueSelector& out) const noexcept {
        if(!available(state_)) return Status::Precondition;
        return handle_selector(*state_,1,0,handle,out,budget);
    }
    Status write_member(const DataMemberHandle& handle,const ValueInput& input,OperationBudget& budget) noexcept {
        if(!available(state_)) return Status::Precondition;
        return write_handle(*state_,1,0,handle,input,budget);
    }

    // native Map name 문법: canonical decimal, UTF-8 및 UTF-16 무손실 변환.
    // locale, whitespace, leading zero, '+' 및 '-0'을 허용하지 않는다.
    static Status validate_map_key(const TypeRef& type,const MapKey& key,OperationBudget& budget) noexcept {
        TypeRef resolved;
        const auto status=resolve_key_type(type,resolved,budget);
        if(status!=Status::Ok) return status;
        return validate_key(resolved.spec(),key,budget);
    }
    static Status parse_map_key(const TypeRef& type,std::string_view text,OperationBudget& budget,MapKey& out) noexcept {
        TypeRef resolved;auto status=resolve_key_type(type,resolved,budget);
        if(status!=Status::Ok) return status;
        return parse_key_spec(resolved.spec(),text,budget,out);
    }
    static Status format_map_key(const TypeRef& type,const MapKey& key,OperationBudget& budget,std::string& out) noexcept {
        TypeRef resolved;auto status=resolve_key_type(type,resolved,budget);
        if(status!=Status::Ok) return status;
        status=validate_key(resolved.spec(),key,budget);
        if(status!=Status::Ok) return status;
        try {
            std::string next;
            if(const auto* v=std::get_if<std::int64_t>(&key.value)) {
                char buffer[32];const auto result=std::to_chars(buffer,buffer+sizeof(buffer),*v);
                if(result.ec!=std::errc{}) return Status::Error;
                const auto size=static_cast<std::size_t>(result.ptr-buffer);
                status=budget.charge(size,size,size);if(status!=Status::Ok) return status;
                next.assign(buffer,size);
            } else if(const auto* v=std::get_if<std::uint64_t>(&key.value)) {
                char buffer[32];const auto result=std::to_chars(buffer,buffer+sizeof(buffer),*v);
                if(result.ec!=std::errc{}) return Status::Error;
                const auto size=static_cast<std::size_t>(result.ptr-buffer);
                status=budget.charge(size,size,size);if(status!=Status::Ok) return status;
                next.assign(buffer,size);
            } else if(const auto* v=std::get_if<std::string>(&key.value)) {
                status=budget.charge(v->size(),v->size(),v->size());if(status!=Status::Ok) return status;
                next=*v;
            } else {
                const auto& wide=std::get<std::u16string>(key.value);
                if(wide.size()>(std::numeric_limits<std::size_t>::max)()/3) return Status::BudgetExceeded;
                status=budget.charge(wide.size(),wide.size(),wide.size()*3);if(status!=Status::Ok) return status;
                next.reserve(wide.size()*3);
                // validate_key에서 surrogate pair를 검증한 이후의 변환.
                for(std::size_t i=0;i<wide.size();++i) {
                    std::uint32_t cp=wide[i];
                    if(cp>=0xd800 && cp<=0xdbff) {cp=0x10000+((cp-0xd800)<<10)+(wide[++i]-0xdc00);}
                    if(cp<0x80) next.push_back(static_cast<char>(cp));
                    else {
                        unsigned tail=cp<0x800?1:cp<0x10000?2:3;
                        const unsigned prefix=tail==1?0xc0:tail==2?0xe0:0xf0;
                        next.push_back(static_cast<char>(prefix|(cp>>(6*tail))));
                        while(tail) {--tail;next.push_back(static_cast<char>(0x80|((cp>>(6*tail))&0x3f)));}
                    }
                }
            }
            out.swap(next);return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

    // 복제는 layout을 공유하지만 독립된 값/owner 장부/storage ID를 갖는다.
    Status clone(OperationBudget& budget,NativeData& out) const noexcept {
        if (!available(state_)) return Status::Precondition;
        // caller-owned 문자열로 내보낸 뒤 다시 복사하지 않고 원본 payload에서
        // 새 owner로 직접 복제한다. 자기 자신을 out으로 넘겨도 발행 전까지 원본 유지.
        const auto layout_copy=state_->payload->layout;
        const auto limits=state_->limits;
        return create_scalar(layout_copy,nullptr,limits,budget,out,state_->payload.get());
    }

    // 동일 layout의 값 복사는 root 및 대상 allocator를 교체하지 않는다.
    // leaf는 기존 checked read/write, compound는 기존 단일 후보 발행을 사용한다.
    Status copy_same_layout(const NativeData& source,OperationBudget& budget) noexcept {
        if(this==&source)return Status::InvalidArgument;
        if(!available(state_) || !available(source.state_))return Status::Precondition;
        const auto& payload=*source.state_->payload;
        if(state_->payload->layout.identity()!=payload.layout.identity())return Status::InvalidArgument;
        if(std::holds_alternative<InstanceRecord>(payload.value) || std::holds_alternative<TypedBlock>(payload.value))
            return write_complex_copy({},source,budget);
        if(payload.kind==Kind::String8 || payload.kind==Kind::String16) {
            if(state_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
            auto& target=*state_->payload;
            const auto& spec=std::get<StringSpec>(target.resolved_type.spec());
            Status status;
            if(payload.kind==Kind::String8) {
                const auto& old=std::get<Text8>(payload.value);
                status=assign_text<char>(std::get<Text8>(target.value),{old.data(),old.size()},spec,budget,true);
            } else {
                const auto& old=std::get<Text16>(payload.value);
                status=assign_text<char16_t>(std::get<Text16>(target.value),{old.data(),old.size()},spec,budget,true);
            }
            if(status==Status::Ok) ++state_->revision;
            return status;
        }
        // 동일 immutable layout의 발행된 fixed scalar는 이미 도메인 검증을 통과했다.
        // 외부 ValueInput 변환 및 재검증 없이 대상 owner/revision을 유지한다.
        if(state_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        const auto debit=budget.charge(1,1,FixedScalarStorage::width(payload.resolved_type.spec()));
        if(debit!=Status::Ok) return debit;
        static_assert(std::is_nothrow_copy_assignable_v<FixedScalarValue>);
        std::get<FixedScalarValue>(state_->payload->value)=std::get<FixedScalarValue>(payload.value);
        ++state_->revision;return Status::Ok;
    }

    // 복합 copy는 동일 선언 snapshot에서만 허용한다. assignability 변환은 WP06.
    Status read_complex_copy(const ValueSelector& selector,OperationBudget& budget,NativeData& out) const noexcept {
        if(!available(state_)) return Status::Precondition;
        return read_complex(*state_,1,state_->payload->layout.model_type(),selector,budget,out);
    }
    Status write_complex_copy(const ValueSelector& selector,const NativeData& source,OperationBudget& budget) noexcept {
        if(!available(state_) || !available(source.state_)) return Status::Precondition;
        return write_complex(*state_,1,state_->payload->layout.model_type(),selector,*source.state_,budget);
    }

    // 동일 선언 snapshot의 실제 값만 비교한다. 내부 ID/registry tombstone은 비교하지 않는다.
    Status equals(const NativeData& other,bool& out,OperationBudget& budget) const noexcept {
        if(!available(state_) || !available(other.state_)) return Status::Precondition;
        return equal_payload(*state_,*other.state_,out,budget);
    }

    // root/중첩 구조체/컬렉션의 실제 원소 수를 공통 해소한다.
    Status item_count(const ValueSelector& selector,std::size_t& out,OperationBudget& budget) const noexcept {
        if(!available(state_)) return Status::Precondition;
        if(selector.path.empty() && state_->payload->kind==Kind::Bitmask)
            return mask_count(*state_->payload,1,selector,out,budget);
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto status=locate_instance(*state_->payload,selector,id,declared,budget,selector.path.size());
        if(status!=Status::Ok) return status;
        return count_instance(*state_->payload,id,out,budget);
    }
    Status resize(const ValueSelector& selector,std::uint64_t count,OperationBudget& budget) noexcept {
        if(!available(state_)) return Status::Precondition;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=locate_instance(*state_->payload,selector,id,declared,budget,selector.path.size());
        if(found!=Status::Ok) return found;
        return resize_instance(*state_,id,count,budget);
    }

    /**
     * @brief 현재 존재하는 typed block의 지정 범위에 필요한 원소 수를 계산한다.
     * @note exact kind만 지원한다. 바이트 크기가 아닌 원소 수이며 실패 시 out을 유지한다.
     */
    Status measure_bulk(const ValueSelector& selector,BulkRequest request,std::size_t& out,
                        OperationBudget& budget) const noexcept {
        if (!available(state_)) return Status::Precondition;
        std::uint64_t id=0;
        const auto found=locate_block(*state_->payload,selector,id,budget);
        if(found!=Status::Ok) return found;
        const auto* block=block_at(*state_->payload,id);
        if (request.kind!=block->element_kind()) return Status::InvalidArgument;
        const auto charged=validate_bulk_request(request,block->size(),request.count,budget);
        if (charged!=Status::Ok) return charged;
        out=request.count;
        return Status::Ok;
    }

    /**
     * @brief 전체 컬렉션을 caller-owned 값 목록으로 반환한다.
     * @note 현재 exact-kind 고정 스칼라만 지원한다. 출력 allocation은 owner cap 외부이며
     *       논리적 처리량으로 제한한다. 전체 후보 준비 후 swap하여 실패 시 기존 out을 보존한다.
     */
    Status read_collection_as(const ValueSelector& selector,Kind kind,OperationBudget& budget,
                              std::vector<ValueInput>& out) const noexcept {
        if (!available(state_)) return Status::Precondition;
        std::uint64_t id=0;
        std::uint32_t declared=0;
        const auto found=locate_instance(*state_->payload,selector,id,declared,budget,selector.path.size());
        if(found!=Status::Ok) return found;
        return read_owned_collection(*state_->payload,id,kind,budget,out);
    }

    /**
     * @brief 같은 owner 장부에서 전체 typed block 교체 후보를 구성한다.
     * @note 고정 배열은 동일 extent, sequence는 선언 bound를 유지한다.
     *       오류 시 값/크기/revision 및 기존 접근자 권한을 변경하지 않는다.
     */
    Status replace_collection(const ValueSelector& selector,const std::vector<ValueInput>& input,
                              OperationBudget& budget) noexcept {
        if (!available(state_)) return Status::Precondition;
        std::uint64_t id=0;
        std::uint32_t declared=0;
        const auto found=locate_instance(*state_->payload,selector,id,declared,budget,selector.path.size());
        if(found!=Status::Ok) return found;
        if (state_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        const auto status=replace_owned_collection(*state_->payload,id,input,budget);
        if (status==Status::Ok) ++state_->revision;
        return status;
    }

    /**
     * @brief 현재 root typed collection의 native bytes를 호출자 버퍼에 복사한다.
     * @param output 실제 유효한 외부 바이트 버퍼 (capacity는 bytes)
     * @note 결과 원소 수는 성공 시에만 변경. 출력 범위와 result/budget/authority
     *       객체는 서로 겹치지 않아야 한다. CDR 또는 endian 변환 API가 아니다.
     */
    Status read_collection_block(const ValueSelector& selector,BulkRequest request,
                                 MutableByteView output,BulkResult& result,OperationBudget& budget) const noexcept {
        if (!available(state_)) return Status::Precondition;
        std::uint64_t id=0;
        const auto found=locate_block(*state_->payload,selector,id,budget);
        if(found!=Status::Ok) return found;
        const auto* block=block_at(*state_->payload,id);
        return block->read_block(request,output,result,budget);
    }

    /**
     * @brief 이미 존재하는 원소 범위를 정확한 native holder bytes로 교체한다.
     * @note 입력 크기는 count*holder width와 동일해야 한다. 크기 변경은 resize/replace.
     *       실패 시 원본 및 revision 보존. 빈 범위 성공은 revision을 변경하지 않는다.
     */
    Status write_collection_block(const ValueSelector& selector,BulkRequest request,
                                  ByteView input,OperationBudget& budget) noexcept {
        if (!available(state_)) return Status::Precondition;
        std::uint64_t id=0;
        const auto found=locate_block(*state_->payload,selector,id,budget);
        if(found!=Status::Ok) return found;
        auto* block=block_at(*state_->payload,id);
        if (request.count && state_->revision==(std::numeric_limits<std::uint64_t>::max)())
            return Status::LimitExceeded;
        const auto status=block->write_block(request,input,budget);
        if (status==Status::Ok && request.count) ++state_->revision;
        return status;
    }

    // Optional 멤버 제거. 부재 상태는 멱등 성공이며 revision을 변경하지 않는다.
    // 명시적 insert preview. 일반 write는 이미 존재하는 key만 수정한다.
    Status insert_map(const ValueSelector& selector,const MapKey& key,const ValueInput& input,
                      OperationBudget& budget) noexcept {
        if(!available(state_)) return Status::Precondition;
        if(state_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=locate_instance(*state_->payload,selector,id,declared,budget,selector.path.size());
        if(found!=Status::Ok) return found;
        const auto status=write_map_value(*state_->payload,id,key,input,budget,true,true);
        if(status==Status::Ok) ++state_->revision;
        return status;
    }
    // 복합 값의 기본 subtree 생성은 same-owner 미발행 후보에서 완료한다.
    // native discriminator와 branch ID를 독립 전달하여 PSM 숫자 충돌을 피한다.
    Status union_active_member(const ValueSelector& selector,std::optional<MemberId>& out,
                               OperationBudget& budget) const noexcept {
        if(!available(state_)) return Status::Precondition;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=locate_instance(*state_->payload,selector,id,declared,budget,selector.path.size());
        if(found!=Status::Ok) return found;
        return active_union_member(*state_->payload,id,out,budget);
    }
    Status write_union_branch(const ValueSelector& selector,MemberId member,
                              const ValueInput& discriminator,const ValueInput& input,
                              OperationBudget& budget) noexcept {
        if(!available(state_)) return Status::Precondition;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=locate_instance(*state_->payload,selector,id,declared,budget,selector.path.size());
        if(found!=Status::Ok) return found;
        return write_union_instance(*state_,id,member,discriminator,input,budget);
    }
    Status select_union(const ValueSelector& selector,const ValueInput& input,
                        OperationBudget& budget) noexcept {
        if(!available(state_)) return Status::Precondition;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=locate_instance(*state_->payload,selector,id,declared,budget,selector.path.size());
        if(found!=Status::Ok) return found;
        return select_union_instance(*state_,id,input,budget);
    }
    Status insert_map_child(const ValueSelector& selector,const MapKey& key,
                            OperationBudget& budget) noexcept {
        if(!available(state_)) return Status::Precondition;
        if(state_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=locate_instance(*state_->payload,selector,id,declared,budget,selector.path.size());
        if(found!=Status::Ok) return found;
        return insert_map_child_instance(*state_,id,key,budget);
    }
    // Optional 존재 여부는 변경 없이 검사하고 명시 ensure만 기본값을 생성한다.
    Status optional_present(const ValueSelector& selector,bool& out,OperationBudget& budget) const noexcept {
        if(!available(state_)) return Status::Precondition;
        std::uint64_t parent=0;std::size_t slot=0;bool present=false;
        const auto status=optional_slot(*state_->payload,1,selector,parent,slot,present,budget);
        if(status==Status::Ok) out=present;
        return status;
    }
    Status ensure_optional(const ValueSelector& selector,OperationBudget& budget) noexcept {
        if(!available(state_)) return Status::Precondition;
        return ensure_optional_instance(*state_,1,selector,budget);
    }
    // Clear는 성공한 same-owner 후보만 발행한다.
    Status clear(ClearMode mode,const ValueSelector& selector,OperationBudget& budget) noexcept {
        if(!available(state_)) return Status::Precondition;
        return clear_instance(*state_,1,mode,selector,budget);
    }
    Status erase(const ValueSelector& selector,OperationBudget& budget) noexcept {
        if (!available(state_)) return Status::Precondition;
        if(!selector.path.empty()) {
            if(const auto* key=std::get_if<MapKey>(&selector.path.back())) {
                if(selector.path.size()>budget.remaining().depth) return Status::BudgetExceeded;
                if(state_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
                std::uint64_t id=0;std::uint32_t declared=0;
                const auto found=locate_instance(*state_->payload,selector,id,declared,budget,selector.path.size()-1);
                if(found!=Status::Ok) return found;
                return erase_map_value(*state_,id,*key,budget);
            }
        }
        if (!std::holds_alternative<InstanceRecord>(state_->payload->value)) return Status::Unsupported;
        std::uint64_t instance=0;
        std::size_t slot=0;
        const auto found=locate_member(*state_->payload,selector,instance,slot,budget);
        if (found!=Status::Ok) return found;
        auto* record=record_at(*state_->payload,instance);
        const auto& definition=record_slots(*state_->payload,*record)[slot];
        if (!definition.optional) return Status::Precondition;
        auto& field=record->aggregate.fields[slot];
        if (!field.value) return Status::Ok;
        if (state_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        const auto status=erase_optional_field(*state_->payload,instance,slot,budget);
        if(status==Status::Ok) ++state_->revision;
        return status;
    }

    // Native 전용: 절대 bitfield 위치 접근. PSM MemberId 계약과 독립적이다.
    // Bitmask flag와 holder 값은 동일 scalar 저장을 사용한다.
    Status read_bitmask_flag(const ValueSelector& path,std::uint32_t position,bool& out,OperationBudget& budget) const noexcept {
        if(!available(state_)) return Status::Precondition;
        return mask_flag(*state_->payload,1,path,position,out,budget);
    }
    Status bitmask_flag_by_name(const ValueSelector& path,std::string_view name,std::uint32_t& out,OperationBudget& budget) const noexcept {
        if(!available(state_)) return Status::Precondition;
        return mask_flag_name(*state_->payload,1,path,name,out,budget);
    }
    Status bitmask_item_count(const ValueSelector& path,std::size_t& out,OperationBudget& budget) const noexcept {
        if(!available(state_)) return Status::Precondition;
        return mask_count(*state_->payload,1,path,out,budget);
    }
    Status write_bitmask_flag(const ValueSelector& path,std::uint32_t position,bool enabled,OperationBudget& budget) noexcept {
        if(!available(state_)) return Status::Precondition;
        if(state_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        const auto status=set_mask_flag(*state_->payload,1,path,position,enabled,budget);
        if(status==Status::Ok) ++state_->revision;
        return status;
    }
    Status read_bitfield(const ValueSelector& path,std::uint32_t position,ValueInput& out,
                         OperationBudget& budget) const noexcept {
        if(!available(state_)) return Status::Precondition;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=locate_instance(*state_->payload,path,id,declared,budget,path.path.size());
        if(found!=Status::Ok) return found;
        return read_bitfield_at(*state_->payload,id,position,out,budget);
    }
    Status write_bitfield(const ValueSelector& path,std::uint32_t position,const ValueInput& input,
                          OperationBudget& budget) noexcept {
        if(!available(state_)) return Status::Precondition;
        if(state_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=locate_instance(*state_->payload,path,id,declared,budget,path.path.size());
        if(found!=Status::Ok) return found;
        const auto status=write_bitfield_at(*state_->payload,id,position,input,budget);
        if(status==Status::Ok) ++state_->revision;
        return status;
    }
    Status bind_read(const ValueLayout&,ConstBoundAccess&) const noexcept;
    Status begin_write(const ValueLayout&,StagedWrite&,OperationBudget&) noexcept;
    Status loan(const ValueSelector&,LoanLease&,OperationBudget&) noexcept;
    Status loan(const ValueSelector&,LoanMode,LoanLease&,OperationBudget&) noexcept;
    Status return_loan(LoanLease&) noexcept;

    // 실제 allocator 요청 바이트의 순간값. scalar에는 compound instance가 없다.
    Status storage_usage(DataStorageUsage& out) const noexcept {
        if (!live(state_) || callback_busy(state_)) return Status::Precondition;
        out={(std::holds_alternative<TypedBlock>(state_->payload->value) ||
              std::holds_alternative<InstanceRecord>(state_->payload->value))?
                 std::size_t{1}+state_->payload->live_children:std::size_t{0},
             live_reservation_count(*state_),state_->loans.size(),state_->account.requested_bytes().value_or(0)};
        return Status::Ok;
    }
    ValueLayout layout() const noexcept { return live(state_) && !callback_busy(state_)?state_->payload->layout:ValueLayout{}; }
    explicit operator bool() const noexcept { return live(state_); }

private:
    friend class BindingDataReference;
    friend class ConstBoundAccess;
    friend class LoanLease;
    friend class StagedWrite;
    friend class DynamicDecoder;
    Status begin_decode(const ValueLayout&,StagedWrite&,OperationBudget&) noexcept;
    // 완전 교체 primitive root decode만 count를 전달한다. 일반 Edit/Graph는 복제 경로 유지.
    Status begin_decode_collection(const ValueLayout&,std::size_t count,StagedWrite&,OperationBudget&) noexcept;
    // exact leaf decode의 완전히 검증된 wire extent를 가진 새 값만 전달한다.
    Status begin_decode_leaf(const ValueLayout&,const ValueInput&,StagedWrite&,OperationBudget&) noexcept;
    Status begin_stage(const ValueLayout&,StagedWrite&,OperationBudget&,bool decode,
                       std::optional<std::size_t> replacement_count={},
                       const ValueInput* replacement_leaf=nullptr,
                       bool exact_aggregate=false) noexcept;

    // String8/16, 문자열 collection 및 map key의 공통 native 저장 연산.
    // 같은 owner의 지역 후보를 검증한 후 교체하며 CDR 바이트 처리는 하지 않는다.
    template<class Char>
    struct StringSampleStorage {
        static_assert(std::is_same_v<Char,char> || std::is_same_v<Char,char16_t>);
        using View=std::basic_string_view<Char>;
        using Value=std::basic_string<Char>;
        using Storage=std::basic_string<Char,std::char_traits<Char>,SampleStorageAllocator<Char>>;

        // 기본값 view는 원본 불변 TypeRef가 보유한 metadata에 귀속된다.
        // ref steps를 사용해 상위 누적 작업량에도 소비를 반영할 수 있게 한다.
        static std::optional<View> default_for(const TypeRef& type,std::size_t& steps) {
            const auto metadata=type.metadata();
            if (std::holds_alternative<AliasSpec>(type.spec()) && metadata && metadata->parts().defaults) {
                const auto selected=metadata->parts().defaults->lookup_alias_with_budget(type.node(),steps);
                if (selected.kind==MemberDefaultKind::Unknown) return std::nullopt;
                if (selected.kind==MemberDefaultKind::AliasDefault)
                    return View(std::get<Value>(*selected.value));
            }
            return View{};
        }
    };

    using Text8=StringSampleStorage<char>::Storage;
    using Text16=StringSampleStorage<char16_t>::Storage;
    // root Structure는 fixed scalar/text 필드를 조밀하게 저장한다.
    // 문자열 객체 자체는 슬롯에 위치하며 동적 문자 버퍼만 같은 owner 장부에서 할당한다.
    // immutable layout 및 공통 root authority를 유지한다.
    struct ChildInstance { std::uint64_t id; };
    using FieldValue=std::variant<FixedScalarValue,Text8,Text16,ChildInstance>;
    struct AggregateValueSlots {
        struct Field { std::uint32_t resolved_node=0; std::optional<FieldValue> value; };
        using Fields=std::vector<Field,SampleStorageAllocator<Field>>;
        explicit AggregateValueSlots(const SampleStorageAllocator<std::byte>& account)
            : fields(SampleStorageAllocator<Field>(account)) {}
        Fields fields;
    };
    // 문자열 컬렉션은 원소별 variant/child ID가 아닌 하나의 정확한 문자열 vector.
    // vector 및 각 문자열의 동적 buffer는 동일 owner allocator에 귀속된다.
    template<class Char> using TextValues=std::vector<typename StringSampleStorage<Char>::Storage,
        SampleStorageAllocator<typename StringSampleStorage<Char>::Storage>>;
    struct TextCollection {
        std::uint32_t declared,resolved;
        std::variant<TextValues<char>,TextValues<char16_t>> values;
        TextCollection(std::uint32_t d,std::uint32_t r,Kind kind,const SampleStorageAllocator<std::byte>& owner)
            : declared(d),resolved(r),values(std::in_place_type<TextValues<char>>,
                SampleStorageAllocator<Text8>(owner)) {
            if(kind==Kind::String16) values.emplace<TextValues<char16_t>>(SampleStorageAllocator<Text16>(owner));
        }
        std::size_t size() const noexcept {
            return std::visit([](const auto& v){return v.size();},values);
        }
    };
    struct InstanceRecord {
        explicit InstanceRecord(const SampleStorageAllocator<std::byte>& account,
                                std::uint32_t layout_node=0,std::size_t logical_depth=1)
            : node(layout_node),depth(logical_depth),aggregate(account) {}
        std::uint32_t node;
        std::size_t depth;
        std::uint64_t parent_id=0;
        bool alive=true;
        AggregateValueSlots aggregate;
        // collection record에는 aggregate 필드가 없으며 동일 owner typed block만 활성화한다.
        std::optional<TypedBlock> block;
        // 복합 원소는 동일 flat registry의 ID만 저장. 빈 sequence도 활성 optional로 구별.
        using Elements=std::vector<std::uint64_t,SampleStorageAllocator<std::uint64_t>>;
        std::optional<Elements> elements;
        std::optional<TextCollection> text;
        // Map은 기존 owner 필드 vector를 [key,value] 쌍으로 재사용한다.
        // 명시적인 map shape tag로 선언 멤버 slot과 혼동하지 않는다.
        struct MapShape {std::uint32_t key,value;};
        std::optional<MapShape> map;
        // 정렬된 key 순서 → 삽입 순서 ordinal. key 값은 중복 보유하지 않는다.
        using MapIndex=std::vector<std::size_t,SampleStorageAllocator<std::size_t>>;
        std::optional<MapIndex> map_index;
        // discriminator와 활성 선언 slot은 하나의 후보에서만 변경한다.
        // selected=false는 아직 공개되지 않은 초기화 후보에서만 허용된다.
        struct UnionShape {
            std::uint32_t declared,resolved;
            FixedScalarValue discriminator;
            std::optional<std::size_t> active;
            bool selected=false;
            bool explicit_initial=false;
        };
        std::optional<UnionShape> choice;
        // 논리 비트 위치 저장; CDR 및 C++ bit-field ABI가 아니다.
        using BitBytes=std::vector<std::uint8_t,SampleStorageAllocator<std::uint8_t>>;
        std::optional<BitBytes> bits;
    };
    // 원본 선언을 참조하고 한 가지 값만 보유한다. text의 allocator는 root 장부와 동일하다.
    struct PayloadState {
        PayloadState(ValueLayout layout_value,TypeRef resolved,Kind scalar_kind,
                     const SampleStorageAllocator<std::byte>& owner)
            : layout(std::move(layout_value)),resolved_type(std::move(resolved)),kind(scalar_kind),
              children(SampleStorageAllocator<InstanceRecord>(owner)) {}
        ValueLayout layout;
        TypeRef resolved_type;
        Kind kind;
        std::variant<FixedScalarValue,Text8,Text16,TypedBlock,InstanceRecord> value;
        // ID 1은 root, ID >=2는 children[id-2]. 삭제된 ID는 tombstone으로 유지한다.
        // 동적 내용은 즉시 회수하며 registry capacity 자체는 owner 장부에 남는다.
        std::vector<InstanceRecord,SampleStorageAllocator<InstanceRecord>> children;
        std::size_t live_children=0;
    };
    // control은 root 소멸 이후 남을 수 있지만 payload를 보유하지 않는다.
    // 대여/단계/콜백의 실행 경계는 이후에도 동일 authority를 사용한다.
    struct LoanRecord {
        LoanToken token;
        std::uint64_t instance;
        std::uint32_t declared_node;
        LoanMode mode;
    };
    // Optional/append 예약은 owning selector를 저장하지 않고 검증된 단일 ID만 보유.
    struct MemberReservation {DataMemberHandle handle;};
    struct StorageState {
        StorageState(DataAccessLimits configured,SampleStorageAllocator<std::byte> owner,
                     std::shared_ptr<PayloadState> value)
            : limits(configured),account(std::move(owner)),payload(std::move(value)),
              loans(SampleStorageAllocator<LoanRecord>(account)),
              reservations(SampleStorageAllocator<MemberReservation>(account)) {}
        std::uint64_t storage_id=0,revision=1,next_serial=1;
        bool root_alive=true;
        std::optional<std::uint64_t> active_leaf_serial,active_stage_serial;
        std::size_t scoped_access_count=0;
        bool callback_active=false;
        DataAccessLimits limits;
        SampleStorageAllocator<std::byte> account;
        std::shared_ptr<PayloadState> payload;
        // stage handle은 control만 보유. revoke 시 후보도 즉시 회수한다.
        std::shared_ptr<PayloadState> staged_payload;
        bool stage_poisoned=false;
        // 활성 대여 경로만 보유한다. 뒤쪽이 active leaf, 앞쪽은 suspended.
        std::vector<LoanRecord,SampleStorageAllocator<LoanRecord>> loans;
        std::vector<MemberReservation,SampleStorageAllocator<MemberReservation>> reservations;
    };

    // 국소 append journal. 공개된 기존 ID는 그대로 보존한다. 실패한 신규
    // record는 아직 외부에 노출되지 않았으므로 tail을 제거한다.
    // reserve로 증가한 capacity는 owner 장부에 남고 실제 allocation으로 계속 계산된다.
    // 호출자는 단일 authority를 독점하며 callback/loan 재진입을 허용하지 않는다.
    class AppendJournal final {
    public:
        explicit AppendJournal(PayloadState& payload,std::uint64_t sequence=0) noexcept
            : payload_(payload),size_(payload.children.size()),live_(payload.live_children),sequence_(sequence),
              elements_(sequence?record_at(payload,sequence)->elements->size():0) {}
        AppendJournal(const AppendJournal&)=delete;
        AppendJournal& operator=(const AppendJournal&)=delete;
        ~AppendJournal() noexcept {
            if(committed_) return;
            if(sequence_) {
                auto& values=*record_at(payload_,sequence_)->elements;
                while(values.size()>elements_) values.pop_back();
            }
            while(payload_.children.size()>size_) payload_.children.pop_back();
            payload_.live_children=live_;
        }
        void commit() noexcept {committed_=true;}
    private:
        PayloadState& payload_;
        std::size_t size_,live_;
        std::uint64_t sequence_;
        std::size_t elements_;
        bool committed_=false;
    };

    // Flat registry: 자식의 destructor가 다른 자식 소유권을 재귀 해제하지 않는다.
    // ID는 이 root의 storage_id 안에서만 해석되며 registry 이동 후에도 안정적이다.
    static const InstanceRecord* record_at(const PayloadState& payload,std::uint64_t id) noexcept {
        if (id==1) return std::get_if<InstanceRecord>(&payload.value);
        if (id<2 || id-2>=payload.children.size()) return nullptr;
        const auto& record=payload.children[static_cast<std::size_t>(id-2)];
        return record.alive?&record:nullptr;
    }
    static InstanceRecord* record_at(PayloadState& payload,std::uint64_t id) noexcept {
        return const_cast<InstanceRecord*>(record_at(static_cast<const PayloadState&>(payload),id));
    }
    static const TypedBlock* block_at(const PayloadState& payload,std::uint64_t id) noexcept {
        if(id==1) return std::get_if<TypedBlock>(&payload.value);
        const auto* record=record_at(payload,id);
        return record && record->block?&*record->block:nullptr;
    }
    static TypedBlock* block_at(PayloadState& payload,std::uint64_t id) noexcept {
        return const_cast<TypedBlock*>(block_at(static_cast<const PayloadState&>(payload),id));
    }
    // bound reader와 stage는 같은 child lookup을 사용한다. 삭제된 ID는 반환하지 않는다.
    static Status lookup_collection_child(const PayloadState& payload,std::uint64_t instance,
                                          std::uint64_t index,std::uint64_t& out,
                                          OperationBudget& budget) noexcept {
        const auto* record=record_at(payload,instance);
        if(!record) return Status::NotFound;
        if(!record->elements) return Status::Unsupported;
        if(index>=record->elements->size()) return Status::NotFound;
        const auto child=(*record->elements)[static_cast<std::size_t>(index)];
        const auto* item=record_at(payload,child);
        if(!item || item->parent_id!=instance) return Status::Error;
        const auto debit=budget.charge(1,1,0);
        if(debit==Status::Ok) out=child;
        return debit;
    }
    // 기본 typed block과 복합 ID 배열은 동일 count 조회를 사용한다.
    static std::optional<std::size_t> collection_size(const PayloadState& payload,std::uint64_t id) noexcept {
        if(id==1) {
            if(const auto* block=std::get_if<TypedBlock>(&payload.value)) return block->size();
        }
        const auto* record=record_at(payload,id);
        if(id!=1 && record && record->block) return record->block->size();
        if(record && record->elements) return record->elements->size();
        if(record && record->text) return record->text->size();
        if(record && record->map) return record->aggregate.fields.size()/2;
        return {};
    }
    // 기존 불변 layout에서 원소 선언 및 alias 해소된 노드를 가져온다.
    // 구조체/배열/시퀀스 원소만 이번 범위; 문자열 원소/Map/Union은 후속.
    static Status collection_shape(const PayloadState& payload,std::uint32_t node,
                                   std::uint32_t& declared,std::uint32_t& resolved,
                                   bool& compound,OperationBudget& budget) noexcept {
        const auto& layout=*payload.layout.state_;
        const auto& plan=layout.nodes[node];
        if(!plan.element || (plan.kind!=Kind::Array && plan.kind!=Kind::Sequence))
            return Status::Unsupported;
        declared=resolved=*plan.element;
        while(layout.nodes[resolved].related) {
            const auto debit=budget.charge(1,0,0);
            if(debit!=Status::Ok) return debit;
            resolved=*layout.nodes[resolved].related;
        }
        const auto kind=layout.nodes[resolved].kind;
        compound=kind==Kind::Structure || kind==Kind::Array || kind==Kind::Sequence || kind==Kind::Map || kind==Kind::Union || kind==Kind::Bitset ||
            kind==Kind::String8 || kind==Kind::String16; // record-backed, text는 scalar element
        return compound || FixedScalarStorage::width(layout.model.arena()->at(layout.model_nodes[resolved]))?
            Status::Ok:Status::Unsupported;
    }
    static Status count_instance(const PayloadState& payload,std::uint64_t id,std::size_t& out,
                                 OperationBudget& budget) noexcept {
        if(const auto count=collection_size(payload,id)) {
            const auto debit=budget.charge(1,0,0);
            if(debit==Status::Ok) out=*count;
            return debit;
        }
        const auto* record=record_at(payload,id);
        if(!record) return Status::Unsupported;
        if(record->bits) return bitfield_count(payload,*record,out,budget);
        if(record->choice) {
            const auto debit=budget.charge(1,0,0);
            if(debit!=Status::Ok) return debit;
            if(!record->choice->selected) return Status::Precondition;
            out=record->choice->active?2:1;return Status::Ok;
        }
        const auto count=record->aggregate.fields.size();
        const auto debit=budget.charge(count,count,0);
        if(debit!=Status::Ok) return debit;
        std::size_t present=0;
        for(const auto& field:record->aggregate.fields) if(field.value) ++present;
        out=present;return Status::Ok;
    }

    // Bitmask의 실제 holder를 찾아 read/write가 동일한 선언 bound를 사용하게 한다.
    static Status mask_value(const PayloadState& payload,std::uint64_t base,const ValueSelector& path,
                             const BitmaskSpec*& out,std::uint64_t& bits,OperationBudget& budget) noexcept {
        const TypeSpec* spec=nullptr;
        const auto& steps=path.path;
        if(steps.empty()) {
            if(base!=1 || payload.kind!=Kind::Bitmask) return Status::Unsupported;
            spec=&payload.resolved_type.spec();
        } else {
            if(steps.size()>budget.remaining().depth) return Status::BudgetExceeded;
            std::uint64_t id=0;std::uint32_t declared=0;
            const auto found=locate_instance(payload,path,id,declared,budget,steps.size()-1,base);
            if(found!=Status::Ok) return found;
            const auto* record=record_at(payload,id);
            if(const auto* member=std::get_if<MemberSelector>(&steps.back())) {
                if(!record || record->block || record->map || record->elements || record->text || record->bits)
                    return Status::Unsupported;
                std::size_t slot=0;
                const auto status=find_slot(payload,*record,member->id,slot,budget);
                if(status!=Status::Ok) return status;
                if(record->choice && record->choice->active!=slot) return Status::NotFound;
                spec=&field_spec(payload,record->aggregate.fields[slot]);
            } else if(std::holds_alternative<IndexSelector>(steps.back())) {
                const auto* block=block_at(payload,id);
                if(!block) return Status::Unsupported;
                spec=&block->resolved_.spec();
            } else if(const auto* key=std::get_if<MapKey>(&steps.back())) {
                if(!record || !record->map) return Status::Unsupported;
                std::size_t ordinal=0;
                const auto status=find_map_entry(payload,*record,*key,ordinal,budget);
                if(status!=Status::Ok) return status;
                spec=&field_spec(payload,record->aggregate.fields[2*ordinal+1]);
            } else return Status::Unsupported;
        }
        const auto* mask=std::get_if<BitmaskSpec>(spec);
        if(!mask) return Status::Unsupported;
        ValueInput value{};
        Status status;
        if(steps.empty()) {
            status=budget.charge(1,1,FixedScalarStorage::width(*spec));
            if(status==Status::Ok) value={Kind::Bitmask,FixedScalarStorage::export_value(std::get<FixedScalarValue>(payload.value))};
        } else status=read_relative(payload,base,path,value,budget);
        if(status!=Status::Ok) return status;
        const auto* v=std::get_if<std::uint64_t>(&value.scalar);
        if(!v || value.kind!=Kind::Bitmask) return Status::Error;
        out=mask;bits=*v;return Status::Ok;
    }
    static Status mask_flag(const PayloadState& payload,std::uint64_t base,const ValueSelector& path,
                            std::uint32_t position,bool& out,OperationBudget& budget) noexcept {
        const BitmaskSpec* mask=nullptr;std::uint64_t bits=0;
        const auto status=mask_value(payload,base,path,mask,bits,budget);
        if(status!=Status::Ok) return status;
        if(position>=mask->bound || position>=64) return Status::NotFound;
        out=(bits&(std::uint64_t{1}<<position))!=0;return Status::Ok;
    }
    static Status mask_flag_name(const PayloadState& payload,std::uint64_t base,const ValueSelector& path,
                                 std::string_view name,std::uint32_t& out,OperationBudget& budget) noexcept {
        const BitmaskSpec* mask=nullptr;std::uint64_t bits=0;
        const auto status=mask_value(payload,base,path,mask,bits,budget);
        if(status!=Status::Ok) return status;
        for(const auto& flag:mask->flags) {
            const auto debit=budget.charge(1,1,(std::min)(name.size(),flag.name.size()));
            if(debit!=Status::Ok) return debit;
            if(name==flag.name) {out=flag.position;return Status::Ok;}
        }
        return Status::NotFound;
    }
    static Status mask_count(const PayloadState& payload,std::uint64_t base,const ValueSelector& path,
                             std::size_t& out,OperationBudget& budget) noexcept {
        const BitmaskSpec* mask=nullptr;std::uint64_t bits=0;
        const auto status=mask_value(payload,base,path,mask,bits,budget);
        if(status!=Status::Ok) return status;
        const auto debit=budget.charge(mask->flags.size(),mask->flags.size(),0);if(debit!=Status::Ok) return debit;
        std::size_t count=0;
        for(const auto& flag:mask->flags) if(bits&(std::uint64_t{1}<<flag.position)) ++count;
        out=count;return Status::Ok;
    }
    // unnamed bit도 선언 bound 내에서는 보존한다. named set count와 별개이다.
    static Status set_mask_flag(PayloadState& payload,std::uint64_t base,const ValueSelector& path,
                                std::uint32_t position,bool enabled,OperationBudget& budget) noexcept {
        const BitmaskSpec* mask=nullptr;std::uint64_t bits=0;
        const auto status=mask_value(payload,base,path,mask,bits,budget);
        if(status!=Status::Ok) return status;
        if(position>=mask->bound || position>=64) return Status::NotFound;
        const auto bit=std::uint64_t{1}<<position;
        const ValueInput value{Kind::Bitmask,enabled?bits|bit:bits&~bit};
        return path.path.empty()?write_value(payload,value,budget):write_relative(payload,base,path,value,budget);
    }

    // 원본 Arena의 상속 chain을 budget 내에서 방문한다. 위치는 MemberId가 아니다.
    template<class Visitor>
    static Status visit_bitfields(const PayloadState& payload,const InstanceRecord& record,
                                  OperationBudget& budget,Visitor visitor) noexcept {
        if(!record.bits) return Status::Unsupported;
        try {
            const auto& layout=*payload.layout.state_;
            const auto arena=layout.model.arena();
            auto node=layout.model_nodes[record.node];
            for(;;) {
                const auto step=budget.charge(1,0,0);
                if(step!=Status::Ok) return step;
                const auto& spec=arena->at(node);
                if(const auto* alias=std::get_if<AliasSpec>(&spec)) {
                    node=alias->base;continue;
                }
                const auto* bits=std::get_if<BitsetSpec>(&spec);
                if(!bits) return Status::Error;
                for(std::size_t i=0;i<bits->fields.size();++i) {
                    const auto debit=budget.charge(1,1,0);
                    if(debit!=Status::Ok) return debit;
                    if(!visitor(bits->fields[i],arena->bitfield_position(node,i))) return Status::Ok;
                }
                if(!bits->base) return Status::Ok;
                node=*bits->base;
            }
        } catch(...) {return Status::Error;}
    }
    // 명명된 선언 필드 수만 반환한다. 예약 gap은 포함하지 않는다.
    static Status bitfield_count(const PayloadState& payload,const InstanceRecord& record,
                                 std::size_t& out,OperationBudget& budget) noexcept {
        std::size_t count=0;
        const auto status=visit_bitfields(payload,record,budget,[&](const BitfieldSpec&,std::uint32_t){
            ++count;return true;
        });
        if(status==Status::Ok) out=count;
        return status;
    }
    // 절대 논리 위치가 필드 시작점과 일치해야 한다.
    static Status locate_bitfield(const PayloadState& payload,const InstanceRecord& record,
                                  std::uint32_t position,const BitfieldSpec*& out,
                                  OperationBudget& budget) noexcept {
        const BitfieldSpec* found=nullptr;
        const auto status=visit_bitfields(payload,record,budget,[&](const BitfieldSpec& field,std::uint32_t offset){
            if(offset!=position) return true;
            found=&field;return false;
        });
        if(status!=Status::Ok) return status;
        if(!found) return Status::NotFound;
        out=found;return Status::Ok;
    }
    static bool signed_holder(Kind kind) noexcept {
        return kind==Kind::Int8 || kind==Kind::Int16 || kind==Kind::Int32 || kind==Kind::Int64;
    }
    static std::uint64_t field_mask(std::uint32_t width) noexcept {
        return width==64?(std::numeric_limits<std::uint64_t>::max)():((std::uint64_t{1}<<width)-1);
    }
    // 내장 정수 변환의 implementation-defined signed overflow를 피한다.
    static std::int64_t signed_bits(std::uint64_t value,std::uint32_t width) noexcept {
        if(!(value & (std::uint64_t{1}<<(width-1)))) return static_cast<std::int64_t>(value);
        const auto magnitude=(field_mask(width)-value)+1;
        if(magnitude==(std::uint64_t{1}<<63)) return (std::numeric_limits<std::int64_t>::min)();
        return -static_cast<std::int64_t>(magnitude);
    }
    // 읽기는 원본 holder Kind를 유지하고 output은 성공 시에만 변경한다.
    static Status read_bitfield_at(const PayloadState& payload,std::uint64_t id,std::uint32_t position,
                                   ValueInput& out,OperationBudget& budget) noexcept {
        const auto* record=record_at(payload,id);
        if(!record) return Status::NotFound;
        const BitfieldSpec* field=nullptr;
        const auto found=locate_bitfield(payload,*record,position,field,budget);
        if(found!=Status::Ok) return found;
        const auto debit=budget.charge(field->width,1,sizeof(std::uint64_t));
        if(debit!=Status::Ok) return debit;
        std::uint64_t value=0;
        for(std::uint32_t i=0;i<field->width;++i) {
            const auto bit=static_cast<std::uint64_t>(position)+i;
            if((*record->bits)[static_cast<std::size_t>(bit/8)] & (1u<<(bit%8)))
                value|=std::uint64_t{1}<<i;
        }
        ScalarValue result=value;
        if(field->holder==Kind::Boolean) result=bool(value);
        else if(signed_holder(field->holder)) result=signed_bits(value,field->width);
        out={field->holder,std::move(result)};
        return Status::Ok;
    }
    // 정확한 holder와 실제 bit width를 모두 검사하고 차감 완료 후에만 저장한다.
    static Status write_bitfield_at(PayloadState& payload,std::uint64_t id,std::uint32_t position,
                                    const ValueInput& input,OperationBudget& budget) noexcept {
        auto* record=record_at(payload,id);
        if(!record) return Status::NotFound;
        const BitfieldSpec* field=nullptr;
        const auto found=locate_bitfield(payload,*record,position,field,budget);
        if(found!=Status::Ok) return found;
        FixedScalarValue fixed;
        const auto prepared=FixedScalarStorage::prepare(PrimitiveSpec{field->holder},input.kind,input.scalar,budget,fixed);
        if(prepared!=Status::Ok) return prepared;
        const auto mask=field_mask(field->width);
        std::uint64_t value=0;
        if(const auto* b=std::get_if<bool>(&fixed)) value=*b?1:0;
        else if(const auto* s=std::get_if<std::int64_t>(&fixed)) {
            value=static_cast<std::uint64_t>(*s)&mask;
            if(signed_bits(value,field->width)!=*s) return Status::InvalidArgument;
        } else if(const auto* u=std::get_if<std::uint64_t>(&fixed)) {
            if(*u>mask) return Status::InvalidArgument;
            value=*u;
        } else return Status::InvalidArgument;
        const auto debit=budget.charge(field->width,1,sizeof(std::uint64_t));
        if(debit!=Status::Ok) return debit;
        for(std::uint32_t i=0;i<field->width;++i) {
            const auto bit=static_cast<std::uint64_t>(position)+i;
            auto& byte=(*record->bits)[static_cast<std::size_t>(bit/8)];
            const auto bitmask=static_cast<std::uint8_t>(1u<<(bit%8));
            if(value&(std::uint64_t{1}<<i)) byte|=bitmask;
            else byte=static_cast<std::uint8_t>(byte & ~bitmask);
        }
        return Status::Ok;
    }

    static const std::vector<LayoutSlot>& record_slots(const PayloadState& payload,
                                                        const InstanceRecord& record) noexcept {
        return payload.layout.state_->nodes[record.node].slots;
    }
    // root/child의 동일 immutable layout 역색인을 사용한다.
    static Status find_slot(const PayloadState& payload,const InstanceRecord& record,
                            MemberId id,std::size_t& out,OperationBudget& budget) noexcept {
        return payload.layout.find_member_slot(record.node,id,out,&budget);
    }
    // 이미 찾은 slot은 재검색하지 않는다. 초기 후보 및 일반 selector가 공유한다.
    static Status member_child(const PayloadState& payload,const InstanceRecord& record,
                               std::size_t slot,std::uint64_t& child) noexcept {
        const auto& field=record.aggregate.fields[slot];
        if(!field.value) return Status::NotFound;
        const auto* value=std::get_if<ChildInstance>(&*field.value);
        if(!value) return Status::Unsupported;
        if(!record_at(payload,value->id)) return Status::Error;
        child=value->id;return Status::Ok;
    }
    // MemberSelector/IndexSelector가 섞인 경로를 실제 child ID로 반복 해소.
    // 선언 alias는 마지막 이동 시 원래 layout node를 유지한다.
    static Status follow_child(const PayloadState& payload,std::uint64_t current,
                               const SelectorStep& step,std::uint64_t& child,
                               std::uint32_t& declared,OperationBudget& budget) noexcept {
        const auto* record=record_at(payload,current);
        if(!record) return Status::Unsupported;
        if(const auto* index=std::get_if<IndexSelector>(&step)) {
            if(!record->elements) return Status::Unsupported;
            const auto& node=payload.layout.state_->nodes[record->node];
            if(!node.element) return Status::Error;
            const auto found=lookup_collection_child(payload,current,index->index,child,budget);
            if(found!=Status::Ok) return found;
            declared=*node.element;
            return Status::Ok; // collection child helper에서 alive/parent 검사 완료
        } else if(const auto* key=std::get_if<MapKey>(&step)) {
            if(!record->map) return Status::Unsupported;
            std::size_t entry=0;
            const auto found=find_map_entry(payload,*record,*key,entry,budget);
            if(found!=Status::Ok) return found;
            const auto& field=record->aggregate.fields[2*entry+1];
            if(!field.value) return Status::Error;
            const auto* value=std::get_if<ChildInstance>(&*field.value);
            if(!value) return Status::Unsupported;
            const auto& node=payload.layout.state_->nodes[record->node];
            if(!node.element) return Status::Error;
            child=value->id;declared=*node.element;
            const auto* next=record_at(payload,child);
            if(!next || next->parent_id!=current) return Status::Error;
            return Status::Ok;
        } else if(const auto* member=std::get_if<MemberSelector>(&step)) {
            if(record->block || record->elements || record->text || record->map) return Status::Unsupported;
            std::size_t slot=0;
            const auto status=find_slot(payload,*record,member->id,slot,budget);
            if(status!=Status::Ok) return status;
            const auto found=member_child(payload,*record,slot,child);
            if(found!=Status::Ok) return found;
            declared=record_slots(payload,*record)[slot].child;
            return Status::Ok;
        } else return Status::Unsupported;
    }
    static Status locate_instance(const PayloadState& payload,const ValueSelector& selector,
                                  std::uint64_t& out,std::uint32_t& declared,OperationBudget& budget,
                                  std::size_t length,std::uint64_t base=1) noexcept {
        length=(std::min)(length,selector.path.size());
        if(length>budget.remaining().depth) return Status::BudgetExceeded;
        auto current=base;
        std::uint32_t node=0;
        for(std::size_t i=0;i<length;++i) {
            std::uint64_t next=0;
            const auto status=follow_child(payload,current,selector.path[i],next,node,budget);
            if(status!=Status::Ok) return status;
            current=next;
        }
        out=current;declared=node;return Status::Ok;
    }
    static Status locate_member(const PayloadState& payload,const ValueSelector& selector,
                                std::uint64_t& instance,std::size_t& out,OperationBudget& budget,
                                std::size_t length=(std::numeric_limits<std::size_t>::max)(),
                                std::uint64_t base_instance=1) noexcept {
        length=(std::min)(length,selector.path.size());
        if(!length) return Status::Unsupported;
        if(length>budget.remaining().depth) return Status::BudgetExceeded;
        const auto* member=std::get_if<MemberSelector>(&selector.path[length-1]);
        if(!member) return Status::Unsupported;
        std::uint64_t current=0;std::uint32_t declared=0;
        const auto status=locate_instance(payload,selector,current,declared,budget,length-1,base_instance);
        if(status!=Status::Ok) return status;
        const auto* record=record_at(payload,current);
        if(!record || record->block || record->elements || record->text || record->map) return Status::Unsupported;
        const auto found=find_slot(payload,*record,member->id,out,budget);
        if(found==Status::Ok) instance=current;
        return found;
    }
    // typed block API는 복합 원소 ID 배열을 raw bytes로 노출하지 않는다.
    static Status locate_block(const PayloadState& payload,const ValueSelector& selector,
                               std::uint64_t& id,OperationBudget& budget,
                               std::size_t length=(std::numeric_limits<std::size_t>::max)(),
                               std::uint64_t base_instance=1) noexcept {
        std::uint64_t next=0;std::uint32_t declared=0;
        const auto status=locate_instance(payload,selector,next,declared,budget,length,base_instance);
        if(status!=Status::Ok) return status;
        if(!block_at(payload,next)) return Status::Unsupported;
        id=next;return Status::Ok;
    }
    static TypeRef declared_type(const PayloadState& payload,std::uint32_t node) {
        return payload.layout.state_->model.related(payload.layout.state_->model_nodes[node]);
    }
    static Status locate_compound(const PayloadState& payload,std::uint64_t base_instance,
                                  const ValueSelector& selector,std::uint64_t& id,
                                  std::uint32_t& declared,OperationBudget& budget) noexcept {
        if(selector.path.empty()) return Status::Unsupported;
        return locate_instance(payload,selector,id,declared,budget,selector.path.size(),base_instance);
    }
    // root와 active loan은 동일한 typed vector를 읽는다. 후보 전체가 준비된 후에만
    // 호출자 소유 결과를 교체하며 작업량은 동일 누적 budget에서 차감한다.
    static Status read_owned_block(const TypedBlock& block_ref,Kind kind,OperationBudget& budget,
                                   std::vector<ValueInput>& out) noexcept {
        const auto* block=&block_ref;
        if (kind!=block->element_kind()) return Status::Unsupported;
        const auto count=block->size();
        const auto max=(std::numeric_limits<std::size_t>::max)();
        if (count>max/(sizeof(ValueInput)+block->width())) return Status::BudgetExceeded;
        // 원소 방문/복사 및 owning 결과의 논리 저장 크기를 일괄 차감한다.
        const auto charged=budget.charge(1+count,count,count*(sizeof(ValueInput)+block->width()));
        if (charged!=Status::Ok) return charged;
        try {
            std::vector<ValueInput> next;
            next.reserve(count);
            // vector 종류를 한 번만 분기하고 연속 저장을 순회한다.
            block->visit_values<void>([&](const auto& values) {
                using T=typename std::decay_t<decltype(values)>::value_type;
                for (const auto& value:values) {
                    if constexpr (std::is_integral_v<T>) {
                        if constexpr (std::is_signed_v<T>) next.push_back({kind,std::int64_t{value}});
                        else if (kind==Kind::Boolean) next.push_back({kind,value!=0});
                        else next.push_back({kind,std::uint64_t{value}});
                    } else next.push_back({kind,value});
                }
            });
            out.swap(next);
            return Status::Ok;
        } catch (const std::length_error&) { return Status::LimitExceeded; }
          catch (const std::bad_alloc&) { return Status::NoMemory; }
          catch (...) { return Status::Error; }
    }

    // PSM의 고정 원소 owning vector는 원본 typed holder에서 직접 복사한다.
    // Boolean의 vector<bool> 및 Char의 표현 차이는 값 단위 변환으로 처리한다.
    // 중간 ValueInput 배열 없이 호출자 결과 후보만 만들고 성공 시 swap한다.
    template<class T>
    static Status read_typed_block(const TypedBlock& block,Kind kind,OperationBudget& budget,
                                   std::vector<T>& out) noexcept {
        if(block.element_kind()!=kind) return Status::InvalidArgument;
        using Holder=std::conditional_t<std::is_same_v<T,bool> || std::is_same_v<T,char>,std::uint8_t,
                     std::conditional_t<std::is_same_v<T,char16_t>,std::uint16_t,T>>;
        const auto* values=std::get_if<TypedBlock::Values<Holder>>(&block.values_);
        if(!values) return Status::Error;
        const auto count=values->size();
        constexpr auto unit=sizeof(Holder)+sizeof(T);
        const auto max=(std::numeric_limits<std::size_t>::max)();
        if(count==max || count>max/unit) return Status::BudgetExceeded;
        const auto debit=budget.charge(1+count,count,count*unit);
        if(debit!=Status::Ok) return debit;
        try {
            std::vector<T> next;
            if constexpr(std::is_same_v<T,Holder>) next.assign(values->begin(),values->end());
            else {
                next.reserve(count);
                for(const auto& value:*values) next.push_back(static_cast<T>(value));
            }
            out.swap(next);return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

    // 동일 owner의 기존 replace 경로를 재사용한다. 원소마다 지역 전달값만
    // 구성하므로 전체 variant 목록을 만들지 않는다. 빈 입력도 Kind가 일치해야 한다.
    template<class T,Kind K>
    static Status replace_typed_block(TypedBlock& block,const std::vector<T>& input,
                                      OperationBudget& budget) noexcept {
        if(block.element_kind()!=K) return Status::InvalidArgument;
        return block.replace(input.size(),[&](std::size_t i)->ValueInput {
            const T value=input[i];
            if constexpr(std::is_same_v<T,char>) return {K,std::uint64_t{static_cast<unsigned char>(value)}};
            else if constexpr(std::is_same_v<T,char16_t>) return {K,std::uint64_t{value}};
            else if constexpr(std::is_same_v<T,bool> || std::is_floating_point_v<T>) return {K,value};
            else if constexpr(std::is_signed_v<T>) return {K,static_cast<std::int64_t>(value)};
            else return {K,static_cast<std::uint64_t>(value)};
        },budget);
    }

    static Status read_native_block(const TypedBlock& block,BulkRequest request,MutableByteView output,
                                    BulkResult& result,OperationBudget& budget) noexcept {
        return block.read_block(request,output,result,budget);
    }
    static Status write_native_block(TypedBlock& block,BulkRequest request,ByteView input,
                                     OperationBudget& budget) noexcept {
        return block.write_block(request,input,budget);
    }
    static Status read_element(const TypedBlock& block,std::uint64_t index,ValueInput& out,
                               OperationBudget& budget) noexcept {
        ValueInput next{block.element_kind(),false};
        const auto status=block.read(index,next.scalar,budget);
        if(status==Status::Ok) out=std::move(next);
        return status;
    }
    static bool matches_slot(const PayloadState& payload,const InstanceRecord& record,
                             LayoutAddress address) noexcept {
        return address.layout_id==payload.layout.identity() &&
            !record.block && !record.elements && !record.text && !record.map && address.node==record.node && address.slot<record_slots(payload,record).size();
    }
    static const TypeSpec& field_spec(const PayloadState& payload,const AggregateValueSlots::Field& field) noexcept {
        return payload.layout.state_->model.arena()->at(payload.layout.state_->model_nodes[field.resolved_node]);
    }
    static Status read_field(const PayloadState& payload,const InstanceRecord& record,std::size_t slot,
                             ValueInput& out,OperationBudget& budget) noexcept {
        if (slot>=record.aggregate.fields.size() || (record.choice && record.choice->active!=slot)) return Status::NotFound;
        return read_field_value(payload,record.aggregate.fields[slot],out,budget);
    }
    static Status read_field_value(const PayloadState& payload,const AggregateValueSlots::Field& field,
                                   ValueInput& out,OperationBudget& budget) noexcept {
        if (!field.value) return Status::NotFound;
        if (std::holds_alternative<ChildInstance>(*field.value)) return Status::Unsupported;
        const auto& spec=field_spec(payload,field);
        const auto kind=binding_kind(spec);
        if (kind==Kind::String8)
            return read_text<char>(std::get<Text8>(*field.value),kind,out,budget);
        if (kind==Kind::String16)
            return read_text<char16_t>(std::get<Text16>(*field.value),kind,out,budget);
        const auto charged=budget.charge(1,1,FixedScalarStorage::width(spec));
        if (charged!=Status::Ok) return charged;
        ValueInput next{kind,FixedScalarStorage::export_value(std::get<FixedScalarValue>(*field.value))};
        out=std::move(next);
        return Status::Ok;
    }
    static Status write_field(PayloadState& payload,InstanceRecord& record,std::size_t slot,
                              const ValueInput& input,OperationBudget& budget) noexcept {
        if (slot>=record.aggregate.fields.size() || (record.choice && record.choice->active!=slot)) return Status::NotFound;
        return write_field_value(payload,record.aggregate.fields[slot],record.aggregate.fields.get_allocator(),
                                 input.kind,input.scalar,budget);
    }
    // 기존 구조체/문자열 저장 검증을 map의 key/value에도 적용한다.
    static Status write_field_value(PayloadState& payload,AggregateValueSlots::Field& field,
                                   const SampleStorageAllocator<AggregateValueSlots::Field>& owner,
                                   Kind input_kind,const ScalarValue& input,OperationBudget& budget) noexcept {
        const auto& spec=field_spec(payload,field);
        const auto kind=binding_kind(spec);
        if (!FixedScalarStorage::width(spec) && !std::holds_alternative<StringSpec>(spec)) return Status::Unsupported;
        if (input_kind!=kind) return Status::InvalidArgument;
        if (kind==Kind::String8) {
            const auto* text=std::get_if<std::string>(&input);
            if (!text) return Status::InvalidArgument;
            return write_field_text<char>(field,*text,std::get<StringSpec>(spec),owner,budget);
        }
        if (kind==Kind::String16) {
            const auto* text=std::get_if<std::u16string>(&input);
            if (!text) return Status::InvalidArgument;
            return write_field_text<char16_t>(field,*text,std::get<StringSpec>(spec),owner,budget);
        }
        FixedScalarValue candidate;
        const auto status=FixedScalarStorage::prepare(spec,input_kind,input,budget,candidate);
        // 고정 값 후보 검증 후에만 optional presence를 생성한다.
        if (status==Status::Ok) field.value.emplace(std::in_place_type<FixedScalarValue>,candidate);
        return status;
    }

    // 이미 존재하는 문자열은 기존 same-allocator 교체 helper를 사용한다.
    // 부재 문자열은 지역 후보에 모든 검증/할당을 끝낸 뒤에만 presence를 발행한다.
    template<class Char>
    static Status write_field_text(AggregateValueSlots::Field& field,std::basic_string_view<Char> input,
                                   const StringSpec& spec,
                                   const SampleStorageAllocator<AggregateValueSlots::Field>& owner,
                                   OperationBudget& budget,bool validated=false) noexcept {
        using Storage=typename StringSampleStorage<Char>::Storage;
        try {
            if (field.value)
                return assign_text<Char>(std::get<Storage>(*field.value),input,spec,budget,validated);
            Storage candidate{SampleStorageAllocator<Char>(owner)};
            const auto status=assign_text<Char>(candidate,input,spec,budget,validated);
            if (status!=Status::Ok) return status;
            // allocator를 포함한 move construction만 사용한다. 다른 allocator로의
            // move assignment를 하지 않으며 성공 이후 추가 allocation은 없다.
            static_assert(std::is_nothrow_move_constructible_v<Storage>);
            field.value.emplace(std::in_place_type<Storage>,std::move(candidate));
            return Status::Ok;
        } catch (const std::length_error&) { return Status::LimitExceeded; }
          catch (const std::bad_alloc&) { return Status::NoMemory; }
          catch (...) { return Status::Error; }
    }

    // 원본 선언에서 이미 선택한 기본값을 owning 중간 문자열 없이 사용한다.
    template<class Char>
    static Status default_field_text(AggregateValueSlots::Field& field,const StringSpec& spec,
                                     const MemberDefaultSelection& selection,
                                     const SampleStorageAllocator<AggregateValueSlots::Field>& owner,
                                     OperationBudget& budget) noexcept {
        using Ops=StringSampleStorage<Char>;
        typename Ops::View input;
        if (selection.kind==MemberDefaultKind::Unknown || selection.kind==MemberDefaultKind::Absent)
            return Status::InsufficientInformation;
        if (selection.kind==MemberDefaultKind::Explicit || selection.kind==MemberDefaultKind::AliasDefault) {
            if (!selection.value) return Status::Error;
            const auto* text=std::get_if<typename Ops::Value>(selection.value);
            if (!text) return Status::InvalidArgument;
            input=typename Ops::View(*text);
        }
        return write_field_text<Char>(field,input,spec,owner,budget);
    }

    // DCR-009: portable exact key domain. 문자열 키 조회 시 owner 할당 없음.
    static bool map_key_kind(Kind kind) noexcept {
        switch(kind) {
        case Kind::Int8: case Kind::UInt8: case Kind::Int16: case Kind::UInt16:
        case Kind::Int32: case Kind::UInt32: case Kind::Int64: case Kind::UInt64:
        case Kind::String8: case Kind::String16:return true;
        default:return false;
        }
    }
    static const TypeSpec& node_spec(const PayloadState& payload,std::uint32_t node) noexcept {
        const auto& l=*payload.layout.state_;
        return l.model.arena()->at(l.model_nodes[node]);
    }
    template<class Char>
    static Status validate_key_text(const StringSpec& spec,const ScalarValue& value,
                                    OperationBudget& budget) noexcept {
        const auto* str=std::get_if<std::basic_string<Char>>(&value);
        if(!str) return Status::InvalidArgument;
        const auto size=str->size();
        if(spec.bound && size>spec.bound) return Status::LimitExceeded;
        if(size==(std::numeric_limits<std::size_t>::max)()) return Status::BudgetExceeded;
        const auto debit=budget.charge(1+size,size,0);
        if(debit!=Status::Ok) return debit;
        if constexpr(std::is_same_v<Char,char>)
            return valid_utf8_no_nul(*str)?Status::Ok:Status::InvalidArgument;
        else return valid_utf16_no_nul(*str)?Status::Ok:Status::InvalidArgument;
    }
    static Status validate_key(const TypeSpec& spec,const MapKey& key,OperationBudget& budget,
                               FixedScalarValue* prepared=nullptr) noexcept {
        const auto kind=binding_kind(spec);
        if(!map_key_kind(kind)) return Status::Unsupported;
        if(key.kind!=kind) return Status::InvalidArgument;
        if(kind==Kind::String8) return validate_key_text<char>(std::get<StringSpec>(spec),key.value,budget);
        if(kind==Kind::String16) return validate_key_text<char16_t>(std::get<StringSpec>(spec),key.value,budget);
        FixedScalarValue checked;
        const auto status=FixedScalarStorage::prepare(spec,key.kind,key.value,budget,checked);
        if(status==Status::Ok && prepared) *prepared=checked;
        return status;
    }
    static Status resolve_key_type(const TypeRef& input,TypeRef& out,OperationBudget& budget) noexcept {
        if(!input) return Status::InvalidArgument;
        try {
            auto type=input;
            while(const auto* alias=std::get_if<AliasSpec>(&type.spec())) {
                const auto debit=budget.charge(1,0,0);if(debit!=Status::Ok) return debit;
                type=type.related(alias->base);
            }
            out=std::move(type);return Status::Ok;
        } catch(...) {return Status::Error;}
    }
    static Status parse_key_spec(const TypeSpec& spec,std::string_view text,OperationBudget& budget,MapKey& out) noexcept {
        const auto kind=binding_kind(spec);
        if(!map_key_kind(kind)) return Status::Unsupported;
        const auto size=text.size(),max=(std::numeric_limits<std::size_t>::max)();
        if(size>max/sizeof(char16_t) || size==max) return Status::BudgetExceeded;
        const auto debit=budget.charge(1+size,size,kind==Kind::String16?size*sizeof(char16_t):kind==Kind::String8?size:0);
        if(debit!=Status::Ok) return debit;
        try {
            MapKey next{kind,false};
            if(kind==Kind::String8 || kind==Kind::String16) {
                if(!valid_utf8_no_nul(text)) return Status::InvalidArgument;
                if(kind==Kind::String8) next.value=std::string(text);
                else {
                    std::u16string units;units.reserve(size);
                    // 유효 UTF-8에서 scalar 값을 복원하며 supplementary pair를 생성.
                    for(std::size_t i=0;i<size;) {
                        const auto first=static_cast<std::uint8_t>(text[i++]);
                        std::uint32_t cp=first;unsigned tail=0;
                        if(first>=0xf0){cp=first&7u;tail=3;}
                        else if(first>=0xe0){cp=first&15u;tail=2;}
                        else if(first>=0xc0){cp=first&31u;tail=1;}
                        while(tail--){cp=(cp<<6)|(static_cast<std::uint8_t>(text[i++])&63u);}
                        if(cp<0x10000) units.push_back(static_cast<char16_t>(cp));
                        else {cp-=0x10000;units.push_back(static_cast<char16_t>(0xd800|(cp>>10)));units.push_back(static_cast<char16_t>(0xdc00|(cp&0x3ff)));}
                    }
                    next.value=std::move(units);
                }
            } else {
                if(text.empty() || text.front()=='+' || (size>1 && text.front()=='0') ||
                   (text.front()=='-' && (size<2 || text[1]=='0'))) return Status::InvalidArgument;
                const auto signed_kind=signed_holder(kind);
                if(signed_kind) {
                    std::int64_t value=0;const auto read=std::from_chars(text.data(),text.data()+size,value);
                    if(read.ec!=std::errc{} || read.ptr!=text.data()+size) return Status::InvalidArgument;
                    next.value=value;
                } else {
                    std::uint64_t value=0;const auto read=std::from_chars(text.data(),text.data()+size,value);
                    if(read.ec!=std::errc{} || read.ptr!=text.data()+size) return Status::InvalidArgument;
                    next.value=value;
                }
            }
            const auto status=validate_key(spec,next,budget);
            if(status!=Status::Ok) return status;
            out=std::move(next);return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }
    // 저장된 key와 입력 key의 정확한 순서 비교. UTF normalization/locale 변환 없음.
    template<class Char>
    static Status compare_key_text(const typename StringSampleStorage<Char>::Storage& saved,
                                  const std::basic_string<Char>& input,int& order,OperationBudget& budget) noexcept {
        const auto count=(std::min)(saved.size(),input.size());
        if(count==(std::numeric_limits<std::size_t>::max)()) return Status::BudgetExceeded;
        const auto debit=budget.charge(1+count,0,0);
        if(debit!=Status::Ok) return debit;
        order=std::basic_string_view<Char>(saved.data(),saved.size()).compare(std::basic_string_view<Char>(input));
        return Status::Ok;
    }
    static Status compare_map_key(const AggregateValueSlots::Field& field,const MapKey& key,
                                  int& order,OperationBudget& budget) noexcept {
        const auto debit=budget.charge(1,1,0);if(debit!=Status::Ok) return debit;
        if(!field.value) return Status::Error;
        try {
            const auto& value=*field.value;
            if(key.kind==Kind::String8)
                return compare_key_text<char>(std::get<Text8>(value),std::get<std::string>(key.value),order,budget);
            if(key.kind==Kind::String16)
                return compare_key_text<char16_t>(std::get<Text16>(value),std::get<std::u16string>(key.value),order,budget);
            const auto& fixed=std::get<FixedScalarValue>(value);
            if(const auto* v=std::get_if<std::int64_t>(&key.value)) {
                const auto saved=std::get<std::int64_t>(fixed);order=saved<*v?-1:saved>*v?1:0;
            } else {
                const auto unsigned_value=std::get<std::uint64_t>(key.value),saved=std::get<std::uint64_t>(fixed);
                order=saved<unsigned_value?-1:saved>unsigned_value?1:0;
            }
            return Status::Ok;
        } catch(...) {return Status::Error;}
    }
    // 삽입 순서 저장을 보존하며 별도 ordinal index에서 O(log n) 비교한다.
    static Status find_map_entry(const PayloadState& payload,const InstanceRecord& record,const MapKey& key,
                                 std::size_t& out,OperationBudget& budget,std::size_t* insertion=nullptr,
                                 FixedScalarValue* prepared=nullptr) noexcept {
        if(!record.map || !record.map_index) return Status::Unsupported;
        const auto valid=validate_key(node_spec(payload,record.map->key),key,budget,prepared);
        if(valid!=Status::Ok) return valid;
        const auto& fields=record.aggregate.fields;
        const auto& sorted=*record.map_index;
        if(sorted.size()!=fields.size()/2) return Status::Error;
        std::size_t lo=0,hi=sorted.size();
        while(lo<hi) {
            const auto mid=lo+(hi-lo)/2,ordinal=sorted[mid];
            if(ordinal>=fields.size()/2) return Status::Error;
            int order=0;
            const auto status=compare_map_key(fields[2*ordinal],key,order,budget);
            if(status!=Status::Ok) return status;
            if(order==0) {out=ordinal;if(insertion) *insertion=mid;return Status::Ok;}
            if(order<0) lo=mid+1;else hi=mid;
        }
        if(insertion) *insertion=lo;
        return Status::NotFound;
    }
    static Status read_map_value(const PayloadState& payload,std::uint64_t id,const MapKey& key,
                                 ValueInput& out,OperationBudget& budget) noexcept {
        const auto* record=record_at(payload,id);
        if(!record) return Status::NotFound;
        std::size_t index=0;
        const auto found=find_map_entry(payload,*record,key,index,budget);
        if(found!=Status::Ok) return found;
        return read_field_value(payload,record->aggregate.fields[2*index+1],out,budget);
    }
    // find_map_entry가 동일 호출에서 검증한 key만 새 local slot에 보관한다.
    // lookup 이후 key/spec 변경이나 사용자 callback은 없으며 owner copy는 별도 차감.
    static Status store_validated_map_key(PayloadState& payload,AggregateValueSlots::Field& field,const MapKey& key,
            const FixedScalarValue& prepared,
            const SampleStorageAllocator<AggregateValueSlots::Field>& owner,
            OperationBudget& budget) {
        if(key.kind==Kind::String8 || key.kind==Kind::String16) {
            const auto& spec=std::get<StringSpec>(field_spec(payload,field));
            return key.kind==Kind::String8?
                write_field_text<char>(field,std::get<std::string>(key.value),spec,owner,budget,true):
                write_field_text<char16_t>(field,std::get<std::u16string>(key.value),spec,owner,budget,true);
        }
        field.value.emplace(std::in_place_type<FixedScalarValue>,prepared);
        return Status::Ok;
    }
    // 삽입 전 pair vector의 실제 할당 상한 및 bound를 확인한다.
    // 실패 이후 공개 entry 수는 변경되지 않는다. registry 이동 전 호출한다.
    static Status reserve_map_pair(PayloadState& payload,InstanceRecord& record,OperationBudget& budget,std::size_t sorted_position) {
        auto& fields=record.aggregate.fields;
        const auto& node=payload.layout.state_->nodes[record.node];
        const auto cap=node.bound?node.bound:(std::numeric_limits<std::uint32_t>::max)();
        if(fields.size()/2>=cap || fields.max_size()-fields.size()<2) return Status::LimitExceeded;
        const auto debit=budget.charge(2,2,0);
        if(debit!=Status::Ok) return debit;
        if(fields.capacity()-fields.size()<2) {
            using Field=AggregateValueSlots::Field;
            const auto old=fields.capacity(),max=fields.max_size();
            const auto doubled=old>max-old?max:old*2;
            const auto next=(std::max)(fields.size()+2,doubled);
            if(next>(std::numeric_limits<std::size_t>::max)()/sizeof(Field)) return Status::LimitExceeded;
            const auto charged=budget.charge(fields.size(),0,next*sizeof(Field));
            if(charged!=Status::Ok) return charged;
            fields.reserve(next);
        }
        if(!record.map_index || sorted_position>record.map_index->size()) return Status::Error;
        auto& sorted=*record.map_index;
        const auto steps=budget.charge(sorted.size()-sorted_position,0,0);
        if(steps!=Status::Ok) return steps;
        if(sorted.size()==sorted.capacity()) {
            const auto old=sorted.capacity(),max=sorted.max_size();
            if(old==max) return Status::LimitExceeded;
            const auto next=old?(old>max-old?max:old*2):std::size_t{1};
            if(next>(std::numeric_limits<std::size_t>::max)()/sizeof(std::size_t)) return Status::LimitExceeded;
            const auto work=budget.charge(old,0,next*sizeof(std::size_t));
            if(work!=Status::Ok) return work;
            sorted.reserve(next);
        }
        return Status::Ok;
    }
    // key/value 모두 검증된 지역 후보를 구성한 후 2개 slot을 한 번에 발행한다.
    static Status write_map_value(PayloadState& payload,std::uint64_t id,const MapKey& key,
                                  const ValueInput& input,OperationBudget& budget,
                                  bool insert,bool unique=false) noexcept {
        auto* record=record_at(payload,id);
        if(!record) return Status::NotFound;
        if(!record->map) return Status::Unsupported;
        auto& fields=record->aggregate.fields;
        const auto owner=fields.get_allocator();
        std::size_t index=0,position=0;
        FixedScalarValue prepared;
        const auto found=find_map_entry(payload,*record,key,index,budget,&position,&prepared);
        if(found==Status::Ok) {
            if(unique) return Status::InvalidArgument;
            return write_field_value(payload,fields[2*index+1],owner,input.kind,input.scalar,budget);
        }
        if(found!=Status::NotFound || !insert) return found;
        const auto& node=payload.layout.state_->nodes[record->node];
        const auto cap=node.bound?node.bound:(std::numeric_limits<std::uint32_t>::max)();
        if(fields.size()/2>=cap || fields.max_size()-fields.size()<2) return Status::LimitExceeded;
        try {
            using Field=AggregateValueSlots::Field;
            Field k{record->map->key,std::nullopt},v{record->map->value,std::nullopt};
            auto status=store_validated_map_key(payload,k,key,prepared,owner,budget);
            if(status!=Status::Ok) return status;
            status=write_field_value(payload,v,owner,input.kind,input.scalar,budget);
            if(status!=Status::Ok) return status;
            status=reserve_map_pair(payload,*record,budget,position);
            if(status!=Status::Ok) return status;
            static_assert(std::is_nothrow_move_constructible_v<Field>);
            const auto ordinal=fields.size()/2;
            fields.push_back(std::move(k));fields.push_back(std::move(v));
            auto& sorted=*record->map_index;
            sorted.insert(sorted.begin()+static_cast<typename InstanceRecord::MapIndex::difference_type>(position),ordinal);
            return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }
    /**
     * @brief 미발행 후보에 compound Map value subtree를 준비한다.
     * @note 기존 키는 같은 child ID, 새 키는 append-only registry ID를 사용한다.
     *       부분 실패 후보는 폐기하거나 stage poison해야 한다. 기본값 지연은
     *       최초 명시 초기값의 prefix 전개에서만 허용한다.
     */
    static Status prepare_map_child(PayloadState& payload,std::uint64_t id,const MapKey& key,
                                    std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                    OperationBudget& budget,std::uint64_t& out,
                                    bool defer_initial=false,bool unique=false) noexcept {
        try {
            auto* record=record_at(payload,id);
            if(!record) return Status::NotFound;
            if(!record->map) return Status::Unsupported;
            const auto value_node=record->map->value;
            const auto kind=payload.layout.state_->nodes[value_node].kind;
            if(kind!=Kind::Structure && kind!=Kind::Array && kind!=Kind::Sequence && kind!=Kind::Map && kind!=Kind::Union && kind!=Kind::Bitset)
                return Status::Unsupported;
            std::size_t entry=0,position=0;
            FixedScalarValue prepared;
            const auto found=find_map_entry(payload,*record,key,entry,budget,&position,&prepared);
            if(found==Status::Ok) {
                if(unique) return Status::InvalidArgument;
                const auto& field=record->aggregate.fields[2*entry+1];
                if(!field.value) return Status::Error;
                const auto* child=std::get_if<ChildInstance>(&*field.value);
                const auto* next=child?record_at(payload,child->id):nullptr;
                if(!next || next->parent_id!=id) return Status::Error;
                out=child->id;return Status::Ok;
            }
            if(found!=Status::NotFound) return found;
            using Field=AggregateValueSlots::Field;
            Field k{record->map->key,std::nullopt},v{value_node,std::nullopt};
            const auto owner=record->aggregate.fields.get_allocator();
            auto status=store_validated_map_key(payload,k,key,prepared,owner,budget);
            if(status!=Status::Ok) return status;
            status=reserve_map_pair(payload,*record,budget,position);
            if(status!=Status::Ok) return status;
            const auto depth=record->depth;
            if(depth==(std::numeric_limits<std::size_t>::max)()) return Status::BudgetExceeded;
            std::uint64_t first=0;
            status=append_record(payload,value_node,depth+1,limit,account,budget,first,id);
            if(status!=Status::Ok) return status;
            for(auto child=first;child-1<=payload.children.size();++child) {
                status=build_record(payload,child,limit,account,budget,defer_initial);
                if(status!=Status::Ok) return status;
            }
            if(!defer_initial) {
                for(auto child=first;child-1<=payload.children.size();++child) {
                    status=initialize_record_defaults(payload,*record_at(payload,child),budget);
                    if(status!=Status::Ok) return status;
                }
            }
            v.value.emplace(std::in_place_type<ChildInstance>,ChildInstance{first});
            auto& fields=record_at(payload,id)->aggregate.fields;
            static_assert(std::is_nothrow_move_constructible_v<Field>);
            const auto ordinal=fields.size()/2;
            fields.push_back(std::move(k));fields.push_back(std::move(v));
            auto& sorted=*record_at(payload,id)->map_index;
            sorted.insert(sorted.begin()+static_cast<typename InstanceRecord::MapIndex::difference_type>(position),ordinal);
            out=first;return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }
    // root 및 active writable loan에서 새 복합 값을 생성하는 동일 후보 발행 경로.
    static Status insert_map_child_instance(StorageState& control,std::uint64_t id,const MapKey& key,
                                            OperationBudget& budget) noexcept {
        const auto* record=record_at(*control.payload,id);
        if(!record || !record->map) return Status::Unsupported;
        if(control.revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        // prepare_map_child의 unique lookup이 key 검증과 중복 검사를 모두 수행.
        // key/value/index는 reserve 및 신규 subtree 준비가 끝난 후 한 번에 발행된다.
        AppendJournal journal(*control.payload);
        std::uint64_t child=0;
        const auto status=prepare_map_child(*control.payload,id,key,control.limits.max_live_instances,
                                            control.account,budget,child,false,true);
        if(status!=Status::Ok) return status;
        journal.commit();++control.revision;return Status::Ok;
    }
    // Map 삭제는 변경 대상 fields/index와 실제 제거 subtree만 변경한다.
    static Status erase_map_candidate(PayloadState& payload,std::uint64_t id,const MapKey& key,
                                  OperationBudget& budget) noexcept {
        const auto* record=record_at(payload,id);
        if(!record) return Status::NotFound;
        std::size_t index=0,position=0;
        const auto found=find_map_entry(payload,*record,key,index,budget,&position);
        if(found!=Status::Ok) return found;
        const auto debit=budget.charge(record->aggregate.fields.size()-2*index,1,0);
        if(debit!=Status::Ok) return debit;
        try {
            auto& fields=record_at(payload,id)->aggregate.fields;
            const auto& value=fields[2*index+1].value;
            if(!value) return Status::Error;
            auto& sorted=*record_at(payload,id)->map_index;
            const auto work=budget.charge(sorted.size(),0,0);if(work!=Status::Ok) return work;
            InstanceRecord* removed=nullptr;
            if(const auto* child=std::get_if<ChildInstance>(&*value)) {
                removed=record_at(payload,child->id);
                if(!removed || removed->parent_id!=id) return Status::Error;
                const auto reclaim=reserve_reclaim_work(payload,1,budget);
                if(reclaim!=Status::Ok) return reclaim;
            }
            // 모든 실패 가능 검사/차감은 위에서 완료. Field move construction은
            // no-throw이고 allocator가 동일하다. throwing move assignment 대신
            // 동일 타입 객체를 제자리에서 재생성하여 삽입 ordinal을 유지한다.
            using Field=AggregateValueSlots::Field;
            static_assert(std::is_nothrow_move_constructible_v<Field>);
            static_assert(std::is_nothrow_destructible_v<Field>);
            if(removed) {retire_record(payload,*removed);reclaim_descendants(payload);}
            for(std::size_t i=2*index;i+2<fields.size();++i) {
                auto* destination=std::addressof(fields[i]);
                destination->~Field();
                ::new (static_cast<void*>(destination)) Field(std::move(fields[i+2]));
            }
            fields.pop_back();fields.pop_back();
            sorted.erase(sorted.begin()+static_cast<typename InstanceRecord::MapIndex::difference_type>(position));
            for(auto& ordinal:sorted) if(ordinal>index) --ordinal;
            return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }
    static Status erase_map_value(StorageState& control,std::uint64_t id,const MapKey& key,
                                  OperationBudget& budget) noexcept {
        if(control.revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        const auto status=erase_map_candidate(*control.payload,id,key,budget);
        if(status!=Status::Ok) return status;
        ++control.revision;return Status::Ok;
    }
    static Status map_scalar_entry_at(const PayloadState& payload,std::uint64_t id,std::size_t index,
                                      MapKey& key,ValueInput& out,OperationBudget& budget) noexcept {
        const auto* record=record_at(payload,id);
        if(!record) return Status::NotFound;
        if(!record->map) return Status::Unsupported;
        const auto& fields=record->aggregate.fields;
        if(index>=fields.size()/2) return Status::NotFound;
        ValueInput k{},v{};
        auto status=read_field_value(payload,fields[2*index],k,budget);
        if(status!=Status::Ok) return status;
        status=read_field_value(payload,fields[2*index+1],v,budget);
        if(status!=Status::Ok) return status;
        key={k.kind,std::move(k.scalar)};out=std::move(v);return Status::Ok;
    }
    // bound 접근의 compound map key와 child ID를 함께 발행한다.
    static Status map_child_entry_at(const PayloadState& payload,std::uint64_t id,std::size_t index,
                                    MapKey& key,std::uint64_t& out,OperationBudget& budget) noexcept {
        const auto* record=record_at(payload,id);
        if(!record || !record->map) return Status::Unsupported;
        const auto& fields=record->aggregate.fields;
        if(index>=fields.size()/2) return Status::NotFound;
        const auto& value=fields[2*index+1].value;
        if(!value) return Status::Error;
        const auto* child=std::get_if<ChildInstance>(&*value);
        if(!child) return Status::Unsupported;
        const auto* next=record_at(payload,child->id);
        if(!next || next->parent_id!=id) return Status::Error;
        ValueInput k{};
        const auto status=read_field_value(payload,fields[2*index],k,budget);
        if(status!=Status::Ok) return status;
        key={k.kind,std::move(k.scalar)};out=child->id;return Status::Ok;
    }
    static std::optional<std::uint64_t> element_index(const ValueSelector& selector) noexcept {
        if (selector.path.size()!=1) return {};
        const auto* index=std::get_if<IndexSelector>(&selector.path.front());
        return index?std::optional<std::uint64_t>{index->index}:std::nullopt;
    }

    static bool live(const std::shared_ptr<StorageState>& state) noexcept {
        return state && state->root_alive && state->payload;
    }
    static bool callback_busy(const std::shared_ptr<StorageState>& state) noexcept {
        return state && (state->callback_active || state->scoped_access_count!=0);
    }

    // 한 번의 내부 동기 callback 동안 control과 payload만 임시 pin한다.
    // 모든 root/bound 접근은 available 검사에서 차단된다. root 파기는 권한 회수 후
    // 자신의 payload를 분리하되 이 guard가 마지막 실제 할당을 안전하게 보유한다.
    class ScopedBlockRead final {
    public:
        explicit ScopedBlockRead(std::shared_ptr<StorageState> control) noexcept
            : control_(std::move(control)),payload_(control_->payload) {
            // 진입 조건 available()에서 count==0 및 callback_active==false를 보장한다.
            ++control_->scoped_access_count;
            control_->callback_active=true;
        }
        ScopedBlockRead(const ScopedBlockRead&)=delete;
        ScopedBlockRead& operator=(const ScopedBlockRead&)=delete;
        ~ScopedBlockRead() noexcept {
            payload_.reset();
            control_->callback_active=false;
            --control_->scoped_access_count;
        }
        const PayloadState& payload() const noexcept { return *payload_; }
        bool still_live(std::uint64_t revision) const noexcept {
            return control_->root_alive && control_->payload==payload_ &&
                control_->revision==revision;
        }
    private:
        std::shared_ptr<StorageState> control_;
        std::shared_ptr<PayloadState> payload_;
    };

    static bool available(const std::shared_ptr<StorageState>& state) noexcept {
        return live(state) && !state->active_leaf_serial && !state->active_stage_serial &&
            !state->callback_active && state->scoped_access_count==0;
    }
    // 원본 파기 시 접근 권한을 먼저 회수하고 실제 payload를 반환한다.
    void revoke() noexcept {
        if (!state_) return;
        state_->root_alive=false;
        state_->active_leaf_serial.reset();
        decltype(state_->loans) empty(state_->loans.get_allocator());
        state_->loans.swap(empty);
        decltype(state_->reservations) no_reservations(state_->reservations.get_allocator());
        state_->reservations.swap(no_reservations);
        state_->active_stage_serial.reset();
        state_->staged_payload.reset();
        state_->payload.reset();
        state_.reset();
    }
    // 단위 수와 바이트 수를 별도로 검사한다. 공개 입력/default는 UTF 검사와
    // 복사를 차감하고, 동일 layout의 유효한 native 값 또는 직전 검증 key만
    // validated=true로 전달한다. 실제 할당량은 동일 owner 장부가 관리한다.
    template<class Char>
    static Status assign_text(typename StringSampleStorage<Char>::Storage& target,
                              std::basic_string_view<Char> input,const StringSpec& spec,
                              OperationBudget& budget,bool validated=false) noexcept {
        const auto n=input.size();
        if ((spec.bound && n>spec.bound) || n>target.max_size()) return Status::LimitExceeded;
        const auto max=(std::numeric_limits<std::size_t>::max)();
        const std::size_t passes=validated?1:2;
        if (n>(max-1)/passes || n>max/(passes*sizeof(Char))) return Status::BudgetExceeded;
        const auto debit=budget.charge(1+passes*n,n,passes*n*sizeof(Char));
        if (debit!=Status::Ok) return debit;
        try {
            if(!validated) {
                if constexpr(std::is_same_v<Char,char>) {
                    if(!valid_utf8_no_nul(input)) return Status::InvalidArgument;
                } else if(!valid_utf16_no_nul(input)) return Status::InvalidArgument;
            }
            // 별도 allocator 또는 중간 std::string 없이 same-owner 후보로 교체.
            typename StringSampleStorage<Char>::Storage candidate(target.get_allocator());
            if(!input.empty()) candidate.assign(input.data(),n);
            target.swap(candidate);
            return Status::Ok;
        } catch (const std::length_error&) { return Status::LimitExceeded; }
          catch (const std::bad_alloc&) { return Status::NoMemory; }
          catch (const std::invalid_argument&) { return Status::InvalidArgument; }
          catch (...) { return Status::Error; }
    }

    template<class Char>
    static Status init_text(PayloadState& payload,const ValueInput* initial,
                            const PayloadState* source,const SampleStorageAllocator<std::byte>& account,
                            OperationBudget& budget) {
        using Ops=StringSampleStorage<Char>;
        using View=typename Ops::View;
        using Storage=typename Ops::Storage;
        View input;
        if (source) {
            const auto& old=std::get<Storage>(source->value);
            input=View(old.data(),old.size());
        } else if (initial) {
            if (initial->kind!=payload.kind) return Status::InvalidArgument;
            const auto* value=std::get_if<typename Ops::Value>(&initial->scalar);
            if (!value) return Status::InvalidArgument;
            input=View(*value);
        } else {
            const auto before=budget.remaining().steps;
            auto remaining=before;
            std::optional<View> selected;
            try {
                selected=Ops::default_for(payload.layout.model_type(),remaining);
            } catch (const std::length_error&) {
                const auto debit=budget.charge(before-remaining,0,0);
                if (debit!=Status::Ok) return debit;
                return Status::BudgetExceeded;
            } catch (...) {
                const auto debit=budget.charge(before-remaining,0,0);
                if (debit!=Status::Ok) return debit;
                throw;
            }
            const auto debit=budget.charge(before-remaining,0,0);
            if (debit!=Status::Ok) return debit;
            if (!selected) return Status::InsufficientInformation;
            input=*selected;
        }
        // 기존 root 문자열은 동일 owner의 assign_text 후보로만 교체한다.
        // 기본값 조회/검증/할당 실패 시 이전 값과 variant 대안은 유지된다.
        const bool validated=source && source->layout.identity()==payload.layout.identity();
        if(auto* existing=std::get_if<Storage>(&payload.value))
            return assign_text<Char>(*existing,input,std::get<StringSpec>(payload.resolved_type.spec()),budget,validated);
        // 새 variant 대안은 아직 공개되지 않은 초기화 후보에서만 생성한다.
        auto& storage=payload.value.template emplace<Storage>(SampleStorageAllocator<Char>(account));
        return assign_text<Char>(storage,input,std::get<StringSpec>(payload.resolved_type.spec()),budget,validated);
    }

    // 기존 ValueInput과 borrowed root view에 동일한 kind/arena 검사 및 allocator를 적용한다.
    template<class Char>
    static Status write_text_value(PayloadState& payload,std::basic_string_view<Char> input,
                                   OperationBudget& budget) noexcept {
        constexpr auto kind=std::is_same_v<Char,char>?Kind::String8:Kind::String16;
        if(payload.kind!=kind)return Status::InvalidArgument;
        auto& value=std::get<typename StringSampleStorage<Char>::Storage>(payload.value);
        return assign_text<Char>(value,input,std::get<StringSpec>(payload.resolved_type.spec()),budget);
    }

    static Status write_value(PayloadState& payload,const ValueInput& input,OperationBudget& budget) noexcept {
        if (input.kind!=payload.kind) return Status::InvalidArgument;
        const auto& spec=payload.resolved_type.spec();
        if (payload.kind==Kind::String8) {
            const auto* text=std::get_if<std::string>(&input.scalar);
            if (!text) return Status::InvalidArgument;
            return write_text_value(payload,std::string_view(*text),budget);
        }
        if (payload.kind==Kind::String16) {
            const auto* text=std::get_if<std::u16string>(&input.scalar);
            if (!text) return Status::InvalidArgument;
            return write_text_value(payload,std::u16string_view(*text),budget);
        }
        FixedScalarValue candidate;
        const auto status=FixedScalarStorage::prepare(spec,input.kind,input.scalar,budget,candidate);
        if (status==Status::Ok) std::get<FixedScalarValue>(payload.value)=candidate;
        return status;
    }

    template<class Char>
    static Status read_text(const typename StringSampleStorage<Char>::Storage& text,Kind kind,
                            ValueInput& out,OperationBudget& budget) noexcept {
        using Value=typename StringSampleStorage<Char>::Value;
        const auto n=text.size();
        const auto max=(std::numeric_limits<std::size_t>::max)();
        if (n==max || n>max/sizeof(Char)) return Status::BudgetExceeded;
        const auto charged=budget.charge(1+n,n,n*sizeof(Char));
        if (charged!=Status::Ok) return charged;
        try {
            // 출력은 호출자 소유 문자열. owner cap 외부이며 실패 시 기존 out 보존.
            // allocating variant의 복사 생성 대신 최종 대안을 직접 생성한다.
            ValueInput next{kind,ScalarValue(std::in_place_type<Value>,text.data(),text.size())};
            static_assert(std::is_nothrow_move_assignable_v<ValueInput>);
            out=std::move(next);
            return Status::Ok;
        } catch (const std::length_error&) { return Status::LimitExceeded; }
          catch (const std::bad_alloc&) { return Status::NoMemory; }
          catch (...) { return Status::Error; }
    }

    // 문자열 컬렉션의 원소 형식 및 bound는 기존 layout의 원소 선언에서 얻는다.
    static Kind text_kind(const PayloadState& payload,const TextCollection& text) noexcept {
        return payload.layout.state_->nodes[text.resolved].kind;
    }
    static const StringSpec& text_spec(const PayloadState& payload,const TextCollection& text) noexcept {
        const auto& l=*payload.layout.state_;
        return std::get<StringSpec>(l.model.arena()->at(l.model_nodes[text.resolved]));
    }
    template<class Char>
    static Status text_default(const PayloadState& payload,const TextCollection& text,
                               std::basic_string_view<Char>& out,OperationBudget& budget) {
        const auto before=budget.remaining().steps;auto left=before;
        std::optional<std::basic_string_view<Char>> selected;
        try {
            selected=StringSampleStorage<Char>::default_for(declared_type(payload,text.declared),left);
        } catch(const std::length_error&) {
            const auto debit=budget.charge(before-left,0,0);
            return debit==Status::Ok?Status::BudgetExceeded:debit;
        } catch(...) {
            const auto debit=budget.charge(before-left,0,0);
            if(debit!=Status::Ok) return debit;
            throw;
        }
        const auto debit=budget.charge(before-left,0,0);
        if(debit!=Status::Ok) return debit;
        if(!selected) return Status::InsufficientInformation;
        out=*selected;return Status::Ok;
    }
    static Status check_text_extent(const PayloadState& payload,const InstanceRecord& record,
                                    std::uint64_t count) noexcept {
        const auto& node=payload.layout.state_->nodes[record.node];
        if(node.kind==Kind::Array) return count==node.bound?Status::Ok:Status::LimitExceeded;
        if(node.kind!=Kind::Sequence) return Status::Unsupported;
        const auto limit=node.bound?node.bound:(std::numeric_limits<std::uint32_t>::max)();
        return count<=limit?Status::Ok:Status::LimitExceeded;
    }
    // caller get은 명시 값/기존 값/default 중 하나의 borrow view만 제공한다.
    // 성공 후 동일 allocator vector swap; 실패 시 기존 전체 값과 extent 유지.
    template<class Get>
    static Status rebuild_text(PayloadState& payload,InstanceRecord& record,std::uint64_t extent,
                               Get&& get,OperationBudget& budget,bool validated=false) noexcept {
        const auto valid=check_text_extent(payload,record,extent);
        if(valid!=Status::Ok) return valid;
        if(extent>(std::numeric_limits<std::size_t>::max)()) return Status::LimitExceeded;
        const auto count=static_cast<std::size_t>(extent);
        try {
            auto& text=*record.text;
            const auto& spec=text_spec(payload,text);
            return std::visit([&](auto& old)->Status {
                using Vec=std::decay_t<decltype(old)>;
                using Storage=typename Vec::value_type;
                using Char=typename Storage::value_type;
                if(count>old.max_size() || count>(std::numeric_limits<std::size_t>::max)()/sizeof(Storage))
                    return Status::LimitExceeded;
                const auto debit=budget.charge(count,count,count*sizeof(Storage));
                if(debit!=Status::Ok) return debit;
                Vec candidate(old.get_allocator());candidate.reserve(count);
                for(std::size_t i=0;i<count;++i) {
                    std::basic_string_view<Char> input;
                    const auto found=get(i,input);
                    if(found!=Status::Ok) return found;
                    candidate.emplace_back(SampleStorageAllocator<Char>(old.get_allocator()));
                    const auto status=assign_text<Char>(candidate.back(),input,spec,budget,validated);
                    if(status!=Status::Ok) return status;
                }
                old.swap(candidate);return Status::Ok;
            },text.values);
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }
    template<class Char>
    static Status input_text(const ValueInput& input,std::basic_string_view<Char>& out) noexcept {
        constexpr auto kind=std::is_same_v<Char,char>?Kind::String8:Kind::String16;
        if(input.kind!=kind) return Status::InvalidArgument;
        const auto* value=std::get_if<std::basic_string<Char>>(&input.scalar);
        if(!value) return Status::InvalidArgument;
        out=*value;return Status::Ok;
    }
    // root/loan/stage에서 동일 scalar collection 접근. 복합 ID는 scalar로 반환하지 않는다.
    static Status read_collection_element(const PayloadState& payload,std::uint64_t id,
                                          std::uint64_t index,ValueInput& out,OperationBudget& budget) noexcept {
        if(const auto* block=block_at(payload,id)) return read_element(*block,index,out,budget);
        const auto* record=record_at(payload,id);
        if(!record) return Status::NotFound;
        if(!record->text) return Status::Unsupported;
        const auto& text=*record->text;
        if(index>=text.size()) return Status::NotFound;
        return std::visit([&](const auto& v)->Status {
            using Char=typename std::decay_t<decltype(v)>::value_type::value_type;
            return read_text<Char>(v[static_cast<std::size_t>(index)],text_kind(payload,text),out,budget);
        },text.values);
    }
    static Status write_collection_element(PayloadState& payload,std::uint64_t id,std::uint64_t index,
                                           const ValueInput& input,OperationBudget& budget) noexcept {
        if(auto* block=block_at(payload,id)) return block->write(index,input.kind,input.scalar,budget);
        auto* record=record_at(payload,id);
        if(!record) return Status::NotFound;
        if(!record->text) return Status::Unsupported;
        auto& text=*record->text;
        if(index>=text.size()) return Status::NotFound;
        return std::visit([&](auto& v)->Status {
            using Char=typename std::decay_t<decltype(v)>::value_type::value_type;
            std::basic_string_view<Char> value;
            const auto valid=input_text(input,value);
            if(valid!=Status::Ok) return valid;
            return assign_text<Char>(v[static_cast<std::size_t>(index)],value,text_spec(payload,text),budget);
        },text.values);
    }
    // 초기화/resize: 누락 원소가 있을 때만 alias 기본값을 조회하고 기존 원소는 보존.
    static Status resize_text(PayloadState& payload,InstanceRecord& record,std::uint64_t count,
                              OperationBudget& budget,bool initial=false) noexcept {
        auto& text=*record.text;
        const auto old=text.size();
        if(!initial && payload.layout.state_->nodes[record.node].kind!=Kind::Sequence) return Status::Unsupported;
        if(!initial && count==old) return budget.charge(1,0,0);
        return rebuild_text(payload,record,count,[&](std::size_t i,auto& view)->Status {
            using Char=typename std::decay_t<decltype(view)>::value_type;
            const auto& v=std::get<TextValues<Char>>(text.values);
            if(i<old) {view={v[i].data(),v[i].size()};return Status::Ok;}
            return text_default(payload,text,view,budget);
        },budget);
    }
    template<class T>
    static Status read_text_values(const PayloadState& payload,std::uint64_t id,Kind kind,
                                   std::vector<T>& out,OperationBudget& budget) noexcept {
        using Char=typename T::value_type;
        const auto* record=record_at(payload,id);
        if(!record) return Status::NotFound;
        if(!record->text) return Status::Unsupported;
        if(text_kind(payload,*record->text)!=kind) return Status::InvalidArgument;
        const auto* source=std::get_if<TextValues<Char>>(&record->text->values);
        if(!source) return Status::InvalidArgument;
        const auto count=source->size();
        const auto max=(std::numeric_limits<std::size_t>::max)();
        if(count>max/sizeof(T)) return Status::LimitExceeded;
        const auto debit=budget.charge(count,count,count*sizeof(T));
        if(debit!=Status::Ok) return debit;
        try {
            std::vector<T> next;next.reserve(count);
            for(const auto& str:*source) {
                const auto size=str.size();
                if(size==max || size>max/sizeof(Char)) return Status::BudgetExceeded;
                const auto charged=budget.charge(1+size,size,size*sizeof(Char));
                if(charged!=Status::Ok) return charged;
                next.emplace_back(str.data(),size);
            }
            out.swap(next);return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }
    template<class T>
    static Status replace_text_values(PayloadState& payload,std::uint64_t id,Kind kind,
                                      const std::vector<T>& input,OperationBudget& budget) noexcept {
        auto* record=record_at(payload,id);
        if(!record) return Status::NotFound;
        if(!record->text) return Status::Unsupported;
        if(text_kind(payload,*record->text)!=kind) return Status::InvalidArgument;
        return rebuild_text(payload,*record,input.size(),[&](std::size_t i,auto& view)->Status {
            using Char=typename std::decay_t<decltype(view)>::value_type;
            if constexpr(std::is_same_v<Char,typename T::value_type>) {
                view=input[i];return Status::Ok;
            } else return Status::InvalidArgument;
        },budget);
    }
    // owning bulk는 외부 출력 vector에만 복제. raw byte API와 분리한다.
    static Status read_owned_collection(const PayloadState& payload,std::uint64_t id,Kind kind,
                                        OperationBudget& budget,std::vector<ValueInput>& out) noexcept {
        if(const auto* block=block_at(payload,id)) return read_owned_block(*block,kind,budget,out);
        const auto* record=record_at(payload,id);
        if(!record) return Status::NotFound;
        if(!record->text) return Status::Unsupported;
        if(kind!=text_kind(payload,*record->text)) return Status::InvalidArgument;
        const auto count=record->text->size();
        if(count>(std::numeric_limits<std::size_t>::max)()/sizeof(ValueInput)) return Status::LimitExceeded;
        const auto debit=budget.charge(count,count,count*sizeof(ValueInput));
        if(debit!=Status::Ok) return debit;
        try {
            std::vector<ValueInput> next;next.reserve(count);
            for(std::size_t i=0;i<count;++i) {
                ValueInput value{};
                const auto status=read_collection_element(payload,id,i,value,budget);
                if(status!=Status::Ok) return status;
                next.push_back(std::move(value));
            }
            out.swap(next);return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }
    static Status replace_owned_collection(PayloadState& payload,std::uint64_t id,
                                           const std::vector<ValueInput>& input,OperationBudget& budget) noexcept {
        if(auto* block=block_at(payload,id))
            return block->replace(input.size(),[&](std::size_t i)->const ValueInput& {return input[i];},budget);
        auto* record=record_at(payload,id);
        if(!record) return Status::NotFound;
        if(!record->text) return Status::Unsupported;
        return rebuild_text(payload,*record,input.size(),[&](std::size_t i,auto& view) {
            return input_text(input[i],view);
        },budget);
    }
    // loan의 relative selector에서 root와 같은 실제 저장/검증 함수를 사용한다.
    static Status read_relative(const PayloadState& payload,std::uint64_t base,const ValueSelector& selector,
                                ValueInput& out,OperationBudget& budget) noexcept {
        if(selector.path.empty()) return Status::Unsupported;
        if(selector.path.size()>budget.remaining().depth) return Status::BudgetExceeded;
        if(std::holds_alternative<DiscriminatorSelector>(selector.path.back())) {
            std::uint64_t id=0;std::uint32_t declared=0;
            const auto found=locate_instance(payload,selector,id,declared,budget,selector.path.size()-1,base);
            if(found!=Status::Ok) return found;
            return read_discriminator(payload,id,out,budget);
        }
        if(const auto* key=std::get_if<MapKey>(&selector.path.back())) {
            std::uint64_t id=0;std::uint32_t declared=0;
            const auto found=locate_instance(payload,selector,id,declared,budget,selector.path.size()-1,base);
            if(found!=Status::Ok) return found;
            return read_map_value(payload,id,*key,out,budget);
        }
        if(const auto* index=std::get_if<IndexSelector>(&selector.path.back())) {
            std::uint64_t id=0;
            std::uint32_t declared=0;
            const auto found=locate_instance(payload,selector,id,declared,budget,selector.path.size()-1,base);
            if(found!=Status::Ok) return found;
            return read_collection_element(payload,id,index->index,out,budget);
        }
        std::uint64_t parent=0;
        std::size_t slot=0;
        const auto found=locate_member(payload,selector,parent,slot,budget,selector.path.size(),base);
        if(found!=Status::Ok) return found;
        return read_field(payload,*record_at(payload,parent),slot,out,budget);
    }
    static Status write_relative(PayloadState& payload,std::uint64_t base,const ValueSelector& selector,
                                 const ValueInput& input,OperationBudget& budget) noexcept {
        if(selector.path.empty()) return Status::Unsupported;
        if(selector.path.size()>budget.remaining().depth) return Status::BudgetExceeded;
        if(const auto* key=std::get_if<MapKey>(&selector.path.back())) {
            std::uint64_t id=0;std::uint32_t declared=0;
            const auto found=locate_instance(payload,selector,id,declared,budget,selector.path.size()-1,base);
            if(found!=Status::Ok) return found;
            return write_map_value(payload,id,*key,input,budget,false);
        }
        if(const auto* index=std::get_if<IndexSelector>(&selector.path.back())) {
            std::uint64_t id=0;
            std::uint32_t declared=0;
            const auto found=locate_instance(payload,selector,id,declared,budget,selector.path.size()-1,base);
            if(found!=Status::Ok) return found;
            return write_collection_element(payload,id,index->index,input,budget);
        }
        std::uint64_t parent=0;
        std::size_t slot=0;
        const auto found=locate_member(payload,selector,parent,slot,budget,selector.path.size(),base);
        if(found!=Status::Ok) return found;
        return write_field(payload,*record_at(payload,parent),slot,input,budget);
    }

    // native 단일 view의 member provenance. public ID의 PSM 매핑은 별도 gate.
    static constexpr MemberId native_self_id=0xffffffffu;
    static bool same_handle(const DataMemberHandle& a,const DataMemberHandle& b) noexcept {
        return a.storage_id==b.storage_id && a.view_id==b.view_id && a.serial==b.serial &&
            a.epoch==b.epoch && a.public_id==b.public_id;
    }
    // Loan은 증가하는 view_id/serial 순서로 append하고 suffix만 제거한다.
    // 별도 mutable index 없이 기존 owner vector에서 검색한다.
    static const LoanRecord* find_loan(const StorageState& control,std::uint64_t view) noexcept {
        const auto& loans=control.loans;
        if(loans.empty()) return nullptr;
        if(loans.back().token.view_id==view) return &loans.back();
        const auto it=std::lower_bound(loans.begin(),loans.end(),view,
            [](const LoanRecord& r,std::uint64_t id){return r.token.view_id<id;});
        return it!=loans.end() && it->token.view_id==view?&*it:nullptr;
    }
    static std::size_t lookup_work(std::size_t count) noexcept {
        std::size_t work=1;
        for(;count;count/=2) ++work;
        return work;
    }
    static bool reservation_live(const StorageState& control,const DataMemberHandle& handle) noexcept {
        if(handle.epoch!=control.revision) return false;
        if(handle.view_id==0) return true;
        return find_loan(control,handle.view_id)!=nullptr;
    }
    static std::size_t live_reservation_count(const StorageState& control) noexcept {
        std::size_t count=0;
        for(const auto& r:control.reservations) if(reservation_live(control,r.handle)) ++count;
        return count;
    }
    // 실제 선언 타입 및 현재 존재 여부. collection index와 선언 MemberId는 분리한다.
    static Status describe_id(const PayloadState& payload,std::uint64_t base,MemberId id,
                              RuntimeMemberInfo& info,OperationBudget& budget,
                              std::optional<std::size_t> known_slot={},std::size_t* resolved_slot=nullptr) noexcept {
        try {
            const auto* record=record_at(payload,base);
            const auto node=record?record->node:payload.layout.state_->resolved_root;
            const auto& plan=payload.layout.state_->nodes[node];
            if(plan.kind==Kind::Array || plan.kind==Kind::Sequence) {
                if(id==native_self_id || !plan.element) return Status::NotFound;
                const auto count=collection_size(payload,base);
                if(!count) return Status::Error;
                const auto cap=plan.bound?plan.bound:(std::numeric_limits<std::uint32_t>::max)();
                if(id>=*count && (plan.kind!=Kind::Sequence || id!=*count || id>=cap)) return Status::NotFound;
                const auto debit=budget.charge(1,1,0);
                if(debit!=Status::Ok) return debit;
                info.declared_type=declared_type(payload,*plan.element);
                info.declaration_id.reset();info.present=id<*count;info.key=false;info.optional=false;
                return Status::Ok;
            }
            if(plan.kind==Kind::Structure || plan.kind==Kind::Union) {
                if(!record) return Status::Error;
                std::size_t slot=0;
                if(known_slot) {
                    slot=*known_slot;
                    const auto& slots=record_slots(payload,*record);
                    if(slot>=slots.size() || slots[slot].member!=id) return Status::Error;
                } else {
                    const auto status=find_slot(payload,*record,id,slot,budget);
                    if(status!=Status::Ok) return status;
                }
                const auto& declared=record_slots(payload,*record)[slot];
                if(record->choice && record->choice->active!=slot) return Status::NotFound;
                info.declared_type=declared_type(payload,declared.child);
                info.declaration_id=declared.member;info.present=bool(record->aggregate.fields[slot].value);
                info.key=declared.key;info.optional=declared.optional;
                if(resolved_slot) *resolved_slot=slot;
                return Status::Ok;
            }
            if(base==1 && id==native_self_id && scalar_spec(payload.resolved_type.spec())) {
                const auto debit=budget.charge(1,1,0);
                if(debit!=Status::Ok) return debit;
                info.declared_type=payload.layout.model_type();
                info.declaration_id.reset();info.present=true;info.key=false;info.optional=false;
                return Status::Ok;
            }
            return Status::Unsupported;
        } catch(...) {return Status::Error;}
    }
    // ExistingOnly은 존재하는 값만 반환한다. 예약은 owner 장부의 bounded vector.
    static Status mint_member(StorageState& control,std::uint64_t base,std::uint64_t view,
                              MemberId id,MemberLookupMode mode,bool writable_view,
                              DataMemberHandle& out,OperationBudget& budget,
                              std::optional<std::size_t> known_slot={}) noexcept {
        RuntimeMemberInfo info{};
        const auto found=describe_id(*control.payload,base,id,info,budget,known_slot);
        if(found!=Status::Ok) return found;
        DataMemberHandle next{control.storage_id,view,0,control.revision,id};
        if(info.present) {out=next;return Status::Ok;}
        if(mode!=MemberLookupMode::AllowInsertReservation || !writable_view) return Status::NotFound;
        auto& reservations=control.reservations;
        // revision 변화/대여 회수에 따른 무효 항목 제거; 살아 있는 예약은 동일 ID로 재사용.
        const auto max=(std::numeric_limits<std::size_t>::max)();
        // prune의 view lookup 및 stable compaction, 이어지는 동일 예약 탐색 상한.
        const auto per=lookup_work(control.loans.size())+3;
        if(reservations.size()>max/per) return Status::BudgetExceeded;
        const auto work=budget.charge(reservations.size()*per,0,0);
        if(work!=Status::Ok) return work;
        reservations.erase(std::remove_if(reservations.begin(),reservations.end(),
            [&](const auto& r){return !reservation_live(control,r.handle);}),reservations.end());
        for(const auto& r:reservations)
            if(r.handle.view_id==view && r.handle.public_id==id) {out=r.handle;return Status::Ok;}
        if(reservations.size()>=control.limits.max_lookup_tokens ||
           control.next_serial==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        try {
            if(reservations.size()==reservations.capacity()) {
                const auto cap=reservations.capacity();
                const auto limit=(std::min)(reservations.max_size(),control.limits.max_lookup_tokens);
                if(cap>=limit) return Status::LimitExceeded;
                const auto size=cap?(cap>limit-cap?limit:2*cap):std::size_t{1};
                if(size>max/sizeof(MemberReservation)) return Status::LimitExceeded;
                const auto debit=budget.charge(reservations.size(),1,size*sizeof(MemberReservation));
                if(debit!=Status::Ok) return debit;
                reservations.reserve(size);
            } else {
                const auto debit=budget.charge(1,1,0);
                if(debit!=Status::Ok) return debit;
            }
            next.serial=control.next_serial;
            reservations.push_back({next});++control.next_serial;out=next;return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }
    static Status member_index(StorageState& control,std::uint64_t base,std::uint64_t view,
                               std::uint64_t index,MemberLookupMode mode,bool writable_view,
                               DataMemberHandle& out,OperationBudget& budget) noexcept {
        const auto& payload=*control.payload;
        const auto* record=record_at(payload,base);
        const auto node=record?record->node:payload.layout.state_->resolved_root;
        const auto kind=payload.layout.state_->nodes[node].kind;
        if(kind==Kind::Array || kind==Kind::Sequence) {
            if(index>=native_self_id) return Status::LimitExceeded;
            return mint_member(control,base,view,static_cast<MemberId>(index),mode,writable_view,out,budget);
        }
        if(kind==Kind::Structure || kind==Kind::Union) {
            if(!record) return Status::Error;
            std::size_t slot=0;
            const auto status=find_present_slot(payload,*record,index,slot,budget);
            if(status!=Status::Ok) return status;
            return mint_member(control,base,view,record_slots(payload,*record)[slot].member,mode,writable_view,out,budget,slot);
        }
        if(index) return Status::NotFound;
        return mint_member(control,base,view,native_self_id,mode,writable_view,out,budget);
    }
    static Status member_name(StorageState& control,std::uint64_t base,std::uint64_t view,
                              std::string_view name,MemberLookupMode mode,bool writable_view,
                              DataMemberHandle& out,OperationBudget& budget) noexcept {
        const auto& payload=*control.payload;
        const auto* record=record_at(payload,base);
        if(!record) return Status::Unsupported;
        const auto& layout=*payload.layout.state_;
        const auto kind=layout.nodes[record->node].kind;
        if(kind!=Kind::Structure && kind!=Kind::Union) return Status::Unsupported;
        std::size_t slot=0;
        const auto status=find_named_slot(payload,*record,name,slot,budget);
        if(status!=Status::Ok) return status;
        return mint_member(control,base,view,record_slots(payload,*record)[slot].member,mode,writable_view,out,budget,slot);
    }
    // 선언 이름 및 현재 present 순번은 native/PSM 공통 탐색을 사용한다.
    static Status find_present_slot(const PayloadState& payload,const InstanceRecord& record,
                                    std::uint64_t index,std::size_t& out,OperationBudget& budget) noexcept {
        const auto& slots=record_slots(payload,record);
        for(std::size_t i=0;i<slots.size();++i) {
            const auto debit=budget.charge(1,1,0);if(debit!=Status::Ok) return debit;
            if(!record.aggregate.fields[i].value) continue;
            if(!index) {out=i;return Status::Ok;}
            --index;
        }
        return Status::NotFound;
    }
    static Status find_named_slot(const PayloadState& payload,const InstanceRecord& record,
                                  std::string_view name,std::size_t& out,OperationBudget& budget) noexcept {
        try {
            const auto& layout=*payload.layout.state_;
            const auto& slots=record_slots(payload,record);
            const auto& sites=layout.member_sites[record.node];
            for(std::size_t i=0;i<slots.size();++i) {
                const auto& site=sites[i];
                const auto& spec=layout.model.arena()->at(site.owner);
                const auto& declared=std::holds_alternative<StructSpec>(spec)?
                    std::get<StructSpec>(spec).members.at(site.index).name:
                    std::get<UnionSpec>(spec).branches.at(site.index).name;
                const auto debit=budget.charge(1,1,(std::min)(name.size(),declared.size()));
                if(debit!=Status::Ok) return debit;
                if(name==declared) {out=i;return Status::Ok;}
            }
            return Status::NotFound;
        } catch(...) {return Status::Error;}
    }
    static Status describe_handle(const StorageState& control,std::uint64_t base,std::uint64_t view,
                                  const DataMemberHandle& handle,RuntimeMemberInfo& out,
                                  OperationBudget& budget,std::size_t* resolved_slot=nullptr) noexcept {
        if(handle.storage_id!=control.storage_id || handle.view_id!=view || handle.epoch!=control.revision)
            return Status::Precondition;
        RuntimeMemberInfo info{};
        std::size_t slot=0;
        const auto status=describe_id(*control.payload,base,handle.public_id,info,budget,{},&slot);
        if(status!=Status::Ok) return status;
        if(!handle.serial) {
            if(!info.present) return Status::NotFound;
        } else {
            // 예약 serial도 증가 순서로 append되며 erase는 상대 순서를 보존한다.
            const auto& reservations=control.reservations;
            const auto debit=budget.charge(lookup_work(reservations.size()),0,0);
            if(debit!=Status::Ok) return debit;
            const auto it=std::lower_bound(reservations.begin(),reservations.end(),handle.serial,
                [](const MemberReservation& r,std::uint64_t serial){return r.handle.serial<serial;});
            if(it==reservations.end() || !same_handle(it->handle,handle) || info.present)
                return Status::Precondition;
        }
        if(resolved_slot && info.declaration_id) *resolved_slot=slot;
        info.handle=handle;out=std::move(info);return Status::Ok;
    }
    // 예약 handle은 read/loan의 실제 selector로 해소되지 않는다.
    static Status handle_selector(const StorageState& control,std::uint64_t base,std::uint64_t view,
                                   const DataMemberHandle& handle,ValueSelector& out,OperationBudget& budget) noexcept {
        RuntimeMemberInfo info{};
        const auto status=describe_handle(control,base,view,handle,info,budget);
        if(status!=Status::Ok) return status;
        if(!info.present) return Status::NotFound;
        if(handle.public_id==native_self_id) {out.path.clear();return Status::Ok;}
        const auto debit=budget.charge(1,1,sizeof(SelectorStep));
        if(debit!=Status::Ok) return debit;
        try {
            ValueSelector next;
            if(info.declaration_id) next.path.emplace_back(MemberSelector{*info.declaration_id});
            else next.path.emplace_back(IndexSelector{handle.public_id});
            out=std::move(next);return Status::Ok;
        } catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }
    // scalar reserved append는 root/loan의 실제 parent에서 수행한다.
    static Status write_handle(StorageState& control,std::uint64_t base,std::uint64_t view,
                               const DataMemberHandle& handle,const ValueInput& input,
                               OperationBudget& budget) noexcept {
        if(control.revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        RuntimeMemberInfo info{};
        std::size_t slot=0;
        const auto status=describe_handle(control,base,view,handle,info,budget,&slot);
        if(status!=Status::Ok) return status;
        auto& payload=*control.payload;
        Status changed;
        if(handle.public_id==native_self_id) changed=write_value(payload,input,budget);
        else if(handle.serial && !info.declaration_id) {
            // 예약된 sequence append는 기존 scalar append 구현을 직접 재사용한다.
            changed=append_scalar(payload,base,input,budget);
        } else {
            if(budget.remaining().depth<1) return Status::BudgetExceeded;
            if(info.declaration_id) {
                auto* record=record_at(payload,base);
                if(!record) return Status::Error;
                changed=write_field(payload,*record,slot,input,budget);
            } else changed=write_collection_element(payload,base,handle.public_id,input,budget);
        }
        if(changed==Status::Ok) ++control.revision;
        return changed;
    }

    // 경로 복제 비용: selector 객체와 owning key 문자열의 실제 길이를 차감한다.
    static Status charge_selector_copy(const ValueSelector& selector,OperationBudget& budget) noexcept {
        const auto max=(std::numeric_limits<std::size_t>::max)();
        const auto count=selector.path.size();
        if(count>max/sizeof(SelectorStep)) return Status::BudgetExceeded;
        auto status=budget.charge(count,count,count*sizeof(SelectorStep));
        if(status!=Status::Ok) return status;
        for(const auto& step:selector.path) if(const auto* key=std::get_if<MapKey>(&step)) {
            if(const auto* str=std::get_if<std::string>(&key->value))
                status=budget.charge(str->size(),str->size(),str->size());
            else if(const auto* wide=std::get_if<std::u16string>(&key->value)) {
                if(wide->size()>max/sizeof(char16_t)) return Status::BudgetExceeded;
                status=budget.charge(wide->size(),wide->size(),wide->size()*sizeof(char16_t));
            }
            if(status!=Status::Ok) return status;
        }
        return Status::Ok;
    }
    static bool scalar_spec(const TypeSpec& spec) noexcept {
        return FixedScalarStorage::width(spec)!=0 || std::holds_alternative<StringSpec>(spec);
    }
    // 해소는 어떤 값도 생성하지 않는다. 모든 parent는 현재 실제 instance이다.
    static Status classify_write(const PayloadState& payload,const ValueSelector& selector,
                                 WriteIntentKind& kind,std::uint64_t& parent,OperationBudget& budget,
                                 std::size_t* resolved_slot=nullptr) noexcept {
        const auto& path=selector.path;
        if(path.empty()) {
            if(!scalar_spec(payload.resolved_type.spec())) return Status::Unsupported;
            const auto debit=budget.charge(1,1,0);
            if(debit==Status::Ok) {kind=WriteIntentKind::Existing;parent=0;}
            return debit;
        }
        if(path.size()>budget.remaining().depth) return Status::BudgetExceeded;
        std::uint32_t declared=0;
        auto status=locate_instance(payload,selector,parent,declared,budget,path.size()-1);
        if(status!=Status::Ok) return status;
        const auto* record=record_at(payload,parent);
        if(std::holds_alternative<DiscriminatorSelector>(path.back())) {
            if(!record || !record->choice || !record->choice->selected) return Status::NotFound;
            kind=WriteIntentKind::UnionSelect;return budget.charge(1,1,0);
        }
        if(const auto* key=std::get_if<MapKey>(&path.back())) {
            if(!record || !record->map) return Status::Unsupported;
            if(!scalar_spec(node_spec(payload,record->map->value))) return Status::Unsupported;
            std::size_t entry=0;
            status=find_map_entry(payload,*record,*key,entry,budget);
            if(status==Status::Ok) {
                if(resolved_slot) *resolved_slot=entry;
                kind=WriteIntentKind::Existing;return Status::Ok;
            }
            if(status!=Status::NotFound) return status;
            const auto bound=payload.layout.state_->nodes[record->node].bound;
            const auto cap=bound?bound:(std::numeric_limits<std::uint32_t>::max)();
            if(record->aggregate.fields.size()/2>=cap) return Status::LimitExceeded;
            kind=WriteIntentKind::MapInsert;return Status::Ok;
        }
        if(const auto* index=std::get_if<IndexSelector>(&path.back())) {
            const auto* block=block_at(payload,parent);
            if(!block && !(record && record->text)) return Status::Unsupported;
            const auto count=block?block->size():record->text->size();
            if(index->index<count) {kind=WriteIntentKind::Existing;return budget.charge(1,1,0);}
            if(index->index!=count) return Status::NotFound;
            const auto node=record?record->node:payload.layout.state_->resolved_root;
            const auto& plan=payload.layout.state_->nodes[node];
            if(plan.kind!=Kind::Sequence) return Status::NotFound;
            const auto cap=plan.bound?plan.bound:(std::numeric_limits<std::uint32_t>::max)();
            if(index->index>=cap) return Status::LimitExceeded;
            kind=WriteIntentKind::Append;return budget.charge(1,1,0);
        }
        if(!record || record->block || record->elements || record->text || record->map || record->bits)
            return Status::Unsupported;
        const auto* member=std::get_if<MemberSelector>(&path.back());
        if(!member) return Status::Unsupported;
        std::size_t slot=0;
        status=find_slot(payload,*record,member->id,slot,budget);
        if(status!=Status::Ok) return status;
        if(record->choice && record->choice->active!=slot) return Status::NotFound;
        const auto& field=record->aggregate.fields[slot];
        if(!scalar_spec(field_spec(payload,field))) return Status::Unsupported;
        if(field.value) kind=WriteIntentKind::Existing;
        else if(record_slots(payload,*record)[slot].optional) kind=WriteIntentKind::OptionalCreate;
        else return Status::NotFound;
        if(resolved_slot) *resolved_slot=slot;
        return Status::Ok;
    }
    static Status validate_intent(const StorageState& state,const PayloadState& payload,
                                  const WriteIntent& intent,OperationBudget& budget,std::size_t& slot) noexcept {
        if(intent.storage_id!=state.storage_id || intent.epoch!=state.revision) return Status::Precondition;
        WriteIntentKind kind{};std::uint64_t parent=0;
        const auto status=classify_write(payload,intent.selector,kind,parent,budget,&slot);
        if(status!=Status::Ok) return status;
        return kind==intent.kind && parent==intent.parent_instance_id?Status::Ok:Status::Precondition;
    }
    // 명시 입력 append의 공통 구현. handle/intent/stage의 기존 mutation 책임을 공유한다.
    static Status append_scalar(PayloadState& payload,std::uint64_t id,
                                const ValueInput& input,OperationBudget& budget) noexcept {
        if(auto* block=block_at(payload,id)) return block->append(input.kind,input.scalar,budget);
        auto* record=record_at(payload,id);
        if(!record || !record->text) return Status::Unsupported;
        const auto count=record->text->size();
        if(count==(std::numeric_limits<std::size_t>::max)()) return Status::LimitExceeded;
        return rebuild_text(payload,*record,count+1,[&](std::size_t i,auto& view)->Status {
            using Char=typename std::decay_t<decltype(view)>::value_type;
            if(i==count) return input_text(input,view);
            const auto& old=std::get<TextValues<Char>>(record->text->values);
            view={old[i].data(),old[i].size()};return Status::Ok;
        },budget);
    }
    // 동일 호출에서 validate_intent가 해소한 parent/slot만 사용한다.
    // 공개 WriteIntent 자체는 신뢰하지 않으며 stage에서도 현재 후보의 shape를 재검사한다.
    static Status apply_scalar_intent(PayloadState& payload,const WriteIntent& intent,
                                      const ValueInput& input,OperationBudget& budget,std::size_t slot) noexcept {
        const auto id=intent.parent_instance_id;
        switch(intent.kind) {
        case WriteIntentKind::Existing:
        case WriteIntentKind::OptionalCreate: {
            if(intent.selector.path.empty()) return write_value(payload,input,budget);
            const auto& last=intent.selector.path.back();
            if(const auto* index=std::get_if<IndexSelector>(&last))
                return write_collection_element(payload,id,index->index,input,budget);
            auto* record=record_at(payload,id);
            if(!record) return Status::Error;
            if(std::holds_alternative<MapKey>(last)) {
                auto& fields=record->aggregate.fields;
                if(slot>=fields.size()/2) return Status::Error;
                return write_field_value(payload,fields[2*slot+1],fields.get_allocator(),
                    input.kind,input.scalar,budget);
            }
            return write_field(payload,*record,slot,input,budget);
        }
        case WriteIntentKind::MapInsert:
            return write_map_value(payload,id,std::get<MapKey>(intent.selector.path.back()),input,budget,true,true);
        case WriteIntentKind::Append:return append_scalar(payload,id,input,budget);
        case WriteIntentKind::UnionSelect:return Status::Unsupported;
        }
        return Status::InvalidArgument;
    }

    static Status read_scalar(const StorageState& state,ValueInput& out,
                              OperationBudget& budget) noexcept {
        const auto& payload=*state.payload;
        if (std::holds_alternative<TypedBlock>(payload.value) ||
            std::holds_alternative<InstanceRecord>(payload.value)) return Status::Unsupported;
        if (payload.kind==Kind::String8)
            return read_text<char>(std::get<Text8>(payload.value),payload.kind,out,budget);
        if (payload.kind==Kind::String16)
            return read_text<char16_t>(std::get<Text16>(payload.value),payload.kind,out,budget);
        const auto charged=budget.charge(1,1,FixedScalarStorage::width(payload.resolved_type.spec()));
        if (charged!=Status::Ok) return charged;
        ValueInput next{payload.kind,FixedScalarStorage::export_value(std::get<FixedScalarValue>(payload.value))};
        static_assert(std::is_nothrow_move_assignable_v<ValueInput>);
        out=std::move(next);
        return Status::Ok;
    }
    // 단일 제품의 process-local root ID. wire ID가 아니며 overflow 시 재사용하지 않는다.
    static std::optional<std::uint64_t> next_storage_id() noexcept {
        static std::atomic<std::uint64_t> next{1};
        auto current=next.load(std::memory_order_relaxed);
        for (;;) {
            if (current==(std::numeric_limits<std::uint64_t>::max)()) return {};
            if (next.compare_exchange_weak(current,current+1,std::memory_order_relaxed))
                return current;
        }
    }

    // Layout provenance의 collection element 선언을 재사용한다. 별도 type graph는 없다.
    // root/child 모두 같은 typed block 구성 경로 및 원소 alias 해소를 사용한다.
    template<class Make>
    static Status init_block_value(PayloadState& payload,std::uint32_t layout_node,
                                   const TypedBlock* source,const SampleStorageAllocator<std::byte>& account,
                                   OperationBudget& budget,Make&& make,bool defer_initial=false) {
        const auto& layout=*payload.layout.state_;
        const auto type=layout.model.related(layout.model_nodes[layout_node]);
        const auto& spec=type.spec();
        const auto* array=std::get_if<ArraySpec>(&spec);
        const auto* sequence=std::get_if<SequenceSpec>(&spec);
        if (!array && !sequence) return Status::Error;
        const auto declared=type.related(array?array->element:sequence->element);
        // alias 해소에서 실제 소비된 steps를 예외 경로에도 합산한다.
        const auto before=budget.remaining().steps;
        auto remaining=before;
        NodeId leaf=0;
        try {
            const auto arena=declared.arena();
            leaf=resolve_alias_node(declared.node(),[&](NodeId id)->const TypeSpec& {return arena->at(id);},remaining);
        } catch (const std::length_error&) {
            const auto debit=budget.charge(before-remaining,0,0);
            return debit==Status::Ok?Status::BudgetExceeded:debit;
        } catch (...) {
            const auto debit=budget.charge(before-remaining,0,0);
            if (debit!=Status::Ok) return debit;
            throw;
        }
        const auto debit=budget.charge(before-remaining,0,0);
        if (debit!=Status::Ok) return debit;
        const auto resolved=declared.related(leaf);
        if (!FixedScalarStorage::width(resolved.spec())) return Status::Unsupported;
        // Array extent는 ValueLayout compile에서 checked product로 계산된 값이다.
        const auto& node=layout.nodes[layout_node];
        const std::uint64_t limit=array?node.bound:(sequence->bound?sequence->bound:
            (std::numeric_limits<std::uint32_t>::max)());
        auto& block=make(declared,resolved,array!=nullptr,limit,account);
        if(source) return block.clone_from(*source,budget);
        // 명시 indexed 초기값이 있으면 extent/default 확정을 초기값 처리로 미룬다.
        return defer_initial?Status::Ok:block.initialize(budget);
    }
    static Status init_block(PayloadState& payload,const PayloadState* source,
                             const SampleStorageAllocator<std::byte>& account,OperationBudget& budget,
                             bool defer_initial=false) {
        return init_block_value(payload,payload.layout.state_->resolved_root,
            source?std::get_if<TypedBlock>(&source->value):nullptr,account,budget,
            [&](const TypeRef& declared,const TypeRef& resolved,bool fixed,std::uint64_t limit,
                const SampleStorageAllocator<std::byte>& owner)->TypedBlock& {
                return payload.value.emplace<TypedBlock>(declared,resolved,fixed,limit,owner);
            },defer_initial);
    }
    static Status init_child_block(PayloadState& payload,InstanceRecord& record,const TypedBlock* source,
                                   const SampleStorageAllocator<std::byte>& account,OperationBudget& budget,
                                   bool defer_initial=false) {
        return init_block_value(payload,record.node,source,account,budget,
            [&](const TypeRef& declared,const TypeRef& resolved,bool fixed,std::uint64_t limit,
                const SampleStorageAllocator<std::byte>& owner)->TypedBlock& {
                return record.block.emplace(declared,resolved,fixed,limit,owner);
            },defer_initial);
    }

    // 공개 전 후보 root의 선언 슬롯과 기본값을 초기화한다. 상속 선언 위치는
    // ValueLayout provenance에서 가져오며 기존 MemberDefaults 우선순위를 재사용한다.
    // Registry의 실제 vector reserve 요청과 relocation 논리 비용을 사전 차감한다.
    // reserve 이후 참조는 모두 ID로 다시 얻는다.
    static Status append_record(PayloadState& payload,std::uint32_t node,std::size_t depth,
                                std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                OperationBudget& budget,std::uint64_t& id,
                                std::uint64_t parent=0,bool alive=true) {
        auto& records=payload.children;
        if(alive && depth>budget.remaining().depth) return Status::BudgetExceeded;
        if(!limit || (alive && payload.live_children>=limit-1) || records.size()>=records.max_size() ||
            records.size()>=(std::numeric_limits<std::uint64_t>::max)()-2)
            return Status::LimitExceeded;
        const auto charged=budget.charge(1,1,sizeof(InstanceRecord));
        if(charged!=Status::Ok) return charged;
        if(records.size()==records.capacity()) {
            const auto cap=records.capacity();
            const auto max=records.max_size();
            const auto next=cap==0?std::size_t{1}:(cap>max-cap?max:cap*2);
            const auto target=next; // tombstone도 실제 할당량으로 제한된다.
            if(target>(std::numeric_limits<std::size_t>::max)()/sizeof(InstanceRecord))
                return Status::LimitExceeded;
            const auto bytes=target*sizeof(InstanceRecord);
            const auto debit=budget.charge(records.size(),0,bytes);
            if(debit!=Status::Ok) return debit;
            records.reserve(target);
        }
        static_assert(std::is_nothrow_move_constructible_v<InstanceRecord>);
        records.emplace_back(account,node,depth);
        records.back().parent_id=parent;
        records.back().alive=alive;
        if(alive) ++payload.live_children;
        id=static_cast<std::uint64_t>(records.size())+1;
        return Status::Ok;
    }

    // 동일 owner의 ID 목록에 새 원소를 붙인다. registry 이동 후에는 ID로 재조회.
    // 호출자는 미발행 후보를 소유하며 실패한 부분 후보는 외부에 발행하지 않는다.
    static Status grow_elements(PayloadState& payload,std::uint64_t id,std::uint64_t count,
                                std::uint32_t element,std::size_t limit,
                                const SampleStorageAllocator<std::byte>& account,OperationBudget& budget) {
        auto* record=record_at(payload,id);
        const auto old=record->elements->size();
        if(count<old || count>record->elements->max_size() ||
           !limit || payload.live_children>=limit || count-old>limit-1-payload.live_children)
            return Status::LimitExceeded;
        const auto n=static_cast<std::size_t>(count);
        if(n>(std::numeric_limits<std::size_t>::max)()/sizeof(std::uint64_t)) return Status::LimitExceeded;
        const auto debit=budget.charge(n,n-old,n*sizeof(std::uint64_t));
        if(debit!=Status::Ok) return debit;
        const auto depth=record->depth;
        if(n!=old && depth==(std::numeric_limits<std::size_t>::max)()) return Status::BudgetExceeded;
        record->elements->reserve(n);
        for(std::size_t i=old;i<n;++i) {
            std::uint64_t child=0;
            const auto status=append_record(payload,element,depth+1,limit,account,budget,child,id);
            if(status!=Status::Ok) return status;
            record_at(payload,id)->elements->push_back(child);
        }
        return Status::Ok;
    }
    // 복합 sequence의 신규 자식 생성과 BFS 전개를 초기화 및 resize가 공유한다.
    // defer_initial=true이면 명시 초기값 적용까지 모든 leaf default를 미룬다.
    static Status grow_compound(PayloadState& payload,std::uint64_t id,std::uint64_t count,
                                std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                OperationBudget& budget,bool defer_initial) {
        const auto* record=record_at(payload,id);
        if(!record || !record->elements) return Status::Unsupported;
        const auto& node=payload.layout.state_->nodes[record->node];
        if(node.kind!=Kind::Sequence) return Status::Unsupported;
        const auto cap=node.bound?node.bound:(std::numeric_limits<std::uint32_t>::max)();
        if(count>cap || count>record->elements->max_size()) return Status::LimitExceeded;
        if(count<=record->elements->size()) return Status::InvalidArgument;
        std::uint32_t declared=0,element=0;bool compound=false;
        auto status=collection_shape(payload,record->node,declared,element,compound,budget);
        if(status!=Status::Ok) return status;
        if(!compound) return Status::Error;
        const auto first=static_cast<std::uint64_t>(payload.children.size())+2;
        status=grow_elements(payload,id,count,element,limit,account,budget);
        if(status!=Status::Ok) return status;
        for(auto child=first;child-1<=payload.children.size();++child) {
            status=build_record(payload,child,limit,account,budget,defer_initial);
            if(status!=Status::Ok) return status;
        }
        if(!defer_initial) {
            for(auto child=first;child-1<=payload.children.size();++child) {
                status=initialize_record_defaults(payload,*record_at(payload,child),budget);
                if(status!=Status::Ok) return status;
            }
        }
        return Status::Ok;
    }
    // 기존 TypeArena의 immutable UnionCases를 사용한다. 별도 label table을 만들지 않는다.
    static Status union_branch_for(const PayloadState& payload,const InstanceRecord& record,
                                   const FixedScalarValue& fixed,std::optional<std::size_t>& out,
                                   OperationBudget& budget) noexcept {
        const auto debit=budget.charge(1,1,0);
        if(debit!=Status::Ok) return debit;
        DiscriminatorValue value;
        if(const auto* boolean=std::get_if<bool>(&fixed)) value=std::uint64_t{*boolean?1u:0u};
        else if(const auto* signed_value=std::get_if<std::int64_t>(&fixed)) value=*signed_value;
        else if(const auto* unsigned_value=std::get_if<std::uint64_t>(&fixed)) value=*unsigned_value;
        else return Status::InvalidArgument;
        try {
            const auto& l=*payload.layout.state_;
            out=l.model.arena()->select_union_branch(l.model_nodes[record.node],value);
            if(out && *out>=record.aggregate.fields.size()) return Status::Error;
            return Status::Ok;
        } catch(const std::invalid_argument&) {return Status::InvalidArgument;}
          catch(...) {return Status::Error;}
    }
    // 미발행 후보에서만 discriminator와 branch를 변경한다.
    // 같은 branch면 값 유지; 변경되면 기존 subtree를 폐기하고 새 subtree를 생성한다.
    // build_descendants=false는 기존 BFS에서 후속 레코드를 전개할 때만 사용한다.
    static Status select_union_candidate(PayloadState& payload,std::uint64_t id,const ValueInput* input,
                                         std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                         OperationBudget& budget,bool defer_initial,bool build_descendants,
                                         bool decode_scalar=false) noexcept {
        try {
            auto* record=record_at(payload,id);
            if(!record || !record->choice) return Status::Unsupported;
            auto& choice=*record->choice;
            const auto& spec=node_spec(payload,choice.resolved);
            FixedScalarValue discriminator;
            auto status=input?FixedScalarStorage::prepare(spec,input->kind,input->scalar,budget,discriminator):
                FixedScalarStorage::default_value(declared_type(payload,choice.declared),spec,budget,discriminator);
            if(status!=Status::Ok) return status;
            std::optional<std::size_t> selected;
            status=union_branch_for(payload,*record,discriminator,selected,budget);
            if(status!=Status::Ok) return status;
            return select_prepared_union_candidate(payload,id,discriminator,selected,limit,account,
                budget,defer_initial,build_descendants,decode_scalar);
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }
    // 검증된 discriminator/branch는 동일 호출의 미발행 후보에서만 재사용한다.
    static Status select_prepared_union_candidate(PayloadState& payload,std::uint64_t id,
                                         const FixedScalarValue& discriminator,std::optional<std::size_t> selected,
                                         std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                         OperationBudget& budget,bool defer_initial,bool build_descendants,
                                         bool decode_scalar=false) noexcept {
        try {
            auto* record=record_at(payload,id);
            if(!record || !record->choice) return Status::Unsupported;
            auto& choice=*record->choice;
            if(selected && *selected>=record->aggregate.fields.size()) return Status::Error;
            if(choice.active && *choice.active>=record->aggregate.fields.size()) return Status::Error;
            Status status=Status::Ok;
            if(choice.selected && choice.active==selected) {
                choice.discriminator=discriminator;
                return Status::Ok;
            }
            if(choice.active) {
                auto& previous=record->aggregate.fields[*choice.active];
                if(previous.value) {
                    if(const auto* child=std::get_if<ChildInstance>(&*previous.value)) {
                        auto* removed=record_at(payload,child->id);
                        if(!removed || removed->parent_id!=id) return Status::Error;
                        status=reserve_reclaim_work(payload,1,budget);
                        if(status!=Status::Ok) return status;
                        retire_record(payload,*removed);reclaim_descendants(payload);
                    }
                    previous.value.reset();
                }
            }
            choice.discriminator=discriminator;choice.active=selected;choice.selected=true;
            if(!selected) return Status::Ok; // no matching/default case도 유효
            auto& field=record->aggregate.fields[*selected];
            const auto node=field.resolved_node;
            const auto kind=payload.layout.state_->nodes[node].kind;
            const bool compound=kind==Kind::Structure || kind==Kind::Array || kind==Kind::Sequence ||
                kind==Kind::Map || kind==Kind::Union || kind==Kind::Bitset;
            if(!compound && !FixedScalarStorage::width(node_spec(payload,node)) &&
               !std::holds_alternative<StringSpec>(node_spec(payload,node))) return Status::Unsupported;
            if(!compound)
                return !defer_initial && !decode_scalar && build_descendants?
                    initialize_record_defaults(payload,*record,budget):Status::Ok;
            const auto depth=record->depth;
            if(depth==(std::numeric_limits<std::size_t>::max)()) return Status::BudgetExceeded;
            std::uint64_t first=0;
            status=append_record(payload,node,depth+1,limit,account,budget,first,id);
            if(status!=Status::Ok) return status;
            record_at(payload,id)->aggregate.fields[*selected].value.emplace(
                std::in_place_type<ChildInstance>,ChildInstance{first});
            if(!build_descendants) return Status::Ok;
            for(auto child=first;child-1<=payload.children.size();++child) {
                status=build_record(payload,child,limit,account,budget,defer_initial);
                if(status!=Status::Ok) return status;
            }
            if(!defer_initial) {
                for(auto child=first;child-1<=payload.children.size();++child) {
                    status=initialize_record_defaults(payload,*record_at(payload,child),budget);
                    if(status!=Status::Ok) return status;
                }
            }
            return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }
    // discriminator와 지정 branch의 일치 여부를 먼저 확인한다.
    static Status verify_union_branch(const PayloadState& payload,std::uint64_t id,MemberId member,
                                       const ValueInput& discriminator,std::size_t& slot,
                                       OperationBudget& budget,FixedScalarValue& value) noexcept {
        const auto* record=record_at(payload,id);
        if(!record || !record->choice) return Status::Unsupported;
        const auto found=find_slot(payload,*record,member,slot,budget);
        if(found!=Status::Ok) return found;
        if(!scalar_spec(field_spec(payload,record->aggregate.fields[slot]))) return Status::Unsupported;
        const auto& spec=node_spec(payload,record->choice->resolved);
        const auto prepared=FixedScalarStorage::prepare(spec,discriminator.kind,discriminator.scalar,budget,value);
        if(prepared!=Status::Ok) return prepared;
        std::optional<std::size_t> selected;
        const auto status=union_branch_for(payload,*record,value,selected,budget);
        if(status!=Status::Ok) return status;
        return selected==slot?Status::Ok:Status::InvalidArgument;
    }
    // 명시 branch 값을 제공하면 Unknown branch default를 요구하지 않는다.
    // 이 helper는 미발행 candidate에서만 실행. 실패 시 caller가 폐기/poison한다.
    static Status write_union_candidate(PayloadState& payload,std::uint64_t id,MemberId member,
                                        const ValueInput& discriminator,const ValueInput& input,
                                        std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                        OperationBudget& budget) noexcept {
        std::size_t slot=0;
        FixedScalarValue prepared;
        auto status=verify_union_branch(payload,id,member,discriminator,slot,budget,prepared);
        if(status!=Status::Ok) return status;
        status=select_prepared_union_candidate(payload,id,prepared,slot,limit,account,budget,true,true);
        if(status!=Status::Ok) return status;
        return write_field(payload,*record_at(payload,id),slot,input,budget);
    }
    static Status write_union_instance(StorageState& control,std::uint64_t id,MemberId member,
                                       const ValueInput& discriminator,const ValueInput& input,
                                       OperationBudget& budget) noexcept {
        if(control.revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        auto& payload=*control.payload;
        std::size_t slot=0;
        FixedScalarValue next_discriminator;
        auto status=verify_union_branch(payload,id,member,discriminator,slot,budget,next_discriminator);
        if(status!=Status::Ok) return status;
        auto* record=record_at(payload,id);
        auto& choice=*record->choice;
        // 명시 scalar/text branch는 전체 표본 대신 같은 owner의 단일 field 후보를 준비한다.
        // discriminator/값/회수 비용 검증이 끝나기 전에는 공개 슬롯과 revision을 변경하지 않는다.
        if(!choice.selected) return Status::Precondition;
        auto& fields=record->aggregate.fields;
        const auto previous=choice.active;
        if(previous && *previous>=fields.size()) return Status::Error;
        if(previous!=slot && fields[slot].value) return Status::Error;
        AggregateValueSlots::Field candidate{fields[slot].resolved_node,std::nullopt};
        status=write_field_value(payload,candidate,fields.get_allocator(),input.kind,input.scalar,budget);
        if(status!=Status::Ok) return status;
        if(!candidate.value) return Status::Error;
        return publish_union_local(control,id,slot,next_discriminator,candidate.value,budget);
    }
    // 지역 후보 발행 공통 경계: 이전 branch 회수는 모든 검증 이후에만 실행한다.
    static Status publish_union_local(StorageState& control,std::uint64_t id,
                                      std::optional<std::size_t> selected,const FixedScalarValue& discriminator,
                                      std::optional<FieldValue>& candidate,OperationBudget& budget) noexcept {
        auto& payload=*control.payload;
        auto* record=record_at(payload,id);
        if(!record || !record->choice || !record->choice->selected) return Status::Precondition;
        auto& choice=*record->choice;
        auto& fields=record->aggregate.fields;
        const auto previous=choice.active;
        if(previous && *previous>=fields.size()) return Status::Error;
        if(selected && *selected>=fields.size()) return Status::Error;
        if(!selected && candidate) return Status::Error;
        if(selected && previous!=selected && fields[*selected].value) return Status::Error;
        InstanceRecord* removed=nullptr;
        if(previous && fields[*previous].value) {
            if(const auto* child=std::get_if<ChildInstance>(&*fields[*previous].value)) {
                if(previous==selected || child->id<=id) return Status::Error;
                removed=record_at(payload,child->id);
                if(!removed || removed->parent_id!=id) return Status::Error;
                const auto status=reserve_reclaim_work(payload,1,budget);
                if(status!=Status::Ok) return status;
            }
        }
        static_assert(std::is_nothrow_move_constructible_v<FieldValue>);
        static_assert(std::is_nothrow_copy_assignable_v<FixedScalarValue>);
        if(removed) {retire_record(payload,*removed);reclaim_descendants(payload);}
        if(previous && previous!=selected) fields[*previous].value.reset();
        if(selected) {
            if(candidate) fields[*selected].value.emplace(std::move(*candidate));
            else fields[*selected].value.reset();
        }
        choice.discriminator=discriminator;choice.active=selected;
        ++control.revision;
        return Status::Ok;
    }
    static Status active_union_member(const PayloadState& payload,std::uint64_t id,
                                      std::optional<MemberId>& out,OperationBudget& budget) noexcept {
        const auto* record=record_at(payload,id);
        if(!record || !record->choice) return Status::Unsupported;
        if(!record->choice->selected) return Status::Precondition;
        const auto debit=budget.charge(1,1,0);if(debit!=Status::Ok) return debit;
        if(record->choice->active) out=record_slots(payload,*record)[*record->choice->active].member;
        else out.reset();
        return Status::Ok;
    }
    // root/active writable loan의 union 전환은 기존 same-owner 후보 발행으로 원자화.
    static Status select_union_instance(StorageState& control,std::uint64_t id,const ValueInput& input,
                                        OperationBudget& budget) noexcept {
        const auto* record=record_at(*control.payload,id);
        if(!record || !record->choice) return Status::Unsupported;
        if(control.revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        // 같은 branch에서는 discriminator만 검증하고 교체한다. 활성 값과
        // 하위 ID는 유지하며 다른 branch 전환에는 기존 전체 후보를 사용한다.
        FixedScalarValue discriminator;
        auto status=FixedScalarStorage::prepare(node_spec(*control.payload,record->choice->resolved),
                                                input.kind,input.scalar,budget,discriminator);
        if(status!=Status::Ok) return status;
        std::optional<std::size_t> selected;
        status=union_branch_for(*control.payload,*record,discriminator,selected,budget);
        if(status!=Status::Ok) return status;
        if(record->choice->selected && record->choice->active==selected) {
            record_at(*control.payload,id)->choice->discriminator=discriminator;
            ++control.revision;return Status::Ok;
        }
        // scalar/default 및 no-active 전환은 전체 후보 없이 기존 기본값 계약을 재사용한다.
        if(record->choice->selected && (!selected ||
            scalar_spec(field_spec(*control.payload,record->aggregate.fields[*selected])))) {
            try {
                std::optional<FieldValue> prepared;
                if(selected) {
                    AggregateValueSlots::Field field{record->aggregate.fields[*selected].resolved_node,std::nullopt};
                    if(!record_slots(*control.payload,*record)[*selected].optional) {
                        status=prepare_field_default(*control.payload,*record,*selected,field,budget);
                        if(status!=Status::Ok) return status;
                    }
                    if(field.value) prepared.emplace(std::move(*field.value));
                }
                return publish_union_local(control,id,selected,discriminator,prepared,budget);
            } catch(const std::length_error&) {return Status::LimitExceeded;}
              catch(const std::bad_alloc&) {return Status::NoMemory;}
              catch(...) {return Status::Error;}
        }
        // 이전 branch에 child가 없으면 새 subtree만 append하고 성공 시 link를 발행한다.
        // compound→compound는 기존 live-instance 한도 의미가 바뀌지 않도록 보류한다.
        if(record->choice->selected && selected) {
            const auto previous=record->choice->active;
            if(previous && *previous>=record->aggregate.fields.size()) return Status::Error;
            const bool old_compound=previous && record->aggregate.fields[*previous].value &&
                std::holds_alternative<ChildInstance>(*record->aggregate.fields[*previous].value);
            if(!old_compound) {
                auto& payload=*control.payload;
                const auto node=record->aggregate.fields[*selected].resolved_node;
                const auto kind=payload.layout.state_->nodes[node].kind;
                if(kind!=Kind::Structure && kind!=Kind::Array && kind!=Kind::Sequence &&
                   kind!=Kind::Map && kind!=Kind::Union && kind!=Kind::Bitset) return Status::Unsupported;
                const auto depth=record->depth;
                if(depth==(std::numeric_limits<std::size_t>::max)()) return Status::BudgetExceeded;
                AppendJournal journal(payload);
                try {
                    std::uint64_t first=0;
                    status=append_record(payload,node,depth+1,control.limits.max_live_instances,
                                         control.account,budget,first,id);
                    if(status!=Status::Ok) return status;
                    for(auto child=first;child-1<=payload.children.size();++child) {
                        status=build_record(payload,child,control.limits.max_live_instances,control.account,budget);
                        if(status!=Status::Ok) return status;
                    }
                    for(auto child=first;child-1<=payload.children.size();++child) {
                        status=initialize_record_defaults(payload,*record_at(payload,child),budget);
                        if(status!=Status::Ok) return status;
                    }
                    std::optional<FieldValue> prepared;
                    prepared.emplace(std::in_place_type<ChildInstance>,ChildInstance{first});
                    status=publish_union_local(control,id,selected,discriminator,prepared,budget);
                    if(status!=Status::Ok) return status;
                    journal.commit();return Status::Ok;
                } catch(const std::length_error&) {return Status::LimitExceeded;}
                  catch(const std::bad_alloc&) {return Status::NoMemory;}
                  catch(...) {return Status::Error;}
            }
        }
        std::shared_ptr<PayloadState> candidate;
        status=prepare_payload_candidate(control,budget,candidate);
        if(status!=Status::Ok) return status;
        status=select_prepared_union_candidate(*candidate,id,discriminator,selected,
            control.limits.max_live_instances,control.account,budget,false,true);
        if(status!=Status::Ok) return status;
        control.payload.swap(candidate);++control.revision;return Status::Ok;
    }
    static Status read_discriminator(const PayloadState& payload,std::uint64_t id,ValueInput& out,
                                     OperationBudget& budget) noexcept {
        const auto* record=record_at(payload,id);
        if(!record || !record->choice) return Status::Unsupported;
        const auto& choice=*record->choice;
        if(!choice.selected) return Status::NotFound;
        const auto& spec=node_spec(payload,choice.resolved);
        const auto debit=budget.charge(1,1,FixedScalarStorage::width(spec));
        if(debit!=Status::Ok) return debit;
        ValueInput next{binding_kind(spec),FixedScalarStorage::export_value(choice.discriminator)};
        out=std::move(next);return Status::Ok;
    }
    // 원본 immutable layout의 slot과 실제 선언 위치를 공유한다.
    // 필수 자식만 미발행 후보에 생성. optional compound는 absent이며 동적 생성은 후속.
    static Status build_record(PayloadState& payload,std::uint64_t id,std::size_t limit,
                               const SampleStorageAllocator<std::byte>& account,OperationBudget& budget,
                               bool defer_initial=false) {
        const auto& layout=*payload.layout.state_;
        const auto node=record_at(payload,id)->node;
        const auto depth=record_at(payload,id)->depth;
        const auto kind=layout.nodes[node].kind;
        if(kind==Kind::Bitset) {
            const auto extent=layout.nodes[node].bound;
            const auto bytes=extent/8+(extent%8!=0);
            if(bytes>(std::numeric_limits<std::size_t>::max)()) return Status::LimitExceeded;
            const auto count=static_cast<std::size_t>(bytes);
            const auto debit=budget.charge(count,count,count);
            if(debit!=Status::Ok) return debit;
            auto& bits=record_at(payload,id)->bits;
            bits.emplace(SampleStorageAllocator<std::uint8_t>(account));
            bits->resize(count,0);
            return Status::Ok;
        }
        if(kind==Kind::Map) {
            const auto& plan=layout.nodes[node];
            if(!plan.key || !plan.element) return Status::Error;
            auto key=*plan.key,value=*plan.element;
            for(auto* resolved:{&key,&value}) {
                while(layout.nodes[*resolved].related) {
                    const auto debit=budget.charge(1,0,0);
                    if(debit!=Status::Ok) return debit;
                    *resolved=*layout.nodes[*resolved].related;
                }
            }
            if(!map_key_kind(layout.nodes[key].kind)) return Status::Unsupported;
            const auto& spec=node_spec(payload,value);
            const auto vkind=layout.nodes[value].kind;
            if(!FixedScalarStorage::width(spec) && !std::holds_alternative<StringSpec>(spec) &&
               vkind!=Kind::Structure && vkind!=Kind::Array && vkind!=Kind::Sequence && vkind!=Kind::Map && vkind!=Kind::Union && vkind!=Kind::Bitset)
                return Status::Unsupported;
            record_at(payload,id)->map.emplace(InstanceRecord::MapShape{key,value});
            record_at(payload,id)->map_index.emplace(SampleStorageAllocator<std::size_t>(account));
            return Status::Ok;
        }
        if(kind==Kind::Array || kind==Kind::Sequence) {
            std::uint32_t declared=0,element=0;bool compound=false;
            const auto status=collection_shape(payload,node,declared,element,compound,budget);
            if(status!=Status::Ok) return status;
            if(!compound) return init_child_block(payload,*record_at(payload,id),nullptr,account,budget,defer_initial);
            const auto element_kind=layout.nodes[element].kind;
            if(element_kind==Kind::String8 || element_kind==Kind::String16) {
                auto* record=record_at(payload,id);
                record->text.emplace(declared,element,element_kind,account);
                return !defer_initial && kind==Kind::Array?
                    resize_text(payload,*record,layout.nodes[node].bound,budget,true):Status::Ok;
            }
            record_at(payload,id)->elements.emplace(SampleStorageAllocator<std::uint64_t>(account));
            // 배열은 모든 필수 원소를 생성, sequence는 빈 상태에서 시작.
            return kind==Kind::Array?grow_elements(payload,id,layout.nodes[node].bound,element,limit,account,budget):Status::Ok;
        }
        const auto& slots=layout.nodes[node].slots;
        using Field=AggregateValueSlots::Field;
        if(slots.size()>(std::numeric_limits<std::size_t>::max)()/sizeof(Field)) return Status::LimitExceeded;
        const auto charged=budget.charge(slots.size(),slots.size(),slots.size()*sizeof(Field));
        if(charged!=Status::Ok) return charged;
        record_at(payload,id)->aggregate.fields.reserve(slots.size());
        for(const auto& slot:slots) {
            auto child=slot.child;
            while(layout.nodes[child].related) {
                const auto debit=budget.charge(1,0,0);
                if(debit!=Status::Ok) return debit;
                child=*layout.nodes[child].related;
            }
            const auto& spec=layout.model.arena()->at(layout.model_nodes[child]);
            const auto kind=layout.nodes[child].kind;
            const bool compound=kind==Kind::Structure || kind==Kind::Array || kind==Kind::Sequence || kind==Kind::Map || kind==Kind::Union || kind==Kind::Bitset;
            if(layout.nodes[node].kind!=Kind::Union && !compound && !FixedScalarStorage::width(spec) &&
               !std::holds_alternative<StringSpec>(spec)) return Status::Unsupported;
            record_at(payload,id)->aggregate.fields.push_back({child,std::nullopt});
            if(layout.nodes[node].kind!=Kind::Union && compound && !slot.optional) {
                if(depth==(std::numeric_limits<std::size_t>::max)()) return Status::BudgetExceeded;
                std::uint64_t child_id=0;
                const auto status=append_record(payload,child,depth+1,limit,account,budget,child_id,id);
                if(status!=Status::Ok) return status;
                // append_record가 registry를 이동했을 수 있으므로 ID로 다시 접근한다.
                record_at(payload,id)->aggregate.fields.back().value.emplace(
                    std::in_place_type<ChildInstance>,ChildInstance{child_id});
            }
        }
        if(kind==Kind::Union) {
            const auto& plan=layout.nodes[node];
            if(!plan.discriminator) return Status::Error;
            const auto declared=*plan.discriminator;
            auto resolved=declared;
            while(layout.nodes[resolved].related) {
                const auto debit=budget.charge(1,0,0);
                if(debit!=Status::Ok) return debit;
                resolved=*layout.nodes[resolved].related;
            }
            record_at(payload,id)->choice.emplace(InstanceRecord::UnionShape{declared,resolved,FixedScalarValue{},std::nullopt,false,false});
            if(!defer_initial) return select_union_candidate(payload,id,nullptr,limit,account,budget,false,false);
        }
        return Status::Ok;
    }

    // 단일 선언 field의 기본값 복원. optional presence를 명시 생성하는 경우
    // 멤버의 Absent 정책이 아니라 underlying 선언 타입/alias 기본값을 사용한다.
    static Status prepare_field_default(PayloadState& payload,const InstanceRecord& record,std::size_t i,
                                        AggregateValueSlots::Field& candidate,OperationBudget& budget,
                                        bool engage_optional=false) {
        const auto& layout=*payload.layout.state_;
        const auto& slots=record_slots(payload,record);
        const auto& fields=record.aggregate.fields;
        if(i>=slots.size() || i>=fields.size()) return Status::NotFound;
        const auto declared=layout.model.related(layout.model_nodes[slots[i].child]);
        MemberDefaultSelection selection{MemberDefaultKind::TypeDefault,declared.node(),nullptr};
        const auto metadata=layout.model.metadata();
        if(metadata && metadata->parts().defaults) {
            const auto before=budget.remaining().steps;auto remaining=before;
            try {
                if(engage_optional && slots[i].optional) {
                    if(std::holds_alternative<AliasSpec>(declared.spec()))
                        selection=metadata->parts().defaults->lookup_alias_with_budget(declared.node(),remaining);
                } else selection=metadata->parts().defaults->lookup_with_budget(layout.member_sites[record.node][i],remaining);
            } catch(const std::length_error&) {
                const auto debit=budget.charge(before-remaining,0,0);
                return debit==Status::Ok?Status::BudgetExceeded:debit;
            } catch(...) {
                const auto debit=budget.charge(before-remaining,0,0);if(debit!=Status::Ok) return debit;
                throw;
            }
            const auto debit=budget.charge(before-remaining,0,0);if(debit!=Status::Ok) return debit;
        }
        const auto& spec=field_spec(payload,candidate);const auto kind=binding_kind(spec);
        if(kind==Kind::String8)
            return default_field_text<char>(candidate,std::get<StringSpec>(spec),selection,fields.get_allocator(),budget);
        if(kind==Kind::String16)
            return default_field_text<char16_t>(candidate,std::get<StringSpec>(spec),selection,fields.get_allocator(),budget);
        FixedScalarValue value;
        const auto status=FixedScalarStorage::default_value(declared,spec,budget,value,&selection);
        if(status==Status::Ok) candidate.value.emplace(std::in_place_type<FixedScalarValue>,value);
        return status;
    }
    // 기존 초기화와 국소 후보 모두 동일 선언/default 선택을 사용한다.
    static Status initialize_field_default(PayloadState& payload,InstanceRecord& record,std::size_t i,
                                            OperationBudget& budget,bool engage_optional=false) {
        if(i>=record.aggregate.fields.size()) return Status::NotFound;
        return prepare_field_default(payload,record,i,record.aggregate.fields[i],budget,engage_optional);
    }
    static Status initialize_record_defaults(PayloadState& payload,InstanceRecord& record,
                                             OperationBudget& budget) {
        if(record.map || record.bits) return Status::Ok;
        if(record.choice && !record.choice->selected) return Status::Precondition;
        const auto& slots=record_slots(payload,record);
        auto& fields=record.aggregate.fields;
        for(std::size_t i=0;i<fields.size();++i) {
            if(fields[i].value || slots[i].optional || (record.choice && record.choice->active!=i)) continue;
            const auto status=initialize_field_default(payload,record,i,budget);
            if(status!=Status::Ok) return status;
        }
        return Status::Ok;
    }

    // optional subtree 제거: 부모 ID < 자식 ID 불변조건으로 순차 scan만 필요하다.
    // 전량 작업량을 사전 차감하고 이후에는 allocation 없이 동적 저장을 반환한다.
    // 보수적 registry 회수 상한: 살아 있는 레코드의 slot, typed 원소 및 ID 목록.
    // budget 실패는 실제 삭제보다 먼저 발생한다.
    static Status reserve_reclaim_work(const PayloadState& payload,std::size_t direct,
                                       OperationBudget& budget) noexcept {
        const auto scan=budget.charge(payload.children.size(),0,0);
        if(scan!=Status::Ok) return scan;
        const auto max=(std::numeric_limits<std::size_t>::max)();
        auto work=payload.children.size();
        const auto add=[&](std::size_t count) noexcept {
            if(count>max-work) return false;
            work+=count;return true;
        };
        if(!add(direct)) return Status::BudgetExceeded;
        for(const auto& item:payload.children) {
            if(!item.alive) continue;
            if(!add(item.aggregate.fields.size()) ||
               (item.block && !add(item.block->size())) ||
               (item.elements && !add(item.elements->size())) ||
               (item.text && !add(item.text->size())) ||
               (item.bits && !add(item.bits->size())) ||
               (item.map_index && !add(item.map_index->size()))) return Status::BudgetExceeded;
        }
        if(work==max) return Status::BudgetExceeded;
        return budget.charge(1+work,work,0);
    }
    // 동적 저장만 회수하고 node/depth/parent/ID 메타데이터를 유지한다.
    // subtree replacement와 tombstone retirement가 동일 정리 경로를 사용한다.
    static void clear_record_storage(InstanceRecord& item) noexcept {
        item.block.reset();item.elements.reset();item.text.reset();item.map.reset();item.map_index.reset();item.choice.reset();item.bits.reset();
        typename AggregateValueSlots::Fields empty(item.aggregate.fields.get_allocator());
        item.aggregate.fields.swap(empty);
    }
    // 부모가 먼저 발급된 flat registry 순서에서 직접 제거 및 모든 후손을 회수한다.
    static void retire_record(PayloadState& payload,InstanceRecord& item) noexcept {
        clear_record_storage(item);
        item.alive=false;--payload.live_children;
    }
    static void reclaim_descendants(PayloadState& payload) noexcept {
        for(auto& item:payload.children)
            if(item.alive && item.parent_id && !record_at(payload,item.parent_id))
                retire_record(payload,item);
    }
    static Status erase_optional_field(PayloadState& payload,std::uint64_t parent,std::size_t slot,
                                       OperationBudget& budget) noexcept {
        auto* record=record_at(payload,parent);
        if(!record || record->block || record->map || record->choice || slot>=record->aggregate.fields.size()) return Status::NotFound;
        if(!record_slots(payload,*record)[slot].optional) return Status::Precondition;
        auto& field=record->aggregate.fields[slot];
        if(!field.value) return Status::Ok;
        const auto* child=std::get_if<ChildInstance>(&*field.value);
        if(!child) {
            const auto debit=budget.charge(1,1,0);
            if(debit!=Status::Ok) return debit;
            field.value.reset();return Status::Ok;
        }
        const auto first=child->id;
        if(first<=parent || !record_at(payload,first)) return Status::Error;
        auto* removed=record_at(payload,first);
        if(removed->parent_id!=parent) return Status::Error;
        const auto debit=reserve_reclaim_work(payload,1,budget);
        if(debit!=Status::Ok) return debit;
        retire_record(payload,*removed);
        reclaim_descendants(payload);
        field.value.reset();
        return Status::Ok;
    }

    // Optional 조회는 값/instance를 생성하지 않는다.
    static Status optional_slot(const PayloadState& payload,std::uint64_t base,const ValueSelector& path,
                                std::uint64_t& parent,std::size_t& slot,bool& present,
                                OperationBudget& budget) noexcept {
        const auto found=locate_member(payload,path,parent,slot,budget,path.path.size(),base);
        if(found!=Status::Ok) return found;
        const auto* record=record_at(payload,parent);
        if(!record || record->choice || record->bits) return Status::Unsupported;
        const auto& declaration=record_slots(payload,*record)[slot];
        if(!declaration.optional) return Status::Precondition;
        present=bool(record->aggregate.fields[slot].value);return Status::Ok;
    }
    // 미발행 후보의 optional 단일 field를 명시 생성. 부재와 기본값을 구별한다.
    static Status ensure_optional_candidate(PayloadState& payload,std::uint64_t parent,std::size_t slot,
                                           std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                           OperationBudget& budget) noexcept {
        try {
            auto* record=record_at(payload,parent);
            if(!record || record->choice || record->map || record->bits || slot>=record->aggregate.fields.size())
                return Status::NotFound;
            if(!record_slots(payload,*record)[slot].optional) return Status::Precondition;
            if(record->aggregate.fields[slot].value) return Status::Ok;
            if(scalar_spec(field_spec(payload,record->aggregate.fields[slot])))
                return initialize_field_default(payload,*record,slot,budget,true);
            std::uint64_t child=0;
            return create_optional_child(payload,parent,slot,limit,account,budget,child);
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }
    // 공개 authority는 compound 생성에 국소 append journal을 사용한다.
    // scalar는 기존 field helper의 성공 전 불변 보장으로 직접 처리한다.
    static Status ensure_optional_instance(StorageState& control,std::uint64_t base,const ValueSelector& path,
                                           OperationBudget& budget) noexcept {
        std::uint64_t parent=0;std::size_t slot=0;bool present=false;
        const auto found=optional_slot(*control.payload,base,path,parent,slot,present,budget);
        if(found!=Status::Ok || present) return found;
        if(control.revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        auto* record=record_at(*control.payload,parent);
        if(scalar_spec(field_spec(*control.payload,record->aggregate.fields[slot]))) {
            const auto status=ensure_optional_candidate(*control.payload,parent,slot,control.limits.max_live_instances,control.account,budget);
            if(status==Status::Ok) ++control.revision;
            return status;
        }
        // create_optional_child는 신규 subtree가 완성된 후에만 부모 slot을 연결한다.
        AppendJournal journal(*control.payload);
        const auto status=ensure_optional_candidate(*control.payload,parent,slot,control.limits.max_live_instances,
                                                     control.account,budget);
        if(status!=Status::Ok) return status;
        journal.commit();++control.revision;return Status::Ok;
    }

    // Clear의 단일 scalar member default. Enum만 생성 기본값과 별도 규칙.
    static Status clear_field(PayloadState& payload,InstanceRecord& record,std::size_t slot,
                              OperationBudget& budget) {
        auto& field=record.aggregate.fields[slot];
        const auto& spec=field_spec(payload,field);
        if(const auto* enumeration=std::get_if<EnumSpec>(&spec)) {
            if(enumeration->literals.empty()) return Status::InsufficientInformation;
            return write_field(payload,record,slot,{Kind::Enum,std::int64_t{enumeration->literals.front().value}},budget);
        }
        return initialize_field_default(payload,record,slot,budget);
    }
    static Status clear_root_scalar(PayloadState& payload,const SampleStorageAllocator<std::byte>& account,
                                    OperationBudget& budget) {
        if(payload.kind==Kind::String8) return init_text<char>(payload,nullptr,nullptr,account,budget);
        if(payload.kind==Kind::String16) return init_text<char16_t>(payload,nullptr,nullptr,account,budget);
        FixedScalarValue value;
        const auto status=FixedScalarStorage::clear_value(payload.layout.model_type(),payload.resolved_type.spec(),budget,value);
        if(status==Status::Ok) std::get<FixedScalarValue>(payload.value)=value;
        return status;
    }
    static Status clear_text_element(PayloadState& payload,InstanceRecord& record,std::uint64_t index,
                                     OperationBudget& budget) {
        auto& text=*record.text;
        if(index>=text.size()) return Status::NotFound;
        return std::visit([&](auto& values)->Status {
            using Char=typename std::decay_t<decltype(values)>::value_type::value_type;
            std::basic_string_view<Char> view;
            const auto status=text_default(payload,text,view,budget);
            if(status!=Status::Ok) return status;
            return assign_text<Char>(values[static_cast<std::size_t>(index)],view,text_spec(payload,text),budget);
        },text.values);
    }
    // 전체 map 삭제는 child provenance/회수 작업을 먼저 검사하고 후보만 변경한다.
    static Status clear_map(PayloadState& payload,std::uint64_t id,OperationBudget& budget) noexcept {
        auto* record=record_at(payload,id);
        if(!record || !record->map || !record->map_index) return Status::Unsupported;
        auto& fields=record->aggregate.fields;
        const auto debit=budget.charge(fields.size(),fields.size()/2,0);if(debit!=Status::Ok) return debit;
        bool compound=false;
        for(std::size_t i=1;i<fields.size();i+=2) {
            if(!fields[i].value) return Status::Error;
            if(const auto* child=std::get_if<ChildInstance>(&*fields[i].value)) {
                const auto* next=record_at(payload,child->id);
                if(!next || next->parent_id!=id) return Status::Error;
                compound=true;
            }
        }
        if(compound) {
            const auto work=reserve_reclaim_work(payload,fields.size()/2,budget);if(work!=Status::Ok) return work;
            for(std::size_t i=1;i<fields.size();i+=2)
                if(const auto* child=std::get_if<ChildInstance>(&*fields[i].value))
                    retire_record(payload,*record_at(payload,child->id));
            reclaim_descendants(payload);
        }
        fields.clear();record->map_index->clear();return Status::Ok;
    }
    // clear subtree를 반복 작업 목록으로 처리한다. preserve=true는 상위 key
    // projection에 포함된 값, root_nonkey=true는 clear_nonkey의 시작점이다.
    static Status clear_tree(PayloadState& payload,std::uint64_t first,bool root_nonkey,
                             std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                             OperationBudget& budget) {
        struct Task {std::uint64_t id;bool preserve;bool root_nonkey;};
        std::vector<Task,SampleStorageAllocator<Task>> pending{SampleStorageAllocator<Task>(account)};
        const auto push=[&](Task task)->Status {
            if(pending.size()==pending.max_size()) return Status::LimitExceeded;
            const auto debit=budget.charge(1,1,sizeof(Task));if(debit!=Status::Ok) return debit;
            if(pending.size()==pending.capacity()) {
                const auto old=pending.capacity(),max=pending.max_size();
                const auto cap=old?(old>max-old?max:old*2):std::size_t{1};
                if(cap>(std::numeric_limits<std::size_t>::max)()/sizeof(Task)) return Status::LimitExceeded;
                const auto work=budget.charge(pending.size(),0,cap*sizeof(Task));if(work!=Status::Ok) return work;
                pending.reserve(cap);
            }
            pending.push_back(task);return Status::Ok;
        };
        auto status=push({first,false,root_nonkey});if(status!=Status::Ok) return status;
        for(std::size_t cursor=0;cursor<pending.size();++cursor) {
            const auto task=pending[cursor];
            auto* record=record_at(payload,task.id);
            if(auto* block=block_at(payload,task.id)) {
                if(!task.preserve) {status=block->clear_values(budget);if(status!=Status::Ok) return status;}
                continue;
            }
            if(!record) return Status::NotFound;
            if(record->depth>budget.remaining().depth) return Status::BudgetExceeded;
            const auto debit=budget.charge(1,1,0);if(debit!=Status::Ok) return debit;
            const auto& plan=payload.layout.state_->nodes[record->node];
            if(record->bits) {
                if(!task.preserve) {
                    status=budget.charge(record->bits->size(),0,record->bits->size());if(status!=Status::Ok) return status;
                    std::fill(record->bits->begin(),record->bits->end(),0);
                }
                continue;
            }
            if(record->map) {
                if(!task.preserve) {status=clear_map(payload,task.id,budget);if(status!=Status::Ok) return status;}
                continue;
            }
            if(record->text) {
                if(!task.preserve) {
                    if(plan.kind==Kind::Sequence) status=resize_text(payload,*record,0,budget);
                    else status=rebuild_text(payload,*record,record->text->size(),[&](std::size_t,auto& view) {
                        return text_default(payload,*record->text,view,budget);
                    },budget);
                    if(status!=Status::Ok) return status;
                }
                continue;
            }
            if(record->elements) {
                if(!task.preserve && plan.kind==Kind::Sequence) {
                    status=resize_elements(payload,task.id,0,limit,account,budget);if(status!=Status::Ok) return status;
                } else {
                    for(auto child:*record->elements) {status=push({child,task.preserve,false});if(status!=Status::Ok) return status;}
                }
                continue;
            }
            if(record->choice) {
                const auto& layout=*payload.layout.state_;
                const bool keyed=layout.model.arena()->union_discriminator_is_key(layout.model_nodes[record->node]);
                // key projection은 discriminator를 보존하고 branch 값은 clear한다.
                if(!task.preserve && !(task.root_nonkey && keyed)) {
                    status=select_union_candidate(payload,task.id,nullptr,limit,account,budget,false,true);
                    if(status!=Status::Ok) return status;
                    record=record_at(payload,task.id);
                }
                if(record->choice->active) {
                    const auto slot=*record->choice->active;
                    auto& field=record->aggregate.fields[slot];
                    if(!field.value) return Status::Error;
                    if(const auto* child=std::get_if<ChildInstance>(&*field.value))
                        status=push({child->id,false,false});
                    else status=clear_field(payload,*record,slot,budget);
                    if(status!=Status::Ok) return status;
                }
                continue;
            }
            const auto& slots=record_slots(payload,*record);
            status=budget.charge(slots.size(),slots.size(),0);if(status!=Status::Ok) return status;
            bool keyed=false;
            for(const auto& slot:slots) keyed|=slot.key;
            // 선택된 keyless structure는 모든 직렬화 멤버가 key projection에 포함된다.
            // 비직렬화 멤버의 세부 projection은 후속 표준 검토에서 정교화한다.
            for(std::size_t i=0;i<slots.size();++i) {
                auto& field=record->aggregate.fields[i];
                const bool preserve=(task.preserve && (!keyed || slots[i].key)) ||
                    (task.root_nonkey && slots[i].key);
                if(slots[i].optional && !preserve) {
                    status=erase_optional_field(payload,task.id,i,budget);if(status!=Status::Ok) return status;
                    continue;
                }
                if(!field.value) {if(slots[i].optional) continue;return Status::Error;}
                if(const auto* child=std::get_if<ChildInstance>(&*field.value))
                    status=push({child->id,preserve,false});
                else if(!preserve) status=clear_field(payload,*record,i,budget);
                else status=Status::Ok;
                if(status!=Status::Ok) return status;
            }
        }
        return Status::Ok;
    }
    // 한 번의 candidate에서 ClearMode를 해소한다. 단일 map key clear는 erase.
    static Status clear_candidate(PayloadState& payload,std::uint64_t base,ClearMode mode,const ValueSelector& selector,
                                  std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                  OperationBudget& budget) noexcept {
        try {
            if(mode!=ClearMode::Value && mode!=ClearMode::All && mode!=ClearMode::NonKey) return Status::InvalidArgument;
            if(mode!=ClearMode::Value && !selector.path.empty()) return Status::InvalidArgument;
            if(selector.path.empty()) {
                if(base==1 && !record_at(payload,1) && !block_at(payload,1))
                    return clear_root_scalar(payload,account,budget);
                return clear_tree(payload,base,mode==ClearMode::NonKey,limit,account,budget);
            }
            if(selector.path.size()>budget.remaining().depth) return Status::BudgetExceeded;
            std::uint64_t id=0;std::uint32_t declared=0;
            const auto found=locate_instance(payload,selector,id,declared,budget,selector.path.size()-1,base);
            if(found!=Status::Ok) return found;
            auto* record=record_at(payload,id);
            const auto& last=selector.path.back();
            if(std::holds_alternative<DiscriminatorSelector>(last))
                return select_union_candidate(payload,id,nullptr,limit,account,budget,false,true);
            if(const auto* index=std::get_if<IndexSelector>(&last)) {
                if(auto* block=block_at(payload,id)) return block->clear_element(index->index,budget);
                if(record && record->text) return clear_text_element(payload,*record,index->index,budget);
                std::uint64_t child=0;
                const auto status=lookup_collection_child(payload,id,index->index,child,budget);
                return status==Status::Ok?clear_tree(payload,child,false,limit,account,budget):status;
            }
            if(const auto* key=std::get_if<MapKey>(&last))
                return erase_map_candidate(payload,id,*key,budget);
            const auto* member=std::get_if<MemberSelector>(&last);
            if(!member || !record || record->map || record->bits || record->elements || record->block || record->text)
                return Status::Unsupported;
            std::size_t slot=0;
            const auto status=find_slot(payload,*record,member->id,slot,budget);
            if(status!=Status::Ok) return status;
            if(record->choice && record->choice->active!=slot) return Status::NotFound;
            if(record_slots(payload,*record)[slot].optional) return erase_optional_field(payload,id,slot,budget);
            auto& field=record->aggregate.fields[slot];
            if(!field.value) return Status::NotFound;
            if(const auto* child=std::get_if<ChildInstance>(&*field.value))
                return clear_tree(payload,child->id,false,limit,account,budget);
            return clear_field(payload,*record,slot,budget);
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }
    static Status clear_instance(StorageState& control,std::uint64_t base,ClearMode mode,const ValueSelector& selector,
                                 OperationBudget& budget) noexcept {
        if(control.revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        if(mode!=ClearMode::Value && mode!=ClearMode::All && mode!=ClearMode::NonKey) return Status::InvalidArgument;
        if(mode!=ClearMode::Value && !selector.path.empty()) return Status::InvalidArgument;
        // root 단순 값은 기존 공통 clear의 지역 후보만 사용한다.
        // 표본 전체 clone 없이 scalar/default 또는 동일 owner 문자열 후보를 발행하며
        // 실패 시 값·revision을 유지한다. 복합 값은 기존 원자적 전체 후보 경로를 유지한다.
        auto& payload=*control.payload;
        if(base==1 && selector.path.empty() && !record_at(payload,1) && !block_at(payload,1)) {
            try {
                const auto status=clear_root_scalar(payload,control.account,budget);
                if(status==Status::Ok) ++control.revision;
                return status;
            } catch(const std::length_error&) {return Status::LimitExceeded;}
              catch(const std::bad_alloc&) {return Status::NoMemory;}
              catch(...) {return Status::Error;}
        }
        std::shared_ptr<PayloadState> candidate;
        auto status=prepare_payload_candidate(control,budget,candidate);if(status!=Status::Ok) return status;
        status=clear_candidate(*candidate,base,mode,selector,control.limits.max_live_instances,control.account,budget);
        if(status!=Status::Ok) return status;
        control.payload.swap(candidate);++control.revision;return Status::Ok;
    }

    // 미발행 stage candidate에서만 optional compound subtree를 생성한다.
    // 오류 후 부분 후보는 poison되어 commit할 수 없다.
    static Status create_optional_child(PayloadState& payload,std::uint64_t parent,std::size_t slot,
                                       std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                       OperationBudget& budget,std::uint64_t& out,bool defer_initial=false) noexcept {
        try {
            auto* record=record_at(payload,parent);
            if(!record || record->block || record->map || slot>=record->aggregate.fields.size()) return Status::NotFound;
            if(!record_slots(payload,*record)[slot].optional || record->aggregate.fields[slot].value)
                return Status::Precondition;
            const auto node=record->aggregate.fields[slot].resolved_node;
            const auto kind=payload.layout.state_->nodes[node].kind;
            if(kind!=Kind::Structure && kind!=Kind::Array && kind!=Kind::Sequence && kind!=Kind::Map && kind!=Kind::Union && kind!=Kind::Bitset) return Status::Unsupported;
            const auto depth=record->depth;
            if(depth==(std::numeric_limits<std::size_t>::max)()) return Status::BudgetExceeded;
            std::uint64_t first=0;
            auto status=append_record(payload,node,depth+1,limit,account,budget,first,parent);
            if(status!=Status::Ok) return status;
            // append 이후 부모의 참조를 다시 구한다.
            for(auto id=first;id-1<=payload.children.size();++id) {
                status=build_record(payload,id,limit,account,budget,defer_initial);
                if(status!=Status::Ok) return status;
            }
            if(!defer_initial) {
                for(auto id=first;id-1<=payload.children.size();++id) {
                    status=initialize_record_defaults(payload,*record_at(payload,id),budget);
                    if(status!=Status::Ok) return status;
                }
            }
            record_at(payload,parent)->aggregate.fields[slot].value.emplace(
                std::in_place_type<ChildInstance>,ChildInstance{first});
            out=first;
            return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::invalid_argument&) {return Status::InvalidArgument;}
          catch(...) {return Status::Error;}
    }

    // 동일 Arena의 별도 layout은 node 번호가 다를 수 있다. 원본 NodeId로 재해소.
    static Status remap_layout_node(const PayloadState& target,const PayloadState* source,
                                    std::uint32_t input,std::uint32_t& out,OperationBudget& budget) noexcept {
        if(!source || source->layout.state_==target.layout.state_) {out=input;return Status::Ok;}
        const auto& old=*source->layout.state_;const auto& next=*target.layout.state_;
        if(input>=old.model_nodes.size() || old.model.arena()!=next.model.arena() ||
           old.model.metadata()!=next.model.metadata()) return Status::InvalidArgument;
        return target.layout.find_model_node(old.model_nodes[input],out,budget);
    }
    // 기존 clone helper를 독립 subtree copy도 재사용한다. child ID는 후속 BFS에서 재매핑.
    static Status clone_record(PayloadState& payload,InstanceRecord& record,
                               const InstanceRecord& source,OperationBudget& budget,
                               const PayloadState* origin=nullptr) {
        record.map=source.map;record.choice=source.choice;
        if(record.map) {
            auto status=remap_layout_node(payload,origin,source.map->key,record.map->key,budget);
            if(status!=Status::Ok) return status;
            status=remap_layout_node(payload,origin,source.map->value,record.map->value,budget);
            if(status!=Status::Ok) return status;
        }
        if(record.choice) {
            auto status=remap_layout_node(payload,origin,source.choice->declared,record.choice->declared,budget);
            if(status!=Status::Ok) return status;
            status=remap_layout_node(payload,origin,source.choice->resolved,record.choice->resolved,budget);
            if(status!=Status::Ok) return status;
        }
        if(source.map_index) {
            const auto size=source.map_index->size();
            if(size>(std::numeric_limits<std::size_t>::max)()/sizeof(std::size_t)) return Status::LimitExceeded;
            const auto debit=budget.charge(size,size,size*sizeof(std::size_t));if(debit!=Status::Ok) return debit;
            record.map_index.emplace(SampleStorageAllocator<std::size_t>(record.aggregate.fields.get_allocator()));
            record.map_index->assign(source.map_index->begin(),source.map_index->end());
        }
        if(source.bits) {
            const auto count=source.bits->size();
            const auto debit=budget.charge(count,count,count);
            if(debit!=Status::Ok) return debit;
            record.bits.emplace(SampleStorageAllocator<std::uint8_t>(record.aggregate.fields.get_allocator()));
            record.bits->assign(source.bits->begin(),source.bits->end());
            return Status::Ok;
        }
        if(source.block) {
            const SampleStorageAllocator<std::byte> account(record.aggregate.fields.get_allocator());
            return init_child_block(payload,record,&*source.block,account,budget);
        }
        if(source.text) {
            const auto& old=*source.text;
            std::uint32_t declared=0,resolved=0;
            auto status=remap_layout_node(payload,origin,old.declared,declared,budget);
            if(status!=Status::Ok) return status;
            status=remap_layout_node(payload,origin,old.resolved,resolved,budget);
            if(status!=Status::Ok) return status;
            record.text.emplace(declared,resolved,payload.layout.state_->nodes[resolved].kind,
                SampleStorageAllocator<std::byte>(record.aggregate.fields.get_allocator()));
            return rebuild_text(payload,record,old.size(),[&](std::size_t i,auto& view)->Status {
                using Char=typename std::decay_t<decltype(view)>::value_type;
                const auto& v=std::get<TextValues<Char>>(old.values);
                view={v[i].data(),v[i].size()};return Status::Ok;
            },budget,!origin || origin->layout.identity()==payload.layout.identity());
        }
        if(source.elements) {
            const auto count=source.elements->size();
            if(count>(std::numeric_limits<std::size_t>::max)()/sizeof(std::uint64_t)) return Status::LimitExceeded;
            const auto debit=budget.charge(count,count,count*sizeof(std::uint64_t));
            if(debit!=Status::Ok) return debit;
            record.elements.emplace(SampleStorageAllocator<std::uint64_t>(record.aggregate.fields.get_allocator()));
            record.elements->assign(source.elements->begin(),source.elements->end());
            return Status::Ok;
        }
        auto& fields=record.aggregate.fields;
        const auto count=source.aggregate.fields.size();
        using Field=AggregateValueSlots::Field;
        if(count>(std::numeric_limits<std::size_t>::max)()/sizeof(Field)) return Status::LimitExceeded;
        const auto debit=budget.charge(count,count,count*sizeof(Field));
        if(debit!=Status::Ok) return debit;
        fields.reserve(count);
        for(const auto& item:source.aggregate.fields) {
            std::uint32_t resolved=0;
            const auto mapped=remap_layout_node(payload,origin,item.resolved_node,resolved,budget);
            if(mapped!=Status::Ok) return mapped;
            fields.push_back({resolved,std::nullopt});
            auto& field=fields.back();
            if(!item.value) continue;
            const auto& spec=field_spec(payload,field);
            Status status=Status::Ok;
            if(const auto* narrow=std::get_if<Text8>(&*item.value))
                status=write_field_text<char>(field,{narrow->data(),narrow->size()},
                    std::get<StringSpec>(spec),fields.get_allocator(),budget,
                    !origin || origin->layout.identity()==payload.layout.identity());
            else if(const auto* wide=std::get_if<Text16>(&*item.value))
                status=write_field_text<char16_t>(field,{wide->data(),wide->size()},
                    std::get<StringSpec>(spec),fields.get_allocator(),budget,
                    !origin || origin->layout.identity()==payload.layout.identity());
            else if(const auto* child=std::get_if<ChildInstance>(&*item.value))
                field.value.emplace(std::in_place_type<ChildInstance>,*child);
            else field.value.emplace(std::in_place_type<FixedScalarValue>,std::get<FixedScalarValue>(*item.value));
            if(status!=Status::Ok) return status;
        }
        return Status::Ok;
    }

    // 대상 record 자체 ID는 유지하고 기존 후손만 tombstone으로 회수한다.
    // 호출자는 미발행 candidate를 소유한다.
    static Status reset_copy_target(PayloadState& target,std::uint64_t id,OperationBudget& budget) noexcept {
        auto* record=record_at(target,id);
        if(!record) return Status::NotFound;
        const auto debit=reserve_reclaim_work(target,0,budget);if(debit!=Status::Ok) return debit;
        for(auto& item:target.children)
            if(item.alive && item.parent_id==id) retire_record(target,item);
        reclaim_descendants(target);
        record=record_at(target,id);
        clear_record_storage(*record);return Status::Ok;
    }
    // 실제 source/target record ID pair를 순회하며 모든 child link를 재발급한다.
    static Status copy_record_tree(PayloadState& target,std::uint64_t target_id,
                                   const PayloadState& source,std::uint64_t source_id,
                                   std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                   OperationBudget& budget) {
        using Pair=std::pair<std::uint64_t,std::uint64_t>;
        std::vector<Pair,SampleStorageAllocator<Pair>> work{SampleStorageAllocator<Pair>(account)};
        const auto enqueue=[&](Pair item)->Status {
            const auto debit=budget.charge(1,1,sizeof(Pair));if(debit!=Status::Ok) return debit;
            if(work.size()==work.capacity()) {
                const auto old=work.capacity(),max=work.max_size();
                if(old==max) return Status::LimitExceeded;
                const auto next=old?(old>max-old?max:old*2):std::size_t{1};
                if(next>(std::numeric_limits<std::size_t>::max)()/sizeof(Pair)) return Status::LimitExceeded;
                const auto charged=budget.charge(work.size(),0,next*sizeof(Pair));if(charged!=Status::Ok) return charged;
                work.reserve(next);
            }
            work.push_back(item);return Status::Ok;
        };
        auto status=enqueue({source_id,target_id});if(status!=Status::Ok) return status;
        for(std::size_t cursor=0;cursor<work.size();++cursor) {
            const auto [old_id,new_id]=work[cursor];
            auto* record=record_at(target,new_id);
            if(!record) return Status::Error;
            if(record->depth>budget.remaining().depth) return Status::BudgetExceeded;
            if(const auto* block=block_at(source,old_id)) {
                status=init_child_block(target,*record,block,account,budget);
                if(status!=Status::Ok) return status;
                continue;
            }
            const auto* old=record_at(source,old_id);
            if(!old) return Status::Error;
            std::uint32_t mapped=0;
            status=remap_layout_node(target,&source,old->node,mapped,budget);
            if(status!=Status::Ok || mapped!=record->node) return status==Status::Ok?Status::InvalidArgument:status;
            status=clone_record(target,*record,*old,budget,&source);
            if(status!=Status::Ok) return status;
            const auto depth=record->depth;
            const auto add_child=[&](std::uint64_t child,std::uint64_t& out)->Status {
                const auto* original=record_at(source,child);
                if(!original || original->parent_id!=old_id || child<=old_id) return Status::Error;
                if(depth==(std::numeric_limits<std::size_t>::max)()) return Status::BudgetExceeded;
                std::uint32_t node=0;
                auto s=remap_layout_node(target,&source,original->node,node,budget);if(s!=Status::Ok) return s;
                s=append_record(target,node,depth+1,limit,account,budget,out,new_id);if(s!=Status::Ok) return s;
                return enqueue({child,out});
            };
            if(old->elements) {
                for(std::size_t i=0;i<old->elements->size();++i) {
                    std::uint64_t id=0;status=add_child((*old->elements)[i],id);if(status!=Status::Ok) return status;
                    (*record_at(target,new_id)->elements)[i]=id;
                }
            } else {
                for(std::size_t i=0;i<old->aggregate.fields.size();++i) {
                    const auto& field=old->aggregate.fields[i];
                    if(!field.value) continue;
                    if(const auto* child=std::get_if<ChildInstance>(&*field.value)) {
                        std::uint64_t id=0;status=add_child(child->id,id);if(status!=Status::Ok) return status;
                        std::get<ChildInstance>(*record_at(target,new_id)->aggregate.fields[i].value).id=id;
                    }
                }
            }
        }
        return Status::Ok;
    }
    // 새 독립 root 생성: default를 거치지 않고 실제 복제된 값으로만 발행한다.
    static Status copy_new_root(const PayloadState& source,std::uint64_t source_id,const TypeRef& declared,
                                DataAccessLimits limits,OperationBudget& budget,NativeData& out) noexcept {
        if(live(out.state_) && !available(out.state_)) return Status::Precondition;
        if(!limits.max_live_instances) return Status::LimitExceeded;
        try {
            ValueLayout layout;
            auto status=ValueLayout::compile(declared,budget,layout);if(status!=Status::Ok) return status;
            const auto node=layout.state_->resolved_root;
            auto resolved=declared.related(layout.state_->model_nodes[node]);
            const auto kind=binding_kind(resolved.spec());
            const auto debit=budget.charge(2,0,sizeof(PayloadState)+sizeof(StorageState));if(debit!=Status::Ok) return debit;
            const SampleStorageAllocator<std::byte> account(limits.max_storage_bytes);
            auto payload=std::allocate_shared<PayloadState>(SampleStorageAllocator<PayloadState>(account),layout,resolved,kind,account);
            if(const auto* block=block_at(source,source_id)) {
                status=init_block_value(*payload,node,block,account,budget,
                    [&](const TypeRef& element,const TypeRef& resolved_element,bool fixed,std::uint64_t bound,
                        const SampleStorageAllocator<std::byte>& owner)->TypedBlock& {
                        return payload->value.emplace<TypedBlock>(element,resolved_element,fixed,bound,owner);
                    });
            } else {
                if(!record_at(source,source_id)) return Status::Unsupported;
                payload->value.emplace<InstanceRecord>(account,node,1);
                status=copy_record_tree(*payload,1,source,source_id,limits.max_live_instances,account,budget);
            }
            if(status!=Status::Ok) return status;
            auto control=std::allocate_shared<StorageState>(SampleStorageAllocator<StorageState>(account),limits,account,std::move(payload));
            const auto id=next_storage_id();if(!id) return Status::LimitExceeded;
            control->storage_id=*id;NativeData next;next.state_=std::move(control);out=std::move(next);return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::invalid_argument&) {return Status::InvalidArgument;}
          catch(...) {return Status::Error;}
    }
    // root/loan 상대 경로의 실제 compound를 독립 표본으로 읽는다.
    static Status read_complex(const StorageState& control,std::uint64_t base,const TypeRef& base_type,
                               const ValueSelector& selector,OperationBudget& budget,NativeData& out) noexcept {
        try {
            std::uint64_t id=base;std::uint32_t node=0;TypeRef type=base_type;
            if(!selector.path.empty()) {
                const auto status=locate_compound(*control.payload,base,selector,id,node,budget);
                if(status!=Status::Ok) return status;
                type=declared_type(*control.payload,node);
            }
            if(!record_at(*control.payload,id) && !block_at(*control.payload,id)) return Status::Unsupported;
            return copy_new_root(*control.payload,id,type,control.limits,budget,out);
        } catch(...) {return Status::Error;}
    }
    // 전체 root 복합 교체는 이전 동적 값을 복제하지 않는다.
    // 기존 ID의 재사용 금지를 위해 old registry 위치는 모두 tombstone으로 남기며,
    // 새 root/후손은 기존 copy_record_tree로 동일 owner의 미발행 후보에 구축한다.
    static Status replace_root_record(StorageState& control,const PayloadState& source,
                                      OperationBudget& budget) {
        const auto& old=*control.payload;
        const auto* root=record_at(old,1);
        if(!root || !record_at(source,1)) return Status::InvalidArgument;
        if(!budget.remaining().depth) return Status::BudgetExceeded;
        const auto limit=control.limits.max_live_instances;
        if(!limit || source.live_children>=limit) return Status::LimitExceeded;
        // 기존 공개 payload 소멸 작업을 사전 차감한다. 동적 값 복사는 하지 않는다.
        const auto max=(std::numeric_limits<std::size_t>::max)();
        std::size_t direct=root->aggregate.fields.size();
        const auto add=[&](std::size_t count) noexcept {
            if(count>max-direct) return false;
            direct+=count;return true;
        };
        if((root->elements && !add(root->elements->size())) ||
           (root->text && !add(root->text->size())) ||
           (root->bits && !add(root->bits->size())) ||
           (root->map_index && !add(root->map_index->size()))) return Status::BudgetExceeded;
        auto status=reserve_reclaim_work(old,direct,budget);
        if(status!=Status::Ok) return status;
        status=budget.charge(1,0,sizeof(PayloadState));
        if(status!=Status::Ok) return status;
        const auto& account=control.account;
        auto next=std::allocate_shared<PayloadState>(SampleStorageAllocator<PayloadState>(account),
            old.layout,old.resolved_type,old.kind,account);
        next->value.emplace<InstanceRecord>(account,root->node,1);
        // old ID 공간 + 실제 살아 있는 source 후손의 최종 registry 크기를 한 번 확보.
        if(source.live_children>max-old.children.size()) return Status::LimitExceeded;
        const auto count=old.children.size()+source.live_children;
        if(count>next->children.max_size() || count>max/sizeof(InstanceRecord))
            return Status::LimitExceeded;
        status=budget.charge(0,0,count*sizeof(InstanceRecord));
        if(status!=Status::Ok) return status;
        if(count) next->children.reserve(count);
        for(const auto& record:old.children) {
            std::uint64_t dead=0;
            status=append_record(*next,record.node,record.depth,limit,account,budget,dead,record.parent_id,false);
            if(status!=Status::Ok) return status;
        }
        status=copy_record_tree(*next,1,source,1,limit,account,budget);
        if(status!=Status::Ok) return status;
        control.payload.swap(next);
        ++control.revision;
        return Status::Ok;
    }
    // exact snapshot 대상의 복합 copy. 부재 Optional은 기본값 없이 새 record만 마련한다.
    static Status write_complex(StorageState& control,std::uint64_t base,const TypeRef& base_type,
                                const ValueSelector& selector,const StorageState& from,OperationBudget& budget) noexcept {
        try {
            if(control.revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
            const auto& source=*from.payload;
            if(!record_at(source,1) && !block_at(source,1)) return Status::Unsupported;
            std::uint64_t id=base,parent=0;std::uint32_t node=0;
            std::size_t slot=0;bool absent=false;
            TypeRef target_type=base_type;
            if(!selector.path.empty()) {
                auto status=locate_compound(*control.payload,base,selector,id,node,budget);
                if(status==Status::NotFound && std::holds_alternative<MemberSelector>(selector.path.back())) {
                    bool present=false;
                    status=optional_slot(*control.payload,base,selector,parent,slot,present,budget);
                    if(status!=Status::Ok) return status;
                    if(present) return Status::NotFound;
                    const auto* record=record_at(*control.payload,parent);
                    node=record_slots(*control.payload,*record)[slot].child;absent=true;
                } else if(status!=Status::Ok) return status;
                target_type=declared_type(*control.payload,node);
            }
            if(!target_type.same_snapshot(source.layout.model_type())) return Status::InvalidArgument;
            // root primitive block 전체 교체는 기존 payload를 복제할 이유가 없다.
            // 동일 owner에 새 block만 완성하고 noexcept move로 한 번 발행한다.
            if(id==1) {
                auto* old=std::get_if<TypedBlock>(&control.payload->value);
                if(old) {
                    const auto* input=std::get_if<TypedBlock>(&source.value);
                    if(!input) return Status::InvalidArgument;
                    TypedBlock replacement(old->declared_,old->resolved_,old->fixed_,old->limit_,control.account);
                    const auto copied=replacement.clone_from(*input,budget);
                    if(copied!=Status::Ok) return copied;
                    static_assert(std::is_nothrow_move_constructible_v<TypedBlock>);
                    control.payload->value.emplace<TypedBlock>(std::move(replacement));
                    ++control.revision;return Status::Ok;
                }
            }
            // 부재 optional 해소는 id가 아직 root일 수 있으므로 반드시 빈 root selector로 제한.
            // loan/subtree 교체는 기존 후보에서 다른 형제와 ID를 유지해야 한다.
            if(base==1 && selector.path.empty() && !absent && record_at(*control.payload,1))
                return replace_root_record(control,source,budget);
            std::shared_ptr<PayloadState> candidate;
            auto status=prepare_payload_candidate(control,budget,candidate);if(status!=Status::Ok) return status;
            if(absent) {
                auto* record=record_at(*candidate,parent);
                const auto resolved=record->aggregate.fields[slot].resolved_node;
                const auto depth=record->depth;
                if(depth==(std::numeric_limits<std::size_t>::max)()) return Status::BudgetExceeded;
                status=append_record(*candidate,resolved,depth+1,control.limits.max_live_instances,control.account,budget,id,parent);
                if(status!=Status::Ok) return status;
                record_at(*candidate,parent)->aggregate.fields[slot].value.emplace(std::in_place_type<ChildInstance>,ChildInstance{id});
            }
            if(!absent) {status=reset_copy_target(*candidate,id,budget);if(status!=Status::Ok) return status;}
            status=copy_record_tree(*candidate,id,source,1,control.limits.max_live_instances,control.account,budget);
            if(status!=Status::Ok) return status;
            control.payload.swap(candidate);++control.revision;return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::invalid_argument&) {return Status::InvalidArgument;}
          catch(...) {return Status::Error;}
    }

    // Binary128의 numeric equality: NaN은 unequal, signed zero는 equal.
    // 일반 유한값 및 infinity는 canonical MSB-first 표현을 비교한다.
    template<class T> static bool equal_atom(const T& a,const T& b) noexcept {
        if constexpr(std::is_same_v<T,Binary128>) {
            const auto classify=[](const Binary128& value) {
                const auto& bits=value.bits;
                bool fraction=false;
                for(std::size_t i=2;i<bits.size();++i) fraction|=bits[i]!=0;
                const auto exponent=((static_cast<unsigned>(bits[0])&0x7fu)<<8)|bits[1];
                return std::pair<bool,bool>{exponent==0x7fffu && fraction,exponent==0 && !fraction};
            };
            const auto x=classify(a),y=classify(b);
            return !x.first && !y.first && ((x.second && y.second) || a.bits==b.bits);
        } else return a==b;
    }
    template<class V> static bool equal_scalar_variant(const V& a,const V& b) noexcept {
        return std::visit([&](const auto& value) {
            using T=std::decay_t<decltype(value)>;
            const auto* other=std::get_if<T>(&b);
            return other && equal_atom(value,*other);
        },a);
    }
    // 문자열은 복제하지 않고 논리 길이/내용만 비교한다.
    template<class S>
    static Status equal_text(const S& a,const S& b,bool& equal,OperationBudget& budget) noexcept {
        if(a.size()!=b.size()) {equal=false;return budget.charge(1,0,0);}
        if(a.size()>(std::numeric_limits<std::size_t>::max)()/sizeof(typename S::value_type))
            return Status::BudgetExceeded;
        const auto debit=budget.charge(a.size(),0,a.size()*sizeof(typename S::value_type));
        if(debit!=Status::Ok) return debit;
        equal=a==b;return Status::Ok;
    }
    // TypedBlock 비교는 holder vector에서 직접 수행하며 임시 scalar vector가 없다.
    static Status equal_block(const TypedBlock& a,const TypedBlock& b,bool& equal,
                              OperationBudget& budget) noexcept {
        if(a.kind_!=b.kind_ || a.size()!=b.size()) {equal=false;return budget.charge(1,0,0);}
        const auto debit=a.charge_elements(a.size(),0,budget);if(debit!=Status::Ok) return debit;
        return a.visit_values<Status>([&](const auto& values) {
            using V=std::decay_t<decltype(values)>;
            const auto* other=std::get_if<V>(&b.values_);
            if(!other) return Status::Error;
            equal=std::equal(values.begin(),values.end(),other->begin(),
                [](const auto& x,const auto& y){return equal_atom(x,y);});
            return Status::Ok;
        });
    }
    // 두 registry의 독립 ID를 pair로 순회한다. map은 sorted ordinal을 사용하여
    // 삽입 순서와 무관하게 동일 key/value를 비교한다.
    static Status equal_payload(const StorageState& left,const StorageState& right,bool& out,
                                OperationBudget& budget) noexcept {
        try {
            const auto& a=*left.payload;const auto& b=*right.payload;
            const auto initial=budget.charge(1,1,0);if(initial!=Status::Ok) return initial;
            if(!a.layout.model_type().same_snapshot(b.layout.model_type())) {out=false;return Status::Ok;}
            bool equal=true;
            if(const auto* value=std::get_if<FixedScalarValue>(&a.value)) {
                const auto* other=std::get_if<FixedScalarValue>(&b.value);
                const auto debit=budget.charge(1,1,FixedScalarStorage::width(a.resolved_type.spec()));
                if(debit!=Status::Ok) return debit;
                out=other && equal_scalar_variant(*value,*other);return Status::Ok;
            }
            if(const auto* value=std::get_if<Text8>(&a.value)) {
                const auto* other=std::get_if<Text8>(&b.value);if(!other) return Status::Error;
                const auto status=equal_text(*value,*other,equal,budget);
                if(status==Status::Ok) out=equal;return status;
            }
            if(const auto* value=std::get_if<Text16>(&a.value)) {
                const auto* other=std::get_if<Text16>(&b.value);if(!other) return Status::Error;
                const auto status=equal_text(*value,*other,equal,budget);
                if(status==Status::Ok) out=equal;return status;
            }
            using Pair=std::pair<std::uint64_t,std::uint64_t>;
            std::vector<Pair,SampleStorageAllocator<Pair>> work{SampleStorageAllocator<Pair>(left.account)};
            const auto enqueue=[&](Pair item)->Status {
                const auto debit=budget.charge(1,1,sizeof(Pair));if(debit!=Status::Ok) return debit;
                if(work.size()==work.capacity()) {
                    const auto old=work.capacity(),max=work.max_size();if(old==max) return Status::LimitExceeded;
                    const auto next=old?(old>max-old?max:old*2):std::size_t{1};
                    if(next>(std::numeric_limits<std::size_t>::max)()/sizeof(Pair)) return Status::LimitExceeded;
                    const auto charged=budget.charge(work.size(),0,next*sizeof(Pair));if(charged!=Status::Ok) return charged;
                    work.reserve(next);
                }
                work.push_back(item);return Status::Ok;
            };
            auto status=enqueue({1,1});if(status!=Status::Ok) return status;
            for(std::size_t cursor=0;equal && cursor<work.size();++cursor) {
                const auto [id,other_id]=work[cursor];
                if(const auto* block=block_at(a,id)) {
                    const auto* other=block_at(b,other_id);if(!other) return Status::Error;
                    status=equal_block(*block,*other,equal,budget);if(status!=Status::Ok) return status;
                    continue;
                }
                const auto* x=record_at(a,id);const auto* y=record_at(b,other_id);
                if(!x || !y || x->depth>budget.remaining().depth || y->depth>budget.remaining().depth)
                    return !x || !y?Status::Error:Status::BudgetExceeded;
                if(a.layout.state_->model_nodes[x->node]!=b.layout.state_->model_nodes[y->node])
                    return Status::Error;
                if(bool(x->choice)!=bool(y->choice) || bool(x->bits)!=bool(y->bits) ||
                   bool(x->elements)!=bool(y->elements) || bool(x->text)!=bool(y->text) ||
                   bool(x->map)!=bool(y->map)) return Status::Error;
                if(x->choice) {
                    if(!x->choice->selected || !y->choice->selected) return Status::Error;
                    status=budget.charge(1,1,FixedScalarStorage::width(node_spec(a,x->choice->resolved)));
                    if(status!=Status::Ok) return status;
                    equal=x->choice->active==y->choice->active &&
                        equal_scalar_variant(x->choice->discriminator,y->choice->discriminator);
                    if(!equal) break;
                }
                if(x->bits) {
                    status=equal_text(*x->bits,*y->bits,equal,budget);
                    if(status!=Status::Ok) return status;
                    continue;
                }
                if(x->elements) {
                    if(x->elements->size()!=y->elements->size()) {equal=false;break;}
                    for(std::size_t i=0;i<x->elements->size();++i) {
                        status=enqueue({(*x->elements)[i],(*y->elements)[i]});if(status!=Status::Ok) return status;
                    }
                    continue;
                }
                if(x->text) {
                    status=std::visit([&](const auto& values)->Status {
                        using V=std::decay_t<decltype(values)>;
                        const auto* other=std::get_if<V>(&y->text->values);if(!other) return Status::Error;
                        if(values.size()!=other->size()) {equal=false;return Status::Ok;}
                        for(std::size_t i=0;equal && i<values.size();++i) {
                            const auto debit=budget.charge(1,1,0);if(debit!=Status::Ok) return debit;
                            const auto result=equal_text(values[i],(*other)[i],equal,budget);
                            if(result!=Status::Ok) return result;
                        }
                        return Status::Ok;
                    },x->text->values);
                    if(status!=Status::Ok) return status;
                    continue;
                }
                const auto& xf=x->aggregate.fields;const auto& yf=y->aggregate.fields;
                if(xf.size()!=yf.size()) {equal=false;break;}
                if(x->map && (!x->map_index || !y->map_index ||
                   x->map_index->size()!=xf.size()/2 || y->map_index->size()!=yf.size()/2)) return Status::Error;
                for(std::size_t i=0;equal && i<xf.size();++i) {
                    const auto debit=budget.charge(1,1,0);if(debit!=Status::Ok) return debit;
                    const auto xi=x->map?2*(*x->map_index)[i/2]+i%2:i;
                    const auto yi=y->map?2*(*y->map_index)[i/2]+i%2:i;
                    if(xi>=xf.size() || yi>=yf.size()) return Status::Error;
                    const auto& u=xf[xi].value;const auto& v=yf[yi].value;
                    if(bool(u)!=bool(v)) {equal=false;break;}
                    if(!u) continue; // 정상 발행 표본에서는 required 활성 값이 항상 존재.
                    status=std::visit([&](const auto& value)->Status {
                        using T=std::decay_t<decltype(value)>;
                        const auto* other=std::get_if<T>(&*v);if(!other) return Status::Error;
                        if constexpr(std::is_same_v<T,ChildInstance>) return enqueue({value.id,other->id});
                        else if constexpr(std::is_same_v<T,FixedScalarValue>) {
                            const auto charge=budget.charge(1,1,FixedScalarStorage::width(field_spec(a,xf[xi])));
                            if(charge!=Status::Ok) return charge;
                            equal=equal_scalar_variant(value,*other);return Status::Ok;
                        } else return equal_text(value,*other,equal,budget);
                    },*u);
                    if(status!=Status::Ok) return status;
                }
            }
            out=equal;return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

    // 초기값의 정렬용 entry는 원본 입력을 빌린다. 별도 ScalarValue/문자열 복제 없이
    // 실제 instance ID와 flat index만 기록하고, scratch도 후보 owner 장부에 청구한다.
    struct IndexedInitial {
        std::uint64_t instance,index;
        const ValueInput* value;
    };
    struct InitialSortBudgetExceeded {};

    /**
     * @brief 복합 원소 경로의 초기 extent를 leaf 기본값보다 먼저 확정한다.
     * @note 같은 prefix에서 큰 인덱스가 먼저 오도록 경로를 정렬한다. 각 sequence는
     *       필요한 최대 extent로 한 번만 성장한다. 정렬은 원본 포인터만 이동.
     *       마지막 scalar IndexSelector는 기존 typed 초기화가 처리한다.
     */
    static Status expand_initial_prefixes(PayloadState& payload,const InitialValues& initial,
                                          std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                          OperationBudget& budget) {
        using Entry=const InitialValue*;
        std::size_t count=0;
        for(const auto& item:initial) {
            const auto& path=item.selector.path;
            if(path.empty()) return Status::Unsupported;
            if(path.size()>budget.remaining().depth) return Status::BudgetExceeded;
            const auto debit=budget.charge(path.size(),path.size(),0);
            if(debit!=Status::Ok) return debit;
            for(std::size_t i=0;i<path.size();++i) {
                const auto& step=path[i];
                if(!std::holds_alternative<IndexSelector>(step) && !std::holds_alternative<MemberSelector>(step) &&
                   !std::holds_alternative<MapKey>(step) &&
                   !(i+1==path.size() && std::holds_alternative<DiscriminatorSelector>(step))) return Status::Unsupported;
            }
            ++count;
        }
        if(!count) return Status::Ok;
        const auto max=(std::numeric_limits<std::size_t>::max)();
        if(count>max/sizeof(Entry)) return Status::BudgetExceeded;
        const auto debit=budget.charge(initial.size(),count,count*sizeof(Entry));
        if(debit!=Status::Ok) return debit;
        std::vector<Entry,SampleStorageAllocator<Entry>> paths{SampleStorageAllocator<Entry>(account)};
        paths.reserve(count);
        for(const auto& item:initial) {
            const auto& path=item.selector.path;
            const auto scan=budget.charge(path.size(),0,0);
            if(scan!=Status::Ok) return scan;
            paths.push_back(&item);
        }
        // 엄격 약순서: selector 종류, MemberId 오름차순, Index 내림차순, 짧은 prefix 먼저.
        try {
            std::sort(paths.begin(),paths.end(),[&](Entry a,Entry b) {
                if(budget.charge(1,0,2*sizeof(Entry))!=Status::Ok) throw InitialSortBudgetExceeded{};
                const auto& x=a->selector.path;const auto& y=b->selector.path;
                const auto size=(std::min)(x.size(),y.size());
                for(std::size_t i=0;i<size;++i) {
                    if(budget.charge(1,0,0)!=Status::Ok) throw InitialSortBudgetExceeded{};
                    const bool xd=std::holds_alternative<DiscriminatorSelector>(x[i]);
                    const bool yd=std::holds_alternative<DiscriminatorSelector>(y[i]);
                    if(xd!=yd) return xd;
                    if(x[i].index()!=y[i].index()) return x[i].index()<y[i].index();
                    if(const auto* member=std::get_if<MemberSelector>(&x[i])) {
                        const auto other=std::get<MemberSelector>(y[i]).id;
                        if(member->id!=other) return member->id<other;
                    } else if(std::holds_alternative<IndexSelector>(x[i])) {
                        const auto index=std::get<IndexSelector>(x[i]).index;
                        const auto other=std::get<IndexSelector>(y[i]).index;
                        if(index!=other) return index>other;
                    }
                }
                return x.size()<y.size();
            });
        } catch(const InitialSortBudgetExceeded&) {return Status::BudgetExceeded;}
        for(const auto* item:paths) {
            const auto& path=item->selector.path;
            std::uint64_t current=1;
            for(std::size_t i=0;i+1<path.size();++i) {
                if(const auto* index=std::get_if<IndexSelector>(&path[i])) {
                    const auto* record=record_at(payload,current);
                    if(!record || !record->elements) return Status::Unsupported;
                    if(index->index>=record->elements->size()) {
                        const auto& node=payload.layout.state_->nodes[record->node];
                        if(node.kind!=Kind::Sequence) return Status::LimitExceeded;
                        const auto cap=node.bound?node.bound:(std::numeric_limits<std::uint32_t>::max)();
                        if(index->index>=cap) return Status::LimitExceeded;
                        const auto grown=grow_compound(payload,current,index->index+1,limit,account,budget,true);
                        if(grown!=Status::Ok) return grown;
                    }
                }
                // 명시 하위 경로의 optional compound와 map value만 생성한다.
                // leaf default는 모든 초기값의 적용 이후에 처리한다.
                if(const auto* member=std::get_if<MemberSelector>(&path[i])) {
                    auto* record=record_at(payload,current);
                    if(!record || record->block || record->elements || record->text || record->map)
                        return Status::Unsupported;
                    if(record->choice && !record->choice->selected) {
                        const auto status=select_union_candidate(payload,current,nullptr,limit,account,budget,true,true);
                        if(status!=Status::Ok) return status;
                        record=record_at(payload,current);
                    }
                    std::size_t slot=0;
                    const auto found=find_slot(payload,*record,member->id,slot,budget);
                    if(found!=Status::Ok) return found;
                    if(record->choice && record->choice->active!=slot) return Status::NotFound;
                    std::uint64_t child=0;
                    if(!record->aggregate.fields[slot].value) {
                        const auto status=create_optional_child(payload,current,slot,limit,account,budget,child,true);
                        if(status!=Status::Ok) return status;
                        // append로 record pointer가 무효화될 수 있어 생성된 ID만 사용한다.
                        if(!record_at(payload,child)) return Status::Error;
                    } else {
                        const auto status=member_child(payload,*record,slot,child);
                        if(status!=Status::Ok) return status;
                    }
                    current=child;continue;
                } else if(const auto* key=std::get_if<MapKey>(&path[i])) {
                    std::uint64_t child=0;
                    const auto status=prepare_map_child(payload,current,*key,limit,account,budget,child,true);
                    if(status!=Status::Ok) return status;
                    // existing/new key는 prepare_map_child가 검증하고 child ID를 반환한다.
                    current=child;continue;
                }
                std::uint64_t child=0;std::uint32_t declared=0;
                const auto found=follow_child(payload,current,path[i],child,declared,budget);
                if(found!=Status::Ok) return found;
                current=child;
            }
            auto* target=record_at(payload,current);
            if(std::holds_alternative<DiscriminatorSelector>(path.back())) {
                if(!target || !target->choice) return Status::Unsupported;
                if(target->choice->explicit_initial) return Status::InvalidArgument;
                const auto status=select_union_candidate(payload,current,&item->value,limit,account,budget,true,true);
                if(status!=Status::Ok) return status;
                record_at(payload,current)->choice->explicit_initial=true;
            } else if(target && target->choice && !target->choice->selected) {
                const auto status=select_union_candidate(payload,current,nullptr,limit,account,budget,true,true);
                if(status!=Status::Ok) return status;
            }
        }
        // 명시 초기값과 무관한 union도 자신의 discriminator 기본값으로 선택한다.
        // 새로 추가된 기본 branch의 후손도 append-only 순회에 포함한다.
        for(std::uint64_t id=1;id-1<=payload.children.size();++id) {
            const auto debit=budget.charge(1,0,0);
            if(debit!=Status::Ok) return debit;
            const auto* record=record_at(payload,id);
            if(record && record->choice && !record->choice->selected) {
                const auto status=select_union_candidate(payload,id,nullptr,limit,account,budget,true,true);
                if(status!=Status::Ok) return status;
            }
        }
        return Status::Ok;
    }

    /**
     * @brief 미발행 root/Structure의 초기값을 실제 typed block과 scalar slot에 적용.
     * @note 각 컬렉션은 최대 한 번 초기화한다. 입력 순서와 무관하게 중복 인덱스
     *       거부, 누락 default, 동일 owner quota 적용. 실패한 전체 후보는 폐기된다.
     *       명시 경로의 compound prefix는 expand_initial_prefixes에서 먼저 준비한다.
     */
    static Status apply_initial_values(PayloadState& payload,const InitialValues& initial,
                                       const SampleStorageAllocator<std::byte>& account,
                                       OperationBudget& budget) {
        const auto scan=budget.charge(initial.size(),initial.size(),0);
        if(scan!=Status::Ok) return scan;
        std::size_t indexed_count=0;
        for(const auto& item:initial)
            if(!item.selector.path.empty() && std::holds_alternative<IndexSelector>(item.selector.path.back()))
                ++indexed_count;
        const auto max=(std::numeric_limits<std::size_t>::max)();
        if(indexed_count>max/sizeof(IndexedInitial)) return Status::BudgetExceeded;
        const auto scratch=budget.charge(indexed_count,indexed_count,indexed_count*sizeof(IndexedInitial));
        if(scratch!=Status::Ok) return scratch;
        std::vector<IndexedInitial,SampleStorageAllocator<IndexedInitial>> indexed{
            SampleStorageAllocator<IndexedInitial>(account)};
        indexed.reserve(indexed_count);
        for(const auto& item:initial) {
            const auto& path=item.selector.path;
            if(path.empty()) return Status::Unsupported;
            if(path.size()>budget.remaining().depth) return Status::BudgetExceeded;
            if(std::holds_alternative<DiscriminatorSelector>(path.back())) continue; // prefix 단계에서 적용 완료
            if(const auto* key=std::get_if<MapKey>(&path.back())) {
                std::uint64_t id=0;std::uint32_t declared=0;
                const auto found=locate_instance(payload,item.selector,id,declared,budget,path.size()-1);
                if(found!=Status::Ok) return found;
                const auto status=write_map_value(payload,id,*key,item.value,budget,true,true);
                if(status!=Status::Ok) return status;
            } else if(const auto* element=std::get_if<IndexSelector>(&path.back())) {
                std::uint64_t instance=0;
                std::uint32_t declared=0;
                const auto found=locate_instance(payload,item.selector,instance,declared,budget,path.size()-1);
                if(found!=Status::Ok) return found;
                const auto* record=record_at(payload,instance);
                if(!block_at(payload,instance) && !(record && record->text)) return Status::Unsupported;
                const auto debit=budget.charge(1,1,0);
                if(debit!=Status::Ok) return debit;
                indexed.push_back({instance,element->index,&item.value});
            } else {
                if(!record_at(payload,1)) return Status::Unsupported;
                std::uint64_t instance=0;std::size_t slot=0;
                const auto found=locate_member(payload,item.selector,instance,slot,budget);
                if(found!=Status::Ok) return found;
                auto* record=record_at(payload,instance);
                if(record->aggregate.fields[slot].value) return Status::InvalidArgument;
                const auto status=write_field(payload,*record,slot,item.value,budget);
                if(status!=Status::Ok) return status;
            }
        }
        // 비교마다 작업량을 차감한다. 예산 부족은 미발행 scratch에만 영향을 준다.
        // 정렬 relocation 자체는 고정 entry의 논리 비용으로 보수적으로 차감한다.
        try {
            std::sort(indexed.begin(),indexed.end(),[&](const IndexedInitial& a,const IndexedInitial& b) {
                if(budget.charge(1,0,2*sizeof(IndexedInitial))!=Status::Ok)
                    throw InitialSortBudgetExceeded{};
                return a.instance<b.instance || (a.instance==b.instance && a.index<b.index);
            });
        } catch(const InitialSortBudgetExceeded&) {return Status::BudgetExceeded;}
        const auto duplicates=budget.charge(indexed.size(),indexed.size(),0);
        if(duplicates!=Status::Ok) return duplicates;
        for(std::size_t i=1;i<indexed.size();++i)
            if(indexed[i-1].instance==indexed[i].instance && indexed[i-1].index==indexed[i].index)
                return Status::InvalidArgument;
        std::size_t pos=0;
        // root ID=1 및 append-only child ID 순으로 순회하여 초기값 그룹을 한 번만 소비.
        for(std::uint64_t id=1;id-1<=payload.children.size();++id) {
            const auto debit=budget.charge(1,0,0);
            if(debit!=Status::Ok) return debit;
            auto* block=block_at(payload,id);
            auto* record=record_at(payload,id);
            if(!block && !(record && record->text)) continue;
            const auto begin=pos;
            while(pos<indexed.size() && indexed[pos].instance==id) {
                const auto group_debit=budget.charge(1,0,0);
                if(group_debit!=Status::Ok) return group_debit;
                ++pos;
            }
            Status status;
            if(block) status=pos==begin?block->initialize(budget):
                block->initialize_indexed(pos-begin,[&](std::size_t i)->const IndexedInitial& {
                    return indexed[begin+i];
                },budget);
            else {
                const auto& node=payload.layout.state_->nodes[record->node];
                const auto cap=node.kind==Kind::Array?node.bound:
                    (node.bound?node.bound:(std::numeric_limits<std::uint32_t>::max)());
                if(pos!=begin && indexed[pos-1].index>=cap) return Status::LimitExceeded;
                const auto extent=node.kind==Kind::Array?node.bound:(pos==begin?0:indexed[pos-1].index+1);
                auto cursor=begin;
                status=rebuild_text(payload,*record,extent,[&](std::size_t i,auto& view)->Status {
                    if(cursor<pos && indexed[cursor].index==i) return input_text(*indexed[cursor++].value,view);
                    return text_default(payload,*record->text,view,budget);
                },budget);
            }
            if(status!=Status::Ok) return status;
        }
        return pos==indexed.size()?Status::Ok:Status::Error;
    }

    // BFS work list 자체가 owner registry이다. 깊이 cap을 논리 nesting에 적용한다.
    // 전체 후보에 초기값을 먼저 적용한 후 누락된 scalar 기본값을 채운다.
    static Status init_structure(PayloadState& payload,const InitialValues* initial,
                                 const PayloadState* source,const SampleStorageAllocator<std::byte>& account,
                                 std::size_t limit,OperationBudget& budget,
                                 bool decode_shape_only=false) {
        if(!limit) return Status::LimitExceeded;
        if(!budget.remaining().depth) return Status::BudgetExceeded;
        const auto root=payload.layout.state_->resolved_root;
        payload.value.emplace<InstanceRecord>(account,root,1);
        if(source) {
            if(source->live_children>=limit) return Status::LimitExceeded;
            // clone/stage는 전체 registry 길이를 이미 알고 있다. ID/tombstone 순서는
            // 유지하면서 geometric reserve 및 기존 record relocation만 제거한다.
            const auto count=source->children.size();
            if(count>payload.children.max_size() ||
               count>(std::numeric_limits<std::size_t>::max)()/sizeof(InstanceRecord))
                return Status::LimitExceeded;
            const auto reserved=budget.charge(0,0,count*sizeof(InstanceRecord));
            if(reserved!=Status::Ok) return reserved;
            if(count) payload.children.reserve(count);
            const auto status=clone_record(payload,*record_at(payload,1),*record_at(*source,1),budget);
            if(status!=Status::Ok) return status;
            for(const auto& old:source->children) {
                std::uint64_t id=0;
                const auto added=append_record(payload,old.node,old.depth,limit,account,budget,id,old.parent_id,old.alive);
                if(added!=Status::Ok) return added;
                if(!old.alive) continue;
                const auto copied=clone_record(payload,*record_at(payload,id),old,budget);
                if(copied!=Status::Ok) return copied;
            }
            return Status::Ok;
        }
        const bool defer_initial=decode_shape_only || (initial && !initial->empty());
        for(std::uint64_t id=1;id-1<=payload.children.size();++id) {
            const auto status=build_record(payload,id,limit,account,budget,defer_initial);
            if(status!=Status::Ok) return status;
        }
        // exact decoder가 모든 필수 값과 union discriminator를 채우며
        // 기존 seal 검증 전에는 이 후보를 외부로 발행하지 않는다.
        if(decode_shape_only) return Status::Ok;
        if(defer_initial) {
            const auto expanded=expand_initial_prefixes(payload,*initial,limit,account,budget);
            if(expanded!=Status::Ok) return expanded;
            const auto status=apply_initial_values(payload,*initial,account,budget);
            if(status!=Status::Ok) return status;
        }
        for(std::uint64_t id=1;id-1<=payload.children.size();++id) {
            auto* record=record_at(payload,id);
            if(!record) continue;
            const auto status=initialize_record_defaults(payload,*record,budget);
            if(status!=Status::Ok) return status;
        }
        return Status::Ok;
    }

    static Status create_scalar(const ValueLayout& layout_value,const ValueInput* initial,
                                DataAccessLimits limits,OperationBudget& budget,NativeData& out,
                                const PayloadState* source=nullptr,const InitialValues* aggregate_initial=nullptr) noexcept {
        if (live(out.state_) && !available(out.state_)) return Status::Precondition;
        if (!layout_value) return Status::InvalidArgument;
        // compile에서 확정한 provenance로 실제 선언을 조회한다.
        // TypeRef는 layout과 동일한 Arena/metadata를 보유한다.
        TypeRef resolved;
        try {
            resolved=layout_value.model_type().related(
                layout_value.state_->model_nodes[layout_value.state_->resolved_root]);
        } catch (...) { return Status::Error; }
        const auto& spec=resolved.spec();
        const auto kind=binding_kind(spec);
        const bool text=kind==Kind::String8 || kind==Kind::String16;
        const bool collection=kind==Kind::Array || kind==Kind::Sequence;
        const bool structure=kind==Kind::Structure || kind==Kind::Map || kind==Kind::Union || kind==Kind::Bitset;
        if (structure && limits.max_live_instances==0) return Status::LimitExceeded;
        if (collection) {
            if (initial) return Status::Unsupported; // scalar 입력과 indexed 입력을 구별
            if (limits.max_live_instances==0) return Status::LimitExceeded;
        }
        if (!text && !collection && !structure && !FixedScalarStorage::width(spec)) return Status::Unsupported;
        FixedScalarValue sample;
        if (!text && !collection && !structure) {
            Status prepared=Status::Ok;
            if (source) {
                prepared=budget.charge(1,1,FixedScalarStorage::width(spec));
                if (prepared==Status::Ok) sample=std::get<FixedScalarValue>(source->value);
            } else {
                prepared=initial?FixedScalarStorage::prepare(spec,initial->kind,initial->scalar,budget,sample):
                    FixedScalarStorage::default_value(layout_value.model_type(),spec,budget,sample);
            }
            if (prepared!=Status::Ok) return prepared;
        }

        // logical work와 실제 owner quota를 분리한다.
        // allocate_shared rebind는 제어 블록을 포함한 실제 allocator 요청을 같은 장부에 청구한다.
        // 장부 자체와 공유 ValueLayout은 owner cap에서 제외한다.
        const auto charged=budget.charge(2,0,sizeof(PayloadState)+sizeof(StorageState));
        if (charged!=Status::Ok) return charged;
        try {
            const SampleStorageAllocator<std::byte> account(limits.max_storage_bytes);
            auto payload=std::allocate_shared<PayloadState>(SampleStorageAllocator<PayloadState>(account),
                layout_value,std::move(resolved),kind,account);
            // 문자 버퍼도 제어 블록과 같은 장부를 사용한다. 실패하면 후보 전체 해제.
            Status prepared=Status::Ok;
            if (kind==Kind::String8) prepared=init_text<char>(*payload,initial,source,account,budget);
            else if (kind==Kind::String16) prepared=init_text<char16_t>(*payload,initial,source,account,budget);
            else if (collection) {
                std::uint32_t declared=0,element=0;bool compound=false;
                prepared=collection_shape(*payload,layout_value.state_->resolved_root,declared,element,compound,budget);
                if(prepared==Status::Ok && compound)
                    prepared=init_structure(*payload,aggregate_initial,source,account,limits.max_live_instances,budget);
                else if(prepared==Status::Ok) {
                    const bool defer_initial=!source && aggregate_initial && !aggregate_initial->empty();
                    prepared=init_block(*payload,source,account,budget,defer_initial);
                    if(prepared==Status::Ok && defer_initial)
                        prepared=apply_initial_values(*payload,*aggregate_initial,account,budget);
                }
            }
            else if (structure) prepared=init_structure(*payload,aggregate_initial,source,account,limits.max_live_instances,budget);
            else std::get<FixedScalarValue>(payload->value)=sample;
            if (prepared!=Status::Ok) return prepared;
            auto candidate=std::allocate_shared<StorageState>(SampleStorageAllocator<StorageState>(account),
                limits,account,std::move(payload));
            const auto id=next_storage_id();
            if (!id) return Status::LimitExceeded;
            candidate->storage_id=*id;
            // 모든 실패 가능한 준비가 끝난 후 이전 root의 권한을 회수한다.
            NativeData next;
            next.state_=std::move(candidate);
            out=std::move(next);
            return Status::Ok;
        } catch (const std::length_error&) { return Status::LimitExceeded; }
          catch (const std::bad_alloc&) { return Status::NoMemory; }
          catch (const std::invalid_argument&) { return Status::InvalidArgument; }
          catch (...) { return Status::Error; }
    }
    // 같은 owner에 비공개 후보를 복제한다. 공개 NativeData clone과 달리 새
    // storage ID/control/allocator 장부를 만들지 않는다. 현재 전체 후보 방식은
    // 정확성 우선의 첫 구현이며 affected-container journal 최적화는 후속.
    // 발행 후보의 구조 불변조건을 별도 순회한다. 필수 값, union 활성 branch,
    // collection extent 및 child 단일 소유권을 검증한다. scalar 도메인은 write 경로가 검증한다.
    static Status validate_candidate(const StorageState& control,OperationBudget& budget) noexcept {
        try {
            if(!control.staged_payload) return Status::Precondition;
            const auto& p=*control.staged_payload;const auto& layout=*p.layout.state_;
            const auto total=p.children.size();
            if(total==(std::numeric_limits<std::size_t>::max)()) return Status::LimitExceeded;
            // 단일 incoming edge와 Map ordinal 중복 검사는 boolean 상태만 필요하다.
            // 8개 상태/byte로 압축하되 각 검사/원소 작업량은 기존과 동일하게 차감한다.
            const auto bitmap_bytes=[](std::size_t count) noexcept {return count/8+(count%8!=0);};
            const auto mark_once=[](auto& bits,std::size_t index) noexcept {
                auto& byte=bits[index/8];
                const auto mask=static_cast<std::uint8_t>(1u<<(index%8));
                if(byte&mask) return false;
                byte=static_cast<std::uint8_t>(byte|mask);return true;
            };
            const auto marked=[](const auto& bits,std::size_t index) noexcept {
                return (bits[index/8]&(1u<<(index%8)))!=0;
            };
            const auto charged=budget.charge(total+1,total+1,bitmap_bytes(total));
            if(charged!=Status::Ok) return charged;
            std::vector<std::uint8_t,SampleStorageAllocator<std::uint8_t>> incoming(
                bitmap_bytes(total),0,SampleStorageAllocator<std::uint8_t>(control.account));
            const auto edge=[&](std::uint64_t parent,std::uint64_t child,std::uint32_t declared)->Status {
                const auto debit=budget.charge(1,1,0);if(debit!=Status::Ok) return debit;
                while(declared<layout.nodes.size() && layout.nodes[declared].related) {
                    const auto work=budget.charge(1,0,0);if(work!=Status::Ok) return work;
                    declared=*layout.nodes[declared].related;
                }
                const auto* record=record_at(p,child);const auto* owner=record_at(p,parent);
                if(!record || !owner || child<=parent || child<2 || child-2>=total ||
                   record->parent_id!=parent || record->node!=declared ||
                   owner->depth==(std::numeric_limits<std::size_t>::max)() ||
                   record->depth!=owner->depth+1 ||
                   !mark_once(incoming,static_cast<std::size_t>(child-2)))
                    return Status::Error;
                return Status::Ok;
            };
            const auto extent=[&](const LayoutNode& node,std::size_t count)->bool {
                if(node.kind==Kind::Array) return count==node.bound;
                return node.kind==Kind::Sequence && count<=(node.bound?node.bound:
                    (std::numeric_limits<std::uint32_t>::max)());
            };
            if(const auto* block=std::get_if<TypedBlock>(&p.value)) {
                if(total || p.live_children || !extent(layout.nodes[layout.resolved_root],block->size())) return Status::Error;
                return Status::Ok;
            }
            if(!record_at(p,1)) return total || p.live_children?Status::Error:Status::Ok;
            std::size_t live_count=0;
            for(std::uint64_t id=1;id-1<=total;++id) {
                const auto* r=record_at(p,id);if(!r) continue;
                if(id!=1) {
                    ++live_count;
                    if(!marked(incoming,static_cast<std::size_t>(id-2))) return Status::Error;
                } else if(r->parent_id || r->depth!=1 || r->node!=layout.resolved_root) return Status::Error;
                if(r->depth>budget.remaining().depth) return Status::BudgetExceeded;
                if(r->node>=layout.nodes.size()) return Status::Error;
                const auto& node=layout.nodes[r->node];
                if(r->block) {if(!extent(node,r->block->size())) return Status::Error;continue;}
                if(r->text) {if(!extent(node,r->text->size())) return Status::Error;continue;}
                if(r->bits) {
                    if(node.kind!=Kind::Bitset || r->bits->size()!=node.bound/8+(node.bound%8!=0))
                        return Status::Error;
                    continue;
                }
                if(r->elements) {
                    if(!node.element || !extent(node,r->elements->size())) return Status::Error;
                    for(auto child:*r->elements) {
                        const auto status=edge(id,child,*node.element);if(status!=Status::Ok) return status;
                    }
                    continue;
                }
                const auto& fields=r->aggregate.fields;
                if(r->map) {
                    if(node.kind!=Kind::Map || !r->map_index || fields.size()%2 ||
                       r->map_index->size()!=fields.size()/2 ||
                       fields.size()/2>(node.bound?node.bound:(std::numeric_limits<std::uint32_t>::max)()))
                        return Status::Error;
                    // 정렬 인덱스의 permutation 및 ordinal 중복 불변조건.
                    const auto pairs=fields.size()/2;
                    const auto debit=budget.charge(pairs,pairs,bitmap_bytes(pairs));if(debit!=Status::Ok) return debit;
                    std::vector<std::uint8_t,SampleStorageAllocator<std::uint8_t>> seen(
                        bitmap_bytes(pairs),0,SampleStorageAllocator<std::uint8_t>(control.account));
                    for(auto ordinal:*r->map_index) {
                        if(ordinal>=pairs || !mark_once(seen,ordinal)) return Status::Error;
                        if(!fields[ordinal*2].value || !fields[ordinal*2+1].value ||
                           fields[ordinal*2].resolved_node!=r->map->key ||
                           fields[ordinal*2+1].resolved_node!=r->map->value ||
                           std::holds_alternative<ChildInstance>(*fields[ordinal*2].value)) return Status::Error;
                    }
                } else {
                    if(fields.size()!=node.slots.size()) return Status::Error;
                    if(r->choice) {
                        if(node.kind!=Kind::Union || !r->choice->selected) return Status::Error;
                        std::optional<std::size_t> selected;
                        const auto status=union_branch_for(p,*r,r->choice->discriminator,selected,budget);
                        if(status!=Status::Ok || selected!=r->choice->active)
                            return status==Status::Ok?Status::Error:status;
                    } else if(node.kind!=Kind::Structure) return Status::Error;
                }
                for(std::size_t i=0;i<fields.size();++i) {
                    const auto debit=budget.charge(1,1,0);if(debit!=Status::Ok) return debit;
                    const auto& field=fields[i];
                    if(!r->map) {
                        if(r->choice && r->choice->active!=i) {if(field.value) return Status::Error;continue;}
                        if(!field.value && !node.slots[i].optional) return Status::InsufficientInformation;
                    }
                    if(!field.value) continue;
                    if(const auto* child=std::get_if<ChildInstance>(&*field.value)) {
                        const auto status=edge(id,child->id,r->map?r->map->value:node.slots[i].child);
                        if(status!=Status::Ok) return status;
                    }
                }
            }
            return live_count==p.live_children && live_count<control.limits.max_live_instances?Status::Ok:Status::Error;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }

    // exact RX의 전체 교체가 입증되는 경우만 동일 owner의 빈 shape를 허용한다.
    // 이전 값/원소 수가 아니라 도달 가능한 immutable schema를 한 번 순회한다.
    static Status exact_replacement_shape(const PayloadState& source,OperationBudget& budget,
                                          bool& eligible) noexcept {
        eligible=false;
        if(!std::holds_alternative<InstanceRecord>(source.value)) return Status::Ok;
        const auto* root=record_at(source,1);
        if(!root) return Status::Error;
        // Map RX는 기존 모든 entry를 제거한 뒤 unique insert한다. compound
        // value는 기존 신규 entry 초기화 정책으로 처리한다.
        if(source.kind==Kind::Map) {
            if(!root->map || !root->map_index) return Status::Error;
            eligible=true;return budget.charge(1,0,0);
        }
        if(source.kind!=Kind::Structure && source.kind!=Kind::Union &&
           source.kind!=Kind::Array && source.kind!=Kind::Sequence) return Status::Ok;
        if((source.kind==Kind::Array || source.kind==Kind::Sequence) &&
           !root->text && !root->elements) return Status::Error;
        try {
            const auto& layout=*source.layout.state_;
            for(std::size_t i=0;i<layout.nodes.size();++i) {
                const auto debit=budget.charge(1,0,0);if(debit!=Status::Ok) return debit;
                const auto& node=layout.nodes[i];
                if(node.related || node.kind==Kind::Array || node.kind==Kind::Sequence ||
                   scalar_spec(layout.model.arena()->at(layout.model_nodes[i]))) continue;
                const bool root_union=node.kind==Kind::Union && i==layout.resolved_root;
                if(!root_union && node.kind!=Kind::Structure) return Status::Ok;
                for(std::size_t j=0;j<node.slots.size();++j) {
                    const auto work=budget.charge(1,0,0);if(work!=Status::Ok) return work;
                    if(!root_union) {
                        const auto& site=layout.member_sites[i][j];
                        const auto& owner=std::get<StructSpec>(layout.model.arena()->at(site.owner));
                        // 원본 선언(상속 포함)의 nonserialized는 wire가 덮어쓰지 않는다.
                        if(owner.members.at(site.index).non_serialized) return Status::Ok;
                    }
                    // optional compound/compound Union branch는 기존 default/presence
                    // 정책을 보존하기 위해 이 범위에서는 clone으로 fallback한다.
                    if(root_union || node.slots[j].optional) {
                        auto child=node.slots[j].child;
                        while(layout.nodes[child].related) {
                            const auto step=budget.charge(1,0,0);if(step!=Status::Ok) return step;
                            child=*layout.nodes[child].related;
                        }
                        if(!scalar_spec(layout.model.arena()->at(layout.model_nodes[child]))) return Status::Ok;
                    }
                }
            }
            eligible=true;return Status::Ok;
        } catch(...) {return Status::Error;}
    }

    static Status prepare_payload_candidate(const StorageState& control,OperationBudget& budget,
                                std::shared_ptr<PayloadState>& out,
                                std::optional<std::size_t> replacement_count={},
                                const ValueInput* replacement_leaf=nullptr,
                                bool exact_aggregate=false,
                                bool* fresh_collection=nullptr) noexcept {
        const auto& source=*control.payload;
        const auto* old_block=std::get_if<TypedBlock>(&source.value);
        if(replacement_leaf && (replacement_count || old_block ||
            std::holds_alternative<InstanceRecord>(source.value) ||
            !source.children.empty() || source.live_children ||
            replacement_leaf->kind!=source.kind)) return Status::InvalidArgument;
        if(replacement_count && (!old_block || !source.children.empty() || source.live_children))
            return Status::InvalidArgument;
        bool fresh_shape=false;
        if(exact_aggregate) {
            const auto status=exact_replacement_shape(source,budget,fresh_shape);
            if(status!=Status::Ok) return status;
        }
        const auto charged=budget.charge(1,0,sizeof(PayloadState));
        if(charged!=Status::Ok) return charged;
        try {
            const auto& account=control.account;
            auto next=std::allocate_shared<PayloadState>(SampleStorageAllocator<PayloadState>(account),
                source.layout,source.resolved_type,source.kind,account);
            Status status=Status::Ok;
            if(replacement_count) {
                // 기존 immutable element metadata만 재사용한다. old vector/기본값 복사 금지.
                auto& block=next->value.emplace<TypedBlock>(old_block->declared_,old_block->resolved_,
                    old_block->fixed_,old_block->limit_,account);
                status=block.prepare_decode_extent(*replacement_count,budget);
            } else if(replacement_leaf) {
                // 신규 leaf는 기존 값/default를 읽지 않고 공통 kind/domain/Unicode 검증으로 초기화한다.
                if(source.kind==Kind::String8) status=init_text<char>(*next,replacement_leaf,nullptr,account,budget);
                else if(source.kind==Kind::String16) status=init_text<char16_t>(*next,replacement_leaf,nullptr,account,budget);
                else status=write_value(*next,*replacement_leaf,budget);
            } else if(source.kind==Kind::String8) status=init_text<char>(*next,nullptr,&source,account,budget);
            else if(source.kind==Kind::String16) status=init_text<char16_t>(*next,nullptr,&source,account,budget);
            else if(std::holds_alternative<InstanceRecord>(source.value))
                status=init_structure(*next,nullptr,fresh_shape?nullptr:&source,account,
                    control.limits.max_live_instances,budget,fresh_shape);
            else if(source.kind==Kind::Array || source.kind==Kind::Sequence)
                status=init_block(*next,&source,account,budget);
            else {
                status=budget.charge(1,1,FixedScalarStorage::width(source.resolved_type.spec()));
                if(status==Status::Ok) std::get<FixedScalarValue>(next->value)=std::get<FixedScalarValue>(source.value);
            }
            if(status!=Status::Ok) return status;
            if(fresh_collection) *fresh_collection=fresh_shape &&
                (source.kind==Kind::Array || source.kind==Kind::Sequence || source.kind==Kind::Structure);
            out=std::move(next);
            return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(const std::invalid_argument&) {return Status::InvalidArgument;}
          catch(...) {return Status::Error;}
    }
    /**
     * @brief 미발행 compound sequence 후보의 길이를 바꾼다.
     * @note grow는 기존 BFS 생성, shrink는 parent-before-child tombstone 순회.
     *       원소 ID는 재사용하지 않으며 실패 후보는 호출자가 폐기/poison한다.
     */
    static Status resize_elements(PayloadState& payload,std::uint64_t id,std::uint64_t count,
                                  std::size_t limit,const SampleStorageAllocator<std::byte>& account,
                                  OperationBudget& budget,bool defer_initial=false) noexcept {
        try {
            auto* record=record_at(payload,id);
            if(!record || !record->elements) return Status::Unsupported;
            const auto& node=payload.layout.state_->nodes[record->node];
            if(node.kind!=Kind::Sequence) return Status::Unsupported;
            const auto cap=node.bound?node.bound:(std::numeric_limits<std::uint32_t>::max)();
            if(count>cap || count>record->elements->max_size()) return Status::LimitExceeded;
            const auto old=record->elements->size();
            if(count==old) return budget.charge(1,0,0);
            if(count>old) return grow_compound(payload,id,count,limit,account,budget,defer_initial);
            // 직접 제거 대상의 provenance와 전체 회수 비용을 먼저 검증한다.
            const auto removed_count=old-static_cast<std::size_t>(count);
            const auto scan=budget.charge(removed_count,0,0);
            if(scan!=Status::Ok) return scan;
            for(std::size_t i=static_cast<std::size_t>(count);i<old;++i) {
                const auto child=(*record->elements)[i];
                const auto* removed=record_at(payload,child);
                if(!removed || removed->parent_id!=id) return Status::Error;
            }
            const auto debit=reserve_reclaim_work(payload,removed_count,budget);
            if(debit!=Status::Ok) return debit;
            for(std::size_t i=static_cast<std::size_t>(count);i<old;++i)
                retire_record(payload,*record_at(payload,(*record->elements)[i]));
            reclaim_descendants(payload);
            record_at(payload,id)->elements->resize(static_cast<std::size_t>(count));
            return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }
    // root/active writable loan의 국소 collection journal. 전체 payload 복제하지 않는다.
    static Status resize_instance(StorageState& control,std::uint64_t id,std::uint64_t count,
                                  OperationBudget& budget) noexcept {
        if(control.revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        if(auto* block=block_at(*control.payload,id)) {
            const auto before=block->size();
            const auto status=block->resize(count,budget);
            if(status==Status::Ok && block->size()!=before) ++control.revision;
            return status;
        }
        auto* record=record_at(*control.payload,id);
        if(record && record->text) {
            const auto before=record->text->size();
            const auto status=resize_text(*control.payload,*record,count,budget);
            if(status==Status::Ok && count!=before) ++control.revision;
            return status;
        }
        if(!record || !record->elements) return Status::Unsupported;
        const auto& node=control.payload->layout.state_->nodes[record->node];
        if(node.kind!=Kind::Sequence) return Status::Unsupported;
        const auto cap=node.bound?node.bound:(std::numeric_limits<std::uint32_t>::max)();
        if(count>cap || count>record->elements->max_size()) return Status::LimitExceeded;
        if(count==record->elements->size()) return budget.charge(1,0,0);
        // 성장 실패는 tail과 element links만 되돌린다. 축소는 모든 회수
        // 비용/provenance 검사 이후 no-throw 삭제이므로 후보 복제 불필요.
        AppendJournal journal(*control.payload,id);
        const auto status=resize_elements(*control.payload,id,count,control.limits.max_live_instances,
                                          control.account,budget);
        if(status!=Status::Ok) return status;
        journal.commit();++control.revision;
        return Status::Ok;
    }
    std::shared_ptr<StorageState> state_;
};

/**
 * @brief 동일 root revision에 묶인 내부 읽기 접근자.
 * @note payload를 직접 소유하지 않는다. root 파기/교체/변경 시 무효화된다.
 *       현재 scalar 및 root typed collection 읽기만 구현하며 raw pointer 및 사용자 콜백은 노출하지 않는다.
 */
class ConstBoundAccess final {
public:
    // Native 위치 기반 bound read; revision/authority를 먼저 검증한다.
    Status read_bitfield(std::uint64_t instance,std::uint32_t position,ValueInput& out,
                         OperationBudget& budget) const noexcept {
        if(!valid()) return Status::Precondition;
        return NativeData::read_bitfield_at(*control_->payload,instance,position,out,budget);
    }
    Status read_root_value(ValueInput& out,OperationBudget& budget) const noexcept {
        if (!valid()) return Status::Precondition;
        return NativeData::read_scalar(*control_,out,budget);
    }
    // Structure root의 layout address를 검증하고 현재 존재 상태/값을 조회한다.
    Status slot_present(std::uint64_t instance,LayoutAddress address,bool& out,OperationBudget& budget) const noexcept {
        if (!valid()) return Status::Precondition;
        const auto* record=NativeData::record_at(*control_->payload,instance);
        if (!record) return Status::NotFound;
        if (!NativeData::matches_slot(*control_->payload,*record,address)) return Status::InvalidArgument;
        const auto debit=budget.charge(1,1,0);
        if (debit!=Status::Ok) return debit;
        out=record->aggregate.fields[address.slot].value.has_value();
        return Status::Ok;
    }
    Status read_slot(std::uint64_t instance,LayoutAddress address,ValueInput& out,OperationBudget& budget) const noexcept {
        if (!valid()) return Status::Precondition;
        const auto* record=NativeData::record_at(*control_->payload,instance);
        if (!record) return Status::NotFound;
        if (!NativeData::matches_slot(*control_->payload,*record,address)) return Status::InvalidArgument;
        return NativeData::read_field(*control_->payload,*record,address.slot,out,budget);
    }
    // Union discriminator 및 선택 branch의 scalar 읽기는 동일 revision으로 보호.
    Status union_active_member(std::uint64_t instance,std::optional<MemberId>& out,OperationBudget& budget) const noexcept {
        if(!valid()) return Status::Precondition;
        return NativeData::active_union_member(*control_->payload,instance,out,budget);
    }
    Status union_discriminator(std::uint64_t instance,ValueInput& out,OperationBudget& budget) const noexcept {
        if(!valid()) return Status::Precondition;
        return NativeData::read_discriminator(*control_->payload,instance,out,budget);
    }
    Status read_union_scalar(std::uint64_t instance,LayoutAddress address,ValueInput& out,
                             OperationBudget& budget) const noexcept {
        if(!valid()) return Status::Precondition;
        const auto* record=NativeData::record_at(*control_->payload,instance);
        if(!record || !record->choice) return Status::Unsupported;
        return read_slot(instance,address,out,budget);
    }
    struct ChildLocation {std::uint64_t instance;std::uint32_t node;};

    // 동일 bound revision에서 실제 자식 instance와 layout node를 함께 확인한다.
    // scalar slot 및 부재 optional은 구분하고, 구조체의 선언 child와 실제 node가 달라지면 발행하지 않는다.
    Status resolve_child_location(std::uint64_t parent,LayoutAddress address,std::optional<ChildLocation>& out,
                                  OperationBudget& budget) const noexcept {
        if(!valid()) return Status::Precondition;
        const auto& payload=*control_->payload;
        const auto* record=NativeData::record_at(payload,parent);
        if(!record) return Status::NotFound;
        if(!NativeData::matches_slot(payload,*record,address)) return Status::InvalidArgument;
        if(record->choice && record->choice->active!=address.slot) return Status::NotFound;
        const auto& field=record->aggregate.fields[address.slot];
        const auto kind=binding_kind(NativeData::field_spec(payload,field));
        if(kind!=Kind::Structure && kind!=Kind::Array && kind!=Kind::Sequence && kind!=Kind::Map && kind!=Kind::Union && kind!=Kind::Bitset) return Status::Unsupported;
        const auto debit=budget.charge(1,1,0);
        if(debit!=Status::Ok) return debit;
        if(!field.value) {out.reset();return Status::Ok;}
        const auto* child=std::get_if<NativeData::ChildInstance>(&*field.value);
        if(!child)return Status::Error;
        const auto* child_record=NativeData::record_at(payload,child->id);
        if(!child_record || (kind==Kind::Structure &&
           (child->id<=parent || child_record->parent_id!=parent || child_record->node!=field.resolved_node)))
            return Status::Error;
        out=ChildLocation{child->id,child_record->node};
        return Status::Ok;
    }

    // 기존 codec에는 같은 결과의 instance ID만 전달한다.
    Status resolve_child(std::uint64_t parent,LayoutAddress address,std::optional<std::uint64_t>& out,
                         OperationBudget& budget) const noexcept {
        std::optional<ChildLocation> location;
        const auto status=resolve_child_location(parent,address,location,budget);
        if(status==Status::Ok)out=location?std::optional<std::uint64_t>{location->instance}:std::nullopt;
        return status;
    }

    // root compound instance의 codec 내부 읽기 경계.
    Status root_instance(std::uint64_t& out) const noexcept {
        if (!valid()) return Status::Precondition;
        if (!std::holds_alternative<TypedBlock>(control_->payload->value) &&
            !std::holds_alternative<NativeData::InstanceRecord>(control_->payload->value)) return Status::Unsupported;
        out=1;
        return Status::Ok;
    }
    Status collection_count(std::uint64_t instance,std::size_t& out,OperationBudget& budget) const noexcept {
        if (!valid()) return Status::Precondition;
        const auto count=NativeData::collection_size(*control_->payload,instance);
        if(!count) return Status::NotFound;
        const auto charged=budget.charge(1,0,0);
        if(charged!=Status::Ok) return charged;
        out=*count;return Status::Ok;
    }
    // 내부 codec 후보: 복합 컬렉션의 실제 child instance를 얻는다.
    Status collection_child(std::uint64_t instance,std::size_t index,std::uint64_t& out,
                            OperationBudget& budget) const noexcept {
        if(!valid()) return Status::Precondition;
        return NativeData::lookup_collection_child(*control_->payload,instance,index,out,budget);
    }
    Status collection_value(std::uint64_t instance,std::uint64_t index,ValueInput& out,OperationBudget& budget) const noexcept {
        if (!valid()) return Status::Precondition;
        return NativeData::read_collection_element(*control_->payload,instance,index,out,budget);
    }
    // scalar key/value owning 출력은 둘 다 준비한 뒤 교체한다.
    Status map_scalar_entry(std::uint64_t instance,std::size_t index,MapKey& key,ValueInput& out,
                            OperationBudget& budget) const noexcept {
        if(!valid()) return Status::Precondition;
        return NativeData::map_scalar_entry_at(*control_->payload,instance,index,key,out,budget);
    }
    // compound entry의 key와 실제 child ID는 revision에 묶인다.
    Status map_entry(std::uint64_t instance,std::size_t index,MapKey& key,std::uint64_t& out,
                     OperationBudget& budget) const noexcept {
        if(!valid()) return Status::Precondition;
        return NativeData::map_child_entry_at(*control_->payload,instance,index,key,out,budget);
    }
    // 기존 bound revision/authority를 검사한 뒤 같은 typed block copy 경로를 사용한다.
    Status read_collection_block(std::uint64_t instance,BulkRequest request,MutableByteView output,
                                 BulkResult& result,OperationBudget& budget) const noexcept {
        if (!valid()) return Status::Precondition;
        const auto* block=NativeData::block_at(*control_->payload,instance);
        if (!block) return Status::NotFound;
        return block->read_block(request,output,result,budget);
    }
    /**
     * @brief 신뢰된 내부 codec에 현재 collection의 연속 typed block을 일시 제공한다.
     * @param instance 현재 root collection instance ID
     * @param request 정확한 Kind 및 원소 범위
     * @param context 내부 호출자가 소유한 동기 callback context
     * @param read noexcept 내부 읽기 함수
     * @param budget 동일 연산의 누적 작업량
     * @note 외부 동기화 필수. 임의 사용자 함수, pointer 저장, const 제거,
     *       동일 authority 재진입/이동/파기는 계약상 금지된다.
     *       방어적으로 root revoke가 발생해도 callback 동안 메모리만 pin하고,
     *       성공으로 반환하지 않는다. callback 자체의 외부 side effect는 rollback하지 않는다.
     */
    Status with_collection_block(std::uint64_t instance,BulkRequest request,void* context,
                                 ReadBlockFn read,OperationBudget& budget) const noexcept {
        if (!valid()) return Status::Precondition;
        if (!read) return Status::InvalidArgument;
        if (!NativeData::block_at(*control_->payload,instance)) return Status::NotFound;
        const auto revision=revision_;
        // callback이 bound handle을 교체하더라도 이후 this에 접근하지 않는다.
        NativeData::ScopedBlockRead guard(control_);
        const auto& block=*NativeData::block_at(guard.payload(),instance);
        const auto status=block.with_block(request,context,read,budget);
        if (!guard.still_live(revision)) return Status::Precondition;
        return status;
    }
private:
    // TX 크기 계산 전용: owner 문자열을 복제하거나 raw view를 노출하지 않는다.
    // 외부 동기화 및 현재 revision은 기존 bound access 계약을 그대로 적용한다.
    template<class Variant>
    static Status text_units(const Variant& value,Kind kind,std::size_t& out,
                             OperationBudget& budget) noexcept {
        std::size_t count=0;
        if(kind==Kind::String8) {
            const auto* text=std::get_if<NativeData::Text8>(&value);
            if(!text) return Status::Error;
            count=text->size();
        } else if(kind==Kind::String16) {
            const auto* text=std::get_if<NativeData::Text16>(&value);
            if(!text) return Status::Error;
            count=text->size();
        } else return Status::Unsupported;
        const auto status=budget.charge(1,0,0);
        if(status==Status::Ok) out=count;
        return status;
    }
    Status root_text_units(Kind kind,std::size_t& out,OperationBudget& budget) const noexcept {
        if(!valid()) return Status::Precondition;
        const auto& payload=*control_->payload;
        if(payload.kind!=kind) return Status::Error;
        return text_units(payload.value,kind,out,budget);
    }
    Status slot_text_units(std::uint64_t instance,LayoutAddress address,Kind kind,
                           std::size_t& out,OperationBudget& budget) const noexcept {
        if(!valid()) return Status::Precondition;
        const auto& payload=*control_->payload;
        const auto* record=NativeData::record_at(payload,instance);
        if(!record) return Status::NotFound;
        if(!NativeData::matches_slot(payload,*record,address)) return Status::InvalidArgument;
        if(record->choice && record->choice->active!=address.slot) return Status::NotFound;
        const auto& field=record->aggregate.fields[address.slot];
        if(!field.value) return Status::NotFound;
        if(binding_kind(NativeData::field_spec(payload,field))!=kind) return Status::Error;
        return text_units(*field.value,kind,out,budget);
    }
    Status collection_text_units(std::uint64_t instance,std::size_t index,Kind kind,
                                 std::size_t& out,OperationBudget& budget) const noexcept {
        if(!valid()) return Status::Precondition;
        const auto& payload=*control_->payload;
        const auto* record=NativeData::record_at(payload,instance);
        if(!record) return Status::NotFound;
        if(!record->text) return Status::Unsupported;
        const auto& text=*record->text;
        if(NativeData::text_kind(payload,text)!=kind) return Status::Error;
        if(index>=text.size()) return Status::NotFound;
        std::size_t count=0;
        if(kind==Kind::String8) {
            const auto* values=std::get_if<NativeData::TextValues<char>>(&text.values);
            if(!values) return Status::Error;
            count=(*values)[index].size();
        } else if(kind==Kind::String16) {
            const auto* values=std::get_if<NativeData::TextValues<char16_t>>(&text.values);
            if(!values) return Status::Error;
            count=(*values)[index].size();
        } else return Status::Unsupported;
        const auto status=budget.charge(1,0,0);
        if(status==Status::Ok) out=count;
        return status;
    }
    // Map sizing은 key/value의 owning export 없이 실제 native slot과 child
    // provenance를 확인한다. Core의 alignment/extent 계산은 호출자가 담당.
    static Status field_measure_units(const NativeData::PayloadState& payload,
                                      const NativeData::AggregateValueSlots::Field& field,
                                      Kind kind,std::size_t& out,OperationBudget& budget) noexcept {
        if(!field.value) return Status::NotFound;
        const auto& spec=NativeData::field_spec(payload,field);
        if(binding_kind(spec)!=kind) return Status::Error;
        if(kind==Kind::String8 || kind==Kind::String16)
            return text_units(*field.value,kind,out,budget);
        if(!FixedScalarStorage::width(spec) || !std::holds_alternative<FixedScalarValue>(*field.value))
            return Status::Unsupported;
        const auto status=budget.charge(1,1,0);
        if(status==Status::Ok) out=1;
        return status;
    }
    Status map_measure_entry(std::uint64_t instance,std::size_t index,Kind key_kind,
                             std::optional<Kind> value_kind,std::size_t& key_units,
                             std::size_t& value_units,std::uint64_t& child,
                             OperationBudget& budget) const noexcept {
        if(!valid()) return Status::Precondition;
        const auto& payload=*control_->payload;
        const auto* record=NativeData::record_at(payload,instance);
        if(!record || !record->map) return Status::Unsupported;
        const auto& fields=record->aggregate.fields;
        if(index>=fields.size()/2) return Status::NotFound;
        const auto& k=fields[2*index];const auto& v=fields[2*index+1];
        if(k.resolved_node!=record->map->key || v.resolved_node!=record->map->value) return Status::Error;
        std::size_t nk=0,nv=0;std::uint64_t id=0;
        auto status=field_measure_units(payload,k,key_kind,nk,budget);
        if(status!=Status::Ok) return status;
        if(value_kind) status=field_measure_units(payload,v,*value_kind,nv,budget);
        else {
            if(!v.value) return Status::NotFound;
            const auto* location=std::get_if<NativeData::ChildInstance>(&*v.value);
            if(!location) return Status::Unsupported;
            const auto* next=NativeData::record_at(payload,location->id);
            if(!next || next->parent_id!=instance || next->node!=v.resolved_node) return Status::Error;
            status=budget.charge(1,1,0);id=location->id;
        }
        if(status==Status::Ok) {key_units=nk;value_units=nv;child=id;}
        return status;
    }
    bool valid() const noexcept {
        return NativeData::available(control_) && control_->revision==revision_ &&
            control_->payload->layout.identity()==layout_id_;
    }
    friend class NativeData;
    friend class DynamicEncoder;
    friend class GraphSizer;
    std::shared_ptr<NativeData::StorageState> control_;
    std::uint64_t layout_id_=0,revision_=0;
};

/**
 * @brief 단일 root authority의 복합 값 대여.
 * @note 실제 값은 control의 live payload만 소유한다. 핸들은 payload를 pin하지 않는다.
 *       strict descendant 대여 시 부모는 suspended, leaf만 읽기/쓰기 가능.
 *       동일 authority의 모든 접근/이동/소멸은 외부 동기화가 필요하다.
 *       현재 기존 Structure 및 고정 원소 collection의 접근/반환 범위.
 */
class LoanLease final {
public:
    LoanLease() noexcept=default;
    LoanLease(const LoanLease&)=delete;
    LoanLease& operator=(const LoanLease&)=delete;
    LoanLease(LoanLease&& other) noexcept
        : control_(std::move(other.control_)),token_(other.token_) {other.token_={};}
    LoanLease& operator=(LoanLease&& other) noexcept {
        if(this!=&other) {release();control_=std::move(other.control_);token_=other.token_;other.token_={};}
        return *this;
    }
    ~LoanLease() noexcept {release();}

    // phase 조회는 값을 빌리지 않으며 root/ancestor 회수와 정상 반환을 구별한다.
    LoanPhase phase() const noexcept {
        if(!control_) return LoanPhase::Returned;
        if(!NativeData::live(control_) || token_.storage_id!=control_->storage_id) return LoanPhase::Revoked;
        const auto* record=NativeData::find_loan(*control_,token_.view_id);
        if(!record || !same_token(record->token,token_) ||
           !NativeData::record_at(*control_->payload,record->instance)) return LoanPhase::Revoked;
        return control_->active_leaf_serial==token_.serial?LoanPhase::Active:LoanPhase::Suspended;
    }

    // 대여 범위의 상대 경로에 대해 위치 기반 bitfield 접근을 제공한다.
    // active loan에서 상대 경로의 flag를 읽고 ReadWrite에서만 변경한다.
    Status read_bitmask_flag(const ValueSelector& path,std::uint32_t position,bool& out,OperationBudget& budget) const noexcept {
        const auto* lease=active();if(!lease) return Status::Precondition;
        return NativeData::mask_flag(*control_->payload,lease->instance,path,position,out,budget);
    }
    Status bitmask_flag_by_name(const ValueSelector& path,std::string_view name,std::uint32_t& out,OperationBudget& budget) const noexcept {
        const auto* lease=active();if(!lease) return Status::Precondition;
        return NativeData::mask_flag_name(*control_->payload,lease->instance,path,name,out,budget);
    }
    Status bitmask_item_count(const ValueSelector& path,std::size_t& out,OperationBudget& budget) const noexcept {
        const auto* lease=active();if(!lease) return Status::Precondition;
        return NativeData::mask_count(*control_->payload,lease->instance,path,out,budget);
    }
    Status write_bitmask_flag(const ValueSelector& path,std::uint32_t position,bool enabled,OperationBudget& budget) noexcept {
        const auto* lease=writable();if(!lease) return Status::Precondition;
        if(control_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        const auto status=NativeData::set_mask_flag(*control_->payload,lease->instance,path,position,enabled,budget);
        if(status==Status::Ok) ++control_->revision;
        return status;
    }
    Status read_bitfield(const ValueSelector& path,std::uint32_t position,ValueInput& out,
                         OperationBudget& budget) const noexcept {
        const auto* lease=active();
        if(!lease) return Status::Precondition;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=NativeData::locate_instance(*control_->payload,path,id,declared,budget,path.path.size(),lease->instance);
        if(found!=Status::Ok) return found;
        return NativeData::read_bitfield_at(*control_->payload,id,position,out,budget);
    }
    Status write_bitfield(const ValueSelector& path,std::uint32_t position,const ValueInput& input,
                          OperationBudget& budget) noexcept {
        const auto* lease=writable();
        if(!lease) return Status::Precondition;
        if(control_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=NativeData::locate_instance(*control_->payload,path,id,declared,budget,path.path.size(),lease->instance);
        if(found!=Status::Ok) return found;
        const auto status=NativeData::write_bitfield_at(*control_->payload,id,position,input,budget);
        if(status==Status::Ok) ++control_->revision;
        return status;
    }
    Status read(const ValueSelector& selector,ValueInput& out,OperationBudget& budget) const noexcept {
        const auto* record=active();
        if(!record) return Status::Precondition;
        return NativeData::read_relative(*control_->payload,record->instance,selector,out,budget);
    }
    Status write(const ValueSelector& selector,const ValueInput& input,OperationBudget& budget) noexcept {
        const auto* record=writable();
        if(!record) return Status::Precondition;
        if(control_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        if(!selector.path.empty() && std::holds_alternative<DiscriminatorSelector>(selector.path.back())) {
            if(selector.path.size()>budget.remaining().depth) return Status::BudgetExceeded;
            std::uint64_t id=0;std::uint32_t declared=0;
            const auto found=NativeData::locate_instance(*control_->payload,selector,id,declared,budget,
                selector.path.size()-1,record->instance);
            if(found!=Status::Ok) return found;
            return NativeData::select_union_instance(*control_,id,input,budget);
        }
        const auto status=NativeData::write_relative(*control_->payload,record->instance,selector,input,budget);
        if(status==Status::Ok) ++control_->revision;
        return status;
    }
    // 기본 mode는 부모 권한을 상속한다. explicit mode는 권한 확대 금지.
    Status loan(const ValueSelector& selector,LoanLease& out,OperationBudget& budget) noexcept {
        const auto* record=active();
        if(!record) return Status::Precondition;
        return mint(control_,record->instance,token_.view_id,selector,record->mode,out,budget);
    }
    Status loan(const ValueSelector& selector,LoanMode mode,LoanLease& out,OperationBudget& budget) noexcept {
        const auto* record=active();
        if(!record || (record->mode==LoanMode::ReadOnly && mode==LoanMode::ReadWrite))
            return Status::Precondition;
        return mint(control_,record->instance,token_.view_id,selector,mode,out,budget);
    }
    // 직계 자식 leaf만 명시 반환할 수 있다. 부모가 suspended이어도 반환은 가능하다.
    Status return_loan(LoanLease& child) noexcept {
        if(!NativeData::live(control_) || NativeData::callback_busy(control_) ||
           phase()!=LoanPhase::Suspended || child.control_!=control_ ||
           child.token_.parent_view_id!=token_.view_id || !child.active())
            return Status::Precondition;
        child.release();return Status::Ok;
    }
    // 현재 active leaf view만 member 조회/예약/쓰기 권한을 갖는다.
    Status member_by_index(std::uint64_t index,MemberLookupMode mode,OperationBudget& budget,DataMemberHandle& out) noexcept {
        const auto* lease=active();if(!lease) return Status::Precondition;
        return NativeData::member_index(*control_,lease->instance,token_.view_id,index,mode,lease->mode==LoanMode::ReadWrite,out,budget);
    }
    Status member_by_name(std::string_view name,MemberLookupMode mode,OperationBudget& budget,DataMemberHandle& out) noexcept {
        const auto* lease=active();if(!lease) return Status::Precondition;
        return NativeData::member_name(*control_,lease->instance,token_.view_id,name,mode,lease->mode==LoanMode::ReadWrite,out,budget);
    }
    Status describe_member(const DataMemberHandle& handle,OperationBudget& budget,RuntimeMemberInfo& out) const noexcept {
        const auto* lease=active();if(!lease) return Status::Precondition;
        return NativeData::describe_handle(*control_,lease->instance,token_.view_id,handle,out,budget);
    }
    Status resolve_member(const DataMemberHandle& handle,OperationBudget& budget,ValueSelector& out) const noexcept {
        const auto* lease=active();if(!lease) return Status::Precondition;
        return NativeData::handle_selector(*control_,lease->instance,token_.view_id,handle,out,budget);
    }
    Status write_member(const DataMemberHandle& handle,const ValueInput& input,OperationBudget& budget) noexcept {
        const auto* lease=writable();if(!lease) return Status::Precondition;
        return NativeData::write_handle(*control_,lease->instance,token_.view_id,handle,input,budget);
    }
    // active loan의 clone은 그 view만 새 owner로 복사하며 원래 대여는 유지한다.
    Status read_complex_copy(const ValueSelector& selector,OperationBudget& budget,NativeData& out) const noexcept {
        const auto* lease=active();if(!lease) return Status::Precondition;
        try {
            return NativeData::read_complex(*control_,lease->instance,
                NativeData::declared_type(*control_->payload,lease->declared_node),selector,budget,out);
        } catch(...) {return Status::Error;}
    }
    Status clone(OperationBudget& budget,NativeData& out) const noexcept {
        return read_complex_copy({},budget,out);
    }
    Status write_complex_copy(const ValueSelector& selector,const NativeData& source,OperationBudget& budget) noexcept {
        const auto* lease=writable();if(!lease || !NativeData::available(source.state_)) return Status::Precondition;
        try {
            return NativeData::write_complex(*control_,lease->instance,
                NativeData::declared_type(*control_->payload,lease->declared_node),selector,*source.state_,budget);
        } catch(...) {return Status::Error;}
    }
    Status view_type(TypeRef& out) const noexcept {
        const auto* record=active();
        if(!record) return Status::Precondition;
        try {
            auto next=NativeData::declared_type(*control_->payload,record->declared_node);
            out=std::move(next);return Status::Ok;
        } catch(...) {return Status::Error;}
    }
    Status item_count(const ValueSelector& selector,std::size_t& out,OperationBudget& budget) const noexcept {
        const auto* lease=active();
        if(!lease) return Status::Precondition;
        const auto& payload=*control_->payload;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=NativeData::locate_instance(payload,selector,id,declared,budget,selector.path.size(),lease->instance);
        if(found!=Status::Ok) return found;
        return NativeData::count_instance(payload,id,out,budget);
    }
    Status resize(const ValueSelector& selector,std::uint64_t count,OperationBudget& budget) noexcept {
        const auto* lease=writable();
        if(!lease) return Status::Precondition;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=NativeData::locate_instance(*control_->payload,selector,id,declared,budget,selector.path.size(),lease->instance);
        if(found!=Status::Ok) return found;
        return NativeData::resize_instance(*control_,id,count,budget);
    }
    /**
     * @brief 대여 중인 컬렉션 또는 그 하위 컬렉션 전체를 독립 소유 값으로 복사한다.
     * @param selector 현재 loan 기준 상대 경로 (빈 경로는 대여 컬렉션 자체)
     * @param kind 요청한 원소의 정확한 Kind
     * @param budget 호출 전체의 누적 작업량
     * @param out 성공 시에만 교체되는 호출자 소유 목록
     * @return 권한/경로/형식/자원 오류 시 기존 out 유지.
     */
    Status read_collection_as(const ValueSelector& selector,Kind kind,OperationBudget& budget,
                              std::vector<ValueInput>& out) const noexcept {
        const auto* lease=active();
        if(!lease) return Status::Precondition;
        const auto& payload=*control_->payload;
        std::uint64_t id=0;
        std::uint32_t declared=0;
        const auto found=NativeData::locate_instance(payload,selector,id,declared,budget,selector.path.size(),lease->instance);
        if(found!=Status::Ok) return found;
        return NativeData::read_owned_collection(payload,id,kind,budget,out);
    }

    /**
     * @brief ReadWrite loan의 컬렉션 전체를 같은 owner 장부의 후보로 교체한다.
     * @param selector 현재 loan 기준 상대 경로
     * @param input 정확한 Kind의 원소 목록
     * @param budget 누적 작업량
     * @return 읽기 전용/중단된 loan, extent/bound/원소 오류는 발행하지 않는다.
     * @note 성공 후에만 revision 증가. 기존 TypedBlock의 검증 및 swap 경로 재사용.
     */
    Status replace_collection(const ValueSelector& selector,const std::vector<ValueInput>& input,
                              OperationBudget& budget) noexcept {
        const auto* lease=writable();
        if(!lease) return Status::Precondition;
        if(control_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        auto& payload=*control_->payload;
        std::uint64_t id=0;
        std::uint32_t declared=0;
        const auto found=NativeData::locate_instance(payload,selector,id,declared,budget,selector.path.size(),lease->instance);
        if(found!=Status::Ok) return found;
        const auto status=NativeData::replace_owned_collection(payload,id,input,budget);
        if(status==Status::Ok) ++control_->revision;
        return status;
    }

    Status measure_bulk(const ValueSelector& selector,BulkRequest request,std::size_t& out,
                        OperationBudget& budget) const noexcept {
        const auto* lease=active();
        if(!lease) return Status::Precondition;
        const auto& payload=*control_->payload;
        std::uint64_t id=0;
        const auto found=NativeData::locate_block(payload,selector,id,budget,selector.path.size(),lease->instance);
        if(found!=Status::Ok) return found;
        const auto* block=NativeData::block_at(payload,id);
        if(request.kind!=block->element_kind()) return Status::InvalidArgument;
        const auto debit=validate_bulk_request(request,block->size(),request.count,budget);
        if(debit!=Status::Ok) return debit;
        out=request.count;return Status::Ok;
    }
    Status read_collection_block(const ValueSelector& selector,BulkRequest request,MutableByteView output,
                                 BulkResult& result,OperationBudget& budget) const noexcept {
        const auto* lease=active();
        if(!lease) return Status::Precondition;
        const auto& payload=*control_->payload;
        std::uint64_t id=0;
        const auto found=NativeData::locate_block(payload,selector,id,budget,selector.path.size(),lease->instance);
        if(found!=Status::Ok) return found;
        return NativeData::read_native_block(*NativeData::block_at(payload,id),request,output,result,budget);
    }
    Status write_collection_block(const ValueSelector& selector,BulkRequest request,ByteView input,
                                  OperationBudget& budget) noexcept {
        const auto* lease=writable();
        if(!lease) return Status::Precondition;
        if(request.count && control_->revision==(std::numeric_limits<std::uint64_t>::max)())
            return Status::LimitExceeded;
        auto& payload=*control_->payload;
        std::uint64_t id=0;
        const auto found=NativeData::locate_block(payload,selector,id,budget,selector.path.size(),lease->instance);
        if(found!=Status::Ok) return found;
        const auto status=NativeData::write_native_block(*NativeData::block_at(payload,id),request,input,budget);
        if(status==Status::Ok && request.count) ++control_->revision;
        return status;
    }
    // 활성 ReadWrite 대여를 통해 명시 map entry 삽입을 수행한다.
    Status insert_map(const ValueSelector& selector,const MapKey& key,const ValueInput& input,
                      OperationBudget& budget) noexcept {
        const auto* lease=writable();
        if(!lease) return Status::Precondition;
        if(control_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=NativeData::locate_instance(*control_->payload,selector,id,declared,budget,
            selector.path.size(),lease->instance);
        if(found!=Status::Ok) return found;
        const auto status=NativeData::write_map_value(*control_->payload,id,key,input,budget,true,true);
        if(status==Status::Ok) ++control_->revision;
        return status;
    }
    // ReadWrite 대여의 상대 경로에서 compound map entry를 삽입한다.
    // 대여 view 내부의 union에 대해서만 explicit branch write를 허용한다.
    Status union_active_member(const ValueSelector& selector,std::optional<MemberId>& out,
                               OperationBudget& budget) const noexcept {
        const auto* lease=active();if(!lease) return Status::Precondition;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=NativeData::locate_instance(*control_->payload,selector,id,declared,budget,
            selector.path.size(),lease->instance);
        if(found!=Status::Ok) return found;
        return NativeData::active_union_member(*control_->payload,id,out,budget);
    }
    Status write_union_branch(const ValueSelector& selector,MemberId member,
                              const ValueInput& discriminator,const ValueInput& input,
                              OperationBudget& budget) noexcept {
        const auto* lease=writable();if(!lease) return Status::Precondition;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=NativeData::locate_instance(*control_->payload,selector,id,declared,budget,
            selector.path.size(),lease->instance);
        if(found!=Status::Ok) return found;
        return NativeData::write_union_instance(*control_,id,member,discriminator,input,budget);
    }
    Status select_union(const ValueSelector& selector,const ValueInput& input,
                        OperationBudget& budget) noexcept {
        const auto* lease=writable();
        if(!lease) return Status::Precondition;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=NativeData::locate_instance(*control_->payload,selector,id,declared,budget,
            selector.path.size(),lease->instance);
        if(found!=Status::Ok) return found;
        return NativeData::select_union_instance(*control_,id,input,budget);
    }
    Status insert_map_child(const ValueSelector& selector,const MapKey& key,
                            OperationBudget& budget) noexcept {
        const auto* lease=writable();
        if(!lease) return Status::Precondition;
        if(control_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        std::uint64_t id=0;std::uint32_t declared=0;
        const auto found=NativeData::locate_instance(*control_->payload,selector,id,declared,budget,
            selector.path.size(),lease->instance);
        if(found!=Status::Ok) return found;
        return NativeData::insert_map_child_instance(*control_,id,key,budget);
    }
    // 대여 view의 optional을 상대 경로로 조회/생성한다. 읽기 대여는 생성 금지.
    Status optional_present(const ValueSelector& selector,bool& out,OperationBudget& budget) const noexcept {
        const auto* lease=active();if(!lease) return Status::Precondition;
        std::uint64_t parent=0;std::size_t slot=0;bool present=false;
        const auto status=NativeData::optional_slot(*control_->payload,lease->instance,selector,parent,slot,present,budget);
        if(status==Status::Ok) out=present;
        return status;
    }
    Status ensure_optional(const ValueSelector& selector,OperationBudget& budget) noexcept {
        const auto* lease=writable();if(!lease) return Status::Precondition;
        return NativeData::ensure_optional_instance(*control_,lease->instance,selector,budget);
    }
    Status clear(ClearMode mode,const ValueSelector& selector,OperationBudget& budget) noexcept {
        const auto* lease=writable();if(!lease) return Status::Precondition;
        return NativeData::clear_instance(*control_,lease->instance,mode,selector,budget);
    }
    Status erase(const ValueSelector& selector,OperationBudget& budget) noexcept {
        const auto* lease=writable();
        if(!lease) return Status::Precondition;
        if(control_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        if(!selector.path.empty()) {
            if(const auto* key=std::get_if<MapKey>(&selector.path.back())) {
                if(selector.path.size()>budget.remaining().depth) return Status::BudgetExceeded;
                std::uint64_t id=0;std::uint32_t declared=0;
                const auto found=NativeData::locate_instance(*control_->payload,selector,id,declared,budget,
                    selector.path.size()-1,lease->instance);
                if(found!=Status::Ok) return found;
                return NativeData::erase_map_value(*control_,id,*key,budget);
            }
        }
        auto& payload=*control_->payload;
        std::uint64_t parent=0;std::size_t slot=0;
        const auto found=NativeData::locate_member(payload,selector,parent,slot,budget,selector.path.size(),lease->instance);
        if(found!=Status::Ok) return found;
        const bool present=NativeData::record_at(payload,parent)->aggregate.fields[slot].value.has_value();
        const auto status=NativeData::erase_optional_field(payload,parent,slot,budget);
        if(status==Status::Ok && present) ++control_->revision;
        return status;
    }
private:
    friend class NativeData;
    friend class BindingDataReference;
    static bool same_token(const LoanToken& a,const LoanToken& b) noexcept {
        return a.storage_id==b.storage_id && a.view_id==b.view_id &&
            a.parent_view_id==b.parent_view_id && a.serial==b.serial && a.serial!=0;
    }
    const NativeData::LoanRecord* active() const noexcept {
        if(!NativeData::live(control_) || NativeData::callback_busy(control_) ||
           control_->active_stage_serial || control_->loans.empty() ||
           control_->active_leaf_serial!=token_.serial ||
           token_.storage_id!=control_->storage_id ||
           !same_token(control_->loans.back().token,token_) ||
           !NativeData::record_at(*control_->payload,control_->loans.back().instance)) return nullptr;
        return &control_->loans.back();
    }
    const NativeData::LoanRecord* writable() const noexcept {
        const auto* record=active();
        return record && record->mode==LoanMode::ReadWrite?record:nullptr;
    }
    // 소멸은 자신 및 하위 대여를 회수한다. 폐기된 핸들은 control만 유지.
    void release() noexcept {
        if(NativeData::live(control_) && token_.storage_id==control_->storage_id) {
            auto& loans=control_->loans;
            const auto* record=NativeData::find_loan(*control_,token_.view_id);
            if(record && same_token(record->token,token_)) {
                const auto index=static_cast<std::size_t>(record-loans.data());
                // 폐기된 view와 epoch 예약을 함께 회수한다. serial은 재사용하지 않는다.
                // pop 이후에는 이전 record 포인터를 사용하지 않는다.
                while(loans.size()>index) loans.pop_back();
                auto& reservations=control_->reservations;
                reservations.erase(std::remove_if(reservations.begin(),reservations.end(),
                    [&](const NativeData::MemberReservation& r){
                        return !NativeData::reservation_live(*control_,r.handle);
                    }),reservations.end());
                if(loans.empty()) control_->active_leaf_serial.reset();
                else control_->active_leaf_serial=loans.back().token.serial;
            }
        }
        control_.reset();token_={};
    }
    static Status mint(const std::shared_ptr<NativeData::StorageState>& control,std::uint64_t base,
                       std::uint64_t parent,const ValueSelector& selector,LoanMode mode,
                       LoanLease& out,OperationBudget& budget) noexcept {
        if(out.control_ || selector.path.empty()) return Status::Precondition;
        if(mode!=LoanMode::ReadOnly && mode!=LoanMode::ReadWrite) return Status::InvalidArgument;
        if(control->loans.size()>=control->limits.max_live_loans ||
           control->next_serial==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        std::uint64_t id=0;std::uint32_t declared=0;
        // 호출자의 view와 실제 base가 동일한 활성 경계인지 재확인한다.
        if(!NativeData::live(control) || NativeData::callback_busy(control) || control->active_stage_serial)
            return Status::Precondition;
        if(parent==0) {
            if(base!=1 || !control->loans.empty() || control->active_leaf_serial) return Status::Precondition;
        } else {
            if(control->loans.empty() || control->loans.back().token.view_id!=parent ||
               control->loans.back().instance!=base ||
               control->active_leaf_serial!=control->loans.back().token.serial ||
               (control->loans.back().mode==LoanMode::ReadOnly && mode==LoanMode::ReadWrite))
                return Status::Precondition;
        }
        const auto found=NativeData::locate_compound(*control->payload,base,selector,id,declared,budget);
        if(found!=Status::Ok) return found;
        const auto* target=NativeData::record_at(*control->payload,id);
        if(!target || id==base) return Status::Precondition;
        // parent chain은 flat registry의 실제 소유 관계로 검증한다.
        auto ancestor=target->parent_id;
        while(ancestor!=base) {
            const auto work=budget.charge(1,0,0);if(work!=Status::Ok) return work;
            const auto* record=NativeData::record_at(*control->payload,ancestor);
            if(!record || record->parent_id>=ancestor) return Status::Error;
            ancestor=record->parent_id;
        }
        const auto debit=budget.charge(1,1,sizeof(NativeData::LoanRecord));
        if(debit!=Status::Ok) return debit;
        try {
            auto& loans=control->loans;
            if(loans.size()==loans.capacity()) {
                const auto cap=loans.capacity();
                const auto max=(std::min)(loans.max_size(),control->limits.max_live_loans);
                if(cap>=max) return Status::LimitExceeded;
                const auto next=cap==0?std::size_t{1}:(cap>max-cap?max:cap*2);
                const auto charged=budget.charge(loans.size(),0,next*sizeof(NativeData::LoanRecord));
                if(charged!=Status::Ok) return charged;
                loans.reserve(next);
            }
            const auto serial=control->next_serial;
            const LoanToken token{control->storage_id,serial,parent,serial};
            loans.push_back({token,id,declared,mode});
            ++control->next_serial;
            control->active_leaf_serial=serial;
            out.control_=control;out.token_=token;
            return Status::Ok;
        } catch(const std::length_error&) {return Status::LimitExceeded;}
          catch(const std::bad_alloc&) {return Status::NoMemory;}
          catch(...) {return Status::Error;}
    }
    std::shared_ptr<NativeData::StorageState> control_;
    LoanToken token_{};
};

inline Status NativeData::loan(const ValueSelector& selector,LoanLease& out,OperationBudget& budget) noexcept {
    return loan(selector,LoanMode::ReadWrite,out,budget);
}
inline Status NativeData::loan(const ValueSelector& selector,LoanMode mode,LoanLease& out,
                               OperationBudget& budget) noexcept {
    if(!available(state_)) return Status::Precondition;
    return LoanLease::mint(state_,1,0,selector,mode,out,budget);
}
inline Status NativeData::return_loan(LoanLease& child) noexcept {
    if(!live(state_) || callback_busy(state_) || child.control_!=state_ ||
       child.token_.parent_view_id!=0 || !child.active()) return Status::Precondition;
    child.release();return Status::Ok;
}

/**
 * @brief 동일 NativeData owner의 비공개 수정 후보.
 * @note 첫 실행 범위는 기존 구현된 scalar/text/structure/typed collection이다.
 *       Edit는 Open, Decode는 신뢰된 DynamicDecoder가 seal한 Verified에서만 commit.
 *       후보 전체 복제는 초기 구현 상세이며 affected-container journal은 미완료.
 */
class StagedWrite final {
public:
    StagedWrite() noexcept=default;
    StagedWrite(const StagedWrite&)=delete;
    StagedWrite& operator=(const StagedWrite&)=delete;
    StagedWrite(StagedWrite&& other) noexcept
        : control_(std::move(other.control_)),serial_(other.serial_),revision_(other.revision_),
          purpose_(other.purpose_),phase_(other.phase_),fresh_collection_(other.fresh_collection_) {other.phase_=Phase::Aborted;}
    StagedWrite& operator=(StagedWrite&& other) noexcept {
        if(this!=&other) {
            abort();control_=std::move(other.control_);serial_=other.serial_;revision_=other.revision_;
            purpose_=other.purpose_;phase_=other.phase_;fresh_collection_=other.fresh_collection_;other.phase_=Phase::Aborted;
        }
        return *this;
    }
    ~StagedWrite() noexcept {abort();}

    // stage의 미발행 후보만 변경한다. 유효 범위 실패는 값에 영향을 주지 않는다.
    Status write_bitmask_flag(std::uint64_t instance,const ValueSelector& path,std::uint32_t position,
                              bool enabled,OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        return NativeData::set_mask_flag(*control_->staged_payload,instance,path,position,enabled,budget);
    }
    Status write_bitfield(std::uint64_t instance,std::uint32_t position,const ValueInput& input,
                          OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        return NativeData::write_bitfield_at(*control_->staged_payload,instance,position,input,budget);
    }
    Status write_root_value(const ValueInput& input,OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        auto& payload=*control_->staged_payload;
        if(NativeData::record_at(payload,1) || NativeData::block_at(payload,1)) return Status::Unsupported;
        return NativeData::write_value(payload,input,budget);
    }
    Status root_instance(std::uint64_t& out) const noexcept {
        if(!open()) return Status::Precondition;
        const auto& p=*control_->staged_payload;
        if(!NativeData::record_at(p,1) && !NativeData::block_at(p,1)) return Status::Unsupported;
        out=1;return Status::Ok;
    }
    Status write_slot(std::uint64_t instance,LayoutAddress address,const ValueInput& input,
                      OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        auto& p=*control_->staged_payload;
        auto* record=NativeData::record_at(p,instance);
        if(!record) return Status::NotFound;
        if(!NativeData::matches_slot(p,*record,address)) return Status::InvalidArgument;
        const auto debit=budget.charge(1,1,0);
        if(debit!=Status::Ok) return debit;
        return NativeData::write_field(p,*record,address.slot,input,budget);
    }
    // Edit stage의 의도는 현재 후보의 shape를 다시 검사한다. Decode에는 별도 권한만 허용.
    Status apply(const WriteIntent& intent,const ValueInput& input,OperationBudget& budget) noexcept {
        if(!open() || purpose_!=Purpose::Edit) return Status::Precondition;
        std::size_t slot=0;
        const auto checked=NativeData::validate_intent(*control_,*control_->staged_payload,intent,budget,slot);
        if(checked!=Status::Ok) return checked;
        if(intent.kind==WriteIntentKind::UnionSelect)
            return select_union(intent.parent_instance_id,input,budget);
        return NativeData::apply_scalar_intent(*control_->staged_payload,intent,input,budget,slot);
    }
    // stage 내부에서 discriminator와 branch를 원자적 후보로 전환한다.
    // 선택과 명시 값을 하나의 stage 연산으로 처리한다. 실패는 후보 발행을 금지한다.
    Status write_union_branch(std::uint64_t instance,MemberId member,const ValueInput& discriminator,
                              const ValueInput& input,OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        const auto status=NativeData::write_union_candidate(*control_->staged_payload,instance,member,
            discriminator,input,control_->limits.max_live_instances,control_->account,budget);
        if(status!=Status::Ok) control_->stage_poisoned=true;
        return status;
    }
    Status select_union(std::uint64_t instance,const ValueInput& input,OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        const auto status=NativeData::select_union_candidate(*control_->staged_payload,instance,&input,
            control_->limits.max_live_instances,control_->account,budget,false,true);
        if(status!=Status::Ok) control_->stage_poisoned=true;
        return status;
    }
    Status write_union_scalar(std::uint64_t instance,LayoutAddress address,const ValueInput& input,
                              OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        const auto* record=NativeData::record_at(*control_->staged_payload,instance);
        if(!record || !record->choice) return Status::Unsupported;
        return write_slot(instance,address,input,budget);
    }
    // 존재하는 자식은 동일 ID, 부재 optional compound는 candidate에만 생성한다.
    Status prepare_child(std::uint64_t parent,LayoutAddress address,std::uint64_t& out,
                         OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        auto& p=*control_->staged_payload;
        auto* record=NativeData::record_at(p,parent);
        if(!record) return Status::NotFound;
        if(!NativeData::matches_slot(p,*record,address)) return Status::InvalidArgument;
        const auto debit=budget.charge(1,1,0);
        if(debit!=Status::Ok) return debit;
        if(record->choice && record->choice->active!=address.slot) return Status::NotFound;
        auto& field=record->aggregate.fields[address.slot];
        if(!field.value) {
            const auto status=NativeData::create_optional_child(p,parent,address.slot,
                control_->limits.max_live_instances,control_->account,budget,out);
            if(status!=Status::Ok) control_->stage_poisoned=true;
            return status;
        }
        const auto* child=std::get_if<NativeData::ChildInstance>(&*field.value);
        if(!child) return Status::Unsupported;
        out=child->id;return Status::Ok;
    }
    // 선택한 구조체 자식의 실제 candidate 소유권과 layout node를 검증한다.
    // 선언 node가 일치하고 호출자가 허용할 때만 기존 prepare_child로 부재 optional을 생성한다.
    // create_if_absent=false는 중간 경로 탐색용이며 부재를 NotFound로 반환한다.
    // 생성 뒤 검증에 실패하면 해당 stage는 발행할 수 없으며 out은 유지한다.
    Status prepare_structure_child(std::uint64_t parent,LayoutAddress address,std::uint32_t expected_node,
                                   std::uint64_t& out,OperationBudget& budget,bool create_if_absent=true) noexcept {
        std::optional<std::uint64_t> existing;
        auto status=inspect_structure_child(parent,address,expected_node,false,budget,existing);
        if(status!=Status::Ok)return status;
        if(existing){out=*existing;return Status::Ok;}
        if(!create_if_absent)return Status::NotFound;
        std::uint64_t id=0;
        status=prepare_child(parent,address,id,budget);
        if(status!=Status::Ok)return status;
        // optional 생성 시 record 주소가 이동할 수 있으므로 실제 자식을 다시 확인한다.
        const auto* child=NativeData::record_at(*control_->staged_payload,id);
        if(!child || id<=parent || child->parent_id!=parent || child->node!=expected_node) {
            control_->stage_poisoned=true;
            return Status::Error;
        }
        out=id;return Status::Ok;
    }
    // stage에서도 optional scalar/compound에 동일 초기화 정책을 적용한다.
    Status ensure_optional(std::uint64_t parent,LayoutAddress address,OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        auto& payload=*control_->staged_payload;
        const auto* record=NativeData::record_at(payload,parent);
        if(!record) return Status::NotFound;
        if(!NativeData::matches_slot(payload,*record,address)) return Status::InvalidArgument;
        const auto status=NativeData::ensure_optional_candidate(payload,parent,address.slot,
            control_->limits.max_live_instances,control_->account,budget);
        if(status!=Status::Ok) control_->stage_poisoned=true;
        return status;
    }
    // Clear 실패 후보는 commit할 수 없다.
    Status clear(ClearMode mode,const ValueSelector& selector,OperationBudget& budget) noexcept {
        if(!open() || purpose_!=Purpose::Edit) return Status::Precondition;
        const auto status=NativeData::clear_candidate(*control_->staged_payload,1,mode,selector,
            control_->limits.max_live_instances,control_->account,budget);
        if(status!=Status::Ok) control_->stage_poisoned=true;
        return status;
    }
    Status clear_optional(std::uint64_t parent,LayoutAddress address,OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        auto& p=*control_->staged_payload;
        auto* record=NativeData::record_at(p,parent);
        if(!record) return Status::NotFound;
        if(!NativeData::matches_slot(p,*record,address)) return Status::InvalidArgument;
        return NativeData::erase_optional_field(p,parent,address.slot,budget);
    }
    // 명시된 optional 구조체 자식만 제거한다. 부재를 생성하거나 기본값으로 바꾸지 않는다.
    // stage 내 실제 child 출처 검증 후 기존 subtree reclaim 경로를 사용한다.
    Status clear_structure_child(std::uint64_t parent,LayoutAddress address,std::uint32_t expected_node,
                                 OperationBudget& budget) noexcept {
        std::optional<std::uint64_t> existing;
        const auto status=inspect_structure_child(parent,address,expected_node,true,budget,existing);
        if(status!=Status::Ok)return status;
        if(!existing)return Status::Ok;
        return clear_optional(parent,address,budget);
    }

    Status prepare_collection(std::uint64_t instance,std::size_t count,OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        auto& payload=*control_->staged_payload;
        if(auto* block=NativeData::block_at(payload,instance)) {
            if(fresh_collection_) return block->prepare_decode_extent(count,budget);
            if(block->size()==count) return budget.charge(1,0,0);
            return block->resize(count,budget);
        }
        auto* record=NativeData::record_at(payload,instance);
        if(record && record->text) {
            if(fresh_collection_) {
                // 빈 owner 문자열 slot만 준비한다. wire가 전부 채우므로 alias default 불필요.
                return NativeData::rebuild_text(payload,*record,count,[](std::size_t,auto& view){
                    view={};return Status::Ok;
                },budget);
            }
            if(record->text->size()==count) return budget.charge(1,0,0);
            return NativeData::resize_text(payload,*record,count,budget);
        }
        if(!record || !record->elements) return Status::NotFound;
        if(record->elements->size()==count) return budget.charge(1,0,0);
        const auto status=NativeData::resize_elements(payload,instance,count,
            control_->limits.max_live_instances,control_->account,budget,fresh_collection_);
        if(status!=Status::Ok) control_->stage_poisoned=true;
        return status;
    }
    // 미발행 compound map entry를 준비한다. 실패한 stage는 발행 금지.
    Status prepare_map_entry(std::uint64_t instance,const MapKey& key,std::uint64_t& out,
                             OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        const auto status=NativeData::prepare_map_child(*control_->staged_payload,instance,key,
            control_->limits.max_live_instances,control_->account,budget,out);
        if(status!=Status::Ok) control_->stage_poisoned=true;
        return status;
    }
    // stage 내부의 scalar map upsert; decoder duplicate 정책은 별도 wire에서 검사.
    Status write_map_scalar(std::uint64_t instance,const MapKey& key,const ValueInput& input,
                            OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        return NativeData::write_map_value(*control_->staged_payload,instance,key,input,budget,true);
    }
    // stage candidate의 현재 child ID만 제공. abort/poison/commit 이후 사용 불가.
    Status collection_child(std::uint64_t instance,std::size_t index,std::uint64_t& out,
                            OperationBudget& budget) const noexcept {
        if(!open()) return Status::Precondition;
        return NativeData::lookup_collection_child(*control_->staged_payload,instance,index,out,budget);
    }
    Status write_collection_value(std::uint64_t instance,std::uint64_t index,const ValueInput& input,
                                  OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        return NativeData::write_collection_element(*control_->staged_payload,instance,index,input,budget);
    }
    Status write_collection_block(std::uint64_t instance,BulkRequest request,ByteView input,
                                  OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        auto* block=NativeData::block_at(*control_->staged_payload,instance);
        if(!block) return Status::NotFound;
        return block->write_block(request,input,budget);
    }
    // 신뢰된 동기 fill. callback 도중 stage/root 재진입은 금지한다.
    // 실패 또는 revoke 시 후보는 commit 불가. root payload에는 쓰지 않는다.
    Status fill_collection_block(std::uint64_t instance,BulkRequest request,void* context,
                                 FillBlockFn fill,OperationBudget& budget) noexcept {
        if(!open()) return Status::Precondition;
        if(!fill) return Status::InvalidArgument;
        auto control=control_;
        auto candidate=control->staged_payload;
        auto* block=NativeData::block_at(*candidate,instance);
        if(!block) return Status::NotFound;
        const auto serial=serial_;
        const auto revision=revision_;
        control->callback_active=true;
        ++control->scoped_access_count;
        const auto status=block->fill_block(request,context,fill,budget);
        control->callback_active=false;
        --control->scoped_access_count;
        // callback 후 this에 의존하지 않는다. stage 파기/abort는 방어적으로 허용.
        if(!control->root_alive || control->active_stage_serial!=serial ||
           control->revision!=revision || control->staged_payload!=candidate) return Status::Precondition;
        if(status!=Status::Ok) control->stage_poisoned=true;
        return status;
    }
    // 명시 검증은 누적 budget을 사용한다. 성공 이후 mutation을 금지하고 commit만 허용.
    Status verify(OperationBudget& budget) noexcept {
        return verify_stage(Purpose::Edit,budget);
    }
    Status commit_checked(OperationBudget& budget) noexcept {
        const auto status=verify(budget);return status==Status::Ok?commit():status;
    }
    // 발행 전 재검사. swap/reset은 할당하지 않으며 root storage ID는 유지한다.
    Status commit() noexcept {
        if(!authority() || control_->stage_poisoned || NativeData::callback_busy(control_))
            return Status::Precondition;
        if((purpose_==Purpose::Edit && phase_!=Phase::Open && phase_!=Phase::Verified) ||
           (purpose_==Purpose::Decode && phase_!=Phase::Verified)) return Status::Precondition;
        if(control_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
        control_->payload.swap(control_->staged_payload);
        ++control_->revision;
        control_->staged_payload.reset();
        control_->active_stage_serial.reset();
        control_->stage_poisoned=false;
        phase_=Phase::Committed;
        control_.reset();
        return Status::Ok;
    }
    // 본 stage만 해제한다. 이미 회수된 stage는 다른 authority에 영향을 주지 않는다.
    void abort() noexcept {
        if(control_ && control_->active_stage_serial==serial_) {
            control_->staged_payload.reset();
            control_->active_stage_serial.reset();
            control_->stage_poisoned=false;
        }
        control_.reset();
        phase_=Phase::Aborted;
    }
private:
    friend class NativeData;
    friend class DynamicDecoder;
    friend class GraphReader;
    // Decode 목적의 Map은 기존 target entries를 먼저 후보에서 제거하고
    // 모든 새 key를 unique insert한다. 일반 Edit의 upsert 경로와 구별.
    Status reset_map_for_decode(std::uint64_t instance,OperationBudget& budget) noexcept {
        if(!open() || purpose_!=Purpose::Decode) return Status::Precondition;
        const auto status=NativeData::clear_map(*control_->staged_payload,instance,budget);
        if(status!=Status::Ok) control_->stage_poisoned=true;
        return status;
    }
    Status insert_map_scalar_for_decode(std::uint64_t instance,const MapKey& key,
                                        const ValueInput& input,OperationBudget& budget) noexcept {
        if(!open() || purpose_!=Purpose::Decode) return Status::Precondition;
        const auto status=NativeData::write_map_value(*control_->staged_payload,instance,key,input,budget,true,true);
        if(status!=Status::Ok) control_->stage_poisoned=true;
        return status;
    }
    Status insert_map_child_for_decode(std::uint64_t instance,const MapKey& key,
                                       std::uint64_t& out,OperationBudget& budget) noexcept {
        if(!open() || purpose_!=Purpose::Decode) return Status::Precondition;
        const auto status=NativeData::prepare_map_child(*control_->staged_payload,instance,key,
            control_->limits.max_live_instances,control_->account,budget,out,false,true);
        if(status!=Status::Ok) control_->stage_poisoned=true;
        return status;
    }
    // decoder는 명시 scalar branch를 읽을 예정이므로 Unknown default를 먼저
    // 합성할 필요가 없다. compound subtree는 기존 정상 생성 경로를 유지한다.
    Status select_union_for_decode(std::uint64_t instance,const ValueInput& input,
                                  std::optional<MemberId>& out,OperationBudget& budget) noexcept {
        if(!open() || purpose_!=Purpose::Decode) return Status::Precondition;
        auto& p=*control_->staged_payload;
        // 공통 선택 함수가 discriminator 검증과 branch 탐색을 한 번 수행한다.
        // scalar branch만 default를 생략하고 compound 초기화 정책은 그대로 유지.
        const auto status=NativeData::select_union_candidate(p,instance,&input,control_->limits.max_live_instances,
            control_->account,budget,false,true,true);
        if(status!=Status::Ok) {control_->stage_poisoned=true;return status;}
        return NativeData::active_union_member(p,instance,out,budget);
    }
    // 읽기/제거를 포함한 Edit candidate의 실제 구조체 자식 출처를 공통 검사한다.
    // 부재 optional은 값 생성 없이 표현하며 필수 자식 부재/잘못된 소유권은 후보 결함이다.
    Status inspect_structure_child(std::uint64_t parent,LayoutAddress address,std::uint32_t expected_node,
                                   bool require_optional,OperationBudget& budget,
                                   std::optional<std::uint64_t>& out) noexcept {
        if(!open() || purpose_!=Purpose::Edit)return Status::Precondition;
        const auto& payload=*control_->staged_payload;
        const auto* record=NativeData::record_at(payload,parent);
        if(!record)return Status::NotFound;
        if(!NativeData::matches_slot(payload,*record,address) ||
           address.slot>=record->aggregate.fields.size())return Status::InvalidArgument;
        if(record->choice || record->bits)return Status::Unsupported;
        const auto& field=record->aggregate.fields[address.slot];
        if(field.resolved_node!=expected_node ||
           binding_kind(NativeData::field_spec(payload,field))!=Kind::Structure)return Status::InvalidArgument;
        const bool optional=NativeData::record_slots(payload,*record)[address.slot].optional;
        if(require_optional && !optional)return Status::Precondition;
        const auto debit=budget.charge(1,1,0);if(debit!=Status::Ok)return debit;
        if(!field.value){
            if(!optional){control_->stage_poisoned=true;return Status::Error;}
            out.reset();return Status::Ok;
        }
        const auto* location=std::get_if<NativeData::ChildInstance>(&*field.value);
        const auto* child=location?NativeData::record_at(payload,location->id):nullptr;
        if(!child || location->id<=parent || child->parent_id!=parent || child->node!=expected_node){
            control_->stage_poisoned=true;return Status::Error;
        }
        out=location->id;return Status::Ok;
    }

    enum class Purpose {Edit,Decode};
    // poison은 StorageState::stage_poisoned의 단일 권한 상태로 관리한다.
    enum class Phase {Open,Verified,Committed,Aborted};
    bool authority() const noexcept {
        return NativeData::live(control_) && control_->active_stage_serial==serial_ &&
            control_->revision==revision_ && control_->staged_payload && !control_->active_leaf_serial;
    }
    bool open() const noexcept {
        return authority() && phase_==Phase::Open && !control_->stage_poisoned &&
            !NativeData::callback_busy(control_);
    }
    // Edit verify와 Decode seal은 동일 구조 검증/poison 경계를 공유한다.
    Status verify_stage(Purpose expected,OperationBudget& budget) noexcept {
        if(!open() || purpose_!=expected) return Status::Precondition;
        const auto status=NativeData::validate_candidate(*control_,budget);
        if(status!=Status::Ok) {control_->stage_poisoned=true;return status;}
        phase_=Phase::Verified;return Status::Ok;
    }
    Status seal_verified_decode(OperationBudget& budget) noexcept {
        return verify_stage(Purpose::Decode,budget);
    }
    std::shared_ptr<NativeData::StorageState> control_;
    std::uint64_t serial_=0,revision_=0;
    Purpose purpose_=Purpose::Edit;
    Phase phase_=Phase::Aborted;
    // decode 전용 신규 collection shape에서만 default 없는 extent 준비를 허용.
    bool fresh_collection_=false;
};

inline Status NativeData::begin_stage(const ValueLayout& expected,StagedWrite& out,
                                      OperationBudget& budget,bool decode,
                                      std::optional<std::size_t> replacement_count,
                                      const ValueInput* replacement_leaf,bool exact_aggregate) noexcept {
    if(!available(state_) || out.control_) return Status::Precondition;
    if((replacement_count || replacement_leaf || exact_aggregate) && !decode) return Status::InvalidArgument;
    if(!expected || expected.state_!=state_->payload->layout.state_) return Status::InvalidArgument;
    if(state_->next_serial==(std::numeric_limits<std::uint64_t>::max)() ||
       state_->revision==(std::numeric_limits<std::uint64_t>::max)()) return Status::LimitExceeded;
    std::shared_ptr<PayloadState> candidate;
    bool fresh_collection=false;
    const auto status=prepare_payload_candidate(*state_,budget,candidate,replacement_count,replacement_leaf,
        exact_aggregate,&fresh_collection);
    if(status!=Status::Ok) return replacement_leaf && status==Status::InvalidArgument?Status::Malformed:status;
    const auto serial=state_->next_serial++;
    state_->staged_payload=std::move(candidate);
    state_->active_stage_serial=serial;
    state_->stage_poisoned=false;
    out.control_=state_;out.serial_=serial;out.revision_=state_->revision;
    out.purpose_=decode?StagedWrite::Purpose::Decode:StagedWrite::Purpose::Edit;
    out.phase_=StagedWrite::Phase::Open;out.fresh_collection_=fresh_collection;
    return Status::Ok;
}
inline Status NativeData::begin_write(const ValueLayout& expected,StagedWrite& out,OperationBudget& budget) noexcept {
    return begin_stage(expected,out,budget,false);
}
inline Status NativeData::begin_decode(const ValueLayout& expected,StagedWrite& out,OperationBudget& budget) noexcept {
    return begin_stage(expected,out,budget,true,{},nullptr,true);
}
inline Status NativeData::begin_decode_collection(const ValueLayout& expected,std::size_t count,
                                                   StagedWrite& out,OperationBudget& budget) noexcept {
    return begin_stage(expected,out,budget,true,count);
}
inline Status NativeData::begin_decode_leaf(const ValueLayout& expected,const ValueInput& value,
                                            StagedWrite& out,OperationBudget& budget) noexcept {
    return begin_stage(expected,out,budget,true,{},&value);
}

inline Status NativeData::bind_read(const ValueLayout& expected,ConstBoundAccess& out) const noexcept {
    if (!available(state_)) return Status::Precondition;
    if (!expected || expected.state_!=state_->payload->layout.state_) return Status::InvalidArgument;
    ConstBoundAccess next;
    next.control_=state_;
    next.layout_id_=expected.identity();
    next.revision_=state_->revision;
    out=std::move(next);
    return Status::Ok;
}
// DAT의 내부 공통 key 변환 entry; NativeData와 동일 검증 경로를 사용한다.
inline Status validate_map_key(const TypeRef& type,const MapKey& key,OperationBudget& budget) noexcept {
    return NativeData::validate_map_key(type,key,budget);
}
inline Status parse_map_key(const TypeRef& type,std::string_view text,OperationBudget& budget,MapKey& out) noexcept {
    return NativeData::parse_map_key(type,text,budget,out);
}
inline Status format_map_key(const TypeRef& type,const MapKey& key,OperationBudget& budget,std::string& out) noexcept {
    return NativeData::format_map_key(type,key,budget,out);
}
} // namespace dds::xtypes::detail
