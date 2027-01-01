// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "Model.hpp"
#include "ModelDocument.hpp"
#include "TextSource.hpp"

namespace dds::xtypes::draft {
enum class TypeSyntax { Idl, Xml, Json };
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
