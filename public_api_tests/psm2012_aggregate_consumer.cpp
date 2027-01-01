// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/core/xtypes/StructType.hpp>
#include <dds/core/xtypes/UnionType.hpp>
#include <dds/core/xtypes/CollectionTypes.hpp>
#include <limits>
#include <stdexcept>
using namespace dds::core::xtypes;
static void check(bool value) {if (!value) throw std::runtime_error("public aggregate consumer");}
template<class F> static void rejects(F&& f) {try {f();} catch(const std::logic_error&) {return;} check(false);}
int main() {
    const auto i=PrimitiveType<std::int32_t>();
    const auto b=PrimitiveType<bool>();
    const auto u=PrimitiveType<std::uint64_t>();
    const MemberType detached("value",i);
    const auto identified=detached.add_annotation(annotation::Id(9));
    const auto keyed=identified.add_annotation(annotation::Key());
    check(!hasId(detached) && hasId(identified) && getId(identified)==9 && isKey(keyed));
    check(!isKey(keyed.remove_annotation(annotation::Key())) && isKey(keyed));
    rejects([&]{(void)keyed.add_annotation(annotation::Id(12));});
    rejects([&]{(void)detached.remove_annotation(annotation::Key());});
    rejects([&]{(void)MemberType("bad::name",i);});
    rejects([&]{(void)MemberType("nil",DynamicType{});});
    rejects([&]{(void)MemberType("bad",i,annotation::Nested());});
    rejects([&]{(void)MemberType("bad",i,Annotation{});});
    rejects([&]{(void)annotation::Id((std::numeric_limits<std::uint32_t>::max)());});
    rejects([&]{(void)annotation::BitBound(0);});
    rejects([&]{(void)annotation::Extensibility(ExtensibilityKind::EXTENSIBLE);});
    check(annotation::BitBound(64).bound()==64 && annotation::Id(7).id()==7);
    IdAnnotation typed(7);Annotation& annotation_base=typed;annotation_base=annotation::Key();
    rejects([&]{(void)typed.id();});
    const StructType empty("Empty");check(empty.members().empty() && empty.parent().is_nil());
    const SequenceType seq(i,32);
    const std::vector<MemberType> inputs{keyed,MemberType("samples",seq,annotation::MustUnderstand())};
    const std::vector<Annotation> root_annotations{annotation::Final(),annotation::Nested()};
    const StructType root("Record",StructType{},inputs.begin(),inputs.end(),root_annotations.begin(),root_annotations.end());
    check(root.kind()==TypeKind::STRUCTURE_TYPE && root.name()=="Record" && isAggregationType(root));
    check(root.members().size()==2 && root.member(9).name()=="value" && isKey(root.member(9)) && hasId(root.member(9)));
    check(getId(root.member(9))==9 && root.member(9).effective_id()==9);
    check(!hasId(root.member(10)) && isMustUnderstand(root.member(10)) && root.member(10).type().kind()==TypeKind::SEQUENCE_TYPE);
    check(isFinal(root) && isNested(root) && !isMutable(root) && root.annotations().size()==2);
    static_assert(std::is_same_v<decltype(std::declval<const DynamicType&>().annotations()),const std::vector<Annotation>&>);
    const DynamicType base_reference=root;
    check(base_reference.annotations().size()==2 && &base_reference.annotations()==&root.annotations());
    check(PrimitiveType<std::int32_t>().annotations().empty());
    rejects([&]{(void)DynamicType{}.annotations();});
    rejects([&]{(void)root.member(99);});
    rejects([&]{(void)root.member("missing");});
    rejects([&]{(void)root.add_member(MemberType("value",b));});
    rejects([&]{(void)root.add_member(MemberType("new",i,annotation::Id(9)));});
    rejects([&]{(void)root.add_member(root.member(9));});
    rejects([&]{(void)root.add_annotation(annotation::Mutable());});
    rejects([&]{(void)root.add_annotation(annotation::Key());});
    // A member edit returns a detached input, never mutates its owner.
    const auto unkeyed=root.member(9).remove_annotation(annotation::Key());
    check(!isKey(unkeyed) && getId(unkeyed)==9 && isKey(root.member(9)));
    rejects([&]{(void)unkeyed.effective_id();});
    const auto unkeyed_owner=root.remove_member(root.member(9)).add_member(unkeyed);
    check(!isKey(unkeyed_owner.member(9)) && isKey(root.member(9)));
    const auto new_id=root.member(10).add_annotation(annotation::Id(13));
    check(getId(new_id)==13 && !hasId(root.member(10)));
    const auto no_id=root.member(9).remove_annotation(annotation::Id(9));
    check(!hasId(no_id) && getId(root.member(9))==9);
    const auto non_nested=root.remove_annotation(annotation::Nested());
    check(!isNested(non_nested) && isFinal(non_nested) && non_nested.annotations().size()==1);
    check(non_nested.member(9).effective_id()==9 && isKey(non_nested.member(9)) && isNested(root));
    const auto appendable=non_nested.remove_annotation(annotation::Final());
    check(!isFinal(appendable) && !isMutable(appendable) && appendable.annotations().empty());
    check(appendable.members().size()==2 && isMustUnderstand(appendable.member(10)));
    check(isFinal(appendable.add_annotation(annotation::Final())) && isFinal(root));
    check(!isNested(root.add_member(MemberType("extra",b)).remove_annotation(annotation::Nested())));
    check(!isFinal(root.remove_member(keyed).remove_annotation(annotation::Final())));
    rejects([&]{(void)root.remove_annotation(annotation::Mutable());});
    rejects([&]{(void)root.remove_annotation(Annotation{});});
    rejects([&]{(void)appendable.remove_annotation(annotation::Final());});
    const auto mutable_root=empty.add_annotation(annotation::Mutable());
    check(!isMutable(mutable_root.remove_annotation(annotation::Mutable())) && isMutable(mutable_root));
    const auto extended=root.add_member(MemberType("extra",b));
    check(root.members().size()==2 && extended.members().size()==3 && extended.member(11).type().kind()==TypeKind::BOOLEAN_TYPE);
    check(extended!=root && isFinal(extended));
    // Functional removal keeps the original type and member reference alive,
    // preserves surviving IDs (not their old local indices) and annotations.
    const auto removed=root.remove_member(keyed);
    check(root.members().size()==2 && removed.members().size()==1 && removed.member(10).name()=="samples");
    check(isMustUnderstand(removed.member(10)) && isFinal(removed) && isNested(removed));
    check(root.member(9).name()=="value" && isKey(root.member(9)));
    const auto removed_middle=extended.remove_member(extended.member(10));
    check(removed_middle.members().size()==2 && removed_middle.member(11).name()=="extra" && removed_middle.member(9).name()=="value");
    rejects([&]{(void)extended.remove_member(root.member(9));}); // stale snapshot
    rejects([&]{(void)root.remove_member(MemberType("value",b));});
    rejects([&]{(void)root.remove_member(MemberType("value",i));}); // annotations differ
    rejects([&]{(void)removed.remove_member(keyed);});
    check(removed.remove_member(removed.member(10)).members().empty());
    const StructType derived("Derived",root,{MemberType("extra",b)});
    check(derived.members().size()==3 && derived.member(9).name()=="value" && derived.member(11).name()=="extra");
    check(derived.parent().name()=="Record" && derived.parent().members().size()==2 && isFinal(derived));
    rejects([&]{(void)derived.parent().remove_annotation(annotation::Final());}); // unknown source scope defaults
    rejects([&]{(void)derived.parent().member(9).remove_annotation(annotation::Key());});
    rejects([&]{(void)derived.member(9).remove_annotation(annotation::Key());});
    check(getId(derived.member(11).add_annotation(annotation::Id(12)))==12);
    rejects([&]{(void)derived.remove_member(derived.member(9));});
    const auto explicit_derived=derived.add_annotation(annotation::Final());
    const auto inherited_final=explicit_derived.remove_annotation(annotation::Final());
    check(isFinal(inherited_final) && inherited_final.annotations().empty() && isFinal(inherited_final.parent()));
    check(inherited_final.members().size()==3 && explicit_derived.annotations().size()==1);
    const auto derived_removed=derived.remove_member(derived.member(11));
    check(derived_removed.members().size()==2 && derived.members().size()==3);
    // Modern Reference equality is identity, not a deep schema comparison.
    const auto retained_parent=derived_removed.parent();
    check(retained_parent.name()==root.name() && retained_parent.members().size()==2 &&
        isFinal(retained_parent) && isNested(retained_parent) && isKey(retained_parent.member(9)) &&
        isMustUnderstand(retained_parent.member(10)));
    rejects([&]{(void)StructType("Bad",root,{MemberType("derivedKey",i,annotation::Key())});});
    rejects([&]{(void)StructType("Bad",root,{MemberType("extra",i)},annotation::Mutable());});
    rejects([&]{(void)StructType("Bad",root,{MemberType("extra",i,annotation::Id(9))});});
    // 선언 목록의 [9,2,implicit]은 3으로 이어진다. 런타임 append는
    // 같은 선언의 최대 ID 9를 기준으로 10을 할당한다.
    const MemberType explicit_nine("first",i,annotation::Id(9));
    const MemberType explicit_two("second",i,annotation::Id(2));
    const MemberType inferred("third",i);
    const StructType ordered("Ordered",StructType{}, {explicit_nine,explicit_two,inferred});
    check(ordered.members()[0].effective_id()==9 && ordered.members()[1].effective_id()==2 &&
        ordered.member(3).name()=="third");
    const auto edited_ids=ordered.add_member(MemberType("fourth",i));
    check(edited_ids.member(10).name()=="fourth" && ordered.members().size()==3);
    const StructType parent_ids("ParentIds",StructType{}, {explicit_nine,explicit_two});
    const StructType child_ids("ChildIds",parent_ids,{inferred});
    check(child_ids.member(3).name()=="third" && child_ids.parent().member(2).name()=="second");
    rejects([&]{(void)StructType("Conflict",StructType{},
        {explicit_nine,MemberType("middle",i,annotation::Id(8)),inferred});});
    rejects([&]{(void)StructType("Conflict",parent_ids,
        {MemberType("other",i,annotation::Id(2))});});
    rejects([&]{(void)ordered.add_member(MemberType("other",i,annotation::Id(2)));});
    check(isMutable(empty.add_annotation(annotation::Mutable())) && !isMutable(empty));
    // Reflected children and members own their snapshot after parent destruction.
    const auto saved=[&]{const StructType temporary("Temporary",StructType{},inputs);return temporary.member(9);}();
    check(saved.name()=="value" && saved.type().name()=="int32_t" && getId(saved)==9);
    const SequenceType structures(root,4);check(structures.element_type().name()=="Record");
    const StructType nested("Nested",StructType{}, {MemberType("record",root)});
    check(nested.member(0).type().name()=="Record");
    // A base-class assignment must replace the aggregate projection too.
    StructType assigned=root;DynamicType& base=assigned;base=extended;
    check(assigned.members().size()==3 && assigned.member(11).name()=="extra");
    base=i;rejects([&]{(void)assigned.members();});
    StructType moving=root;const auto moved=std::move(moving);
    check(moving.is_nil() && moved.members().size()==2);rejects([&]{(void)moving.member(9);});
    const DynamicType sliced=root;check(sliced==root);
    base=sliced;check(assigned.members().size()==2);
    // Union single labels, explicit IDs and shared validation.
    using U=UnionType<std::int32_t>;
    const UnionCase<std::int32_t> nil;check(nil.is_nil());rejects([&]{(void)nil.discriminator();});
    const U choice("Choice",i,{{-3,MemberType("neg",i,annotation::Id(7))},{4,MemberType("pos",u)}},annotation::Final());
    check(choice.members().size()==2 && choice.members()[0].discriminator()==-3 && choice.member(7).name()=="neg");
    check(getId(choice.member(7))==7 && choice.annotations().size()==1);
    check(choice.member(8).name()=="pos" && !hasId(choice.member(8)));
    const U descending("Descending",i,{{1,MemberType("first",i,annotation::Id(9))},
        {2,MemberType("second",i,annotation::Id(2))},{3,MemberType("third",u)}});
    check(descending.member(3).name()=="third");
    check(descending.add_member({4,MemberType("fourth",i)}).member(10).name()=="fourth");
    rejects([&]{(void)U("Collision",i,{{1,MemberType("first",i,annotation::Id(3))},
        {2,MemberType("second",i,annotation::Id(2))},{3,MemberType("third",u)}});});
    const auto case_edited=choice.member(7).remove_annotation(annotation::Id(7)).add_annotation(annotation::Id(11));
    const auto edited_choice=choice.remove_member(choice.members()[0]).add_member({-3,case_edited});
    check(edited_choice.member(11).name()=="neg" && getId(choice.member(7))==7);
    const auto no_final=choice.remove_annotation(annotation::Final());
    check(no_final.annotations().empty() && choice.annotations().size()==1);
    check(no_final.members().size()==2 && no_final.members()[0].discriminator()==-3 && getId(no_final.member(7))==7);
    const auto nested_choice=no_final.add_annotation(annotation::Nested());
    rejects([&]{(void)nested_choice.add_annotation(annotation::Nested());});
    rejects([&]{(void)nested_choice.add_annotation(Annotation{});});
    rejects([&]{(void)root.add_annotation(Annotation{});});
    check(nested_choice.annotations().size()==1 && no_final.annotations().empty() &&
          choice.annotations().size()==1 && root.annotations().size()==2);
    check(nested_choice.remove_annotation(annotation::Nested()).annotations().empty());
    rejects([&]{(void)choice.remove_annotation(annotation::Nested());});
    const auto appended=choice.add_member({6,MemberType("appended",b)});
    check(appended.member(9).name()=="appended" && choice.members().size()==2);
    const auto more=choice.add_member({5,MemberType("other",b,annotation::Id(10))});
    check(choice.members().size()==2 && more.members().size()==3 && more.member(10).type().kind()==TypeKind::BOOLEAN_TYPE);
    const auto removed_case=more.remove_member(more.members()[1]);
    check(removed_case.members().size()==2 && removed_case.members()[0].discriminator()==-3 && removed_case.member(10).name()=="other");
    check(more.members().size()==3 && removed_case.annotations().size()==1);
    const auto one_case=choice.remove_member({-3,MemberType("neg",i,annotation::Id(7))});
    check(one_case.members().size()==1 && one_case.member(8).name()=="pos");
    rejects([&]{(void)one_case.remove_member(one_case.members()[0]);}); // empty union forbidden
    rejects([&]{(void)more.remove_member(choice.members()[0]);});
    rejects([&]{(void)choice.remove_member({-4,MemberType("neg",i,annotation::Id(7))});});
    rejects([&]{(void)choice.remove_member(nil);});
    rejects([&]{(void)choice.add_member({4,MemberType("dup",b)});});
    rejects([&]{(void)choice.add_member({5,MemberType("dup",b,annotation::Id(7))});});
    rejects([&]{(void)choice.add_member({5,MemberType("pos",b)});});
    rejects([&]{(void)choice.add_member({5,MemberType("discriminator",b)});});
    rejects([&]{(void)choice.add_member({5,MemberType("key",b,annotation::Key())});});
    rejects([&]{(void)choice.add_annotation(annotation::Mutable());});
    rejects([&]{(void)U("Bad",i,{nil});});
    const UnionType<std::uint64_t> wide("Wide",u,{{(std::numeric_limits<std::uint64_t>::max)(),MemberType("max",i)}});
    check(wide.members()[0].discriminator()==(std::numeric_limits<std::uint64_t>::max)());
    const UnionType<bool> flags("Flags",b,{{false,MemberType("off",i)},{true,MemberType("on",b)}});
    check(!flags.members()[0].discriminator() && flags.members()[1].discriminator());
    U union_assignment=choice;DynamicType& union_base=union_assignment;union_base=more;
    check(union_assignment.members().size()==3);union_base=flags;
    rejects([&]{(void)union_assignment.members();});
    const auto saved_case=[&]{const U temp("Temp",i,{{1,MemberType("one",u)}});return temp.members()[0];}();
    check(saved_case.discriminator()==1 && saved_case.member().type().kind()==TypeKind::UINT_64_TYPE);
}
