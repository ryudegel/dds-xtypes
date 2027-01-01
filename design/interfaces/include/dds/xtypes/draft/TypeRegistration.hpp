// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "TypeObject.hpp"

namespace dds::xtypes::draft {
// Local type metadata description; not DDS TypeSupport or registration lifecycle.
struct TypeRegistration {
    std::string name;
    TypeRef type;
    TypeIdentifierPair identifiers;
    static Status describe(const TypeRef&, TypeRegistration&, Limits={});
};
} // namespace dds::xtypes::draft
