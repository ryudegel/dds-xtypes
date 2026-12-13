# Claude A — DynamicData / Loan / 메모리·예외 안전성

## 제한형 독립 리뷰 요청

기준: ryudegel/dds-xtypes, xtypes-redesign-r2-1-impl-wire, commit `fbb717b409a18e82e2a1084d59729aac79108b22`. dds-cdr pin `f9363e7a68124da5746da2ca1a2cc6383116c353`. C++17, Windows/Linux, DDS-XTypes 1.3. 이 파일 하나의 설계·기존 코드 대조만 수행. 전체 저장소/ZIP/컴파일/시험/수정 불필요. 선정 함수와 선언만 포함하며 생략된 의존 코드가 있음. 근거 부족은 명시하고 필요한 파일/함수만 추가 요청.

1. typed collection과 StructureScalarSample의 root 소멸/move/loan 반환 규칙 차이와 목표 root revoke 계약을 대조. 기존 preview 의도와 신규 설계 결함을 구분.
2. old allocation + candidate + pinned lease, allocator rebind, reserve/release 및 예외 안전성 검토.
3. StagedWrite poison/commit/abort, nonempty loan output, stale revision, cross-owner 권한의 최소 개선 설계.
4. 64KiB 이상 typed block에서 불필요한 per-element allocation/복사/lock 없이 기존 코드 활용 가능성.

결과는 중요한 5~8건 중심으로 P0~P3, 실제 파일/함수, 증거와 발생 조건, 최소 수정, 검증 방법, 판정(GO/CONDITIONAL GO/NO-GO). 확정 기존 결함 / 기존 preview와 목표 차이 / 신규 구현 위험 / 근거 부족을 구분. 전체 표준·ABI·성능 및 D1 통과 판정 금지.

## 1. 목표 설계 원문

### design/r2/contracts/COMMON.hpp — L29–45 (발췌)

Blob `4d434276516e6ee12f8926dd630feba862e6bcd4`. 설계 후보 원문. 제품 구현이 아님.

````cpp
class OperationBudget final {
public:
    explicit OperationBudget(Limits, DiagnosticSink = {nullptr}) noexcept;
    OperationBudget(const OperationBudget&) = delete;
    OperationBudget& operator=(const OperationBudget&) = delete;
    // All three counters are checked before any debit; failed charge changes none.
    // Successful debit is not refunded by stream/data rollback.
    Status charge(std::size_t steps, std::size_t items, std::size_t bytes) noexcept;
    Status enter() noexcept;
    void leave() noexcept;
    Limits remaining() const noexcept; // depth = remaining semantic nesting slots
    void record_failure(const ErrorContext&) noexcept; // first causal TERMINAL failure only; recovered alternatives are not errors
private:
    Limits remaining_;
    DiagnosticSink diagnostic_; bool failure_recorded_ = false;
    std::size_t active_depth_ = 0;
};
````

### design/r2/contracts/DAT.hpp — L79–115 (발췌)

Blob `51ad55534306cb22d14a233111373b86baac4abc`. 설계 후보 원문. 제품 구현이 아님.

