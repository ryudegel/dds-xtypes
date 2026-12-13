# TypeSupport — R2.3 final-review candidate
Basis 1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4; exact contract extracts; lexical class inventory not AST, class diagrams indicate declarations and include relationships, not ownership proof. One product, group is compile/test responsibility.

## SUP_COMMON

Direct includes: COMMON

```cpp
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
```

~~~mermaid
classDiagram
namespace SUP_COMMON {
 class SUP_COMMON_TypeRegistry
 class SUP_COMMON_ConstSampleRef
 class SUP_COMMON_SampleRef
 class SUP_COMMON_OwnedSample
 class SUP_COMMON_PrintOptions
 class SUP_COMMON_PrintSink
 class SUP_COMMON_TypeSupport
}
~~~

## SUP_STATIC

Direct includes: STAT, SUP_COMMON

```cpp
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
```

~~~mermaid
classDiagram
namespace SUP_STATIC {
 class SUP_STATIC_StaticTypeSupport
 class SUP_STATIC_State
}
~~~

## SUP_DYNAMIC

Direct includes: DYN, SCHEMA_NATIVE, SUP_COMMON

```cpp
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
```

~~~mermaid
classDiagram
namespace SUP_DYNAMIC {
 class SUP_DYNAMIC_DynamicSupportOptions
 class SUP_DYNAMIC_DynamicTypeSupport
 class SUP_DYNAMIC_ReceivePlan
 class SUP_DYNAMIC_State
}
~~~

## SUP_CONVERT

Direct includes: DAT, STAT, COMP_NATIVE, SCHEMA_NATIVE

```cpp
// T must provide reviewed typed access/semantic metadata; no sizeof(T) or wire roundtrip.
// Same semantic type only in the first bridge; evolution requires an explicit separate conversion contract.
// from_native_data uses a private typed candidate and the reviewed StaticPublishTraits<T> preflight/publication; no partial target mutation.
template<class T> Status to_native_data(const T&, NativeData&, OperationBudget&) noexcept;
template<class T> Status from_native_data(const NativeData&, T&, OperationBudget&) noexcept;
```

~~~mermaid
classDiagram
namespace SUP_CONVERT {

}
~~~

## DDS_COMPOSE

Direct includes: SUP_STATIC, SUP_DYNAMIC, MATCH, REGISTRY, TOBJ_IMPORT, SUP_CONVERT

