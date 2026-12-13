#pragma once
// R2 DESIGN ONLY: Minimal static support; registration adapter separate
#include "STAT.hpp"
#include "SUP_COMMON.hpp"
namespace dds::xtypes::design_r2 {
template<class T> class StaticTypeSupport final : public TypeSupport {
public:
    // Mutation/deserialization and copy_data require the same reviewed StaticPublishTraits<T> as STAT.
    // Do not admit arbitrary T to a strong-guarantee TypeSupport if typed publication is unproved.
    static Status create(const ValidatedProfile&, const DecodePolicy&, OperationBudget&, StaticTypeSupport&) noexcept;
    explicit operator bool() const noexcept;
    Status borrow_sample(const T&, ConstSampleRef&) const noexcept;
    Status borrow_sample(T&, SampleRef&) const noexcept;
    Status borrow_sample(const T&&, ConstSampleRef&) const = delete;
    Status borrow_sample(T&&, SampleRef&) const = delete;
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
    // Preserve existing typed direct APIs for codec-only consumers.
    static Status data_to_string(const T&, const PrintOptions&, OperationBudget&, std::string&) noexcept;
    static std::string_view type_name() noexcept;
    static Status size(const T&, const ValidatedProfile&, OperationBudget&, std::size_t&) noexcept;
    static Status serialize(const T&, const ValidatedProfile&, OperationBudget&, Bytes&) noexcept;
    // Bounded caller span; failure written=0 and entire caller span unchanged; no direct Core/zero-copy promise.
    static Status serialize_into(const T&, const ValidatedProfile&, MutableByteView, OperationBudget&, std::size_t& written) noexcept;
    static Status deserialize(ByteView, const DecodePolicy&, T&, OperationBudget&) noexcept;
    // Bare exact rejects trailing bytes; prefix reports consumed only on success. Explicit RX profile.
    static Status deserialize_bare_exact(ByteView, const ValidatedProfile&, T&, OperationBudget&) noexcept;
    static Status deserialize_bare_prefix(ByteView, const ValidatedProfile&, T&, OperationBudget&, std::size_t& consumed) noexcept;
    // Historical design spelling: exact semantics only; retain solely if consumer audit requires it.
    static Status deserialize_bare(ByteView, const ValidatedProfile&, T&, OperationBudget&) noexcept;
    static Status deserialize_framed_prefix(ByteView, FramedExtent, const DecodePolicy&, T&, OperationBudget&, std::size_t& consumed) noexcept;
    static Status key_hash(const T&, OperationBudget&, KeyHash&) noexcept;
private:
    std::shared_ptr<const void> binding_identity() const noexcept override;
    struct State { ValidatedProfile profile; DecodePolicy decode; SizeBound maximum; bool keyed; };
    std::shared_ptr<const State> state_;
};
}
