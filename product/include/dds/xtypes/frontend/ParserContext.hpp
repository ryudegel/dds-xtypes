// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "LocalXmlImport.hpp"

namespace dds::xtypes::frontend {
using Syntax=detail::TypeSyntax;
using ParseOptions=detail::TypeParseOptions;
using SourceText=detail::ParserSourceText;
using ParseFailure=detail::ParseFailure;
using ParseStatus=detail::Status;
using WorkLimits=detail::Limits;

// Own the parser and its budget in the shared library. Use one context
// per top-level request. The returned references live until its destruction.
// An empty root denies filesystem access, including all nested includes.
// With a root, URI arguments are UTF-8 paths relative to that directory.
class ParserContext final {
    struct Impl;
    std::unique_ptr<Impl> impl_;
public:
    DDS_XTYPES_API explicit ParserContext(Syntax syntax,
        const std::filesystem::path& root={},XmlProfile profile=XmlProfile::Omg,
        WorkLimits limits={500000000,50000000,128,512u*1024*1024});
    DDS_XTYPES_API ~ParserContext();
    ParserContext(const ParserContext&)=delete;
    ParserContext& operator=(const ParserContext&)=delete;
    DDS_XTYPES_API const detail::TypeParser& parser() const noexcept;
    DDS_XTYPES_API const ParseOptions& options() const noexcept;
    DDS_XTYPES_API detail::OperationBudget& budget() noexcept;
    DDS_XTYPES_API WorkLimits remaining() const noexcept;
};
}
