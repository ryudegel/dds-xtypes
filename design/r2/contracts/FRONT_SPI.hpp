#pragma once
// R2 DESIGN ONLY: Explicit injected source resolver and owning result
#include "BLD_CORE.hpp"
#include "COMMON.hpp"
namespace dds::xtypes::design_r2 {
enum class TypeSyntax { Idl, Xml, Xsd, Json };
struct SourceText { std::string uri, text; };
struct ParseOptions { TypeSyntax syntax; std::vector<std::string> includes; };
struct Diagnostic { Status status; std::string uri, message; std::size_t line, column; };
struct ModelDocument { std::vector<TypeRef> roots; std::vector<Diagnostic> diagnostics; };
class SourceResolver {
public:
    virtual ~SourceResolver() = default;
    virtual Status resolve(std::string_view, std::string_view, OperationBudget&, SourceText&) noexcept = 0;
};
}
