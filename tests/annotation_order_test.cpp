// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/AnnotationOrder.hpp>
#include <cstdlib>
#include <vector>
using namespace dds::xtypes::detail;
namespace {
void check(bool value) {if (!value) std::abort();}
template<class E,class F> void rejects(F&& f) {try {f();}catch (const E&) {return;}check(false);}
using Orders=std::vector<AnnotationOrder>;
std::optional<AnnotationOrderIndex> select(const Orders& c,const Orders& b,std::size_t index,
        std::size_t steps=1000000) {
    return select_annotation_occurrence(c.size(),b.size(),index,[&](auto i){return c.at(i);},
        [&](auto i){return b.at(i);},steps);
}
}
int main() {
    check(!select({}, {}, 0));
    const auto only=select({}, {0,1},1);check(only && only->builtin && only->index==1 && only->order==1);
    const auto custom=select({0,1}, {},1);check(custom && !custom->builtin && custom->index==1);
    const Orders c={{},2,4},b={{},3,5};
    for (std::size_t i=0;i<6;++i) {
        auto item=select(c,b,i);check(bool(item));check(item->builtin==bool(i%2));
        check(item->index==i/2);check(i<2?!item->order:item->order==i);
    }
    check(!select(c,b,6));
    check(!select(c,b,(std::numeric_limits<std::size_t>::max)()));
    // Every possible interleaving of eight known occurrences.
    for (unsigned mask=0;mask<256;++mask) {
        Orders left,right;
        for (std::size_t i=0;i<8;++i) ((mask&(1u<<i))?right:left).push_back(i);
        for (std::size_t i=0;i<8;++i) {
            auto item=select(left,right,i);check(bool(item));
            check(item->builtin==bool(mask&(1u<<i)) && item->order==i);
        }
    }
    AnnotationOrderCounter counter;check(counter.next()==0);
    counter.observe({});counter.observe({});check(counter.next()==2);
    counter.observe(9);counter.observe(4);check(counter.next()==10);
    rejects<std::length_error>([&]{counter.observe((std::numeric_limits<std::size_t>::max)());});
    check(counter.next()==10);
    const auto maximum=(std::numeric_limits<std::size_t>::max)();
    counter.observe(maximum-1);
    rejects<std::length_error>([&]{(void)counter.next();});
    validate_annotation_order_append({},{});
    validate_annotation_order_append({},0);
    validate_annotation_order_append(0,maximum-1);
    rejects<std::length_error>([&]{validate_annotation_order_append({},maximum);});
    rejects<std::invalid_argument>([]{validate_annotation_order_append(0,{});});
    rejects<std::invalid_argument>([]{validate_annotation_order_append(1,0);});
    rejects<std::invalid_argument>([]{validate_annotation_order_append(0,0);});
    const auto disjoint=[](const Orders& left,const Orders& right,std::size_t& steps) {
        validate_annotation_order_disjoint(left.size(),right.size(),[&](auto i){return left.at(i);},
            [&](auto i){return right.at(i);},steps);
    };
    std::size_t steps=5;
    disjoint(c,b,steps);check(steps==0);
    rejects<std::length_error>([&]{disjoint(c,b,steps);});
    steps=10;
    rejects<std::invalid_argument>([&]{disjoint({{},2,4},{{},3,4},steps);});
    // Different declaration sites may reuse the same ordinal; only same-site
    // sequences are passed to disjoint(). Unknown entries never collide.
    steps=2;disjoint({{},{}},{{},{}},steps);check(steps==0);
    rejects<std::logic_error>([]{(void)select({0},{0},0);});
    rejects<std::logic_error>([]{(void)select({2,1},{3},1);});
    rejects<std::logic_error>([]{(void)select({0,{}},{1},1);});
    rejects<std::length_error>([]{(void)select({0},{1},1,1);});
    check(select({0},{1},1,2)->builtin);
}
