#pragma once
// R2 DESIGN ONLY: Explicit injected source resolver and owning result
#include "BLD_CORE.hpp"
#include "COMMON.hpp"
namespace dds::xtypes::design_r2 {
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
}
