// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/traditional/DynamicType.hpp>
#include <dds/core/xtypes/PrimitiveTypes.hpp>
#include "../tests/allocation_failure_fixture.hpp"
using namespace dds::xtypes::traditional;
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
    // Exercise the real public extension, including copying its long name
    // inside the noexcept status boundary. Every allocation failure must
    // leave the empty draft unpublished and permit an identical retry.
    TypeDescriptor en;en.kind=TK_ENUM;en.name="ExplicitEnum";
    const ObjectName literal="LongEnumerationLiteralNameForAllocationFailure";
    const auto allocations=sweep([&](std::size_t n){
        auto draft=DynamicTypeBuilderFactory::create_type(&en);check(bool(draft));
        const auto preserved=wide;
        ReturnCode_t rc=RETCODE_ERROR;
        const auto failed=fail_at(n,[&]{
            rc=draft->add_enum_literal(literal,-17,0);
            if (rc==RETCODE_OUT_OF_RESOURCES) throw std::bad_alloc();
        });
        if (failed) {
            check(draft->get_member_count()==0);
            auto keep=preserved;check(draft->build(keep)!=RETCODE_OK && keep==preserved);
            check(draft->add_enum_literal(literal,-17,0)==RETCODE_OK);
        } else check(rc==RETCODE_OK);
        const auto frozen=draft->build();check(bool(frozen));
        const auto& ref=preview_detail::Access::get(frozen)->model_type();
        const auto& values=std::get<EnumSpec>(ref.spec()).literals;
        check(values.size()==1 && values[0].name==literal && values[0].value==-17 && !values[0].is_default);
        return failed;
    });
    std::cout<<"public enum bootstrap allocation positions: "<<allocations<<'\n';
    // Both public headers can coexist in a single consumer translation unit.
    const auto modern=dds::core::xtypes::PrimitiveType<std::int32_t>();
    const auto classic=DynamicTypeBuilderFactory::get_primitive_type(TK_INT32);
    check(modern.kind()==dds::core::xtypes::TypeKind::INT_32_TYPE && classic->get_kind()==TK_INT32);
}
