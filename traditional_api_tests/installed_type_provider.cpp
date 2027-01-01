// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/core/xtypes/TypeProvider.hpp>
#include <dds/xtypes/traditional/DynamicType.hpp>
#include <stdexcept>

namespace modern=dds::core::xtypes;
namespace classic=dds::xtypes::traditional;
static void check(bool value) {if(!value) throw std::runtime_error("installed provider check");}

template<class F> static void unavailable(F&& operation) {
    try {operation();} catch(const std::logic_error&) {return;}
    check(false);
}
int main() {
    // A package without an explicitly configured backend must not access files.
    const std::string uri="file:///unconfigured.xml";
    unavailable([&]{(void)modern::TypeProvider::load_type(uri);});
    unavailable([&]{(void)modern::TypeProvider::load_type(uri,"Record");});
    unavailable([&]{(void)modern::TypeProvider::load_types(uri);});
    check(!classic::DynamicTypeBuilderFactory::create_type_w_uri(uri,"Record",{}));
    check(!classic::DynamicTypeBuilderFactory::create_type_w_document("<types/>","Record",{}));
}
