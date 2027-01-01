// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "Model.hpp"
#include "ModelDocument.hpp"
#include "StaticBinding.hpp"
#include "SerializationPlan.hpp"

namespace dds::xtypes::draft {
enum class CppMapping { Traditional, Modern };
struct GeneratorOptions { CppMapping mapping=CppMapping::Modern; Limits limits; };
struct GeneratedFile { std::string relative_path, content; };
class CodeGenerator final {
public:
    // 공통 SerializationIR lowering을 사용하되, 직접 typed codec을 생성한다.
    // parser나 DynamicData를 런타임에 요구하지 않는다.
    static Status generate(const ModelDocument&, const GeneratorOptions&, std::vector<GeneratedFile>&);
};
} // namespace dds::xtypes::draft
