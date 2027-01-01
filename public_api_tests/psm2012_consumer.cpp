// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
// The two negative template instantiations below always throw before the
// base initializer completes. MSVC reports their generated epilogues as C4702.
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable:4702)
#endif
#include <dds/core/xtypes/PrimitiveTypes.hpp>
#include <dds/core/xtypes/CollectionTypes.hpp>
#ifdef _MSC_VER
#pragma warning(pop)
#endif
#include <stdexcept>
#include <type_traits>
using namespace dds::core::xtypes;
static void check(bool value) {if (!value) throw std::runtime_error("public preview consumer");}
template<class F> static void rejects(F&& f) {try {f();} catch(const std::logic_error&) {return;} check(false);}
int main() {
    static_assert(TypeKind(TypeKind::INT_32_TYPE).underlying()==0x4005);
    static_assert(std::is_same_v<decltype(PrimitiveType<std::int32_t>()),TPrimitiveType<std::int32_t>>);
    const auto i=PrimitiveType<std::int32_t>();
    check(i.kind()==TypeKind::INT_32_TYPE && i.name()=="int32_t" && isPrimitiveType(i));
    check(i==PrimitiveType<std::int32_t>() && i!=PrimitiveType<std::uint32_t>());
    const DynamicType nil;check(nil.is_nil() && nil.kind()==TypeKind::NO_TYPE && !isPrimitiveType(nil));
    DynamicType snapshot=i;
    DynamicType transferred=std::move(snapshot);
    check(snapshot==nil && transferred==i && transferred.name()==i.name());
    const SequenceType s(i,32),unbounded(i);
    check(s.bounds()==32 && unbounded.bounds()==CollectionType::UNBOUNDED);
    check(isCollectionType(s) && isConstructedType(s) && !isAggregationType(s));
    check(s.element_type().kind()==i.kind() && s.element_type().name()==i.name());
    const DynamicType copy=s;check(copy==s && s!=SequenceType(i,32));
    const MapType m(i,s,4);check(m.key_type().name()=="int32_t" && m.value_type().kind()==TypeKind::SEQUENCE_TYPE);
    check(m.bounds()==4);
    const TStringType<char> str(CollectionType::UNBOUNDED);check(str.kind()==TypeKind::STRING_TYPE);
    const DynamicType saved=[] {MapType temporary(PrimitiveType<std::int16_t>(),PrimitiveType<bool>());return temporary.key_type();}();
    check(saved.name()=="int16_t" && saved.kind()==TypeKind::INT_16_TYPE);
    rejects([&]{(void)SequenceType(i,0);});
    rejects([&]{(void)SequenceType(nil);});
    rejects([&]{(void)MapType(s,i);});
    rejects([&]{(void)PrimitiveType<std::uint8_t>();});
    rejects([&]{(void)TStringType<wchar_t>(8);});
    rejects([&]{(void)s.name();});
    SequenceType assigned(i,8);
    DynamicType& base=assigned;
    base=SequenceType(PrimitiveType<bool>(),16);
    check(assigned.bounds()==16 && assigned.element_type().kind()==TypeKind::BOOLEAN_TYPE);
    base=i;
    rejects([&]{(void)assigned.element_type();});
    rejects([&]{(void)assigned.bounds();});
    SequenceType movable(i,2);const auto moved=std::move(movable);
    check(moved.element_type().kind()==TypeKind::INT_32_TYPE && movable.is_nil());
    rejects([&]{(void)movable.element_type();});
}
