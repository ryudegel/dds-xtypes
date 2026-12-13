#pragma once
// R2 DESIGN ONLY: Dynamic support composition
#include "DYN.hpp"
#include "SCHEMA_NATIVE.hpp"
#include "SUP_COMMON.hpp"
namespace dds::xtypes::design_r2 {
// profile is transmit selection; decode has independent bounded framed IDs and explicit bare profiles.
// create validates and prebinds both RX sets against the schema; empty sets disable those receive paths.
struct DynamicSupportOptions { ValidatedProfile profile; DecodePolicy decode; bool prepare_key_hash; std::optional<DataAccessLimits> default_data_limits; };
class DynamicTypeSupport final : public TypeSupport {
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
    // Failure: written=0; entire caller span unchanged.
    Status serialize_into(const NativeData&, MutableByteView, OperationBudget&, std::size_t& written) const noexcept;
    Status deserialize(ByteView, NativeData&, OperationBudget&) const noexcept; // framed exact; admitted receive profile, not transmit profile
    Status deserialize_framed_prefix(ByteView, FramedExtent, NativeData&, OperationBudget&, std::size_t& consumed) const noexcept;
    Status deserialize_bare_exact(ByteView, const ValidatedProfile& receive_profile, NativeData&, OperationBudget&) const noexcept;
    Status deserialize_bare_prefix(ByteView, const ValidatedProfile& receive_profile, NativeData&, OperationBudget&, std::size_t& consumed) const noexcept;
    Status bind_reader(const WirePlan& writer, const ConversionPlan&, OperationBudget&, DynamicDecoder&) const noexcept; // validate exact writer/profile/projection, target layout and conversion context before private bind
    Status key_hash(const NativeData&, OperationBudget&, KeyHash&) const noexcept;
    Status data_to_string(const NativeData&, const PrintOptions&, OperationBudget&, std::string&) const noexcept;
    Status borrow_sample(const NativeData&, ConstSampleRef&) const noexcept;
    Status borrow_sample(NativeData&, SampleRef&) const noexcept;
    Status borrow_sample(const NativeData&&, ConstSampleRef&) const = delete;
    Status borrow_sample(NativeData&&, SampleRef&) const = delete;
    std::string_view get_type_name() const noexcept override;
    Status get_profile(ValidatedProfile&) const noexcept override;
    Status is_keyed(bool&) const noexcept override;
    Status get_serialized_sample_size(const ConstSampleRef&, OperationBudget&, std::size_t&) const noexcept override;
    Status get_serialized_sample_max_size(SizeBound&) const noexcept override;
    Status serialize(const ConstSampleRef&, OperationBudget&, Bytes&) const noexcept override;
    // Failure: written=0; entire caller span unchanged.
    Status serialize_into(const ConstSampleRef&, MutableByteView, OperationBudget&, std::size_t&) const noexcept override;
    Status deserialize(ByteView, const SampleRef&, OperationBudget&) const noexcept override;
    Status get_key_hash(const ConstSampleRef&, OperationBudget&, KeyHash&) const noexcept override;
    Status create_data(OperationBudget&, OwnedSample&) const noexcept override;
    Status copy_data(const ConstSampleRef&, const SampleRef&, OperationBudget&) const noexcept override;
    Status data_to_string(const ConstSampleRef&, const PrintOptions&, OperationBudget&, std::string&) const noexcept override;
private:
    std::shared_ptr<const void> binding_identity() const noexcept override;
    // Framed and bare entries are distinct by exact validated profile, never inferred from TX.
    struct ReceivePlan { ValidatedProfile profile; DynamicDecoder decoder; };
    struct State { TypeRef type; ValueLayout layout; ValidatedProfile profile; DecodePolicy decode; WirePlan plan; DynamicEncoder encoder; std::vector<ReceivePlan> receive_plans; std::optional<BoundKeyHash> key; bool keyless; std::string type_name; std::optional<DataAccessLimits> default_data_limits; };
    std::shared_ptr<const State> state_;
};
}
