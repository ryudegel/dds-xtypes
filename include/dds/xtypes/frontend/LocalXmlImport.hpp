// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "LocalTypeImport.hpp"
#include "XmlTypeSource.hpp"

namespace dds::xtypes::frontend {
class ScopedXmlImport final:private detail::ExternalTypeLoading::ScopedSource {
public:
    explicit ScopedXmlImport(const std::filesystem::path& root,XmlProfile profile=XmlProfile::Omg,bool includes=true)
        :ScopedSource(std::make_shared<import_detail::Source>(root,std::make_shared<XmlParserBackend>(profile),includes)){}
};
}
