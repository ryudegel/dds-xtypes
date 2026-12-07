#pragma once
#include "Model.hpp"

namespace dds::xtypes::draft {
enum class TypeSyntax { Idl, Xml, Json };
enum class Severity { Error, Warning };
struct SourceText { std::string name; std::string text; };
struct Diagnostic { Severity severity; std::string source; std::size_t line=0, column=0; std::string message; };
class IncludeResolver {
public:
    virtual ~IncludeResolver()=default;
    virtual Status resolve(std::string_view from, std::string_view requested, SourceText& out)=0;
};
struct ParseOptions { Limits limits; IncludeResolver* includes=nullptr; };
class TypeParser final {
public:
    // 파싱은 source grammar 및 semantic lowering으로 분리하며 단일 ModelDocument를 반환한다.
    static Status parse(TypeSyntax, const SourceText&, const ParseOptions&, ModelDocument&, std::vector<Diagnostic>&);
};
} // namespace dds::xtypes::draft
