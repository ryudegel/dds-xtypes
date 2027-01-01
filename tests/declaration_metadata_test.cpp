// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/DeclarationMetadata.hpp>
#include <cstdlib>
using namespace dds::xtypes::detail;
static void check(bool ok) { if (!ok) std::abort(); }
template<class E, class F> static void fails(F f) {
    try { f(); } catch (const E&) { return; }
    std::abort();
}
int main() {
    using V = AnnotationValue;
    const auto v = [](std::int64_t n) { return V{n}; };
    TypeArenaBuilder b({{5, 8}, 100});
    for (int i = 0; i < 5; ++i) b.reserve_node();
    b.define_node(0, PrimitiveSpec{Kind::Int32});
    b.define_node(1, AliasSpec{"A", 0});
    b.define_node(2, AliasSpec{"B", 1});
    b.define_node(3, StructSpec{"S", AggregateExt::Final, {},
        {{0,"x",2},{1,"optional",2,false,true},{2,"implicit",2},{3,"free",0}}});
    b.define_node(4, UnionSpec{"U", AggregateExt::Final, 0,
        {{0,"value",2,{{std::int64_t{1}}}}}});
    auto arena = b.freeze();
    auto foreign = b.freeze(); // structurally equal but a distinct snapshot
    check(arena.get() != foreign.get());
    MemberDefaultBuilder defaults(arena);
    defaults.add({3,0}, v(5));
    defaults.add({3,3}, v(-50));
    defaults.add({4,0}, v(10));
    NumericRangeBuilder ranges(arena);
    ranges.add_alias(1,{v(1),v(20)});
    ranges.add_alias(2,{v(3),{}});
    ranges.add_member({3,0},{{},v(5)});
    ranges.add_member({4,0},{{},v(10)});
    AnnotationAttachmentBuilder custom(arena);
    // The foreign declaration has its own parameter arena, as before.
    auto annotation = std::make_shared<const AnnotationDeclaration>(foreign,"Tag",
        std::vector<AnnotationParameter>{{"v",0,v(7)}});
    custom.add_custom({3,AnnotationSiteKind::Type}, annotation);
    custom.add_custom_named({3,AnnotationSiteKind::Type}, annotation,{{"V",v(9)}},AnnotationOmissionPolicy::XTypes13);
    custom.add_custom_positional({3,AnnotationSiteKind::StructMember,0}, annotation,v(11),AnnotationOmissionPolicy::Idl42);
    TypeUsageBuilder usage(arena);
    usage.add(3,{TopicAnnotation{"sample","DDS"},{}});
    const DeclarationMetadataParts parts{custom.freeze(),defaults.freeze(),ranges.freeze(),usage.freeze()};
    auto model = std::make_shared<const DeclarationMetadata>(arena,parts);
    check(model->arena().get()==arena.get() && model->parts().custom==parts.custom);
    check(model->parts().defaults->lookup({3,1}).kind==MemberDefaultKind::Absent);
    check(model->parts().defaults->lookup({3,2}).kind==MemberDefaultKind::TypeDefault);
    check(model->parts().ranges->contains({3,0},v(5)));
    const auto assessed=model->parts().ranges->assess_default({3,2},model->parts().defaults.get());
    check(assessed.kind==MemberDefaultKind::TypeDefault && assessed.status==DefaultRangeStatus::OutsideRange);
    check(model->parts().custom->at({3,AnnotationSiteKind::Type}).size()==2);
    check(std::get<std::int64_t>(model->parts().custom->at({3,AnnotationSiteKind::Type})[1].values[0])==9);
    check(std::get<std::int64_t>(model->parts().custom->at({3,AnnotationSiteKind::StructMember,0})[0].values[0])==11);
    check(std::get<std::int64_t>(model->parts().custom->at({3,AnnotationSiteKind::Type})[0].values[0])==7);
    fails<std::invalid_argument>([&]{ DeclarationMetadata bad(nullptr,parts); });
    fails<std::invalid_argument>([&]{ DeclarationMetadata bad(foreign,parts); });
    fails<std::length_error>([&]{ DeclarationMetadata bad(arena,parts,1); });
    const DeclarationMetadata empty(arena,{},0);
    check(!empty.parts().defaults && !empty.parts().ranges);
    MemberDefaultBuilder invalid(arena);
    invalid.add({3,0},v(6));
    fails<std::invalid_argument>([&]{ DeclarationMetadata bad(arena,{{},invalid.freeze(),parts.ranges,{}}); });
    MemberDefaultBuilder invalid_alias(arena);
    invalid_alias.add({4,0},v(2));
    fails<std::invalid_argument>([&]{ DeclarationMetadata bad(arena,{{},invalid_alias.freeze(),parts.ranges,{}}); });
    // Failed publication must not mutate either input snapshot.
    check(model->parts().defaults->lookup({3,0}).kind==MemberDefaultKind::Explicit);
    check(parts.ranges->contains({4,0},v(10)));
    MemberDefaultBuilder external(foreign);
    fails<std::invalid_argument>([&]{ DeclarationMetadata bad(arena,{{},external.freeze(),{}, {}}); });
    NumericRangeBuilder external_ranges(foreign);
    fails<std::invalid_argument>([&]{ DeclarationMetadata bad(arena,{{},{},external_ranges.freeze(),{}}); });
    AnnotationAttachmentBuilder external_custom(foreign);
    fails<std::invalid_argument>([&]{ DeclarationMetadata bad(arena,{external_custom.freeze(),{},{},{}}); });
    TypeUsageBuilder external_usage(foreign);
    fails<std::invalid_argument>([&]{ DeclarationMetadata bad(arena,{{},{},{},external_usage.freeze()}); });
    // Validate explicit typedef defaults against their declared effective
    // ranges with the same publication budget as direct member defaults.
    MemberDefaultBuilder alias_defaults(arena);
    alias_defaults.add_alias(1,v(2));
    const auto inherited=alias_defaults.freeze();
    const DeclarationMetadata alias_model(arena,{{},inherited,parts.ranges,{}});
    check(alias_model.parts().defaults->lookup({3,2}).kind==MemberDefaultKind::AliasDefault);
    // Derived/member narrowing is a diagnostic at use site, not a global scan.
    check(parts.ranges->assess_default({3,2},inherited.get()).status==DefaultRangeStatus::OutsideRange);
    fails<std::length_error>([&]{DeclarationMetadata bad(arena,{{},inherited,parts.ranges,{}},4);});
    const DeclarationMetadata exact(arena,{{},inherited,parts.ranges,{}},5);
    std::size_t remaining=5;
    const DeclarationMetadata cumulative(arena,{{},inherited,parts.ranges,{}},remaining,
        DeclarationMetadata::CumulativeBudgetTag{});
    check(remaining==0 && cumulative.parts().defaults==inherited);
    remaining=4;
    fails<std::length_error>([&]{DeclarationMetadata bad(arena,{{},inherited,parts.ranges,{}},remaining,
        DeclarationMetadata::CumulativeBudgetTag{});});
    check(remaining<4);
    alias_defaults.add_alias(2,v(21));
    fails<std::invalid_argument>([&]{DeclarationMetadata bad(arena,{{},alias_defaults.freeze(),parts.ranges,{}});});
    check(*alias_model.parts().defaults->lookup({3,2}).value==v(2));
    arena.reset(); foreign.reset(); annotation.reset();
    check(model->arena()->size()==5 && model->parts().usage->can_be_topic(3));
}
