// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "DynamicData.hpp"
#include "TextSource.hpp"

namespace dds::xtypes::draft {
enum class DataSyntax { Xml, Json };
class TextDataCodec final {
public:
    static Status read(DataSyntax, const SourceText&, DynamicData&, std::vector<Diagnostic>&, Limits={});
    static Status write(DataSyntax, const DynamicData&, std::string&, Limits={});
};
} // namespace dds::xtypes::draft
