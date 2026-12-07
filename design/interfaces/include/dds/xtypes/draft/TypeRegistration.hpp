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
