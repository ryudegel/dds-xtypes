#include <dds/xtypes/detail/ScalarSample.hpp>
#include <dds/xtypes/detail/TypeObjectImport.hpp>
#include <cstdlib>

namespace n=dds::xtypes::detail;
namespace w=dds::xtypes::type_object_preview;

int main() {
    const w::CompleteAliasType alias{{"M::Number"},{n::Kind::Int32}};
    const auto imported=n::CompleteObjectImport::import(alias,{},{{16,32},10000});
    try {
        n::ScalarSample unsupported(imported);
        std::abort();
    } catch (const std::domain_error&) {}
    n::ScalarSample sample(imported,std::int32_t{12});
    if (sample.read()!=n::ScalarSampleValue{std::int32_t{12}} ||
        !sample.model_type().same_snapshot(imported)) std::abort();
    sample.write(std::int32_t{25});
    try {
        sample.clear();
        std::abort();
    } catch (const std::domain_error&) {}
    if (sample.read()!=n::ScalarSampleValue{std::int32_t{25}}) std::abort();
}