````cpp
class LoanLease final {
public:
    LoanLease() noexcept = default;
    LoanLease(LoanLease&&) noexcept;
    LoanLease& operator=(LoanLease&&) noexcept;
    ~LoanLease() noexcept;
    LoanLease(const LoanLease&) = delete;
    LoanLease& operator=(const LoanLease&) = delete;
    Status read(const ValueSelector&, ValueInput&, OperationBudget&) const noexcept;
    Status write(const ValueSelector&, const ValueInput&, OperationBudget&) noexcept;
    Status loan(const ValueSelector&, LoanLease&, OperationBudget&) noexcept;
    Status loan(const ValueSelector&, LoanMode, LoanLease&, OperationBudget&) noexcept; // internal explicit permission; old entry mapping pending S05
    Status return_loan(LoanLease&) noexcept;
    Status member_by_index(std::uint64_t, MemberLookupMode, OperationBudget&, DataMemberHandle&) noexcept;
    Status member_by_name(std::string_view, MemberLookupMode, OperationBudget&, DataMemberHandle&) noexcept;
    Status describe_member(const DataMemberHandle&, OperationBudget&, RuntimeMemberInfo&) const noexcept;
    Status resolve_member(const DataMemberHandle&, OperationBudget&, ValueSelector&) const noexcept;
    Status write_member(const DataMemberHandle&, const ValueInput&, OperationBudget&) noexcept;
    Status read_complex_copy(const ValueSelector&, OperationBudget&, NativeData&) const noexcept;
    Status write_complex_copy(const ValueSelector&, const NativeData&, OperationBudget&) noexcept;
    Status read_collection_as(const ValueSelector&, Kind, OperationBudget&, std::vector<ValueInput>&) const noexcept;
    Status replace_collection(const ValueSelector&, const std::vector<ValueInput>&, OperationBudget&) noexcept;
    Status clear(ClearMode, const ValueSelector&, OperationBudget&) noexcept;
    Status item_count(const ValueSelector&, std::size_t&, OperationBudget&) const noexcept;
    Status clone(OperationBudget&, NativeData&) const noexcept;
    Status view_type(TypeRef&) const noexcept; // active valid loan; no raw owner access
private:
    friend class NativeData;
    friend class ConstBoundAccess;
    friend class StagedWrite;
    // One root value/account; implementation owns allocator, bounded records/free-list,
    // address generations, root lifetime, one active loan chain and one stage gate.
    // No DDS sample cache, history, reader loan, or global owner registry.
    struct StorageState;
    std::shared_ptr<StorageState> pin_;
    ValueAddress address_{}; LoanToken token_{};
};
````

### design/r2/contracts/DAT.hpp — L180–209 (발췌)

Blob `51ad55534306cb22d14a233111373b86baac4abc`. 설계 후보 원문. 제품 구현이 아님.

````cpp
class StagedWrite final {
public:
    StagedWrite() noexcept = default;
    StagedWrite(StagedWrite&&) noexcept;
    StagedWrite& operator=(StagedWrite&&) noexcept;
    ~StagedWrite() noexcept;
    Status write_root_value(const ValueInput&, OperationBudget&) noexcept;
    Status write_slot(std::uint64_t instance_id, LayoutAddress, const ValueInput&, OperationBudget&) noexcept;
    Status write_union_scalar(std::uint64_t instance_id, LayoutAddress, const ValueInput&, OperationBudget&) noexcept; // already selected branch
    Status apply(const WriteIntent&, const ValueInput&, OperationBudget&) noexcept;
    Status root_instance(std::uint64_t&) const noexcept;
    Status prepare_child(std::uint64_t parent, LayoutAddress, std::uint64_t&, OperationBudget&) noexcept;
    Status clear_optional(std::uint64_t parent, LayoutAddress, OperationBudget&) noexcept;
    Status prepare_collection(std::uint64_t instance, std::size_t count, OperationBudget&) noexcept;
    Status collection_child(std::uint64_t instance, std::size_t index, std::uint64_t&, OperationBudget&) const noexcept;
    Status write_collection_value(std::uint64_t instance, std::uint64_t index, const ValueInput&, OperationBudget&) noexcept;
    Status write_collection_block(std::uint64_t instance, BulkRequest, ByteView, OperationBudget&) noexcept; // native typed copy, not CDR
    Status prepare_map_entry(std::uint64_t instance, const MapKey&, std::uint64_t&, OperationBudget&) noexcept; // compound only
    Status write_map_scalar(std::uint64_t instance, const MapKey&, const ValueInput&, OperationBudget&) noexcept;
    Status select_union(std::uint64_t instance, const ValueInput&, OperationBudget&) noexcept;
    Status commit() noexcept;
    void abort() noexcept;
private:
    friend class NativeData;
    enum class Phase { Open, Poisoned, Committed, Aborted };
    // Affected-container candidates and journal share target allocator account.
    // Commit is prevalidated and nonthrowing, not a second whole-sample store.
    struct State;
    std::unique_ptr<State> state_;
};
````

### design/r2_1/implementation/COMPOSITE_DATA_DETAIL.ko.md — L147–163 (발췌)

Blob `e4e7c8a129c3f2602d838f675af3c41fb84483c2`. 설계 후보 원문. 제품 구현이 아님.

````text
## 7. R2.1 선언 동기화와 구현 전 세부 계약 (2026-12-13)

DAT.hpp 및 CONTRACTS.md의 DAT 본문을 동일하게 갱신했다. 이 선언은 설계 전용이며 ABI/제품 컴파일을 의미하지 않는다. 기존 함수는 보존하고 내부 LoanMode 및 scalar collection/map 접근을 추가했다. DYN의 기존 collection_child/map_entry/prepare_map_entry는 복합 타입에서만 사용하며 primitive에 phantom instance ID를 발급하지 않는다. DYN binding/IR의 scalar-vs-compound 분기는 다음 상세 배치에서 동기화한다.

