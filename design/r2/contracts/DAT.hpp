#pragma once
// R2 DESIGN ONLY: Sample ownership, layout, selector, loan and mutation
#include "VIEW.hpp"
#include "COMMON.hpp"
namespace dds::xtypes::design_r2 {
struct LayoutAddress { std::uint32_t node; std::uint32_t slot; };
struct ValueAddress { std::uint64_t storage_id; std::uint32_t node; std::uint32_t slot; std::uint64_t epoch; };
struct MemberSelector { MemberId id; };
struct IndexSelector { std::uint64_t index; };
struct MapKey { Kind kind; ScalarValue value; }; // typed equality; exact allowed kinds open
using SelectorStep = std::variant<MemberSelector,IndexSelector,MapKey>;
struct ValueSelector { std::vector<SelectorStep> path; };
struct ValueInput { Kind kind; ScalarValue scalar; };
struct InitialValue { ValueSelector selector; ValueInput value; };
using InitialValues = std::vector<InitialValue>;
struct BulkRequest { std::uint64_t start; std::size_t count; Kind kind; };
struct BulkResult { std::size_t needed, actual; };
enum class MutationKind { Write, Insert, Resize, Erase, SelectUnion, Clear, ClearAll, ClearNonKey, Replace };
enum class ClearMode { Value, All, NonKey };
struct LoanToken { std::uint64_t storage_id, view_id, parent_view_id, serial; };
struct LayoutSlot { MemberId member; std::uint32_t declaration_index, slot, child; bool optional, key; };
struct BitfieldSlot { MemberId member; std::uint32_t offset, width; Kind holder; };
struct LayoutNode { Kind kind; std::vector<LayoutSlot> slots; std::vector<BitfieldSlot> bitfields; std::vector<std::uint32_t> dimensions; std::uint64_t bound; };
class ValueLayout final {
public:
    static Status compile(const TypeRef&, OperationBudget&, ValueLayout&) noexcept;
    Status resolve_declared(MemberId, LayoutAddress&) const noexcept;
    TypeRef model_type() const noexcept;
    explicit operator bool() const noexcept;
private:
    struct State; std::shared_ptr<const State> state_;
};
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
private:
    friend class NativeData;
    friend class ConstBoundAccess;
    friend class StagedWrite;
    struct StorageState; std::shared_ptr<StorageState> pin_;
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
    static Status create(const ValueLayout&, const InitialValues&, OperationBudget&, NativeData&) noexcept;
    Status read(const ValueSelector&, ValueInput&, OperationBudget&) const noexcept;
    Status write(const ValueSelector&, const ValueInput&, OperationBudget&) noexcept;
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
    Status read_slot(LayoutAddress, ValueInput&, OperationBudget&) const noexcept;
private:
    friend class NativeData;
    std::shared_ptr<const LoanLease::StorageState> pin_;
    std::uint64_t epoch_ = 0;
};
class StagedWrite final {
public:
    StagedWrite() noexcept = default;
    StagedWrite(StagedWrite&&) noexcept;
    StagedWrite& operator=(StagedWrite&&) noexcept;
    ~StagedWrite() noexcept;
    Status write_slot(LayoutAddress, const ValueInput&, OperationBudget&) noexcept;
    Status commit() noexcept;
    void abort() noexcept;
private:
    friend class NativeData;
    struct State; std::unique_ptr<State> state_;
};
}
