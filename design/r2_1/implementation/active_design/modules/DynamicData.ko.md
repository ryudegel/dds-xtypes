# DynamicData — current class and interface design

기준 `1eaf3d2a62c90a266e13f57cf403e81594e6b32e`. 계약 원본 [CONTRACTS.md](../../../../r2/CONTRACTS.md), existing source [DynamicData.tsv](../source/DynamicData.tsv). 설계 선언과 실제 source ledger는 별도. 기존 source record가 없는 책임도 미구현/보강으로 유지. [전체 모듈 클래스 관계 DOT](../diagrams/DynamicData.dot), [관계 인덱스](../CLASS_RELATIONS.tsv). 

## DAT

Sample ownership, layout, selector, loan and mutation. Direct dependencies: VIEW, COMMON. Design disposition: `PARTIAL_REUSE`.

- 기존 재사용 근거: ScalarSample.hpp; StructureScalarSample.hpp; typed arrays/sequences/maps/unions/string; SampleStorageAllocator.hpp
- 잔여 구현 계약: General compound storage, NativeData/ValueLayout, write loans/staging, exact API authority
- 검토 차단: A08/A13/S08
- [계약 헤더](../../../../r2/contracts/DAT.hpp), blob `51ad55534306cb22d14a233111373b86baac4abc` (manifest body match).

```mermaid
classDiagram
  class C49["LayoutAddress"]
  class C49 {
    <<struct>>
  }
  class C50["AddressKind"]
  class C50 {
    <<enumeration>>
  }
  class C51["ValueAddress"]
  class C51 {
    <<struct>>
  }
  class C52["MemberSelector"]
  class C52 {
    <<struct>>
  }
  class C53["IndexSelector"]
  class C53 {
    <<struct>>
  }
  class C54["MapKey"]
  class C54 {
    <<struct>>
  }
  class C55["DiscriminatorSelector"]
  class C55 {
    <<struct>>
  }
  class C56["AccessDirection"]
  class C56 {
    <<enumeration>>
  }
  class C57["LoanMode"]
  class C57 {
    <<enumeration>>
  }
  class C58["LoanPhase"]
  class C58 {
    <<enumeration>>
  }
  class C59["MemberLookupMode"]
  class C59 {
    <<enumeration>>
  }
  class C60["DataMemberHandle"]
  class C60 {
    <<struct>>
  }
  class C61["RuntimeMemberInfo"]
  class C61 {
    <<struct>>
  }
  class C62["ValueSelector"]
  class C62 {
    <<struct>>
  }
  class C63["ValueInput"]
  class C63 {
    <<struct>>
  }
  class C64["WriteIntentKind"]
  class C64 {
    <<enumeration>>
  }
  class C65["WriteIntent"]
  class C65 {
    <<struct>>
  }
  class C66["InitialValue"]
  class C66 {
    <<struct>>
  }
  class C67["BulkRequest"]
  class C67 {
    <<struct>>
  }
  class C68["BulkResult"]
  class C68 {
    <<struct>>
  }
  class C69["MutationKind"]
  class C69 {
    <<enumeration>>
  }
  class C70["ClearMode"]
  class C70 {
    <<enumeration>>
  }
  class C71["LoanToken"]
  class C71 {
    <<struct>>
  }
  class C72["LayoutSlot"]
  class C72 {
    <<struct>>
  }
  class C73["BitfieldSlot"]
  class C73 {
    <<struct>>
  }
  class C74["LayoutNode"]
  class C74 {
    <<struct>>
  }
  class C75["ValueLayout"]
  class C75 {
    <<design>>
  }
  class C76["ValueLayout::State"]
  class C76 {
    <<struct>>
  }
  class C77["LoanRecord"]
  class C77 {
    <<struct>>
  }
  class C78["LookupToken"]
  class C78 {
    <<struct>>
  }
  class C79["DataAccessLimits"]
  class C79 {
    <<struct>>
  }
  class C80["DataStorageUsage"]
  class C80 {
    <<struct>>
  }
  class C81["LoanLease"]
  class C81 {
    <<design>>
  }
  class C82["NativeData"]
  class C82 {
    <<design>>
  }
  class C83["ConstBoundAccess"]
  class C83 {
    <<design>>
  }
  class C84["StagedWrite"]
  class C84 {
    <<design>>
  }
  class C85["StagedWrite::Phase"]
  class C85 {
    <<enumeration>>
  }
  C76 ..> C75 : nested declaration
  C85 ..> C84 : nested declaration
```

