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
#include <dds/xtypes/detail/TypeObjectImport.hpp>
#include <dds/xtypes/frontend/LocalXmlImport.hpp>
#include <dds/xtypes/frontend/ParserContext.hpp>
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

namespace dds::xtypes::frontend {
traditional::DynamicTypeRef load_xml_document(const std::string& xml,const std::string& type_name,
                                             XmlProfile profile) noexcept {
    try {
        struct DocumentScope final:detail::ExternalTypeLoading::ScopedSource {
            explicit DocumentScope(XmlProfile p)
                :ScopedSource(std::make_shared<import_detail::Source>(std::make_shared<XmlParserBackend>(p))){}
        } scope(profile);
        auto builder=traditional::DynamicTypeBuilderFactory::create_type_w_document(xml,type_name,{});
        return builder?builder->build():traditional::DynamicTypeRef{};
    } catch(...) {return {};}
}
traditional::DynamicTypeRef load_xml_file(const std::filesystem::path& path,const std::string& type_name,
                                         XmlProfile profile) noexcept {
    try {
        const auto file=std::filesystem::absolute(path);
        ScopedXmlImport scope(file.parent_path(),profile);
        auto builder=traditional::DynamicTypeBuilderFactory::create_type_w_uri(file_url(file),type_name,{});
        return builder?builder->build():traditional::DynamicTypeRef{};
    } catch(...) {return {};}
}
}

namespace dds::xtypes::frontend {
struct ParserContext::Impl {
    // A file root has already established its own guard by the time the
    // backend runs. Clear all guards at the end of each translation unit,
    // even on failure, so the next in-memory document starts independently.
    struct IdlBackend final : detail::TypeParserBackend {
        detail::IdlTypeParser backend;
        ParseStatus parse(const SourceText& source,const ParseOptions& options,
                detail::TypeSourceResolver& files,detail::OperationBudget& budget,
                detail::ParsedTypeDocument& out) const noexcept override {
            return parse_with_failure(source,options,files,budget,out,nullptr);
        }
        ParseStatus parse_with_failure(const SourceText& source,const ParseOptions& options,
                detail::TypeSourceResolver& files,detail::OperationBudget& budget,
                detail::ParsedTypeDocument& out,ParseFailure* failure) const noexcept override {
            const auto status=backend.parse_with_failure(source,options,files,budget,out,failure);
            if(auto* local=dynamic_cast<import_detail::Files*>(&files))local->state.clear();
            return status;
        }
    };
    static std::shared_ptr<detail::TypeSourceResolver> resolver(Syntax syntax,const std::filesystem::path& root){
        if(syntax!=Syntax::Idl && syntax!=Syntax::Xml)throw std::invalid_argument("unsupported parser syntax");
        if(root.empty())return std::make_shared<import_detail::NoFiles>();
        const auto directory=std::filesystem::canonical(root);
        if(!std::filesystem::is_directory(directory))throw std::invalid_argument("parser root");
        return std::make_shared<import_detail::Files>(directory,syntax==Syntax::Idl);
    }
    detail::TypeParser parser;
    ParseOptions options;
    detail::OperationBudget budget;
    Impl(Syntax syntax,const std::filesystem::path& root,XmlProfile profile,WorkLimits limits)
        :parser(resolver(syntax,root),
                syntax==Syntax::Idl?std::make_shared<IdlBackend>():nullptr,
                syntax==Syntax::Xml?std::make_shared<XmlParserBackend>(profile):nullptr),
         options{syntax,{}, {8u<<20,4096,256,4096,64,256u<<20,128,1000000}},
         budget(limits){
        options.memory=detail::ParserMemoryPolicy::SourceBoundedDom;
        if(syntax==Syntax::Idl)options.idl_input=detail::IdlInputForm::RestrictedIncludes;
        if(root.empty())options.limits.include_count=options.limits.include_depth=0;
    }
};
ParserContext::ParserContext(Syntax syntax,const std::filesystem::path& root,XmlProfile profile,WorkLimits limits)
    :impl_(std::make_unique<Impl>(syntax,root,profile,limits)){}
ParserContext::~ParserContext()=default;
const detail::TypeParser& ParserContext::parser() const noexcept{return impl_->parser;}
const ParseOptions& ParserContext::options() const noexcept{return impl_->options;}
detail::OperationBudget& ParserContext::budget() noexcept{return impl_->budget;}
WorkLimits ParserContext::remaining() const noexcept{return impl_->budget.remaining();}
}