| 내부 표현 | 구체 계약 |
|---|---|
| AddressKind/ValueAddress | Root, MemberSlot, CollectionIndex, MapEntry(serial), UnionBranch, Discriminator 구분. selector는 uint64, layout slot narrowing은 검증 이후. storage_id 및 compound instance_id + selector kind/value + epoch로 검증. |
| StorageState | 한 NativeData root의 layout/identity/revision, 같은 SampleStorageAllocator account, compound records/free-list, bounded loan/reservation 및 stage gate. opaque는 선언 경계이며 객체마다 추가 PIMPL 할당을 강제하지 않는다. |
| TypedBlock | 실제 원소형(T), bool은 0/1 octet, native width 및 endian과 CDR wire 표현 구분. 동일 계정의 연속 저장소. scalar collection에는 per-element object/ID 없음. |
| Address generation | root 교체는 전역 address epoch, slot/union/optional은 해당 scope epoch, map은 non-reused entry serial. sequence는 동질적인 epoch의 index 구간(run)으로 suffix invalidation 표현, append는 새 epoch; erase/shrink 이후 재사용 index는 새 epoch. 구간 분할/병합 및 quota를 prepare에 포함, cap에서 실패 시 이전 상태 유지. per-element generation 배열 강제 금지. |
| Stage | Open→Poisoned/Committed/Aborted; 첫 실패 후 commit 금지. one stage per owner; destructor abort, no callback/allocate at commit. journal은 변경 컨테이너의 후보, ID/generation/revision 계획, no-throw publish actions. |
| Budget failure | 기존 SampleStorageAllocator의 length_error와 bad_array_new_length를 오류 문자열로 분류하지 않음. allocator 내부 typed limit signal(기존 catch 호환 보존) 또는 explicit reserve result를 구현 전 선택; allocation failure와 size overflow 구분. |

Bulk internal draft는 native typed **copy**만 의미한다. Kind가 요청과 정확히 일치할 때에만 사용, width/count/capacity/alignment 및 overflow 검증, bool canonical 확인, input/output alias 안전, output unchanged on error. ByteView의 byte storage를 T*로 임의 cast하지 않고 memcpy 또는 정렬된 typed access를 사용한다. 실제 zero-copy callback/borrow는 별도 계약 및 Core pin 검증 후 허용. 기존 public read_bulk(ValueInput*)는 유지. write_collection_block은 stage candidate만 변경. map scalar 접근은 key와 value 출력 모두 준비 후 publish; compound access는 child ID를 반환한다. 문자열 bulk 경로 및 Float128 host conversion은 아직 미확정. LoanMode 없는 기존 진입점의 public mapping은 S05에서 확정하며 read-only 권한 승격 금지. 

추가 시험 후보 DAT-R21-10: UINT32_MAX 초과 selector truncation/epoch wrap; 11: scalar collection/map에서 instance 수 증가 없음, suffix epoch/재삽입; 12: typed copy alignment/width/count/boolean/alias 및 출력 보존; 13: poisoned stage와 quota/account 실패. 컴파일/시험 없음. 기존 제품 소스, allocator 구현 및 고정 Core 변경 없음. 독립 리뷰, DYN 연동 선언 및 전체 생성 도식 갱신 남음.

````

### design/r2_1/implementation/RESOURCE_FAILURE_CONTRACT.ko.md — L62–86 (발췌)

Blob `c9d4eac1401443eb4d4665a872755877d969faf1`. 설계 후보 원문. 제품 구현이 아님.

````text
## 3. Allocation and peak ownership

실제 SampleStorageAllocator<T>는 allocator rebind가 shared SampleStorageByteBudget를 공유, allocate(count*sizeof(T)) 전에 CAS reserve, allocation exception에서 release, deallocate 시 실제 capacity refund. std::length_error는 byte cap, std::bad_array_new_length는 arithmetic count overflow. replace_sample_storage는 동일 allocator candidate와 swap. 이 구현은 payload capacity를 제한하고 allocator metadata/control blocks/일반 heap/RSS까지 제한하는 것은 아니다.

