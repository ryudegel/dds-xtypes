# LanguageBinding — current class and interface design

기준 `1eaf3d2a62c90a266e13f57cf403e81594e6b32e`. 계약 원본 [CONTRACTS.md](../../../../r2/CONTRACTS.md), existing source [LanguageBinding.tsv](../source/LanguageBinding.tsv). 설계 선언과 실제 source ledger는 별도. 기존 source record가 없는 책임도 미구현/보강으로 유지. [전체 모듈 클래스 관계 DOT](../diagrams/LanguageBinding.dot), [관계 인덱스](../CLASS_RELATIONS.tsv). 

## API_COMMON

Internal mapping and status translation only. Direct dependencies: BLD_CORE, DAT, VIEW. Design disposition: `PARTIAL_REUSE`.

- 기존 재사용 근거: BindingMapping.hpp; BindingFacade.hpp
- 잔여 구현 계약: Shared status, factory/loan/sample authority; exact PSM mapping
- 검토 차단: S05/S08/A13
- [계약 헤더](../../../../r2/contracts/API_COMMON.hpp), blob `5be8301f208c98ff3672e1c5baeb9abb453646a1` (manifest body match).

```mermaid
classDiagram
  class C247["BindingContext"]
  class C247 {
    <<struct>>
  }
  class C248["BindingFailureKind"]
  class C248 {
    <<enumeration>>
  }
  class C249["BindingResultKind"]
  class C249 {
    <<enumeration>>
  }
  class C250["BindingOperation"]
  class C250 {
    <<enumeration>>
  }
  class C251["BindingErrorPolicy"]
  class C251 {
    <<struct>>
  }
  class C252["BindingFailure"]
  class C252 {
    <<struct>>
  }
  class C253["FactoryEpoch"]
  class C253 {
    <<struct>>
  }
  class C254["FactoryState"]
  class C254 {
    <<enumeration>>
  }
  class C255["FactoryContext"]
  class C255 {
    <<design>>
  }
  class C256["BindingDataReference"]
  class C256 {
    <<design>>
  }

```

### Exact contract declarations (design only)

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
    explicit FactoryContext(BindingContext);
    ~FactoryContext() noexcept;
    FactoryContext(const FactoryContext&) = delete;
    FactoryContext& operator=(const FactoryContext&) = delete;
    FactoryEpoch epoch() const noexcept;
    FactoryState state() const noexcept;
    Status retire() noexcept;
    // Admission linearization with retire; copy configured limits, never reset a caller's budget.
    Status admit(FactoryEpoch expected, BindingContext&) const noexcept;
private:
    struct State;
    std::shared_ptr<State> state_;
};
// PSM singleton handle is a binding-owned context adapter, not a native global TypeArena.
// Native PSM dispatch; reference copies share owner/lease, not a second sample model.
class BindingDataReference final {
public:
    explicit operator bool() const noexcept;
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
    Status clear(ClearMode, const ValueSelector&, OperationBudget&) noexcept;
    Status item_count(OperationBudget&, std::size_t&) const noexcept;
    Status view_type(TypeRef&) const noexcept;
    TypeRef type() const noexcept; // legacy helper: nil if no active valid view, not public error mapping
private:
    std::variant<std::monostate,std::shared_ptr<NativeData>,std::shared_ptr<LoanLease>> owner_;
};
```

## API_TRAD

Independent Traditional PSM; exact Annex C mapping gate open. Direct dependencies: API_COMMON. Design disposition: `PARTIAL_REUSE`.

- 기존 재사용 근거: traditional/DynamicType.hpp
- 잔여 구현 계약: Traditional type/data public mapping; missing DynamicData full ABI
- 검토 차단: S05
- [계약 헤더](../../../../r2/contracts/API_TRAD.hpp), blob `352fcf39b18b188263df03fa918e48262f5adfed` (manifest body match).

```mermaid
classDiagram
  class C257["TraditionalTypeReference"]
  class C257 {
    <<struct>>
  }
  class C258["TraditionalDataReference"]
  class C258 {
    <<struct>>
  }

```

### Exact contract declarations (design only)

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

## API_MODERN

Independent Modern PSM; official archive audit open. Direct dependencies: API_COMMON. Design disposition: `PARTIAL_REUSE`.

- 기존 재사용 근거: core/xtypes/DynamicType.hpp; StructType.hpp
- 잔여 구현 계약: Modern data/public mapping; exact language surface
- 검토 차단: S05
- [계약 헤더](../../../../r2/contracts/API_MODERN.hpp), blob `40d91815c41f46e61049c45053b228ea5ff95f7f` (manifest body match).

```mermaid
classDiagram
  class C259["ModernTypeDelegate"]
  class C259 {
    <<struct>>
  }
  class C260["ModernDataDelegate"]
  class C260 {
    <<struct>>
  }

