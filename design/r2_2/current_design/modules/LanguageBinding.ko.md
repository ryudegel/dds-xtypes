# LanguageBinding — R2.2 current contract declarations

Basis c0b4d1ac88dbc5a455a992d9f733b1f4ea2ef3d2, manifest blob 08cb23ec318539020b475dd6658d2ce630437409. Exact bodies copied; aliases refer existing production types, not new classes. Lexical diagrams [DOT](../diagrams/LanguageBinding.dot) show declaration/nested structure, not inferred ownership. Explicit logical edges in runtime_modules.dot; detailed lifetime flows separate. No AST/render/compile.

## API_COMMON — Internal mapping and status translation only

Direct dependencies: BLD_CORE,DAT,VIEW; [header](../../../r2/contracts/API_COMMON.hpp) blob 7d085bf629f4417cb1c47dae5f3e437dff5cafa1

```cpp
struct BindingContext { Limits limits; DataAccessLimits data_limits; };
enum class BindingFailureKind { BadParameter, Precondition, Unsupported, OutOfResources, NoData, Error };
enum class BindingResultKind { ReturnCode, ReferenceOrNil, Predicate, ScalarValue };
enum class BindingOperation { General, MemberLookup, FactoryCreate, FactoryDelete, LoanAcquire, LoanReturn, ProviderLoad, WireReceive };
struct BindingErrorPolicy { BindingResultKind result; BindingOperation operation; };
struct BindingFailure { BindingFailureKind kind; Status native_status; };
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

## API_TRAD — Independent Traditional PSM; exact Annex C mapping gate open

Direct dependencies: API_COMMON; [header](../../../r2/contracts/API_TRAD.hpp) blob 352fcf39b18b188263df03fa918e48262f5adfed

```cpp
// Public signature authority: audit/TRADITIONAL_SIGNATURES.tsv (182 records).
// Existing preview is preserved; actual DDS Core adapter binds public ref/allocator/error types.
struct TraditionalTypeReference { TypeRef native; };
struct TraditionalDataReference { BindingDataReference native; };
// Annex C methods delegate to API_COMMON/BLD_CORE/VIEW; no Modern dependency.
// Internal projection seams, not final _ptr/_var signatures. Do not expose native pointers.
Status project_traditional_type(const TypeRef&, OperationBudget&, TraditionalTypeReference&) noexcept;
Status project_traditional_data(const BindingDataReference&, OperationBudget&, TraditionalDataReference&) noexcept;
```

## API_MODERN — Independent Modern PSM; official archive audit open

Direct dependencies: API_COMMON; [header](../../../r2/contracts/API_MODERN.hpp) blob 40d91815c41f46e61049c45053b228ea5ff95f7f

```cpp
// Public source-level signature authority: audit/MODERN_SIGNATURES.ko.md.
// 2012 Reference/DELEGATE mapping is independent of Annex C.
struct ModernTypeDelegate { TypeRef native; };
struct ModernDataDelegate { BindingDataReference native; };
// 2012 value() wrappers use common typed access. Additional operations explicit extensions.
// Delegate storage pins borrowed name/member/annotation views; exact Reference ABI pending S05.
Status project_modern_type(const TypeRef&, OperationBudget&, ModernTypeDelegate&) noexcept;
Status project_modern_data(const BindingDataReference&, OperationBudget&, ModernDataDelegate&) noexcept;
```

## API_INTEROP — Optional explicit interop, not required by either PSM

Direct dependencies: API_TRAD,API_MODERN; [header](../../../r2/contracts/API_INTEROP.hpp) blob f31554415c15b6677a759cc8c3e485775552fced

```cpp
// Existing BindingInteropAccess retained: same immutable TypeRef provenance.
// Explicit type projections only; no TypeObject import or byte serialization dependency.
// Nil maps to nil; nonnil retains the exact immutable native snapshot.
Status to_traditional(const ModernTypeDelegate&, OperationBudget&, TraditionalTypeReference&) noexcept;
Status to_modern(const TraditionalTypeReference&, OperationBudget&, ModernTypeDelegate&) noexcept;
// Cross-PSM mutable data/loan aliasing is not part of this extension.
```

## API_INTEROP_FULL — Optional verified Complete receive and dual PSM extension composition

Direct dependencies: API_INTEROP,TOBJ_IMPORT,TW,TYPEID; [header](../../../r2/contracts/API_INTEROP_FULL.hpp) blob 2b0a23d28b38444ea84154b81506eb97e13456f1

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

## API_TRAD_FULL — Traditional explicit provider/import composition; backend injected

Direct dependencies: API_TRAD,TOBJ_IMPORT,FRONT_SPI; [header](../../../r2/contracts/API_TRAD_FULL.hpp) blob 92dba3b026d778d0bb9f16766d9711f4a1303340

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

## API_MODERN_FULL — Modern explicit provider/import composition; backend injected

Direct dependencies: API_MODERN,TOBJ_IMPORT,FRONT_SPI; [header](../../../r2/contracts/API_MODERN_FULL.hpp) blob 74490f77c6a993367a2c30d95c8429649ed25e2d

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