- DAT: 기존 allocator rebind를 모든 retained typed blocks/string/map entries/record/free-list/loan token/journal/candidate에 적용. old pinned capacity+new candidate+commit metadata가 동시에 owner cap에 포함. root create는 finite configured max_storage_bytes; no-limit existing preview는 별도 호환 slice. independent clone은 독립 owner/account, same-root stage는 동일 allocator identity. root metadata, external pins 및 immutable layout 메모리의 별도 scope 명시. actual charged bytes introspection은 DataStorageUsage를 통해 caller-synchronized snapshot; actual allocator counter getter/record count implementation 보강 필요. peak limit을 current element size로 산정하지 않는다.
- 기존 allocator의 std::length_error를 전부 owner cap으로 번역하지 않는다. typed internal subclass of length_error 또는 explicit reserve signal 후보; 기존 catch 호환 유지. count multiplication overflow는 LimitExceeded; allocator capacity overflow/owner cap LimitExceeded; allocation failure NoMemory. 제품 allocator/CRT는 S05. 구현 단계에서 기존 allocator 최소 변경으로 해결하며 별도 allocator 엔진 생성 금지.
- OperationBudget byte credit은 materialization/copy/validation 단계에서 사전 debit. retained storage refund는 실제 allocation release에만. std::vector growth는 requested size뿐 아니라 실제 allocated capacity에 owner cap이 적용. allocation attempt의 논리 byte charge는 실패 후 refund 없음. allocate/deallocate accounting과 logical debit를 같은 물리 메모리 상한이라고 주장하지 않는다. avoid recharging the same native copy at façade and DAT; distinct CDR serialization/copy is separate work.
- LOOK: existing retained_bytes semantics includes actual store-owned immutable evidence, pinned old snapshots, index/mapping/token/assembly allocations and reserved candidate peak. External caller-held evidence outside store ownership separately stated. Dedup by immutable allocation identity, reservation under store lock with generation/revision check, no external callback under lock, candidate allocation outside lock only after reserved capacity. Exact cost cannot be known from vector size alone; use bounded allocator/rebind or conservative pre-reservation with explicit retained accounting. Actual store allocator/ownership audit required. No new global sample/metadata store. release without new budget.
- FRONT: resolver enforces remaining source byte cap before read/alloc and charges I/O/materialization; parser separately charges actual traversal/token/AST/model construction. Repeated includes consume work even if source bytes deduplicated; loaded source and parse result ownership separate. path/source count/depth/diagnostic count and diagnostic text bytes bounded. Libxml DOM uses separate allocator: source cap does not guarantee DOM peak. Until bounded DOM ownership/measurement available, document limited supported provider scope rather than claiming global memory cap. No parser-global allocator hook without separate concurrency/ABI review.
- TypeModel/Builder/TypeObject/COMP/IR/SIZE: graph/node/edge/shape traversal charge before visit; checked multiplication and bounded worklist; immutable publication only after all allocations ready. TypeArena ownership separate from DAT; no second graph solely for accounting. Repeated graph traversal avoided by verified snapshots/bound plans, not by skipping validation on new input.

## 4. Failure / output / authority matrix (A13)

| API family | On failure / authority |
|---|---|
| COMMON budget | failed charge unchanged; previous successful debits retained; diagnostic first causal terminal failure only |
| TypeModel/Builder publication | prior TypeRef/result unchanged; draft prevalidated transaction, incomplete candidate never published; documented consumed/moved-from input semantics audited separately |
| DAT get/measure/bulk | outputs unchanged including BulkResult; measure reports need only on success; capacity failure LimitExceeded, no partial copy |
| DAT scalar/collection/mutation | existing value/IDs/epochs unchanged before commit; validate same owner, authority, bounds, aliases; no full clone for scalar |
| DAT loan/return | failed acquire leaves prior output/authority unchanged, nonempty out lease rejected; failed return retains permission; RAII revoke nonallocating |
| DAT stage | first failed mutation poisons stage; commit fails, abort allowed; target unchanged, staging internal state may change; pre-reserved nonthrow publication |
| DYN/STAT encode_atomic | owning Bytes unchanged, private CDR append rollback; capacity of private scratch may remain |
| DYN/STAT encode_direct / SUP serialize_into | written=0 on any failure; caller bytes unspecified, never published to DDS history |
| DYN/STAT decode_exact/prefix | destination unchanged on failure; consumed unchanged on failure; successful exact consumes required extent; external staging may change under explicit contract |
| KeyHash/SizeProof/ConversionPlan | primary output unchanged on failure, no fabricated zero/default/positive relation |
````

