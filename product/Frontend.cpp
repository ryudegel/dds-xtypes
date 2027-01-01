// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
// Keep the existing resolver, lexer and XML backend private to the runtime.
#define ScopedIdlImport EngineIdlImport
#define ScopedXmlImport EngineXmlImport
#define IdlTypeIndex EngineTypeIndex
#define file_url engine_file_url
#include "../include/dds/xtypes/frontend/LocalXmlImport.hpp"
#include "../include/dds/xtypes/frontend/IdlTypeIndex.hpp"
#undef file_url
#undef IdlTypeIndex
#undef ScopedXmlImport
#undef ScopedIdlImport
#include <dds/xtypes/frontend/IdlTypeIndex.hpp>
#include <dds/xtypes/frontend/LocalXmlImport.hpp>
namespace dds::xtypes::frontend {
struct ScopedIdlImport::Impl {
    EngineIdlImport scope;
    explicit Impl(const std::filesystem::path& root):scope(root){}
};
ScopedIdlImport::ScopedIdlImport(const std::filesystem::path& root):state_(std::make_unique<Impl>(root)){}
ScopedIdlImport::~ScopedIdlImport()=default;
struct ScopedXmlImport::Impl {
    EngineXmlImport scope;
    Impl(const std::filesystem::path& root,XmlProfile profile,bool includes):scope(root,profile,includes){}
};
ScopedXmlImport::ScopedXmlImport(const std::filesystem::path& root,XmlProfile profile,bool includes)
    :state_(std::make_unique<Impl>(root,profile,includes)){}
ScopedXmlImport::~ScopedXmlImport()=default;
std::string file_url(const std::filesystem::path& p){return engine_file_url(p);}
struct IdlTypeIndex::Impl { EngineTypeIndex index; };
bool IdlTypeIndex::set_root_directory(const std::filesystem::path& root) {
    auto next=std::make_shared<Impl>();
    if (!next->index.set_root_directory(root))return false;
    state_=std::move(next);
    return true;
}
std::optional<std::filesystem::path> IdlTypeIndex::find_file(std::string_view name) const {
    return state_?state_->index.find_file(name):std::nullopt;
}
}
