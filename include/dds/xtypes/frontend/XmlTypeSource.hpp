// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include <dds/xtypes/detail/ExternalTypeSource.hpp>
#include <dds/xtypes/detail/TypeParser.hpp>

namespace dds::xtypes::frontend {
// Optional local XML frontend. This preview supports the documented subset
// of XTypes 1.3 XML Type Representation; unsupported syntax fails closed.
// The caller explicitly configures ExternalTypeLoading with this backend.
// Construct the first instance on the main thread before starting workers
// for older libxml2 versions; process-global cleanup belongs to the application.
enum class XmlProfile { Omg, Rti };

class XmlTypeSource final : public detail::ExternalTypeSource {
public:
    explicit XmlTypeSource(detail::AggregateExt default_ext=detail::AggregateExt::Appendable);
    explicit XmlTypeSource(XmlProfile profile,detail::AggregateExt default_ext=detail::AggregateExt::Appendable);
    std::vector<detail::TypeRef> load_uri(std::string_view uri,const std::vector<std::string>& include_paths,
        const detail::ExternalTypeLimits& limits) const override;
    std::vector<detail::TypeRef> load_document(std::string_view document,const std::vector<std::string>& include_paths,
        const detail::ExternalTypeLimits& limits) const override;
private:
    detail::AggregateExt default_ext_;
    XmlProfile profile_=XmlProfile::Omg;
};
// TypeParser의 명시 resolver를 사용하는 선택형 XML preview backend다.
class XmlParserBackend final : public detail::TypeParserBackend {
public:
    XmlParserBackend();
    explicit XmlParserBackend(XmlProfile profile);
    detail::Status parse(const detail::ParserSourceText&,const detail::TypeParseOptions&,
                         detail::TypeSourceResolver&,detail::OperationBudget&,
                         detail::ParsedTypeDocument&) const noexcept override;
    detail::Status parse_with_failure(const detail::ParserSourceText&,const detail::TypeParseOptions&,
                         detail::TypeSourceResolver&,detail::OperationBudget&,
                         detail::ParsedTypeDocument&,detail::ParseFailure*) const noexcept override;
private:
    XmlProfile profile_=XmlProfile::Omg;
};
} // namespace dds::xtypes::frontend