## 2. 실제 기존 소스 원문

### include/dds/xtypes/detail/TypedCollectionReadStorage.hpp — L1–137 (전체)

Blob `212329d5ef9424085bd41f320e745688481265b2`. 실제 기존 소스. 목표 설계 구현 완료를 뜻하지 않음.

````cpp
#pragma once

#include "SampleStorageAllocator.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {

// The owning sample serializes access. Leases pin charged payload storage and
// expose copies after validating both the owner lifetime and the loan serial.
template<class Stored,class Value,class Index>
class TypedCollectionReadStorage final {
public:
    using Values=std::vector<Stored,SampleStorageAllocator<Stored>>;

private:
    struct State {
        explicit State(std::optional<std::size_t> limit)
            : values(SampleStorageAllocator<Stored>(limit)) {}

        Values values;
        std::uint64_t serial=0;
        bool root_alive=true;
        bool leased=false;
    };

public:
    class ReadLease final {
    public:
        ReadLease() noexcept=default;
        ReadLease(const ReadLease&)=delete;
        ReadLease& operator=(const ReadLease&)=delete;
        ReadLease(ReadLease&&) noexcept=default;

        ReadLease& operator=(ReadLease&& other) noexcept {
            if (this!=&other) {
                release();
                state_=std::move(other.state_);
                first_=other.first_;
                count_=other.count_;
                serial_=other.serial_;
            }
            return *this;
        }

        ~ReadLease() { release(); }

        explicit operator bool() const noexcept {
            return state_ && state_->root_alive && state_->leased && state_->serial==serial_;
        }

        std::size_t size() const { require_active(); return count_; }

        Value read_at(Index index) const {
            require_active();
            const auto offset=checked_range(index,1,count_);
            return static_cast<Value>(state_->values[first_+offset]);
        }

        void copy_into(Value* out,std::size_t count) const {
            require_active();
            if (count!=count_ || (count && !out)) throw std::invalid_argument("collection lease extent");
            if (count) std::copy_n(state_->values.data()+first_,count,out);
        }

    private:
        friend class TypedCollectionReadStorage;
        ReadLease(std::shared_ptr<State> state,std::size_t first,std::size_t count) noexcept
            : state_(std::move(state)),first_(first),count_(count),serial_(state_->serial) {}

        void require_active() const {
            if (!*this) throw std::logic_error("inactive collection lease");
        }

        void release() noexcept {
            if (state_ && state_->serial==serial_) state_->leased=false;
            state_.reset();
        }

        std::shared_ptr<State> state_;
        std::size_t first_=0,count_=0;
        std::uint64_t serial_=0;
    };

    explicit TypedCollectionReadStorage(std::optional<std::size_t> limit)
        : state_(std::make_shared<State>(limit)) {}

    TypedCollectionReadStorage(const TypedCollectionReadStorage&)=delete;
    TypedCollectionReadStorage& operator=(const TypedCollectionReadStorage&)=delete;
    ~TypedCollectionReadStorage() { state_->root_alive=false; }

    const Values& values() const noexcept { return state_->values; }

    Values& mutable_values() {
        require_unleased();
        return state_->values;
    }

    ReadLease loan_read(Index first,std::size_t count) {
        require_unleased();
        const auto offset=checked_range(first,count,state_->values.size());
        if (state_->serial==(std::numeric_limits<std::uint64_t>::max)())
            throw std::length_error("collection lease serial");
        ++state_->serial;
        state_->leased=true;
        return ReadLease(state_,offset,count);
    }

    void return_loan(ReadLease& lease) {
        if (lease.state_!=state_ || !lease) throw std::logic_error("collection lease owner or serial");
        lease.release();
    }

private:
    static std::size_t checked_range(Index first,std::size_t count,std::size_t current) {
        if (first.value>current) throw std::out_of_range("typed collection index");
        const auto pos=static_cast<std::size_t>(first.value);
        if (count>current-pos) throw std::out_of_range("typed collection range");
        return pos;
    }

    void require_unleased() const {
        if (state_->leased) throw std::logic_error("collection has an active read lease");
    }

    std::shared_ptr<State> state_;
};

} // namespace dds::xtypes::detail

````

### include/dds/xtypes/detail/SampleStorageAllocator.hpp — L1–99 (전체)

