# TypeParser — current class and interface design

기준 `1eaf3d2a62c90a266e13f57cf403e81594e6b32e`. 계약 원본 [CONTRACTS.md](../../../../r2/CONTRACTS.md), existing source [TypeParser.tsv](../source/TypeParser.tsv). 설계 선언과 실제 source ledger는 별도. 기존 source record가 없는 책임도 미구현/보강으로 유지. [전체 모듈 클래스 관계 DOT](../diagrams/TypeParser.dot), [관계 인덱스](../CLASS_RELATIONS.tsv). 

## FRONT_SPI

Explicit injected source resolver and owning result. Direct dependencies: BLD_CORE, COMMON. Design disposition: `PARTIAL_REUSE`.

- 기존 재사용 근거: ExternalTypeSource.hpp; XmlTypeSource.hpp
- 잔여 구현 계약: Explicit resolver/provider and bounded operation
- 검토 차단: A08
- [계약 헤더](../../../../r2/contracts/FRONT_SPI.hpp), blob `2ae84ddb10ed40ba215a0af7e83fe199bbd83425` (manifest body match).

```mermaid
classDiagram
  class C227["TypeSyntax"]
  class C227 {
    <<enumeration>>
  }
  class C228["SourceText"]
  class C228 {
    <<struct>>
  }
  class C229["SourceRequestKind"]
  class C229 {
    <<enumeration>>
  }
  class C230["SourceRequest"]
  class C230 {
    <<struct>>
  }
  class C231["ParseLimits"]
  class C231 {
    <<struct>>
  }
  class C232["IdlInputForm"]
  class C232 {
    <<enumeration>>
  }
  class C233["ParseOptions"]
  class C233 {
    <<struct>>
  }
  class C234["Diagnostic"]
  class C234 {
    <<struct>>
  }
  class C235["ModelDocument"]
  class C235 {
    <<struct>>
  }
  class C236["ParseFailure"]
  class C236 {
    <<struct>>
  }
  class C237["SourceResolver"]
  class C237 {
    <<design>>
  }
  class C238["ExternalTypeSource"]
  class C238 {
    <<design>>
  }

```

### Exact contract declarations (design only)

```cpp
enum class TypeSyntax { Idl, Xml, Xsd, Json };
// URI is the resolver's canonical source identity, not a type name.
struct SourceText { std::string uri, text; };
enum class SourceRequestKind { RootUri, XmlInclude, IdlQuotedInclude, IdlAngleInclude };
struct SourceRequest { SourceRequestKind kind; std::string_view referring_uri, reference; const std::vector<std::string>* include_roots; std::size_t max_bytes; }; // call-local views
struct ParseLimits { std::size_t source_bytes, path_bytes, include_count, type_count, include_depth; std::size_t syntax_depth = 64, syntax_items = 65536, diagnostics = 32; };
enum class IdlInputForm { Preprocessed, RestrictedIncludes }; // no implied full preprocessor
struct ParseOptions { TypeSyntax syntax; std::vector<std::string> includes; ParseLimits limits; RootExtensibility default_ext = RootExtensibility::Appendable; IdlInputForm idl_input = IdlInputForm::Preprocessed; };
struct Diagnostic { Status status; std::string uri, message; std::size_t line, column; };
struct ModelDocument { std::vector<TypeRef> roots; std::vector<Diagnostic> diagnostics; }; // success-only owning snapshot
struct ParseFailure { Status status; std::size_t line, column; std::array<char,256> uri; bool uri_truncated; }; // optional call-local diagnostic, bounded and nonallocating
class SourceResolver {
public:
    virtual ~SourceResolver() = default;
    virtual Status resolve(std::string_view, std::string_view, OperationBudget&, SourceText&) noexcept = 0; // legacy design seam
    // New provider contract: enforce max_bytes before allocating/reading the full input;
    // canonical identity stable within a session, no retained request views.
    // Provider charges its I/O/materialization work; parser charges subsequent traversal.
    // Failure leaves SourceText unchanged; no refund of consumed work.
    virtual Status resolve_source(const SourceRequest&, OperationBudget&, SourceText&) noexcept = 0;
};
class ExternalTypeSource {
public:
    virtual ~ExternalTypeSource() = default;
    virtual Status load_uri(std::string_view, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&) const noexcept = 0;
    virtual Status load_document(const SourceText&, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&) const noexcept = 0;
    virtual Status load_document(const SourceText&, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&, ParseFailure*) const noexcept = 0;
    virtual Status load_uri(std::string_view, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&, ParseFailure*) const noexcept = 0;
};
// Provider is injected as an owning reference into full PSM composition; no global slot.
```

## FRONT_IDL

Optional IDL type frontend; no mandatory core runtime dependency. Direct dependencies: FRONT_SPI, BLD_SCOPE. Design disposition: `NEW_CONTRACT`.

- 기존 재사용 근거: Existing builder/scope and IntegerExpression.hpp
- 잔여 구현 계약: Runtime IDL grammar and resolver; no full preprocessor assumption
- 검토 차단: G2/G6
- [계약 헤더](../../../../r2/contracts/FRONT_IDL.hpp), blob `ef1fa73273c7e07815204c78bdf23f7f2dfc2adc` (manifest body match).

No class definition in this responsibility block; free-function/alias interface below remains authoritative.

### Exact contract declarations (design only)

```cpp
Status parse_idl(const SourceText&, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&) noexcept;
Status parse_idl(const SourceText&, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&, ParseFailure*) noexcept;
```

## FRONT_XML

DDS XML adapter; XSD/JSON optional profiles. Direct dependencies: FRONT_SPI, BLD_SCOPE. Design disposition: `PARTIAL_REUSE`.

- 기존 재사용 근거: XmlTypeSource.cpp; IntegerExpression.hpp; ScopedIntegerConstants.hpp
- 잔여 구현 계약: Extend verified grammar/DOM bounds; preserve existing parser
- 검토 차단: A08/S11
- [계약 헤더](../../../../r2/contracts/FRONT_XML.hpp), blob `c950debd092b9ddee0d8823338e350a740f10f4f` (manifest body match).

No class definition in this responsibility block; free-function/alias interface below remains authoritative.

### Exact contract declarations (design only)

```cpp
Status parse_xml(const SourceText&, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&) noexcept;
Status parse_xml(const SourceText&, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&, ParseFailure*) noexcept;
```

## Boundary links

8 cross-group declaration-reference links (lexical candidates except explicit bases/nesting); full rows and ambiguous names in global tables. No claim of C++ semantic resolution, ownership or build success. Existing source method descriptions remain in I01 ledger; declarations in this document are exact contract text, not implemented code.
