#pragma once
#include "DynamicType.hpp"
#include <dds/xtypes/detail/ExternalTypeSource.hpp>
#include <string>
#include <utility>
#include <vector>

namespace dds::core::xtypes {
// DDS-PSM-Cxx 2012 preview. No frontend is implicitly selected, and there
// is no filesystem/network access from the DynamicType model itself.
class TypeProvider final {
    using Loading=dds::xtypes::detail::ExternalTypeLoading;
public:
    static DynamicType load_type(const std::string& uri) {
        return DynamicType::reflect_model(Loading::take_first(Loading::load_uri(uri)));
    }
    static std::vector<DynamicType> load_types(const std::string& uri) {
        auto types=Loading::load_uri(uri);std::vector<DynamicType> result;result.reserve(types.size());
        for (auto& type:types) result.push_back(DynamicType::reflect_model(std::move(type)));
        return result;
    }
    static DynamicType load_type(const std::string& uri,const std::string& name) {
        return DynamicType::reflect_model(Loading::load_named_uri(uri,name));
    }
};
} // namespace dds::core::xtypes
