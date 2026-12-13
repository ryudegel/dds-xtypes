#pragma once
// R2 DESIGN ONLY: Neutral common TypeSupport execution; no model or DDS entities
#include "COMMON.hpp"
namespace dds::xtypes::design_r2 {
template<class T> class StaticTypeSupport;
class DynamicTypeSupport;
class TypeSupport;
class TypeRegistry; // local binding identity authority, no reverse include
// Internal synchronous nonescaping lvalue borrows; only trusted typed adapters can mint.
// Binding pin is not sample ownership. Caller retains stable sample and excludes concurrent access,
// move/reset/delete/rebind throughout one synchronous operation scope (mint, use, discard).
// Do not retain beyond that scope or capture asynchronously. Public persistent handles must own/pin sample lifetime.
// A support binding identity is local provenance, NOT a wire TypeIdentifier.
class ConstSampleRef final {
public:
    ConstSampleRef() noexcept = default;
private:
    const void* address_ = nullptr;
    std::shared_ptr<const void> binding_;
    friend class TypeSupport;
    template<class T> friend class StaticTypeSupport;
    friend class DynamicTypeSupport;
};
class SampleRef final {
public:
    SampleRef() noexcept = default;
private:
    void* address_ = nullptr;
    std::shared_ptr<const void> binding_;
    friend class TypeSupport;
    template<class T> friend class StaticTypeSupport;
    friend class DynamicTypeSupport;
};
class OwnedSample final {
public:
    OwnedSample() noexcept = default;
    OwnedSample(OwnedSample&&) noexcept = default;
    OwnedSample& operator=(OwnedSample&&) noexcept; // release old sample before its binding/module pin
    OwnedSample(const OwnedSample&) = delete;
    OwnedSample& operator=(const OwnedSample&) = delete;
    explicit operator bool() const noexcept;
private:
    // Allocator-aware deleter is installed at creation and retained through destruction.
    // Destruction order: sample before binding state.
    std::shared_ptr<const void> binding_;
    std::shared_ptr<void> sample_;
    friend class TypeSupport;
    template<class T> friend class StaticTypeSupport;
    friend class DynamicTypeSupport;
};
// Diagnostic rendering is explicit and bounded, not XML/JSON exchange or implicit logging.
struct PrintOptions { std::size_t max_output_bytes, max_collection_elements, max_depth; };
class PrintSink {
public:
    virtual ~PrintSink() noexcept = default;
protected:
    PrintSink() noexcept = default;
    PrintSink(const PrintSink&) = delete;
    PrintSink& operator=(const PrintSink&) = delete;
public:
    virtual Status write(std::string_view) noexcept = 0; // synchronous; I/O may be partial on failure
};
// Internal common execution interface. Public DDS PSM names/signatures are separate.
class TypeSupport {
public:
    virtual ~TypeSupport() noexcept = default;
    virtual std::string_view get_type_name() const noexcept = 0; // valid handle; stable backing state
    virtual Status get_profile(ValidatedProfile&) const noexcept = 0;
    virtual Status is_keyed(bool&) const noexcept = 0;
    virtual Status get_serialized_sample_size(const ConstSampleRef&, OperationBudget&, std::size_t&) const noexcept = 0;
    virtual Status get_serialized_sample_max_size(SizeBound&) const noexcept = 0;
    virtual Status serialize(const ConstSampleRef&, OperationBudget&, Bytes&) const noexcept = 0;
    // Failure: written=0; entire caller span unchanged. May use scratch/copy; no zero-copy promise.
    virtual Status serialize_into(const ConstSampleRef&, MutableByteView, OperationBudget&, std::size_t& written) const noexcept = 0;
    virtual Status deserialize(ByteView, const SampleRef&, OperationBudget&) const noexcept = 0;
    virtual Status get_key_hash(const ConstSampleRef&, OperationBudget&, KeyHash&) const noexcept = 0;
    virtual Status create_data(OperationBudget&, OwnedSample&) const noexcept = 0;
    virtual Status copy_data(const ConstSampleRef&, const SampleRef&, OperationBudget&) const noexcept = 0;
    virtual Status data_to_string(const ConstSampleRef&, const PrintOptions&, OperationBudget&, std::string&) const noexcept = 0;
    Status print_data(const ConstSampleRef&, const PrintOptions&, PrintSink&, OperationBudget&) const noexcept;
    Status delete_data(OwnedSample&) const noexcept;
    Status borrow_data(const OwnedSample&, ConstSampleRef&) const noexcept;
    Status borrow_data(OwnedSample&, SampleRef&) const noexcept;
    Status borrow_data(const OwnedSample&&, ConstSampleRef&) const = delete;
    Status borrow_data(OwnedSample&&, SampleRef&) const = delete;
protected:
    TypeSupport() noexcept = default;
    // Concrete immutable execution handles may copy their shared state; no public base assignment.
    TypeSupport(const TypeSupport&) noexcept = default;
    TypeSupport& operator=(const TypeSupport&) noexcept = default;
    TypeSupport(TypeSupport&&) noexcept = default;
    TypeSupport& operator=(TypeSupport&&) noexcept = default;
    friend class TypeRegistry;
    virtual std::shared_ptr<const void> binding_identity() const noexcept = 0;
};
}
