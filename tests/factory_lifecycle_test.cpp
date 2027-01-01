// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/BindingMapping.hpp>
#include "allocation_failure_fixture.hpp"

using namespace dds::xtypes::detail;
namespace bc=dds::xtypes::detail::binding_candidate;
namespace m=bc::modern;
namespace t=bc::traditional;
int main() {
    const ArenaLimits limits{{64,256},1000000};using S=bc::Status;
    using TF=t::DynamicTypeBuilderFactory;using MF=m::ReferenceFactory;
    const auto* traditional=TF::get_instance();const auto* modern=MF::get_instance();
    check(traditional && modern && bc::FactoryCore::get_instance());
    check(TF::delete_instance()==S::Ok);MF::delete_instance();
    check(TF::get_instance() && MF::get_instance());
    // Stateless instances remain usable after delete_instance. Primitive and
    // nil deletion must leave the supplied reference unchanged.
    bc::TypeHandle scalar;check(traditional->get_primitive_type(Kind::Int32,&scalar,limits)==S::Ok);
    const auto prior_scalar=scalar;
    check(TF::delete_type(&scalar)==S::Ok && scalar==prior_scalar);
    bc::TypeHandle nil;check(TF::delete_type(&nil)==S::Ok && !nil && TF::delete_type(nullptr)==S::Ok);
    auto primitive=modern->get_primitive_type(Kind::Boolean,limits);auto primitive_copy=primitive;
    MF::delete_type(primitive);check(primitive.same_reference(primitive_copy));
    m::TypeReference absent;MF::delete_type(absent);check(!absent);
    // A primitive kind built through create_type_copy is not the special
    // object returned by get_primitive_type. Its owning reference can be
    // released; the original factory primitive stays unchanged.
    auto primitive_builder=MF::create_type_copy(primitive,limits);
    auto built_primitive=primitive_builder.build();check(built_primitive.equals(primitive));
    MF::delete_type(built_primitive);check(!built_primitive && primitive.same_reference(primitive_copy));
    bc::BuilderHandle copied_scalar;check(TF::create_type_copy(scalar,&copied_scalar,limits)==S::Ok);
    bc::BuilderHandle native_copy;
    check(bc::FactoryCore::create_type_copy(scalar->model_type(),native_copy,limits)==S::Ok);
    const auto old_copy=native_copy;
    check(bc::FactoryCore::create_type_copy(TypeRef{},native_copy,limits)==S::BadParameter && native_copy==old_copy);
    bc::TypeHandle native_built;
    check(native_copy->build(native_built)==S::Ok && native_built->same_resolved_type(*scalar));
    bc::TypeHandle built_scalar;check(copied_scalar->build(built_scalar)==S::Ok);
    check(TF::delete_type(&built_scalar)==S::Ok && !built_scalar && scalar==prior_scalar);
    for (const auto bound:{1u,8u,32u,64u}) {
        bc::BuilderHandle b;check(TF::create_bitmask_type(bound,&b,limits)==S::Ok);
        auto counterpart=MF::create_bitmask_type(bound,limits);
        bc::TypeHandle before;check(b->build(&before)==S::Ok && before->get_member_count()==0);
        auto original=counterpart.build();
        check(before->same_resolved_type(*original.native()));
        auto d=counterpart.descriptor();check(d.properties.kind==Kind::Bitmask && d.properties.bound==std::vector<std::uint32_t>{bound});
        check(d.properties.name==std::string("Bitmask")+std::to_string(bound) && d.properties.element_type.kind()==Kind::Boolean);
        check(d.check_subset());
        m::MemberDescriptorValue member;member.properties.name="First";member.properties.type.implicit=Kind::Boolean;
        counterpart.add_member(member);check(b->add_member(member.properties)==S::Ok);
        if (bound>1) {
            counterpart.add_bit_flag(BitFlag{"Last",bound-1},1);check(b->add_bit_flag(BitFlag{"Last",bound-1},1)==S::Ok);
        }
        const auto frozen=counterpart.build();bc::TypeHandle now;check(b->build(now)==S::Ok);
        check(now->same_resolved_type(*frozen.native()) && before->get_member_count()==0 && original.member_count()==0);
        check(frozen.member_by_name("First").bit_flag().position==0);
        check(b->add_bit_flag(BitFlag{"Overflow",bound},0)==S::BadParameter);
        // Releasing the factory's output reference must not destroy aliases,
        // copies or snapshots held by other owners.
        std::weak_ptr<const bc::DynamicType> weak=now;auto retained=now;
        check(TF::delete_type(&now)==S::Ok && !now && !weak.expired());
        check(retained->get_member_count()==frozen.member_count());retained.reset();check(weak.expired());
        auto releasable=frozen;MF::delete_type(releasable);check(!releasable && frozen.member_count()>0);
    }
    bc::BuilderHandle saved;check(TF::create_bitmask_type(8,&saved,limits)==S::Ok);const auto same=saved;
    for (const auto invalid:{0u,65u,(std::numeric_limits<std::uint32_t>::max)()}) {
        check(TF::create_bitmask_type(invalid,&saved,limits)==S::BadParameter && saved==same);
        bool rejected=false;try {(void)MF::create_bitmask_type(invalid,limits);}catch(const m::InvalidArgumentError&){rejected=true;}check(rejected);
    }
    check(TF::create_bitmask_type(8,nullptr,limits)==S::BadParameter);
    const auto sites=sweep([&](std::size_t n){
        auto out=saved;S status=S::Ok;
        const auto failed=fail_at(n,[&]{status=TF::create_bitmask_type(64,&out,limits);if (status==S::OutOfResources) throw std::bad_alloc();});
        if (failed) {check(out==saved);check(TF::create_bitmask_type(64,&out,limits)==S::Ok);}
        else check(status==S::Ok);
        check(out!=saved && out->get_kind()==Kind::Bitmask);return failed;
    });
    std::cout<<"factory bitmask allocation sites: "<<sites<<'\n';
}
