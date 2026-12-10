#pragma once
#include "DynamicType.hpp"
#include <dds/xtypes/detail/ExternalTypeSource.hpp>

namespace dds::core::xtypes {
// DDS-PSM-Cxx 2012 preview. No frontend is implicitly selected, and there
// is no filesystem/network access from the DynamicType model itself.
class TypeProvider final {
    using Loading=dds::xtypes::detail::ExternalTypeLoading;
    struct Projection : DynamicType {
        static DynamicType from_ref(dds::xtypes::detail::TypeRef type) {return reflect(Native(std::move(type)));}
    };
public:
    static DynamicType load_type(const std::string& uri) {
        return Projection::from_ref(Loading::first(Loading::load_uri(uri)));
    }
    static std::vector<DynamicType> load_types(const std::string& uri) {
        auto types=Loading::load_uri(uri);std::vector<DynamicType> result;result.reserve(types.size());
        for (auto& type:types) result.push_back(Projection::from_ref(std::move(type)));
        return result;
    }
    static DynamicType load_type(const std::string& uri,const std::string& name) {
        return Projection::from_ref(Loading::load_named_uri(uri,name));
    }
};
} // namespace dds::core::xtypes
