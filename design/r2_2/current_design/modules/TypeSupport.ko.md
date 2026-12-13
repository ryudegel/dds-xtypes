# TypeSupport — R2.2 current contract declarations

Basis c0b4d1ac88dbc5a455a992d9f733b1f4ea2ef3d2, manifest blob 08cb23ec318539020b475dd6658d2ce630437409. Exact bodies copied; aliases refer existing production types, not new classes. Lexical diagrams [DOT](../diagrams/TypeSupport.dot) show declaration/nested structure, not inferred ownership. Explicit logical edges in runtime_modules.dot; detailed lifetime flows separate. No AST/render/compile.

## SUP_COMMON — Neutral common TypeSupport execution; no model or DDS entities

Direct dependencies: COMMON; [header](../../../r2/contracts/SUP_COMMON.hpp) blob ef8d3af09b837fee2bc00ba00c1f7cb653a0902b

```cpp
template<class T> class StaticTypeSupport;
class DynamicTypeSupport;
class TypeSupport;
// Internal synchronous borrowed views; only trusted typed adapters can mint.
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
protected:
    TypeSupport() noexcept = default;
    // Concrete immutable execution handles may copy their shared state; no public base assignment.
    TypeSupport(const TypeSupport&) noexcept = default;
    TypeSupport& operator=(const TypeSupport&) noexcept = default;
    TypeSupport(TypeSupport&&) noexcept = default;
    TypeSupport& operator=(TypeSupport&&) noexcept = default;
    virtual std::shared_ptr<const void> binding_identity() const noexcept = 0;
};
```

## SUP_STATIC — Minimal static support; registration adapter separate

Direct dependencies: STAT,SUP_COMMON; [header](../../../r2/contracts/SUP_STATIC.hpp) blob 9c171f2f86b398c094e08dfd9bb25fdc705e5318

```cpp
template<class T> class StaticTypeSupport final : public TypeSupport {
public:
    // Mutation/deserialization and copy_data require the same reviewed StaticPublishTraits<T> as STAT.
    // Do not admit arbitrary T to a strong-guarantee TypeSupport if typed publication is unproved.
    static Status create(const ValidatedProfile&, const DecodePolicy&, OperationBudget&, StaticTypeSupport&) noexcept;
    explicit operator bool() const noexcept;
    Status borrow_sample(const T&, ConstSampleRef&) const noexcept;
    Status borrow_sample(T&, SampleRef&) const noexcept;
    std::string_view get_type_name() const noexcept override;
    Status get_profile(ValidatedProfile&) const noexcept override;
    Status is_keyed(bool&) const noexcept override;
    Status get_serialized_sample_size(const ConstSampleRef&, OperationBudget&, std::size_t&) const noexcept override;
    Status get_serialized_sample_max_size(SizeBound&) const noexcept override;
    Status serialize(const ConstSampleRef&, OperationBudget&, Bytes&) const noexcept override;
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
    // Bounded caller span; not a promise of direct Core writes or zero-copy.
    static Status serialize_into(const T&, const ValidatedProfile&, MutableByteView, OperationBudget&, std::size_t& written) noexcept;
    static Status deserialize(ByteView, const DecodePolicy&, T&, OperationBudget&) noexcept;
    static Status deserialize_bare(ByteView, const ValidatedProfile&, T&, OperationBudget&) noexcept;
    static Status deserialize_framed_prefix(ByteView, FramedExtent, const DecodePolicy&, T&, OperationBudget&, std::size_t& consumed) noexcept;
    static Status key_hash(const T&, OperationBudget&, KeyHash&) noexcept;
private:
    std::shared_ptr<const void> binding_identity() const noexcept override;
    struct State { ValidatedProfile profile; DecodePolicy decode; SizeBound maximum; bool keyed; };
    std::shared_ptr<const State> state_;
};
```

## SUP_DYNAMIC — Dynamic support composition

Direct dependencies: DYN,SCHEMA_NATIVE,SUP_COMMON; [header](../../../r2/contracts/SUP_DYNAMIC.hpp) blob c4bf29961bc3f3ddd0afdf21dbef9a1a4a92cc1e

