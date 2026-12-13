#pragma once
// R2 DESIGN ONLY: Internal mapping and status translation only
#include "BLD_CORE.hpp"
#include "DAT.hpp"
#include "VIEW.hpp"
namespace dds::xtypes::design_r2 {
struct BindingContext { Limits limits; DataAccessLimits data_limits; };
enum class BindingFailureKind { BadParameter, Precondition, Unsupported, OutOfResources, NoData, Error };
enum class BindingResultKind { ReturnCode, ReferenceOrNil, Predicate, ScalarValue };
enum class BindingOperation { General, MemberLookup, FactoryCreate, FactoryDelete, LoanAcquire, LoanReturn, ProviderLoad, WireReceive };
struct BindingErrorPolicy { BindingResultKind result; BindingOperation operation; };
struct BindingFailure { BindingFailureKind kind; Status native_status; };
// Historical result-only helper is not the new dispatch authority; audit existing consumers before removal.
Status translate_failure(Status, BindingResultKind, BindingFailure&) noexcept;
Status translate_failure(Status, BindingErrorPolicy, BindingFailure&) noexcept; // per-method nil/throw/return selection remains facade-owned
// The facade must distinguish an established semantic rejection from an opaque Core false.
// A false predicate or nil result is not a generic fallback for native failure.
// Operation-specific nil/exception contract overrides generic classification; no false result on errors.
struct FactoryEpoch { std::uint64_t context, generation; };
enum class FactoryState { Active, Retired };
class FactoryContext final {
public:
    static Status create(const BindingContext&, OperationBudget&, std::shared_ptr<FactoryContext>&) noexcept;
    ~FactoryContext() noexcept;
    FactoryContext(const FactoryContext&) = delete;
    FactoryContext& operator=(const FactoryContext&) = delete;
    FactoryEpoch epoch() const noexcept;
    FactoryState state() const noexcept;
    Status retire() noexcept; // nonallocating, idempotent admission closure
    // Admission linearization with retire; copy configured limits, never reset a caller's budget.
    Status admit(FactoryEpoch expected, BindingContext&) const noexcept;
private:
    FactoryContext() noexcept;
    struct State;
    std::shared_ptr<State> state_;
};
// PSM singleton handle is a binding-owned context adapter, not a native global TypeArena.
// Native PSM dispatch; reference copies share owner/lease, not a second sample model.
class BindingDataReference final {
public:
    explicit operator bool() const noexcept;
    // Validate/allocate destination holder first; consume source only on successful no-throw publication.
    static Status make_root(NativeData&&, OperationBudget&, BindingDataReference&) noexcept;
    Status read(const DataMemberHandle&, Kind, OperationBudget&, ScalarValue&) const noexcept;
    Status write(const DataMemberHandle&, Kind, const ScalarValue&, OperationBudget&) noexcept;
    Status loan(const DataMemberHandle&, OperationBudget&, BindingDataReference&) noexcept;
    Status loan(const DataMemberHandle&, LoanMode, OperationBudget&, BindingDataReference&) noexcept;
    Status return_loan(BindingDataReference&) noexcept;
    Status clone(OperationBudget&, BindingDataReference&) const noexcept;
    Status equals(const BindingDataReference&, OperationBudget&, bool&) const noexcept;
    Status describe(const DataMemberHandle&, OperationBudget&, RuntimeMemberInfo&) const noexcept;
    Status member_by_index(std::uint64_t, MemberLookupMode, OperationBudget&, DataMemberHandle&) noexcept;
    Status member_by_name(std::string_view, MemberLookupMode, OperationBudget&, DataMemberHandle&) noexcept;
    Status read_complex(const DataMemberHandle&, OperationBudget&, BindingDataReference&) const noexcept;
    Status write_complex(const DataMemberHandle&, const BindingDataReference&, OperationBudget&) noexcept;
    Status read_values(const DataMemberHandle&, Kind, OperationBudget&, std::vector<ValueInput>&) const noexcept;
    Status write_values(const DataMemberHandle&, Kind, const std::vector<ValueInput>&, OperationBudget&) noexcept;
    Status measure_bulk(const DataMemberHandle&, BulkRequest, std::size_t&, OperationBudget&) const noexcept;
    Status read_collection_block(const DataMemberHandle&, BulkRequest, MutableByteView, BulkResult&, OperationBudget&) const noexcept;
    Status write_collection_block(const DataMemberHandle&, BulkRequest, ByteView, OperationBudget&) noexcept;
    Status resize(const DataMemberHandle&, std::uint64_t, OperationBudget&) noexcept;
    Status erase(const DataMemberHandle&, OperationBudget&) noexcept;
    Status select_union(const DataMemberHandle&, const ValueInput&, OperationBudget&) noexcept;
    Status clear(ClearMode, const ValueSelector&, OperationBudget&) noexcept;
    Status item_count(OperationBudget&, std::size_t&) const noexcept;
    Status view_type(TypeRef&) const noexcept;
private:
    // Current binding handle indirection is distinct from single native authority; no claim of one shared_ptr.
    // Optimize only after S05 ownership/ABI and measured cost; never copy sample for reference copying.
    std::variant<std::monostate,std::shared_ptr<NativeData>,std::shared_ptr<LoanLease>> owner_;
};
}
