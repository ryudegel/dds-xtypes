#include <dds/xtypes/traditional/DynamicType.hpp>
#include <dds/core/xtypes/PrimitiveTypes.hpp>
#include <stdexcept>
using namespace dds::xtypes::traditional;
static void check(bool value) {if(!value)throw std::runtime_error("Traditional projection");}
int main() {
    // Native bridge is test-only. Wide native labels are valid but cannot
    // be silently truncated at the Annex C sequence<long> boundary.
    using namespace dds::xtypes::detail;
    const auto limits=preview_detail::limits();
    TypeBuilderCore builder(limits);
    const auto disc=builder.import_type(TypeBuilderFactoryCore::get_primitive_type(Kind::Int64,limits));
    const auto value=builder.import_type(TypeBuilderFactoryCore::get_primitive_type(Kind::Int32,limits));
    builder.define_type(UnionSpec{"Wide",AggregateExt::Final,builder.local_id(disc),
        {{1,"wide",builder.local_id(value),{{std::int64_t{2147483648LL}}}},
         {2,"valid",builder.local_id(value),{{std::int64_t{-2147483648LL}}}}}},{disc,value,value});
    const auto wide=preview_detail::Access::wrap(std::make_shared<const bc::DynamicType>(builder.build().model_type()));
    DynamicTypeMemberRef member;MemberDescriptor output;output.name="preserved";
    check(wide->get_member(member,1)==RETCODE_OK);
    check(member->get_descriptor(output)==RETCODE_UNSUPPORTED && output.name=="preserved");
    check(wide->get_member(member,2)==RETCODE_OK && member->get_descriptor(output)==RETCODE_OK);
    check(output.label==UnionCaseLabelSeq{(std::numeric_limits<std::int32_t>::min)()});
    // Both public headers can coexist in a single consumer translation unit.
    const auto modern=dds::core::xtypes::PrimitiveType<std::int32_t>();
    const auto classic=DynamicTypeBuilderFactory::get_primitive_type(TK_INT32);
    check(modern.kind()==dds::core::xtypes::TypeKind::INT_32_TYPE && classic->get_kind()==TK_INT32);
}
