# TypeParser — R2.3 final-review candidate
Basis 1c9a46fb2b2f5b936a66d01827e3c3ff3a79b1b4; exact contract extracts; lexical class inventory not AST, class diagrams indicate declarations and include relationships, not ownership proof. One product, group is compile/test responsibility.

## FRONT_SPI

Direct includes: BLD_CORE, COMMON

```cpp
enum class TypeSyntax { Idl, Xml, Xsd, Json };
// URI is the resolver's canonical source identity, not a type name.
struct SourceText { std::string uri, text; };
enum class SourceRequestKind { RootUri, XmlInclude, IdlQuotedInclude, IdlAngleInclude };
struct SourceRequest { SourceRequestKind kind; std::string_view referring_uri, reference; const std::vector<std::string>* include_roots; std::size_t max_bytes; }; // call-local views
// Explicit mandatory limits first; zero values have to be admitted by the provider policy (never unbounded by accident).
struct ParseLimits { std::size_t source_bytes = 0, path_bytes = 0, include_count = 0, type_count = 0, include_depth = 0; std::size_t max_session_bytes = 0, max_diagnostic_bytes = 0; std::size_t syntax_depth = 64, syntax_items = 65536, diagnostics = 32; };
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

~~~mermaid
classDiagram
namespace FRONT_SPI {
 class FRONT_SPI_TypeSyntax
 class FRONT_SPI_SourceText
 class FRONT_SPI_SourceRequestKind
 class FRONT_SPI_SourceRequest
 class FRONT_SPI_ParseLimits
 class FRONT_SPI_ParserMemoryPolicy
 class FRONT_SPI_IdlInputForm
 class FRONT_SPI_ParseOptions
 class FRONT_SPI_Diagnostic
 class FRONT_SPI_ModelDocument
 class FRONT_SPI_ParseFailure
 class FRONT_SPI_SourceResolver
 class FRONT_SPI_ExternalTypeSource
}
~~~

## FRONT_IDL

Direct includes: FRONT_SPI, BLD_SCOPE

```cpp
Status parse_idl(const SourceText&, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&, ParseFailure* = nullptr) noexcept;
```

~~~mermaid
classDiagram
namespace FRONT_IDL {

}
~~~

## FRONT_XML

Direct includes: FRONT_SPI, BLD_SCOPE

```cpp
Status parse_xml(const SourceText&, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&, ParseFailure* = nullptr) noexcept;
```

~~~mermaid
classDiagram
namespace FRONT_XML {

}
~~~

