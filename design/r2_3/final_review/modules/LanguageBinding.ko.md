# LanguageBinding — R2.3 final-review candidate
Basis 1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4; exact contract extracts; lexical class inventory not AST, class diagrams indicate declarations and include relationships, not ownership proof. One product, group is compile/test responsibility.

## API_COMMON

Direct includes: BLD_CORE, DAT, VIEW

```cpp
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
```

~~~mermaid
classDiagram
namespace API_COMMON {
 class API_COMMON_BindingContext
 class API_COMMON_BindingFailureKind
 class API_COMMON_BindingResultKind
 class API_COMMON_BindingOperation
 class API_COMMON_BindingErrorPolicy
 class API_COMMON_BindingFailure
 class API_COMMON_FactoryEpoch
 class API_COMMON_FactoryState
 class API_COMMON_FactoryContext
 class API_COMMON_BindingDataReference
}
~~~

## API_TRAD

Direct includes: API_COMMON

```cpp
// Source candidates: audit/TRADITIONAL_SIGNATURES.tsv (182 records); R2.3 per-method overlay.
// Standalone owns its public reference/allocator/error ABI. Vendor ABI is not imported.
// Existing preview is preserved; standalone public ref/allocator/error mapping still needs exact normative validation.
struct TraditionalTypeReference { TypeRef native; };
struct TraditionalDataReference { BindingDataReference native; };
// Annex C methods delegate to API_COMMON/BLD_CORE/VIEW; no Modern dependency.
// Internal projection seams, not final _ptr/_var signatures. Do not expose native pointers.
Status project_traditional_type(const TypeRef&, OperationBudget&, TraditionalTypeReference&) noexcept;
Status project_traditional_data(const BindingDataReference&, OperationBudget&, TraditionalDataReference&) noexcept;
```

~~~mermaid
classDiagram
namespace API_TRAD {
 class API_TRAD_TraditionalTypeReference
 class API_TRAD_TraditionalDataReference
}
~~~

## API_MODERN

Direct includes: API_COMMON

```cpp
// Historical source-level candidates: audit/MODERN_SIGNATURES.ko.md; R2.3 73-entry overlay.
// Standalone owns Reference/delegate and exception ABI; vendor ABI is not imported.
// 2012 Reference/DELEGATE mapping is independent of Annex C.
struct ModernTypeDelegate { TypeRef native; };
struct ModernDataDelegate { BindingDataReference native; };
// 2012 value() wrappers use common typed access. Additional operations explicit extensions.
// Delegate storage pins borrowed name/member/annotation views; exact standalone Reference ABI pending S05-A/B/C.
Status project_modern_type(const TypeRef&, OperationBudget&, ModernTypeDelegate&) noexcept;
Status project_modern_data(const BindingDataReference&, OperationBudget&, ModernDataDelegate&) noexcept;
```

~~~mermaid
classDiagram
namespace API_MODERN {
 class API_MODERN_ModernTypeDelegate
 class API_MODERN_ModernDataDelegate
}
~~~

## API_INTEROP

Direct includes: API_TRAD, API_MODERN

```cpp
// Existing BindingInteropAccess retained: same immutable TypeRef provenance.
// Explicit type projections only; no TypeObject import or byte serialization dependency.
// Nil maps to nil; nonnil retains the exact immutable native snapshot.
Status to_traditional(const ModernTypeDelegate&, OperationBudget&, TraditionalTypeReference&) noexcept;
Status to_modern(const TraditionalTypeReference&, OperationBudget&, ModernTypeDelegate&) noexcept;
// Cross-PSM mutable data/loan aliasing is not part of this extension.
```

~~~mermaid
classDiagram
namespace API_INTEROP {

}
~~~

## API_INTEROP_FULL

Direct includes: API_INTEROP, TOBJ_IMPORT, TW, TYPEID

```cpp
class VerifiedCompleteType final {
public:
    VerifiedCompleteType() noexcept = default;
    static Status receive(const ParsedTypeObjectSet&, const TypeIdentifier&, const IdentityPolicy&, OperationBudget&, VerifiedCompleteType&) noexcept;
    TypeRef model_type() const noexcept;
    explicit operator bool() const noexcept;
private:
    struct State { TypeRef native; VerifiedTypeEvidence evidence; TypeIdentifier root; };
    std::shared_ptr<const State> state_;
};
// Existing dual PSM projection extension is implemented by API_INTEROP, using model_type().
// Receive validates requested Complete root/scope and semantic import before publication.
// Neither PSM nor this extension authenticates peer identity or missing source witnesses.
```

~~~mermaid
classDiagram
namespace API_INTEROP_FULL {
 class API_INTEROP_FULL_VerifiedCompleteType
 class API_INTEROP_FULL_State
}
~~~

## API_TRAD_FULL

Direct includes: API_TRAD, TOBJ_IMPORT, FRONT_SPI

```cpp
class TraditionalFullContext final {
public:
    static Status create(std::shared_ptr<FactoryContext>, std::shared_ptr<const ExternalTypeSource>, std::shared_ptr<SourceResolver>, const ParseOptions&, OperationBudget&, TraditionalFullContext&) noexcept;
    Status load_uri(std::string_view, OperationBudget&, ModelDocument&, ParseFailure* = nullptr) const noexcept;
    Status load_document(const SourceText&, OperationBudget&, ModelDocument&, ParseFailure* = nullptr) const noexcept;
    Status import_type(const VerifiedTypeEvidence&, const TypeIdentifier&, OperationBudget&, TypeRef&) const noexcept;
private:
    // Both full facades delegate to one private composition implementation, without cross-PSM dependency.
    struct State;
    std::shared_ptr<const State> state_;
};
```

~~~mermaid
classDiagram
namespace API_TRAD_FULL {
 class API_TRAD_FULL_TraditionalFullContext
}
~~~

## API_MODERN_FULL

Direct includes: API_MODERN, TOBJ_IMPORT, FRONT_SPI

```cpp
class ModernFullContext final {
public:
    static Status create(std::shared_ptr<FactoryContext>, std::shared_ptr<const ExternalTypeSource>, std::shared_ptr<SourceResolver>, const ParseOptions&, OperationBudget&, ModernFullContext&) noexcept;
    Status load_uri(std::string_view, OperationBudget&, ModelDocument&, ParseFailure* = nullptr) const noexcept;
    Status load_document(const SourceText&, OperationBudget&, ModelDocument&, ParseFailure* = nullptr) const noexcept;
    Status import_type(const VerifiedTypeEvidence&, const TypeIdentifier&, OperationBudget&, TypeRef&) const noexcept;
private:
    // Both full facades delegate to one private composition implementation, without cross-PSM dependency.
    struct State;
    std::shared_ptr<const State> state_;
};
```

~~~mermaid
classDiagram
namespace API_MODERN_FULL {
 class API_MODERN_FULL_ModernFullContext
}
~~~