### Exact contract declarations (design only)

```cpp
struct LayoutAddress { std::uint64_t layout_id; std::uint32_t node; std::uint32_t slot; };
// Instance IDs identify compound records of ONE value, never DDS instances.
enum class AddressKind { Root, MemberSlot, CollectionIndex, MapEntry, UnionBranch, Discriminator };
struct ValueAddress { std::uint64_t storage_id, instance_id; AddressKind kind; std::uint64_t selector, epoch; }; // slot widened only for address representation; checked against layout
struct MemberSelector { MemberId id; };
struct IndexSelector { std::uint64_t index; };
struct MapKey { Kind kind; ScalarValue value; }; // ultimate base: signed/unsigned integer, string8/16
struct DiscriminatorSelector {};
using SelectorStep = std::variant<MemberSelector,IndexSelector,MapKey,DiscriminatorSelector>;
enum class AccessDirection { Read, Write };
enum class LoanMode { ReadOnly, ReadWrite };
enum class LoanPhase { Active, Suspended, Revoked, Returned };
enum class MemberLookupMode { ExistingOnly, AllowInsertReservation };
struct DataMemberHandle { std::uint64_t storage_id, view_id, serial, epoch; MemberId public_id; };
struct RuntimeMemberInfo {
    DataMemberHandle handle; TypeRef declared_type;
    std::optional<MemberId> declaration_id;
    bool present, key, optional;
};
Status validate_map_key(const TypeRef& key_type, const MapKey&, OperationBudget&) noexcept;
Status parse_map_key(const TypeRef& key_type, std::string_view, OperationBudget&, MapKey&) noexcept;
Status format_map_key(const TypeRef& key_type, const MapKey&, OperationBudget&, std::string&) noexcept;
Status convert_access_value(const TypeRef& declared_type, Kind api_kind, AccessDirection, const ScalarValue&, OperationBudget&, ScalarValue&) noexcept;
struct ValueSelector { std::vector<SelectorStep> path; };
struct ValueInput { Kind kind; ScalarValue scalar; };
enum class WriteIntentKind { Existing, OptionalCreate, Append, MapInsert, UnionSelect };
struct WriteIntent { WriteIntentKind kind; std::uint64_t storage_id, parent_instance_id, epoch; ValueSelector selector; };
struct InitialValue { ValueSelector selector; ValueInput value; };
using InitialValues = std::vector<InitialValue>;
struct BulkRequest { std::uint64_t start; std::size_t count; Kind kind; };
struct BulkResult { std::size_t needed, actual; }; // only published on Ok
Status validate_bulk_request(BulkRequest, std::size_t available, std::size_t capacity, OperationBudget&) noexcept;
enum class MutationKind { Write, Insert, Resize, Erase, SelectUnion, Clear, ClearAll, ClearNonKey, Replace };
enum class ClearMode { Value, All, NonKey };
struct LoanToken { std::uint64_t storage_id, view_id, parent_view_id, serial; };
struct LayoutSlot { MemberId member; std::uint32_t declaration_index, slot, child; bool optional, key; };
struct BitfieldSlot { MemberId member; std::uint32_t offset, width; Kind holder; };
struct LayoutNode { Kind kind; std::vector<LayoutSlot> slots; std::vector<BitfieldSlot> bitfields; std::vector<std::uint32_t> dimensions; std::uint64_t bound; std::optional<std::uint32_t> element, key, discriminator, related; };
class ValueLayout final {
public:
    static Status compile(const TypeRef&, OperationBudget&, ValueLayout&) noexcept;
    Status resolve_declared(MemberId, LayoutAddress&) const noexcept;
    TypeRef model_type() const noexcept;
    std::uint64_t identity() const noexcept;
    std::uint32_t root() const noexcept;
    const std::vector<LayoutNode>& nodes() const &;
    const std::vector<LayoutNode>& nodes() const && = delete;
    explicit operator bool() const noexcept;
private:
    struct State { TypeRef model; std::uint64_t layout_id, revision; std::uint32_t root; std::vector<LayoutNode> nodes; };
    std::shared_ptr<const State> state_;
};
// Private representations are defined with the existing SampleStorageAllocator rebind
// in implementation, not default-allocated per-element objects in the contract.
// Dense scalar fields, typed contiguous primitive blocks and compound children are distinct.
// Opaque declarations do not prescribe per-slot heap allocation or public ABI.
struct TypedBlock;
struct AggregateValueSlots;
struct UnionValueSlots;
struct CollectionValueSlots;
struct MapValueSlots;
struct BitValueSlots;
struct InstanceRecord;
struct LoanRecord { LoanToken token; ValueAddress address; LoanMode mode; LoanPhase phase; std::optional<std::uint64_t> child_serial; };
// Only insertion reservations require retained tokens; existing members use identity/epoch checks.
struct LookupToken { DataMemberHandle handle; WriteIntent intent; };
struct DataAccessLimits { std::size_t max_live_instances, max_lookup_tokens, max_live_loans, max_storage_bytes; };
// Actual charged allocator payload capacity (including old pinned/candidate blocks),
// not process RSS, layout storage, or unrelated caller allocations.
struct DataStorageUsage { std::size_t live_instances, lookup_tokens, live_loans, charged_bytes; };
class NativeData;
class ConstBoundAccess;
class StagedWrite;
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
class NativeData final {
public:
    NativeData() noexcept = default;
    NativeData(NativeData&&) noexcept;
    NativeData& operator=(NativeData&&) noexcept;
    ~NativeData() noexcept;
    NativeData(const NativeData&) = delete;
    NativeData& operator=(const NativeData&) = delete;
    static Status create(const ValueLayout&, const InitialValues&, DataAccessLimits, OperationBudget&, NativeData&) noexcept;
    Status member_by_index(std::uint64_t, MemberLookupMode, OperationBudget&, DataMemberHandle&) noexcept;
    Status member_by_name(std::string_view, MemberLookupMode, OperationBudget&, DataMemberHandle&) noexcept;
    Status describe_member(const DataMemberHandle&, OperationBudget&, RuntimeMemberInfo&) const noexcept;
    Status resolve_member(const DataMemberHandle&, OperationBudget&, ValueSelector&) const noexcept;
    Status write_member(const DataMemberHandle&, const ValueInput&, OperationBudget&) noexcept;
    Status read(const ValueSelector&, ValueInput&, OperationBudget&) const noexcept;
    Status write(const ValueSelector&, const ValueInput&, OperationBudget&) noexcept;
    Status resolve_existing(const ValueSelector&, ValueAddress&, OperationBudget&) const noexcept;
    Status resolve_for_write(const ValueSelector&, WriteIntent&, OperationBudget&) const noexcept;
    Status apply_write(const WriteIntent&, const ValueInput&, OperationBudget&) noexcept;
    Status read_complex_copy(const ValueSelector&, OperationBudget&, NativeData&) const noexcept;
    Status write_complex_copy(const ValueSelector&, const NativeData&, OperationBudget&) noexcept;
    Status read_collection_as(const ValueSelector&, Kind, OperationBudget&, std::vector<ValueInput>&) const noexcept;
    Status replace_collection(const ValueSelector&, const std::vector<ValueInput>&, OperationBudget&) noexcept;
    Status measure_bulk(const ValueSelector&, BulkRequest, std::size_t& needed, OperationBudget&) const noexcept;
    Status read_bulk(const ValueSelector&, BulkRequest, ValueInput*, std::size_t capacity, BulkResult&, OperationBudget&) const noexcept;
    Status resize(const ValueSelector&, std::uint64_t, OperationBudget&) noexcept;
    Status erase(const ValueSelector&, OperationBudget&) noexcept;
    Status select_union(const ValueSelector&, const ValueInput&, OperationBudget&) noexcept;
    Status clear(ClearMode, const ValueSelector&, OperationBudget&) noexcept;
    Status item_count(const ValueSelector&, std::size_t&, OperationBudget&) const noexcept;
    Status loan(const ValueSelector&, LoanLease&, OperationBudget&) noexcept;
    Status loan(const ValueSelector&, LoanMode, LoanLease&, OperationBudget&) noexcept; // internal explicit permission; old entry mapping pending S05
    Status return_loan(LoanLease&) noexcept;
    Status clone(OperationBudget&, NativeData&) const noexcept;
    Status equals(const NativeData&, bool&, OperationBudget&) const noexcept;
    Status bind_read(const ValueLayout&, ConstBoundAccess&) const noexcept;
    Status begin_write(const ValueLayout&, StagedWrite&, OperationBudget&) noexcept;
    Status replace_from_staging(NativeData&) noexcept;
    Status storage_usage(DataStorageUsage&) const noexcept; // owner-local snapshot; external synchronization
    ValueLayout layout() const noexcept;
    explicit operator bool() const noexcept;
private:
    std::shared_ptr<LoanLease::StorageState> state_;
};
class ConstBoundAccess final {
public:
    Status read_root_value(ValueInput&, OperationBudget&) const noexcept; // scalar root, no synthetic member
    Status read_slot(std::uint64_t instance_id, LayoutAddress, ValueInput&, OperationBudget&) const noexcept;
    Status slot_present(std::uint64_t instance_id, LayoutAddress, bool&, OperationBudget&) const noexcept;
    Status read_union_scalar(std::uint64_t instance_id, LayoutAddress, ValueInput&, OperationBudget&) const noexcept; // active branch only
    Status root_instance(std::uint64_t&) const noexcept;
    Status resolve_child(std::uint64_t parent, LayoutAddress, std::optional<std::uint64_t>&, OperationBudget&) const noexcept;
    Status collection_count(std::uint64_t instance, std::size_t&, OperationBudget&) const noexcept;
    Status collection_child(std::uint64_t instance, std::size_t index, std::uint64_t&, OperationBudget&) const noexcept; // compound only
    Status collection_value(std::uint64_t instance, std::uint64_t index, ValueInput&, OperationBudget&) const noexcept; // scalar only
    Status read_collection_block(std::uint64_t instance, BulkRequest, MutableByteView, BulkResult&, OperationBudget&) const noexcept; // native typed copy, not CDR
    Status map_scalar_entry(std::uint64_t instance, std::size_t index, MapKey&, ValueInput&, OperationBudget&) const noexcept;
    Status map_entry(std::uint64_t instance, std::size_t index, MapKey&, std::uint64_t&, OperationBudget&) const noexcept;
    Status union_discriminator(std::uint64_t instance, ValueInput&, OperationBudget&) const noexcept;
private:
    friend class NativeData;
    std::shared_ptr<const LoanLease::StorageState> pin_;
    std::uint64_t layout_id_ = 0, revision_ = 0;
};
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
// Non-owning, call-local views only; caller pins lifetime and excludes concurrent mutation.
using ConstDataView = std::variant<const NativeData*,const LoanLease*>;
Status equal_data_views(ConstDataView, ConstDataView, OperationBudget&, bool&) noexcept;
```

## Boundary links

23 cross-group declaration-reference links (lexical candidates except explicit bases/nesting); full rows and ambiguous names in global tables. No claim of C++ semantic resolution, ownership or build success. Existing source method descriptions remain in I01 ledger; declarations in this document are exact contract text, not implemented code.
