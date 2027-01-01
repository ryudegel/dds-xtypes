// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#pragma once
#include "DynamicType.hpp"
#include <dds/xtypes/detail/ExternalTypeSource.hpp>
#include <dds/xtypes/detail/TypeParser.hpp>
#include <dds/xtypes/detail/BindingCalls.hpp>
#include <string>
#include <string_view>
#include <limits>
#include <utility>
#include <vector>

namespace dds::core::xtypes {
// DDS-PSM-Cxx 2012 preview. No frontend is implicitly selected, and there
// is no filesystem/network access from the DynamicType model itself.
class TypeProvider final {
    using Loading=dds::xtypes::detail::ExternalTypeLoading;
    static std::vector<DynamicType> project(std::vector<dds::xtypes::detail::TypeRef>&& types) {
        return project(std::move(types),nullptr);
    }
    static std::vector<DynamicType> project(std::vector<dds::xtypes::detail::TypeRef>&& types,
                                            dds::xtypes::detail::OperationBudget* budget) {
        std::vector<DynamicType> result;result.reserve(types.size());
        for (auto& type:types) result.push_back(DynamicType::reflect_model(std::move(type),budget));
        return result;
    }
    // Logical vector/name/annotation work, not an allocator peak guarantee.
    static std::vector<DynamicType> project_parsed(dds::xtypes::detail::ParsedTypeDocument&& result,
            dds::xtypes::detail::OperationBudget& budget) {
        namespace d=dds::xtypes::detail;
        namespace bc=d::binding_candidate;
        const auto count=result.roots.size();
        if(count>(std::numeric_limits<std::size_t>::max)()/sizeof(DynamicType))
            bc::modern::require(bc::Status::OutOfResources);
        return bc::modern::value<std::vector<DynamicType>>([&]{
            preview_detail::AnnotationAccess::charge_projection(&budget,count,count,count*sizeof(DynamicType));
            return project(std::move(result.roots),&budget);
        });
    }
public:
    static DynamicType load_type(const std::string& uri) {
        return DynamicType::reflect_model(Loading::take_first(Loading::load_uri(uri)));
    }
    static std::vector<DynamicType> load_types(const std::string& uri) {
        return project(Loading::load_uri(uri));
    }
    static DynamicType load_type(const std::string& uri,const std::string& name) {
        return DynamicType::reflect_model(Loading::load_named_uri(uri,name));
    }
    static DynamicType load_type_from(const dds::xtypes::detail::TypeParser& parser,
            std::string_view uri,std::string_view name,
            const dds::xtypes::detail::TypeParseOptions& options,dds::xtypes::detail::OperationBudget& budget,
            dds::xtypes::detail::ParseFailure* failure=nullptr) {
        namespace d=dds::xtypes::detail;
        d::TypeRef ref;
        const auto status=parser.load_named_uri(uri,name,options,budget,ref,failure);
        d::binding_candidate::modern::require(d::binding_candidate::common_status(status));
        return DynamicType::reflect_model(std::move(ref),&budget);
    }
    static DynamicType load_type_from_document(const dds::xtypes::detail::TypeParser& parser,
            const dds::xtypes::detail::ParserSourceText& source,std::string_view name,
            const dds::xtypes::detail::TypeParseOptions& options,dds::xtypes::detail::OperationBudget& budget,
            dds::xtypes::detail::ParseFailure* failure=nullptr) {
        namespace d=dds::xtypes::detail;
        d::TypeRef ref;
        const auto status=parser.load_named_document(source,name,options,budget,ref,failure);
        d::binding_candidate::modern::require(d::binding_candidate::common_status(status));
        return DynamicType::reflect_model(std::move(ref),&budget);
    }
    // Explicit XTypes preview extension, not an OMG TypeProvider overload.
    // Caller owns the parser/resolver/backend composition and work budget.
    static std::vector<DynamicType> load_types_from(const dds::xtypes::detail::TypeParser& parser,
            std::string_view uri,const dds::xtypes::detail::TypeParseOptions& options,
            dds::xtypes::detail::OperationBudget& budget,dds::xtypes::detail::ParseFailure* failure=nullptr) {
        namespace d=dds::xtypes::detail;
        d::ParsedTypeDocument result;
        const auto st=parser.load_uri(uri,options,budget,result,failure);
        d::binding_candidate::modern::require(d::binding_candidate::common_status(st));
        return project_parsed(std::move(result),budget);
    }
    static std::vector<DynamicType> load_types_from_document(const dds::xtypes::detail::TypeParser& parser,
            const dds::xtypes::detail::ParserSourceText& source,const dds::xtypes::detail::TypeParseOptions& options,
            dds::xtypes::detail::OperationBudget& budget,dds::xtypes::detail::ParseFailure* failure=nullptr) {
        namespace d=dds::xtypes::detail;
        d::ParsedTypeDocument result;
        const auto st=parser.load_document(source,options,budget,result,failure);
        d::binding_candidate::modern::require(d::binding_candidate::common_status(st));
        return project_parsed(std::move(result),budget);
    }
};
} // namespace dds::core::xtypes