Blob `7265d3421b0e5d05bbc4bba81a3faa6e90f40830`. 실제 기존 소스. 목표 설계 구현 완료를 뜻하지 않음.

````cpp
#pragma once

#include <atomic>
#include <cstddef>
#include <limits>
#include <memory>
#include <new>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace dds::xtypes::detail {

class SampleStorageByteBudget final {
public:
    explicit SampleStorageByteBudget(std::size_t limit) noexcept : limit_(limit) {}

private:
    template<class> friend class SampleStorageAllocator;

    void reserve(std::size_t bytes) {
        auto used=used_.load(std::memory_order_relaxed);
        do {
            if (bytes>limit_-used) throw std::length_error("sample storage byte limit");
        } while (!used_.compare_exchange_weak(used,used+bytes,std::memory_order_relaxed));
    }

    void release(std::size_t bytes) noexcept {
        used_.fetch_sub(bytes,std::memory_order_relaxed);
    }

    const std::size_t limit_;
    std::atomic<std::size_t> used_{0};
};

// Same-owner allocator copies share an account. Allocated payload capacity is
// charged until deallocation, including storage retained by an old pin.
template<class T>
class SampleStorageAllocator {
public:
    using value_type=T;

    SampleStorageAllocator() noexcept=default;
    explicit SampleStorageAllocator(std::optional<std::size_t> limit)
        : budget_(limit?std::make_shared<SampleStorageByteBudget>(*limit):nullptr) {}

    template<class U>
    SampleStorageAllocator(const SampleStorageAllocator<U>& other) noexcept : budget_(other.budget_) {}

    T* allocate(std::size_t count) {
        if (count>(std::numeric_limits<std::size_t>::max)()/sizeof(T))
            throw std::bad_array_new_length();
        const auto bytes=count*sizeof(T);
        if (budget_) budget_->reserve(bytes);
        try {
            return std::allocator<T>{}.allocate(count);
        } catch (...) {
            if (budget_) budget_->release(bytes);
            throw;
        }
    }

    void deallocate(T* pointer,std::size_t count) noexcept {
        std::allocator<T>{}.deallocate(pointer,count);
        if (budget_) budget_->release(count*sizeof(T));
    }

    std::optional<std::size_t> limit() const noexcept {
        return budget_?std::optional<std::size_t>{budget_->limit_}:std::nullopt;
    }

    template<class U>
    bool operator==(const SampleStorageAllocator<U>& other) const noexcept {
        return budget_==other.budget_;
    }

    template<class U>
    bool operator!=(const SampleStorageAllocator<U>& other) const noexcept {
        return !(*this==other);
    }

private:
    template<class> friend class SampleStorageAllocator;
    std::shared_ptr<SampleStorageByteBudget> budget_;
};

// The existing allocation remains charged until the prepared update is
// successfully published and the previous block is actually deallocated.
template<class T,class Reader>
void replace_sample_storage(std::vector<T,SampleStorageAllocator<T>>& values,
                            std::size_t count,Reader&& read) {
    std::vector<T,SampleStorageAllocator<T>> candidate(count,values.get_allocator());
    std::forward<Reader>(read)(candidate.data());
    values.swap(candidate);
}

} // namespace dds::xtypes::detail

````

### include/dds/xtypes/detail/StructureScalarSample.hpp — L25–132 (발췌)

Blob `2c6c346331869b7b66bb97ff392cbd981489407d`. 실제 기존 소스. 목표 설계 구현 완료를 뜻하지 않음.

````cpp
    struct State {
        explicit State(std::optional<std::size_t> byte_limit)
            : fields(SampleStorageAllocator<Field>(byte_limit)) {}

        std::shared_ptr<const StructureSlotLayout> layout;
        std::vector<Field,SampleStorageAllocator<Field>> fields;
        std::optional<std::size_t> loan_slot;
        std::uint64_t epoch=0;
    };
