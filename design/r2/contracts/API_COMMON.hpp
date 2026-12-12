#pragma once
// R2 DESIGN ONLY: Internal mapping and status translation only
#include "BLD_CORE.hpp"
#include "DAT.hpp"
#include "VIEW.hpp"
namespace dds::xtypes::design_r2 {
struct BindingContext { Limits limits; DataAccessLimits data_limits; };
enum class BindingFailureKind { BadParameter, Precondition, Unsupported, OutOfResources, NoData, Error };
enum class BindingResultKind { ReturnCode, ReferenceOrNil, Predicate, ScalarValue };
struct BindingFailure { BindingFailureKind kind; Status native_status; };
Status translate_failure(Status, BindingResultKind, BindingFailure&) noexcept;
// Operation-specific nil/exception contract overrides generic classification; no false result on errors.
struct FactoryEpoch { std::uint64_t context, generation; };
enum class FactoryState { Active, Retired };
class FactoryContext final {
public:
    explicit FactoryContext(BindingContext);
    ~FactoryContext() noexcept;
    FactoryContext(const FactoryContext&) = delete;
    FactoryContext& operator=(const FactoryContext&) = delete;
    FactoryEpoch epoch() const noexcept;
    FactoryState state() const noexcept;
    Status retire() noexcept;
private:
    struct State;
    std::shared_ptr<State> state_;
};
// PSM singleton handle is a binding-owned context adapter, not a native global TypeArena.
}