```cpp
// profile is transmit selection; decode is independent bounded receive policy.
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
    Status serialize_into(const NativeData&, MutableByteView, OperationBudget&, std::size_t& written) const noexcept;
    Status deserialize(ByteView, NativeData&, OperationBudget&) const noexcept; // framed exact; admitted receive profile, not transmit profile
    Status deserialize_framed_prefix(ByteView, FramedExtent, NativeData&, OperationBudget&, std::size_t& consumed) const noexcept;
    Status deserialize_bare_exact(ByteView, const ValidatedProfile& receive_profile, NativeData&, OperationBudget&) const noexcept;
    Status deserialize_bare_prefix(ByteView, const ValidatedProfile& receive_profile, NativeData&, OperationBudget&, std::size_t& consumed) const noexcept;
    Status bind_reader(const WirePlan& writer, const ConversionPlan&, OperationBudget&, DynamicDecoder&) const noexcept; // explicit remote writer plan, admitted by stored decode policy
    Status key_hash(const NativeData&, OperationBudget&, KeyHash&) const noexcept;
    Status data_to_string(const NativeData&, const PrintOptions&, OperationBudget&, std::string&) const noexcept;
    Status borrow_sample(const NativeData&, ConstSampleRef&) const noexcept;
    Status borrow_sample(NativeData&, SampleRef&) const noexcept;
    std::string_view get_type_name() const noexcept override;
    Status get_profile(ValidatedProfile&) const noexcept override;
    Status is_keyed(bool&) const noexcept override;
    Status get_serialized_sample_size(const ConstSampleRef&, OperationBudget&, std::size_t&) const noexcept override;
    Status get_serialized_sample_max_size(SizeBound&) const noexcept override;
    Status serialize(const ConstSampleRef&, OperationBudget&, Bytes&) const noexcept override;
    Status serialize_into(const ConstSampleRef&, MutableByteView, OperationBudget&, std::size_t&) const noexcept override;
    Status deserialize(ByteView, const SampleRef&, OperationBudget&) const noexcept override;
    Status get_key_hash(const ConstSampleRef&, OperationBudget&, KeyHash&) const noexcept override;
    Status create_data(OperationBudget&, OwnedSample&) const noexcept override;
    Status copy_data(const ConstSampleRef&, const SampleRef&, OperationBudget&) const noexcept override;
    Status data_to_string(const ConstSampleRef&, const PrintOptions&, OperationBudget&, std::string&) const noexcept override;
private:
    std::shared_ptr<const void> binding_identity() const noexcept override;
    struct ReceivePlan { ValidatedProfile profile; DynamicDecoder decoder; };
    struct State { TypeRef type; ValueLayout layout; ValidatedProfile profile; DecodePolicy decode; WirePlan plan; DynamicEncoder encoder; std::vector<ReceivePlan> receive_plans; std::optional<BoundKeyHash> key; bool keyless; std::string type_name; std::optional<DataAccessLimits> default_data_limits; };
    std::shared_ptr<const State> state_;
};
```

## SUP_CONVERT — Explicit static/dynamic bridge

Direct dependencies: DAT,STAT,COMP_NATIVE,SCHEMA_NATIVE; [header](../../../r2/contracts/SUP_CONVERT.hpp) blob 114df62bf9c91803b91778d817172f0fb78da0b0

```cpp
// T must provide reviewed typed access/semantic metadata; no sizeof(T) or wire roundtrip.
// Same semantic type only in the first bridge; evolution requires an explicit separate conversion contract.
// from_native_data uses a private typed candidate and the reviewed StaticPublishTraits<T> preflight/publication; no partial target mutation.
template<class T> Status to_native_data(const T&, NativeData&, OperationBudget&) noexcept;
template<class T> Status from_native_data(const NativeData&, T&, OperationBudget&) noexcept;
```

## DDS_COMPOSE — DDS product wiring; optional built-in types registration

Direct dependencies: SUP_STATIC,SUP_DYNAMIC,MATCH,REGISTRY,TOBJ_IMPORT,SUP_CONVERT; [header](../../../r2/contracts/DDS_COMPOSE.hpp) blob 596d3c4926ee79e5e08f817af150c1a6f35dfb6d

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
// This is metadata preparation only; actual static registration ABI remains S05.
struct StaticTypeAdvertisement {
    VerifiedOrdinaryMapping mapping;
    TypeInformation information;
};
Status prepare_static_advertisement(const VerifiedOrdinaryMapping&, std::size_t max_advertised_dependencies, OperationBudget&, StaticTypeAdvertisement&) noexcept;
// Standard get_type() projection for a static type is explicit/lazy, never a codec prerequisite.
// Adapter must first validate correspondence with its local typed metadata.
Status project_static_type(const VerifiedOrdinaryMapping&, OperationBudget&, TypeRef&) noexcept;
// Public PSM logical contracts; exact DDS participant/ref/ReturnCode ABI remains S05.
// These names are design-only to avoid collisions with the neutral execution classes.
class ParticipantRegistration;
class PublicSupportContext;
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
Status register_builtin_types(TypeRegistry&, const BuiltinTypeSet&, OperationBudget&, std::vector<RegistrationToken>&) noexcept;
// DDS participant enable is the owning lifecycle boundary; no partial publication.
```