public:
    using MemberId=StructureSlotLayout::MemberId;
    struct InitialValue { MemberId member; ScalarSampleValue value; };

    // 내부 이동 전용 RAII 대여. State를 소유하여 표본 소멸 후에도 값 수명을 유지한다.
    class Loan final {
    public:
        Loan() noexcept=default;
        Loan(const Loan&)=delete;
        Loan& operator=(const Loan&)=delete;
        Loan(Loan&&) noexcept=default;
        Loan& operator=(Loan&& other) noexcept {
            if (this!=&other) { release(); state_=std::move(other.state_); epoch_=other.epoch_; slot_=other.slot_; }
            return *this;
        }
        ~Loan() { release(); }
        explicit operator bool() const noexcept {
            return state_ && state_->epoch==epoch_ && state_->loan_slot==slot_;
        }
        TypeRef model_type() const { require_active(); return state_->layout->member_at({slot_}).get_type(); }
        ScalarSampleValue read() const { require_active(); return state_->fields[slot_].value.value(); }
        void write(ScalarSampleValue value) {
            require_active();
            auto& field=state_->fields[slot_];
            field.value=ScalarSample::validated(field.kind,value);
        }
    private:
        friend class StructureScalarSample;
        Loan(std::shared_ptr<State> state,std::size_t slot) noexcept
            : state_(std::move(state)),epoch_(state_->epoch),slot_(slot) {}
        void require_active() const { if (!*this) throw std::logic_error("inactive structure loan"); }
        void release() noexcept {
            if (*this) state_->loan_slot.reset();
            state_.reset();
        }
        std::shared_ptr<State> state_;
        std::uint64_t epoch_=0;
        std::size_t slot_=0;
    };

    explicit StructureScalarSample(TypeRef type,const std::vector<InitialValue>& initial={},
                                   StructureSampleLimits limits={})
        : state_(std::make_shared<State>(limits.field_storage_bytes)) {
        auto& state=*state_;
        state.layout=std::make_shared<const StructureSlotLayout>(std::move(type),limits.slots,limits.layout_steps);
        state.fields.reserve(state.layout->slot_count());
        auto steps=limits.value_steps;
        for (std::size_t slot=0; slot<state.layout->slot_count(); ++slot) {
            const auto member=state.layout->member_at({slot});
            const auto kind=ScalarSample::value_kind(member.get_type(),steps);
            const auto selected=member.default_selection_with_budget(steps);
            state.fields.push_back({kind,selected.kind==MemberDefaultKind::Absent,
                               ScalarSample::declared_default(kind,selected),std::nullopt});
        }
        if (initial.size()>state.fields.size()) throw std::invalid_argument("too many initial field values");
        for (const auto& item:initial) {
            auto& field=state.fields[slot_of(item.member)];
            if (field.value) throw std::invalid_argument("duplicate initial field value");
            field.value=ScalarSample::validated(field.kind,item.value);
        }
        for (auto& field:state.fields)
            if (!field.value) set_default(field);
    }
    StructureScalarSample(const StructureScalarSample&)=delete;
    StructureScalarSample& operator=(const StructureScalarSample&)=delete;
    StructureScalarSample(StructureScalarSample&&) noexcept=default;
    StructureScalarSample& operator=(StructureScalarSample&&) noexcept=default;

    TypeRef model_type() const { return state().layout->model_type(); }
    std::optional<ScalarSampleValue> read(MemberId id) const { return state().fields[slot_of(id)].value; }
    // 동일 불변 schema에 바인딩된 dense slot 읽기. 이름/MemberId 검색 없음.
    // snapshot 일치 및 범위는 매 호출 검사한다. 임의 slot을 다른 schema에 사용하지 않는다.
    std::optional<ScalarSampleValue> read_slot(const TypeRef& schema,StructureSlotLayout::SlotIndex slot) const {
        const auto& s=state();
        if (!s.layout->belongs_to(schema)) throw std::invalid_argument("structure sample slot schema mismatch");
        return s.fields.at(slot.value).value;
    }
    void write(MemberId id,ScalarSampleValue value) {
        auto& field=editable_field(id);
        field.value=ScalarSample::validated(field.kind,value);
    }
    void clear(MemberId id) { set_default(editable_field(id)); }

    Loan loan(MemberId id) {
        auto& s=state();
        if (s.loan_slot) return {};
        const auto slot=s.layout->find_slot(id);
        if (!slot || !s.fields[slot->value].value) return {};
        if (s.epoch==(std::numeric_limits<std::uint64_t>::max)())
            throw std::length_error("structure loan epoch exhausted");
        ++s.epoch;
        s.loan_slot=slot->value;
        return Loan(state_,slot->value);
    }
    void return_loan(Loan& value) {
        if (!state_ || value.state_!=state_ || !value)
            throw std::logic_error("structure loan owner or epoch mismatch");
        value.release();
    }
````

