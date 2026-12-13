#pragma once
// R2 DESIGN ONLY: Dynamic support composition
#include "DYN.hpp"
#include "SCHEMA_NATIVE.hpp"
namespace dds::xtypes::design_r2 {
struct DynamicSupportOptions { ValidatedProfile profile; ReceiveCompatibility receive; bool prepare_key_hash; };
class DynamicTypeSupport final {
public:
    // Native codec facade only; identity/advertisement preparation belongs to DDS_COMPOSE.
    static Status create(const TypeRef&, const DynamicSupportOptions&, OperationBudget&, DynamicTypeSupport&) noexcept;
    explicit operator bool() const noexcept;
    TypeRef type() const noexcept;
    ValueLayout layout() const noexcept;
    ValidatedProfile profile() const noexcept;
    Status create_sample(DataAccessLimits, OperationBudget&, NativeData&) const noexcept;
    Status create_sample(const InitialValues&, DataAccessLimits, OperationBudget&, NativeData&) const noexcept;
    Status size(const NativeData&, OperationBudget&, std::size_t&) const noexcept;
    SizeBound maximum_size() const noexcept;
    Status serialize(const NativeData&, OperationBudget&, Bytes&) const noexcept;
    Status serialize_into(const NativeData&, MutableByteView, OperationBudget&, std::size_t& written) const noexcept;
    Status deserialize(ByteView, NativeData&, OperationBudget&) const noexcept; // exact same-type profile
    Status deserialize_framed_prefix(ByteView, FramedExtent, NativeData&, OperationBudget&, std::size_t& consumed) const noexcept;
    Status deserialize_bare_prefix(ByteView, NativeData&, OperationBudget&, std::size_t& consumed) const noexcept;
    Status bind_reader(const WirePlan& writer, const ConversionPlan&, ReceiveCompatibility, OperationBudget&, DynamicDecoder&) const noexcept; // explicit remote writer plan
    Status key_hash(const NativeData&, OperationBudget&, KeyHash&) const noexcept;
private:
    struct State { TypeRef type; ValueLayout layout; ValidatedProfile profile; WirePlan plan; DynamicEncoder encoder; DynamicDecoder decoder; std::optional<BoundKeyHash> key; bool keyless; };
    std::shared_ptr<const State> state_;
};
}
