#pragma once
// R2 DESIGN ONLY: Explicit injected source resolver and owning result
#include "BLD_CORE.hpp"
#include "COMMON.hpp"
namespace dds::xtypes::design_r2 {
enum class TypeSyntax { Idl, Xml, Xsd, Json };
struct SourceText { std::string uri, text; };
struct ParseLimits { std::size_t source_bytes, path_bytes, include_count, type_count, include_depth; };
struct ParseOptions { TypeSyntax syntax; std::vector<std::string> includes; ParseLimits limits; };
struct Diagnostic { Status status; std::string uri, message; std::size_t line, column; };
struct ModelDocument { std::vector<TypeRef> roots; std::vector<Diagnostic> diagnostics; };
class SourceResolver {
public:
    virtual ~SourceResolver() = default;
    virtual Status resolve(std::string_view, std::string_view, OperationBudget&, SourceText&) noexcept = 0;
};
class ExternalTypeSource {
public:
    virtual ~ExternalTypeSource() = default;
    virtual Status load_uri(std::string_view, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&) const noexcept = 0;
    virtual Status load_document(const SourceText&, const ParseOptions&, SourceResolver&, OperationBudget&, ModelDocument&) const noexcept = 0;
};
// Provider is injected as an owning reference into full PSM composition; no global slot.
}
