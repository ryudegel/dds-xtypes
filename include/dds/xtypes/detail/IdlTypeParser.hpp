#pragma once

#include "IdlLexer.hpp"
#include "EnumeratedResolver.hpp"
#include "IntegerExpression.hpp"
#include <map>
#include "ScopedAggregateResolver.hpp"
#include "TypeParser.hpp"
#include "AnnotationStringDescriptor.hpp"
#include "ScopedAnnotationDeclarations.hpp"

#include <array>
#include <charconv>
#include <optional>

namespace dds::xtypes::detail {

class IdlTypeParser final : public TypeParserBackend {
public:
    Status parse(const ParserSourceText& source,const TypeParseOptions& options,TypeSourceResolver& resolver,
                 OperationBudget& budget,ParsedTypeDocument& out) const noexcept override;

private:
    struct Failure {Status status;};
    static void check(Status st){if(st!=Status::Ok)throw Failure{st};}
    static void require(bool condition){if(!condition)throw Failure{Status::Malformed};}

    // 실제 grammar와 임시 상태는 구현 TU에서만 정의한다.
    class Session;
};

} // namespace dds::xtypes::detail