```

### Exact contract declarations (design only)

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

## API_INTEROP

Optional explicit interop, not required by either PSM. Direct dependencies: API_TRAD, API_MODERN. Design disposition: `REUSE_ADAPT`.

- 기존 재사용 근거: extensions/BindingInterop.hpp
- 잔여 구현 계약: Explicit shared immutable type projection; no hidden cross PSM
- 검토 차단: S05
- [계약 헤더](../../../../r2/contracts/API_INTEROP.hpp), blob `f31554415c15b6677a759cc8c3e485775552fced` (manifest body match).

No class definition in this responsibility block; free-function/alias interface below remains authoritative.

### Exact contract declarations (design only)

```cpp
// Existing BindingInteropAccess retained: same immutable TypeRef provenance.
// Explicit type projections only; no TypeObject import or byte serialization dependency.
// Nil maps to nil; nonnil retains the exact immutable native snapshot.
Status to_traditional(const ModernTypeDelegate&, OperationBudget&, TraditionalTypeReference&) noexcept;
Status to_modern(const TraditionalTypeReference&, OperationBudget&, ModernTypeDelegate&) noexcept;
// Cross-PSM mutable data/loan aliasing is not part of this extension.
```

## API_INTEROP_FULL

Optional verified Complete receive and dual PSM extension composition. Direct dependencies: API_INTEROP, TOBJ_IMPORT, TW, TYPEID. Design disposition: `REUSE_ADAPT`.

- 기존 재사용 근거: CompleteTypeObjectBinding.hpp
- 잔여 구현 계약: Verified import and optional dual PSM adapter
- 검토 차단: S05/S09
- [계약 헤더](../../../../r2/contracts/API_INTEROP_FULL.hpp), blob `2b0a23d28b38444ea84154b81506eb97e13456f1` (manifest body match).

```mermaid
classDiagram
  class C261["VerifiedCompleteType"]
  class C261 {
    <<design>>
  }
  class C262["VerifiedCompleteType::State"]
  class C262 {
    <<struct>>
  }
  C262 ..> C261 : nested declaration
```

### Exact contract declarations (design only)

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

## API_TRAD_FULL

Traditional explicit provider/import composition; backend injected. Direct dependencies: API_TRAD, TOBJ_IMPORT, FRONT_SPI. Design disposition: `PARTIAL_REUSE`.

- 기존 재사용 근거: traditional/DynamicType.hpp; ExternalTypeSource.hpp
- 잔여 구현 계약: Explicit provider/context and import; retain existing convenience only via adapter
- 검토 차단: S05
- [계약 헤더](../../../../r2/contracts/API_TRAD_FULL.hpp), blob `8932c19f796a59df65c208d56d4c936af1e71bdc` (manifest body match).

```mermaid
classDiagram
  class C263["TraditionalFullContext"]
  class C263 {
    <<design>>
  }
  class C264["TraditionalFullContext::State"]
  class C264 {
    <<struct>>
  }
  C264 ..> C263 : nested declaration
```

### Exact contract declarations (design only)

```cpp
class TraditionalFullContext final {
public:
    static Status create(std::shared_ptr<FactoryContext>, std::shared_ptr<const ExternalTypeSource>, std::shared_ptr<SourceResolver>, ParseOptions, OperationBudget&, TraditionalFullContext&) noexcept;
    Status load_uri(std::string_view, OperationBudget&, ModelDocument&) const noexcept;
    Status load_uri(std::string_view, OperationBudget&, ModelDocument&, ParseFailure*) const noexcept;
    Status load_document(const SourceText&, OperationBudget&, ModelDocument&) const noexcept;
    Status load_document(const SourceText&, OperationBudget&, ModelDocument&, ParseFailure*) const noexcept;
    Status import_type(const VerifiedTypeEvidence&, const TypeIdentifier&, OperationBudget&, TypeRef&) const noexcept;
private:
    struct State {
        std::shared_ptr<FactoryContext> factory;
        FactoryEpoch epoch;
        std::shared_ptr<const ExternalTypeSource> provider;
        std::shared_ptr<SourceResolver> resolver;
        ParseOptions options;
    };
    std::shared_ptr<const State> state_;
};
```

## API_MODERN_FULL

Modern explicit provider/import composition; backend injected. Direct dependencies: API_MODERN, TOBJ_IMPORT, FRONT_SPI. Design disposition: `PARTIAL_REUSE`.

- 기존 재사용 근거: core/xtypes/TypeProvider.hpp; ExternalTypeSource.hpp
- 잔여 구현 계약: Explicit provider/context and import
- 검토 차단: S05
- [계약 헤더](../../../../r2/contracts/API_MODERN_FULL.hpp), blob `0060c73ec5cc16e6694d678ce1675ca0d0ab9637` (manifest body match).

```mermaid
classDiagram
  class C265["ModernFullContext"]
  class C265 {
    <<design>>
  }
  class C266["ModernFullContext::State"]
  class C266 {
    <<struct>>
  }
  C266 ..> C265 : nested declaration
```

### Exact contract declarations (design only)

```cpp
class ModernFullContext final {
public:
    static Status create(std::shared_ptr<FactoryContext>, std::shared_ptr<const ExternalTypeSource>, std::shared_ptr<SourceResolver>, ParseOptions, OperationBudget&, ModernFullContext&) noexcept;
    Status load_uri(std::string_view, OperationBudget&, ModelDocument&) const noexcept;
    Status load_uri(std::string_view, OperationBudget&, ModelDocument&, ParseFailure*) const noexcept;
    Status load_document(const SourceText&, OperationBudget&, ModelDocument&) const noexcept;
    Status load_document(const SourceText&, OperationBudget&, ModelDocument&, ParseFailure*) const noexcept;
    Status import_type(const VerifiedTypeEvidence&, const TypeIdentifier&, OperationBudget&, TypeRef&) const noexcept;
private:
    struct State {
        std::shared_ptr<FactoryContext> factory;
        FactoryEpoch epoch;
        std::shared_ptr<const ExternalTypeSource> provider;
        std::shared_ptr<SourceResolver> resolver;
        ParseOptions options;
    };
    std::shared_ptr<const State> state_;
};
```

## Boundary links

58 cross-group declaration-reference links (lexical candidates except explicit bases/nesting); full rows and ambiguous names in global tables. No claim of C++ semantic resolution, ownership or build success. Existing source method descriptions remain in I01 ledger; declarations in this document are exact contract text, not implemented code.
