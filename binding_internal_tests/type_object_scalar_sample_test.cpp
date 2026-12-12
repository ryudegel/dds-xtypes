#include <dds/xtypes/detail/StructureScalarSample.hpp>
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

    const w::CompleteStructType object{4,{"M::Value"},{},{{18,1,{n::Kind::Int32},"required_number"},
        {5,9,{n::Kind::Boolean},"optional_flag"}}};
    const auto type=n::CompleteObjectImport::import(object,{},{{16,32},10000});
    try {
        n::StructureScalarSample unsupported(type);
        std::abort();
    } catch (const std::domain_error&) {}
    n::StructureScalarSample record(type,{{{18},std::int32_t{-2}}});
    if (record.read({18})!=n::ScalarSampleValue{std::int32_t{-2}} ||
        record.read({5}) || record.sample_indices().size()!=1) std::abort();
    record.write({5},false);
    try {
        record.clear({18});
        std::abort();
    } catch (const std::domain_error&) {}
    if (record.read({18})!=n::ScalarSampleValue{std::int32_t{-2}} ||
        record.read({5})!=n::ScalarSampleValue{false} ||
        record.member_at({1}).value!=5) std::abort();
    record.clear({5});
    if (record.read({5}) || record.sample_indices().size()!=1) std::abort();
    auto borrowed=record.loan({18});
    if (!borrowed || record.loan({5}) || borrowed.read()!=n::ScalarSampleValue{std::int32_t{-2}}) std::abort();
    borrowed.write(std::int32_t{8});
    auto copied=record.clone();
    record.return_loan(borrowed);
    try { record.clear({18}); std::abort(); } catch (const std::domain_error&) {}
    record.write({18},std::int32_t{9});
    if (copied.read({18})!=n::ScalarSampleValue{std::int32_t{8}} ||
        record.read({18})!=n::ScalarSampleValue{std::int32_t{9}} ||
        !copied.model_type().same_snapshot(type)) std::abort();
}
