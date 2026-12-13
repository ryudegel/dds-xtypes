# TypeSupport — current class and interface design

기준 `1eaf3d2a62c90a266e13f57cf403e81594e6b32e`. 계약 원본 [CONTRACTS.md](../../../../r2/CONTRACTS.md), existing source [TypeSupport.tsv](../source/TypeSupport.tsv). 설계 선언과 실제 source ledger는 별도. 기존 source record가 없는 책임도 미구현/보강으로 유지. [전체 모듈 클래스 관계 DOT](../diagrams/TypeSupport.dot), [관계 인덱스](../CLASS_RELATIONS.tsv). 

## SUP_COMMON

Neutral common TypeSupport execution; no model or DDS entities. Direct dependencies: COMMON. Design disposition: `NEW_CONTRACT`.

- 기존 재사용 근거: Existing typed codecs and common key routines
- 잔여 구현 계약: Common execution base, safe sample refs/owned sample, bounded print
- 검토 차단: A13/S05
- [계약 헤더](../../../../r2/contracts/SUP_COMMON.hpp), blob `0b35a204f42fd6f1a470ddaba4c97f2ba9e305b0` (manifest body match).

```mermaid
classDiagram
  class C287["ConstSampleRef"]
  class C287 {
    <<design>>
  }
  class C288["SampleRef"]
  class C288 {
    <<design>>
  }
  class C289["OwnedSample"]
  class C289 {
    <<design>>
  }
  class C290["PrintOptions"]
  class C290 {
    <<struct>>
  }
  class C291["PrintSink"]
  class C291 {
    <<design>>
  }
  class C292["TypeSupport"]
  class C292 {
    <<design>>
  }

```

### Exact contract declarations (design only)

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
    virtual std::shared_ptr<const void> binding_identity() const noexcept = 0;
};
```

## SUP_STATIC

Minimal static support; registration adapter separate. Direct dependencies: STAT, SUP_COMMON. Design disposition: `PARTIAL_REUSE`.

- 기존 재사용 근거: Existing typed static codec/key routines
- 잔여 구현 계약: Derived common support, typed borrow/create/copy/print; no DAT dependency
- 검토 차단: A04/A05/S05
- [계약 헤더](../../../../r2/contracts/SUP_STATIC.hpp), blob `57300263dc14c6840bd06b89e898273b8796df36` (manifest body match).

```mermaid
classDiagram
  class C293["StaticTypeSupport"]
  class C293 {
    <<design>>
  }
  class C294["StaticTypeSupport::State"]
  class C294 {
    <<struct>>
  }
  C294 ..> C293 : nested declaration
