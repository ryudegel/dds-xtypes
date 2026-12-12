#pragma once
// R2 DESIGN ONLY: Dynamic support composition
#include "DYN.hpp"
#include "SCHEMA_NATIVE.hpp"
#include "REGISTRY.hpp"
#include "TOBJ_PROJECT.hpp"
#include "TYPEID.hpp"
namespace dds::xtypes::design_r2 {
class DynamicTypeSupport final {
public:
    static Status create(const TypeRef&, const ValidatedProfile&, const IdentityPolicy&, OperationBudget&, DynamicTypeSupport&) noexcept;
    Status create_sample(DataAccessLimits, OperationBudget&, NativeData&) const noexcept;
    Status serialize(const NativeData&, OperationBudget&, Bytes&) const noexcept;
    Status deserialize(ByteView, NativeData&, OperationBudget&) const noexcept;
    Status key_hash(const NativeData&, OperationBudget&, KeyHash&) const noexcept;
    Status type_information(OperationBudget&, TypeInformation&) const noexcept;
private:
    struct State { TypeRef type; ValueLayout layout; ValidatedProfile profile; DynamicEncoder encoder; DynamicDecoder decoder; KeyProjection key; TypeInformation information; };
    std::shared_ptr<const State> state_;
};
}