```cpp
// Compose owns the optional TypeObject/registration dependencies, not native codecs.
// A prepared value is not registration authority; registry revalidates native-root correspondence.
struct TypeAdvertisement {
    TypeRef native;
    TypeIdentifier complete_root, minimal_root;
    VerifiedTypeEvidence complete, minimal;
    VerifiedOrdinaryMapping ordinary_mapping;
    TypeInformation information;
};
Status prepare_type_advertisement(const TypeRef&, const IdentityPolicy&, std::size_t max_advertised_dependencies, OperationBudget&, TypeAdvertisement&) noexcept;
// Static codec correspondence is supplied by a reviewed local product adapter,
// not inferred from a hash, name, sizeof(T), or untrusted metadata.
// Metadata preparation only; standalone typed correspondence proof and registration remain S05-A/D.
struct StaticTypeAdvertisement {
    VerifiedOrdinaryMapping mapping;
    TypeInformation information;
};
Status prepare_static_advertisement(const VerifiedOrdinaryMapping&, std::size_t max_advertised_dependencies, OperationBudget&, StaticTypeAdvertisement&) noexcept;
// Standard get_type() projection for a static type is explicit/lazy, never a codec prerequisite.
// Adapter must first validate correspondence with its local typed metadata.
Status project_static_type(const VerifiedOrdinaryMapping&, OperationBudget&, TypeRef&) noexcept;
// Standalone public PSM logical contracts; exact self-owned ref/ReturnCode and seam remain S05-A/B/D.
// Actual external product ABI is deferred S05-F.
// These names are design-only to avoid collisions with the neutral execution classes.
// Narrow composition boundary, not a new DDS participant, registry or history cache.
// Composition only; registry owns participant identity, generation, names and execution pins.
// Private copy of concrete final support prevents rebinding through a mutable external alias.
class ParticipantRegistration final {
public:
    static Status create(std::shared_ptr<TypeRegistry>, OperationBudget&, ParticipantRegistration&) noexcept;
    Status register_dynamic(std::string_view, const DynamicTypeSupport&, const TypeAdvertisement&, OperationBudget&, RegistrationToken&) noexcept;
    template<class T> Status register_static(std::string_view, const StaticTypeSupport<T>&, const StaticTypeAdvertisement&, OperationBudget&, RegistrationToken&) noexcept;
    // Both methods validate exact typed/native correspondence, then submit trusted immutable copies.
    Status unregister_type(RegistrationToken, OperationBudget&) noexcept;
    Status pin_endpoint(RegistrationToken, OperationBudget&, EndpointSupportLease&) noexcept;
private:
    std::shared_ptr<TypeRegistry> registry_;
};
class PublicSupportContext; // explicit factory configuration; no global provider or transport
class PublicTypeSupport {
public:
    virtual ~PublicTypeSupport() noexcept = default;
protected:
    PublicTypeSupport() noexcept = default;
    PublicTypeSupport(const PublicTypeSupport&) = delete;
    PublicTypeSupport& operator=(const PublicTypeSupport&) = delete;
public:
    virtual Status register_type(ParticipantRegistration&, std::string_view, OperationBudget&) noexcept = 0;
    virtual std::string_view get_type_name() const noexcept = 0;
    virtual Status get_type(OperationBudget&, TypeRef&) const noexcept = 0;
    virtual std::shared_ptr<const TypeSupport> execution() const noexcept = 0;
    Status print_data(const ConstSampleRef&, const PrintOptions&, PrintSink&, OperationBudget&) const noexcept;
};
template<class T> class PublicFooTypeSupport : public PublicTypeSupport {
public:
    // T publication follows the concrete typed strong-guarantee contract; NativeData specialization uses DAT authority.
    virtual Status create_sample(const NativeData& src, OperationBudget&, T& out) const noexcept = 0;
    virtual Status create_dynamic_sample(const T& src, OperationBudget&, NativeData& out) const noexcept = 0;
};
class PublicDynamicTypeSupport : public PublicFooTypeSupport<NativeData> {
public:
    static Status create_type_support(const TypeRef&, PublicSupportContext&, OperationBudget&, std::shared_ptr<PublicDynamicTypeSupport>&) noexcept;
    static Status delete_type_support(std::shared_ptr<PublicDynamicTypeSupport>&) noexcept;
};
// A09 adapter-only attachment. No NativeData representation change or extra history cache.
// Immutable snapshot owns both bytes and exact profile plus one retained-capacity reservation.
struct AttachmentLimits { std::size_t max_retained_bytes, max_live_snapshots; };
struct AttachmentAccount;
struct AttachmentSnapshot;
class CdrBufferLease final {
public:
    CdrBufferLease() noexcept = default;
    explicit operator bool() const noexcept;
    ByteView view() const & noexcept; // immutable bytes, valid only while this lease is retained
    ByteView view() const && = delete;
    Status get_profile(ValidatedProfile&) const noexcept; // from the same immutable snapshot
private:
    friend class CdrSampleAttachment;
    std::shared_ptr<const AttachmentSnapshot> snapshot_;
};
class CdrSampleAttachment final {
public:
    CdrSampleAttachment() noexcept = default;
    CdrSampleAttachment(CdrSampleAttachment&&) noexcept;
    CdrSampleAttachment& operator=(CdrSampleAttachment&&) noexcept;
    CdrSampleAttachment(const CdrSampleAttachment&) = delete;
    CdrSampleAttachment& operator=(const CdrSampleAttachment&) = delete;
    static Status create(AttachmentLimits, OperationBudget&, CdrSampleAttachment&) noexcept;
    // Reserve peak old pinned + new capacity before copy; profile/extent validated, payload unverified.
    Status set_cdr_buffer(ByteView, const ValidatedProfile&, OperationBudget&) noexcept;
    Status get_cdr_buffer(CdrBufferLease&) const noexcept; // both bytes and profile captured by lease
    void clear() noexcept; // old leases remain valid and charged until last release
private:
    std::shared_ptr<AttachmentAccount> account_;
    std::shared_ptr<const AttachmentSnapshot> current_;
};
// CDR conversion is not attachment. Existing TypeSupport execution methods are the authority.
Status to_cdr_buffer(const TypeSupport&, const ConstSampleRef&, OperationBudget&, Bytes&) noexcept;
Status from_cdr_buffer(const TypeSupport&, ByteView, const SampleRef&, OperationBudget&) noexcept;
enum class BuiltinTypeKind { String, KeyedString, Bytes, KeyedBytes };
struct BuiltinTypeDefinition { BuiltinTypeKind kind; std::string physical_name; TypeRef native; TypeIdentifier root; VerifiedTypeEvidence evidence; };
struct BuiltinTypeSet { std::array<BuiltinTypeDefinition,4> types; };
// Metadata-only historic path; not sufficient evidence for an executable DDS built-in registration.
Status register_builtin_types(TypeRegistry&, const BuiltinTypeSet&, OperationBudget&, std::vector<RegistrationToken>&) noexcept;
// DDS participant enable is the owning lifecycle boundary; no partial publication.
```

~~~mermaid
classDiagram
namespace DDS_COMPOSE {
 class DDS_COMPOSE_TypeAdvertisement
 class DDS_COMPOSE_StaticTypeAdvertisement
 class DDS_COMPOSE_ParticipantRegistration
 class DDS_COMPOSE_PublicSupportContext
 class DDS_COMPOSE_PublicTypeSupport
 class DDS_COMPOSE_PublicFooTypeSupport
 class DDS_COMPOSE_PublicDynamicTypeSupport
 class DDS_COMPOSE_AttachmentLimits
 class DDS_COMPOSE_CdrBufferLease
 class DDS_COMPOSE_CdrSampleAttachment
 class DDS_COMPOSE_BuiltinTypeKind
 class DDS_COMPOSE_BuiltinTypeDefinition
 class DDS_COMPOSE_BuiltinTypeSet
}
~~~