```

### Exact contract declarations (design only)

```cpp
template<class T> class StaticTypeSupport final : public TypeSupport {
public:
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

## SUP_DYNAMIC

Dynamic support composition. Direct dependencies: DYN, SCHEMA_NATIVE, SUP_COMMON. Design disposition: `PARTIAL_REUSE`.

- 기존 재사용 근거: Existing dynamic typed bindings and fixed key path
- 잔여 구현 계약: Derived bound support, sample factory and execution, diagnostic print
- 검토 차단: A12/S05
- [계약 헤더](../../../../r2/contracts/SUP_DYNAMIC.hpp), blob `2f96f7e208790ba718fd55ecdcdcf49a296b63e0` (manifest body match).

```mermaid
classDiagram
  class C295["DynamicSupportOptions"]
  class C295 {
    <<struct>>
  }
  class C296["DynamicTypeSupport"]
  class C296 {
    <<design>>
  }
  class C297["DynamicTypeSupport::State"]
  class C297 {
    <<struct>>
  }
  C297 ..> C296 : nested declaration
```

### Exact contract declarations (design only)

```cpp
struct DynamicSupportOptions { ValidatedProfile profile; ReceiveCompatibility receive; bool prepare_key_hash; std::optional<DataAccessLimits> default_data_limits; };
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
    Status deserialize(ByteView, NativeData&, OperationBudget&) const noexcept; // exact same-type profile
    Status deserialize_framed_prefix(ByteView, FramedExtent, NativeData&, OperationBudget&, std::size_t& consumed) const noexcept;
    Status deserialize_bare_prefix(ByteView, NativeData&, OperationBudget&, std::size_t& consumed) const noexcept;
    Status bind_reader(const WirePlan& writer, const ConversionPlan&, ReceiveCompatibility, OperationBudget&, DynamicDecoder&) const noexcept; // explicit remote writer plan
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
    struct State { TypeRef type; ValueLayout layout; ValidatedProfile profile; WirePlan plan; DynamicEncoder encoder; DynamicDecoder decoder; std::optional<BoundKeyHash> key; bool keyless; std::string type_name; std::optional<DataAccessLimits> default_data_limits; };
    std::shared_ptr<const State> state_;
};
```

## SUP_CONVERT

Explicit static/dynamic bridge. Direct dependencies: DAT, STAT, COMP_NATIVE, SCHEMA_NATIVE. Design disposition: `NEW_CONTRACT`.

- 기존 재사용 근거: Existing native typed storage/semantic helpers
- 잔여 구현 계약: Explicit compatible typed conversion; no serialization roundtrip
- 검토 차단: S05/S13
- [계약 헤더](../../../../r2/contracts/SUP_CONVERT.hpp), blob `17c66bd6eddd12658be56e285bbd6efc35f0cdf0` (manifest body match).

No class definition in this responsibility block; free-function/alias interface below remains authoritative.

### Exact contract declarations (design only)

```cpp
// T must provide reviewed typed access/semantic metadata; no sizeof(T) or wire roundtrip.
// Same semantic type only in the first bridge; evolution requires an explicit separate conversion contract.
template<class T> Status to_native_data(const T&, NativeData&, OperationBudget&) noexcept;
template<class T> Status from_native_data(const NativeData&, T&, OperationBudget&) noexcept;
```

## DDS_COMPOSE

DDS product wiring; optional built-in types registration. Direct dependencies: SUP_STATIC, SUP_DYNAMIC, MATCH, REGISTRY, TOBJ_IMPORT, SUP_CONVERT. Design disposition: `BLOCKED_ABI`.

- 기존 재사용 근거: Existing native import and binding extension; actual DDS Core not supplied
- 잔여 구현 계약: Public TypeSupport standard facades, registration, four builtins, CDR attachments/pins
- 검토 차단: S05/A05/A07/A09/S11
- [계약 헤더](../../../../r2/contracts/DDS_COMPOSE.hpp), blob `c3a6d72eb44a854347d3a7c559e8be7b77978a79` (manifest body match).

```mermaid
classDiagram
  class C311["TypeAdvertisement"]
  class C311 {
    <<struct>>
  }
  class C312["StaticTypeAdvertisement"]
  class C312 {
    <<struct>>
  }
  class C313["PublicTypeSupport"]
  class C313 {
    <<design>>
  }
  class C314["PublicFooTypeSupport"]
  class C314 {
    <<design>>
  }
  class C315["PublicDynamicTypeSupport"]
  class C315 {
    <<design>>
  }
  class C316["CdrBufferLease"]
  class C316 {
    <<design>>
  }
  class C317["CdrSampleAttachment"]
  class C317 {
    <<design>>
  }
  class C318["BuiltinTypeKind"]
  class C318 {
    <<enumeration>>
  }
  class C319["BuiltinTypeDefinition"]
  class C319 {
    <<struct>>
  }
  class C320["BuiltinTypeSet"]
  class C320 {
    <<struct>>
  }
  C313 <|-- C314
  C314 <|-- C315
```

### Exact contract declarations (design only)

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
    virtual Status register_type(ParticipantRegistration&, std::string_view, OperationBudget&) noexcept = 0;
    virtual std::string_view get_type_name() const noexcept = 0;
    virtual Status get_type(OperationBudget&, TypeRef&) const noexcept = 0;
    virtual std::shared_ptr<const TypeSupport> execution() const noexcept = 0;
    Status print_data(const ConstSampleRef&, const PrintOptions&, PrintSink&, OperationBudget&) const noexcept;
};
template<class T> class PublicFooTypeSupport : public PublicTypeSupport {
public:
    virtual Status create_sample(const NativeData& src, OperationBudget&, T& out) const noexcept = 0;
    virtual Status create_dynamic_sample(const T& src, OperationBudget&, NativeData& out) const noexcept = 0;
};
class PublicDynamicTypeSupport : public PublicFooTypeSupport<NativeData> {
public:
    static Status create_type_support(const TypeRef&, PublicSupportContext&, OperationBudget&, std::shared_ptr<PublicDynamicTypeSupport>&) noexcept;
    static Status delete_type_support(std::shared_ptr<PublicDynamicTypeSupport>&) noexcept;
};
// A09 adapter-only attachment. No NativeData representation change or extra history cache.
class CdrBufferLease final {
public:
    CdrBufferLease() noexcept = default;
    explicit operator bool() const noexcept;
    ByteView view() const noexcept; // valid while the lease remains alive; immutable storage
private:
    friend class CdrSampleAttachment;
    std::shared_ptr<const Bytes> bytes_;
};
class CdrSampleAttachment final {
public:
    // Copy external input before publication; profile/extent validated, payload unverified.
    Status set_cdr_buffer(ByteView, const ValidatedProfile&, OperationBudget&) noexcept;
    Status get_cdr_buffer(CdrBufferLease&) const noexcept;
    Status get_profile(ValidatedProfile&) const noexcept;
    void clear() noexcept;
private:
    std::shared_ptr<const Bytes> bytes_;
    ValidatedProfile profile_;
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

## Boundary links

71 cross-group declaration-reference links (lexical candidates except explicit bases/nesting); full rows and ambiguous names in global tables. No claim of C++ semantic resolution, ownership or build success. Existing source method descriptions remain in I01 ledger; declarations in this document are exact contract text, not implemented code.
