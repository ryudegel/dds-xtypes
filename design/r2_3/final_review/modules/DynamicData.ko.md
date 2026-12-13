# DynamicData — R2.3 final-review candidate
Basis 1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4; exact contract extracts; lexical class inventory not AST, class diagrams indicate declarations and include relationships, not ownership proof. One product, group is compile/test responsibility.

## DAT

Direct includes: VIEW, COMMON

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
// Suspended: a strict descendant is active; parent access and explicit return rejected.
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
struct BulkResult { std::size_t needed, actual; }; // element counts, only published on Ok
// Internal trusted synchronous callbacks only; no user-supplied arbitrary callable or escaping pointer.
// Kind, native element width, alignment and exact count are prevalidated. Boolean block = canonical uint8_t.
using ReadBlockFn = Status (*)(void* context, const void* typed_data, std::size_t count, OperationBudget&) noexcept;
using FillBlockFn = Status (*)(void* context, void* typed_candidate, std::size_t count, OperationBudget&) noexcept;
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
    // Null on empty handle; borrow only while the immutable snapshot is retained.
    const std::vector<LayoutNode>* nodes() const & noexcept;
    const std::vector<LayoutNode>* nodes() const && = delete;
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
class DynamicDecoder; // private decode authority only; no reverse include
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
    Status measure_bulk(const ValueSelector&, BulkRequest, std::size_t& needed, OperationBudget&) const noexcept;
    Status read_collection_block(const ValueSelector&, BulkRequest, MutableByteView, BulkResult&, OperationBudget&) const noexcept; // typed copy, not CDR
    Status write_collection_block(const ValueSelector&, BulkRequest, ByteView, OperationBudget&) noexcept; // validated exact typed copy
    Status resize(const ValueSelector&, std::uint64_t, OperationBudget&) noexcept;
    Status erase(const ValueSelector&, OperationBudget&) noexcept;
    Status select_union(const ValueSelector&, const ValueInput&, OperationBudget&) noexcept;
    Status clear(ClearMode, const ValueSelector&, OperationBudget&) noexcept;
    Status item_count(const ValueSelector&, std::size_t&, OperationBudget&) const noexcept;
    Status clone(OperationBudget&, NativeData&) const noexcept;
    Status view_type(TypeRef&) const noexcept; // active valid loan; no raw owner access
private:
    friend class NativeData;
    friend class ConstBoundAccess;
    friend class StagedWrite;
    // Logical control, no retained payload in a revoked lease. Payload storage is bounded and owned
    // by the live root via control; scoped access holds only the required allocation alive.
    struct PayloadState;
    // All root/loan/stage/scoped access, including const reads, moves and destruction,
    // on the same authority require external serialization. Separate authorities may run concurrently.
    struct StorageState {
        std::uint64_t storage_id, revision, next_serial;
        bool root_alive;
        std::optional<std::uint64_t> active_leaf_serial, active_stage_serial;
        std::size_t scoped_access_count;
        bool callback_active;
        std::shared_ptr<PayloadState> payload; // reset on revoke; scoped access may temporarily retain it
        // Bounded, allocator-accounted LoanRecord/reservation data; exact storage in implementation.
    };
    std::shared_ptr<StorageState> control_;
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
    Status read_bulk(const ValueSelector&, BulkRequest, ValueInput*, std::size_t capacity, BulkResult&, OperationBudget&) const noexcept; // first scope: Unsupported for nontrivial output; use owning read_collection_as; never DYN primitive block
    Status read_collection_block(const ValueSelector&, BulkRequest, MutableByteView, BulkResult&, OperationBudget&) const noexcept;
    Status write_collection_block(const ValueSelector&, BulkRequest, ByteView, OperationBudget&) noexcept;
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
    // External independent-owner staging is not supported in R2.2; use begin_write/commit.
    // No generic swap of independently created NativeData is exposed.
    Status storage_usage(DataStorageUsage&) const noexcept; // owner-local snapshot; external synchronization
    ValueLayout layout() const noexcept;
    explicit operator bool() const noexcept;
