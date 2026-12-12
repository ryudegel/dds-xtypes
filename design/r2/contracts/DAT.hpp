#pragma once
// R2 DESIGN ONLY: Sample ownership, layout, selector, loan and mutation
#include "VIEW.hpp"
#include "COMMON.hpp"
namespace dds::xtypes::design_r2 {
struct LayoutAddress { std::uint64_t layout_id; std::uint32_t node; std::uint32_t slot; };
struct ValueAddress { std::uint64_t storage_id, instance_id; std::uint32_t slot; std::uint64_t epoch; };
struct MemberSelector { MemberId id; };
struct IndexSelector { std::uint64_t index; };
struct MapKey { Kind kind; ScalarValue value; }; // ultimate base: signed/unsigned integer, string8/16
struct DiscriminatorSelector {};
using SelectorStep = std::variant<MemberSelector,IndexSelector,MapKey,DiscriminatorSelector>;
enum class AccessDirection { Read, Write };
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
struct AggregateValueSlots { std::vector<std::optional<std::uint64_t>> children; };
struct UnionValueSlots { ValueInput discriminator; std::optional<std::uint64_t> branch; };
struct CollectionValueSlots { std::vector<std::uint64_t> elements; };
struct MapValueEntry { MapKey key; std::uint64_t value_instance; };
struct MapValueSlots { std::vector<MapValueEntry> entries; };
struct BitValueSlots { std::vector<std::uint64_t> words; };
using InstancePayload = std::variant<ScalarValue,AggregateValueSlots,UnionValueSlots,CollectionValueSlots,MapValueSlots,BitValueSlots>;
struct InstanceRecord { std::uint64_t id, parent, epoch; std::uint32_t layout_node; bool alive; InstancePayload payload; };
struct LoanRecord { LoanToken token; ValueAddress address; bool active; };
struct LookupToken { DataMemberHandle handle; WriteIntent intent; };
struct DataAccessLimits { std::size_t max_live_instances, max_lookup_tokens, max_live_loans, max_storage_bytes; };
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
private:
    friend class NativeData;
    friend class ConstBoundAccess;
    friend class StagedWrite;
    struct StorageState {
        ValueLayout layout;
        DataAccessLimits limits;
        std::size_t live_instances, retained_bytes;
        std::uint64_t storage_id, root_instance, next_instance, next_serial, revision;
        bool root_alive, mutation_in_progress;
        std::vector<InstanceRecord> instances;
        std::vector<LoanRecord> loans;
        std::vector<LookupToken> lookup_tokens;
    };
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
    Status return_loan(LoanLease&) noexcept;
    Status clone(OperationBudget&, NativeData&) const noexcept;
    Status equals(const NativeData&, bool&, OperationBudget&) const noexcept;
    Status bind_read(const ValueLayout&, ConstBoundAccess&) const noexcept;
    Status begin_write(const ValueLayout&, StagedWrite&, OperationBudget&) noexcept;
    Status replace_from_staging(NativeData&) noexcept;
    ValueLayout layout() const noexcept;
    explicit operator bool() const noexcept;
private:
    std::shared_ptr<LoanLease::StorageState> state_;
};
class ConstBoundAccess final {
public:
    Status read_slot(std::uint64_t instance_id, LayoutAddress, ValueInput&, OperationBudget&) const noexcept;
    Status root_instance(std::uint64_t&) const noexcept;
    Status resolve_child(std::uint64_t parent, LayoutAddress, std::optional<std::uint64_t>&, OperationBudget&) const noexcept;
    Status collection_count(std::uint64_t instance, std::size_t&, OperationBudget&) const noexcept;
    Status collection_child(std::uint64_t instance, std::size_t index, std::uint64_t&, OperationBudget&) const noexcept;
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
    Status write_slot(std::uint64_t instance_id, LayoutAddress, const ValueInput&, OperationBudget&) noexcept;
    Status apply(const WriteIntent&, const ValueInput&, OperationBudget&) noexcept;
    Status root_instance(std::uint64_t&) const noexcept;
    Status prepare_child(std::uint64_t parent, LayoutAddress, std::uint64_t&, OperationBudget&) noexcept;
    Status clear_optional(std::uint64_t parent, LayoutAddress, OperationBudget&) noexcept;
    Status prepare_collection(std::uint64_t instance, std::size_t count, OperationBudget&) noexcept;
    Status collection_child(std::uint64_t instance, std::size_t index, std::uint64_t&, OperationBudget&) const noexcept;
    Status prepare_map_entry(std::uint64_t instance, const MapKey&, std::uint64_t&, OperationBudget&) noexcept;
    Status select_union(std::uint64_t instance, const ValueInput&, OperationBudget&) noexcept;
    Status commit() noexcept;
    void abort() noexcept;
private:
    friend class NativeData;
    enum class Phase { Open, Committed, Aborted };
    struct State {
        std::shared_ptr<LoanLease::StorageState> target, candidate;
        std::uint64_t expected_storage_id, expected_layout_id, expected_revision;
        std::vector<std::uint64_t> affected_instances;
        Phase phase;
    };
    std::unique_ptr<State> state_;
};
// Non-owning, call-local views only; caller pins lifetime and excludes concurrent mutation.
using ConstDataView = std::variant<const NativeData*,const LoanLease*>;
Status equal_data_views(ConstDataView, ConstDataView, OperationBudget&, bool&) noexcept;
}
