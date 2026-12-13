# TypeParser — R2.2 current contract declarations

Basis c0b4d1ac88dbc5a455a992d9f733b1f4ea2ef3d2, manifest blob 08cb23ec318539020b475dd6658d2ce630437409. Exact bodies copied; aliases refer existing production types, not new classes. Lexical diagrams [DOT](../diagrams/TypeParser.dot) show declaration/nested structure, not inferred ownership. Explicit logical edges in runtime_modules.dot; detailed lifetime flows separate. No AST/render/compile.

## FRONT_SPI — Explicit injected source resolver and owning result

Direct dependencies: BLD_CORE,COMMON; [header](../../../r2/contracts/FRONT_SPI.hpp) blob 7ec34f23adf5e60f1f53e93fded84a2bbd2051bb

```cpp
enum class TypeSyntax { Idl, Xml, Xsd, Json };
// URI is the resolver's canonical source identity, not a type name.
struct SourceText { std::string uri, text; };
enum class SourceRequestKind { RootUri, XmlInclude, IdlQuotedInclude, IdlAngleInclude };
struct SourceRequest { SourceRequestKind kind; std::string_view referring_uri, reference; const std::vector<std::string>* include_roots; std::size_t max_bytes; }; // call-local views
struct ParseLimits { std::size_t source_bytes, path_bytes, include_count, type_count, include_depth; std::size_t syntax_depth = 64, syntax_items = 65536, diagnostics = 32; std::size_t max_session_bytes, max_diagnostic_bytes; };
// SourceBoundedDom is explicit opt-in, not a hard DOM allocation bound.
enum class ParserMemoryPolicy { AccountedPeakRequired, SourceBoundedDom };
enum class IdlInputForm { Preprocessed, RestrictedIncludes }; // no implied full preprocessor
struct ParseOptions { TypeSyntax syntax; std::vector<std::string> includes; ParseLimits limits; RootExtensibility default_ext = RootExtensibility::Appendable; IdlInputForm idl_input = IdlInputForm::Preprocessed; ParserMemoryPolicy memory = ParserMemoryPolicy::AccountedPeakRequired; };
struct Diagnostic { Status status; std::string uri, message; std::size_t line, column; };
struct ModelDocument { std::vector<TypeRef> roots; std::vector<Diagnostic> diagnostics; }; // success-only owning snapshot
struct ParseFailure { Status status; std::size_t line, column; std::array<char,256> uri; bool uri_truncated; }; // optional call-local diagnostic, bounded and nonallocating
class SourceResolver {
public:
    virtual ~SourceResolver() noexcept = default;
protected:
    SourceResolver() noexcept = default;
    SourceResolver(const SourceResolver&) = delete;
    SourceResolver& operator=(const SourceResolver&) = delete;
public:
    // New provider contract: enforce max_bytes before allocating/reading the full input;
    // canonical identity stable within a session, no retained request views.
    // Provider charges its I/O/materialization work; parser charges subsequent traversal.
    // Failure leaves SourceText unchanged; no refund of consumed work.
    virtual Status resolve_source(const SourceRequest&, OperationBudget&, SourceText&) noexcept = 0;
};
class ExternalTypeSource {
public:
    virtual ~ExternalTypeSource() noexcept = default;
protected:
    ExternalTypeSource() noexcept = default;
    ExternalTypeSource(const ExternalTypeSource&) = delete;
    ExternalTypeSource& operator=(const ExternalTypeSource&) = delete;
public:
    virtual Status load_document(const SourceText&, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&, ParseFailure* = nullptr) const noexcept = 0;
    virtual Status load_uri(std::string_view, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&, ParseFailure* = nullptr) const noexcept = 0;
};
// Provider is injected as an owning reference into full PSM composition; no global slot.
```

## FRONT_IDL — Optional IDL type frontend; no mandatory core runtime dependency

Direct dependencies: FRONT_SPI,BLD_SCOPE; [header](../../../r2/contracts/FRONT_IDL.hpp) blob de698e4c5f57fb73b86448f54bc87054b97acdf9

```cpp
Status parse_idl(const SourceText&, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&, ParseFailure* = nullptr) noexcept;
```

## FRONT_XML — DDS XML adapter; XSD/JSON optional profiles

Direct dependencies: FRONT_SPI,BLD_SCOPE; [header](../../../r2/contracts/FRONT_XML.hpp) blob 46f7ccf948a11c11683d117a9f21403bac27eda7

```cpp
Status parse_xml(const SourceText&, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&, ParseFailure* = nullptr) noexcept;
```
