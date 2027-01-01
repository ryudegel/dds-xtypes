// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once

#include "TypeParser.hpp"

namespace dds::xtypes::detail {

class IdlTypeParser final : public TypeParserBackend {
public:
    Status parse(const ParserSourceText& source,const TypeParseOptions& options,TypeSourceResolver& resolver,
                 OperationBudget& budget,ParsedTypeDocument& out) const noexcept override;
    Status parse_with_failure(const ParserSourceText&,const TypeParseOptions&,TypeSourceResolver&,
                 OperationBudget&,ParsedTypeDocument&,ParseFailure*) const noexcept override;

private:
    // 실제 grammar와 임시 상태는 구현 TU에서만 정의한다.
    class Session;
};

} // namespace dds::xtypes::detail