private:
    friend class DynamicDecoder;
    // Decode stages are distinct from generic edit stages, minted only by trusted decoder.
    Status begin_decode(const ValueLayout&, StagedWrite&, OperationBudget&) noexcept;
    std::shared_ptr<LoanLease::StorageState> state_;
};
// Const is not thread-safe for shared mutable authority; no callback escape or reentry.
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
    Status with_collection_block(std::uint64_t instance, BulkRequest, void* context, ReadBlockFn, OperationBudget&) const noexcept; // one scoped guarded call
    Status map_scalar_entry(std::uint64_t instance, std::size_t index, MapKey&, ValueInput&, OperationBudget&) const noexcept;
    Status map_entry(std::uint64_t instance, std::size_t index, MapKey&, std::uint64_t&, OperationBudget&) const noexcept;
    Status union_discriminator(std::uint64_t instance, ValueInput&, OperationBudget&) const noexcept;
private:
    friend class NativeData;
    std::shared_ptr<LoanLease::StorageState> control_; // no persistent payload pin; scoped access checks revision and authority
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
    Status fill_collection_block(std::uint64_t instance, BulkRequest, void* context, FillBlockFn, OperationBudget&) noexcept; // candidate only, verify before eligible commit
    Status prepare_map_entry(std::uint64_t instance, const MapKey&, std::uint64_t&, OperationBudget&) noexcept; // compound only
    Status write_map_scalar(std::uint64_t instance, const MapKey&, const ValueInput&, OperationBudget&) noexcept;
    Status select_union(std::uint64_t instance, const ValueInput&, OperationBudget&) noexcept;
    // Edit: Open after preflight; Decode: Verified only. Recheck authority; no allocation.
    Status commit() noexcept;
    void abort() noexcept;
private:
    friend class NativeData;
    friend class DynamicDecoder;
    enum class Purpose { Edit, Decode };
    enum class Phase { Open, Verified, Poisoned, Committed, Aborted };
    // Decode only: invoked by the trusted decoder after all frame/semantic checks.
    // Verify seals candidate mutation; commit rejects unverified Decode and stale authority.
    Status seal_verified_decode() noexcept;
    // Affected-container candidates and journal share target allocator account.
    // Prepare completes all fallible work. Pre-mutation failure can keep Open; partial candidate
    // mutation or lost authority poisons. Commit rechecks authority/revision and is allocation-free.
    struct State;
    std::unique_ptr<State> state_;
};
// Non-owning, call-local views only; caller pins lifetime and externally serializes all accesses on each authority.
using ConstDataView = std::variant<const NativeData*,const LoanLease*>;
Status equal_data_views(ConstDataView, ConstDataView, OperationBudget&, bool&) noexcept;
```

~~~mermaid
classDiagram
namespace DAT {
 class DAT_LayoutAddress
 class DAT_AddressKind
 class DAT_ValueAddress
 class DAT_MemberSelector
 class DAT_IndexSelector
 class DAT_MapKey
 class DAT_DiscriminatorSelector
 class DAT_AccessDirection
 class DAT_LoanMode
 class DAT_LoanPhase
 class DAT_MemberLookupMode
 class DAT_DataMemberHandle
 class DAT_RuntimeMemberInfo
 class DAT_ValueSelector
 class DAT_ValueInput
 class DAT_WriteIntentKind
 class DAT_WriteIntent
 class DAT_InitialValue
 class DAT_BulkRequest
 class DAT_BulkResult
 class DAT_MutationKind
 class DAT_ClearMode
 class DAT_LoanToken
 class DAT_LayoutSlot
 class DAT_BitfieldSlot
 class DAT_LayoutNode
 class DAT_ValueLayout
 class DAT_State
 class DAT_LoanRecord
 class DAT_LookupToken
 class DAT_DataAccessLimits
 class DAT_DataStorageUsage
 class DAT_DynamicDecoder
 class DAT_LoanLease
 class DAT_StorageState
 class DAT_NativeData
 class DAT_ConstBoundAccess
 class DAT_StagedWrite
 class DAT_Purpose
 class DAT_Phase
}
~~~

## TXT

Direct includes: DAT

```cpp
enum class DataSyntax { Xml, Json };
Status read_text(DataSyntax, std::string_view, NativeData&, OperationBudget&) noexcept;
Status write_text(DataSyntax, const NativeData&, OperationBudget&, std::string&) noexcept;
```

~~~mermaid
classDiagram
namespace TXT {
 class TXT_DataSyntax
}
~~~

