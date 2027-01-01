// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "benchmark_idl.hpp"
#include <dds/xtypes/frontend/LocalTypeImport.hpp>
#include <dds/xtypes/traditional/DynamicType.hpp>
#include <memory>
#include <iostream>
#include <stdexcept>

// Resolve declarations once before timing. No file search or include fallback.
namespace bench_schema {
using namespace dds::xtypes::detail;
// The codec and sample metadata need a native view after public construction.
inline TypeRef type(const std::string& local){
    namespace t=dds::xtypes::traditional;
    dds::xtypes::frontend::ScopedIdlImport source(".");
    const auto name="Bench::"+local;
    auto builder=t::DynamicTypeBuilderFactory::create_type_w_document(benchmark_idl,name,{});
    auto built=builder?builder->build():nullptr;
    if(!built || built->get_name()!=name)throw std::runtime_error("Cannot import "+name);
    auto ref=t::preview_detail::Access::get(built)->model_type();
    const auto* spec=std::get_if<StructSpec>(&ref.spec());
    if(!spec || spec->ext!=AggregateExt::Final)throw std::runtime_error("Missing FINAL declaration "+name);
    return ref;
}
}
