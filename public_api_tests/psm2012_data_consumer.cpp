// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/core/xtypes/DynamicData.hpp>
#include <dds/core/xtypes/PrimitiveTypes.hpp>
#include <dds/core/xtypes/CollectionTypes.hpp>
#include <dds/core/xtypes/StructType.hpp>
#include <cstdlib>
using namespace dds::core::xtypes;
static void check(bool v){if(!v) std::abort();}
int main(){
    const SequenceType seq(PrimitiveType<std::int32_t>(),16);
    DynamicData data(seq);data.resize(2);
    data.value<std::int32_t>(0,17);data.value<std::int32_t>(1,23);
    auto alias=data;alias.value<std::int32_t>(1,-7);
    check(data.value<std::int32_t>(1)==-7 && data.item_count()==2);
    auto copy=data.clone();copy.value<std::int32_t>(0,99);
    check(data.value<std::int32_t>(0)==17);
    check(data.type().kind()==seq.kind());
    check(!data.equals(copy));
    copy.value<std::int32_t>(0,17);
    check(data.equals(copy));
    copy.clear_value(0);
    check(copy.item_count()==1 && copy.value<std::int32_t>(0)==-7 && data.value<std::int32_t>(0)==17);
    copy.clear_all_values();
    check(copy.item_count()==0);
    // Modern value<T>의 owning vector 경로와 기존 scalar 원소 접근의 일치.
    const std::vector<std::int32_t> input{1,2,3};
    data.value(DynamicData::collection_self_id,input);
    check(data.value<std::vector<std::int32_t>>(DynamicData::collection_self_id)==input);
    check(data.value<std::int32_t>(2)==3 && data.item_count()==3);
    bool failed=false;
    try {data.value(DynamicData::collection_self_id,std::vector<std::int32_t>(17));}
    catch(...) {failed=true;}
    check(failed && data.value<std::vector<std::int32_t>>(DynamicData::collection_self_id)==input);
    failed=false;
    try {data.value(DynamicData::collection_self_id,std::vector<std::uint32_t>{});}
    catch(...) {failed=true;}
    check(failed && data.value<std::vector<std::int32_t>>(DynamicData::collection_self_id)==input);
    const StructType type("Record",StructType{}, {MemberType("numbers",seq)});
    DynamicData record(type);
    check(record.type()==type && record.type().name()=="Record");
    record.value(0,input);
    auto by_id=record.value<DynamicData>(0);
    auto by_name=record.value<DynamicData>("numbers");
    check(by_id.value<std::int32_t>(0)==1 && by_name.value<std::int32_t>(0)==1);
    by_id.value<std::int32_t>(0,7);
    check(by_name.value<std::int32_t>(0)==1 && record.value<std::vector<std::int32_t>>(0)==input);
    DynamicData wrong_parent(type);
    auto read_only=record.loan_readonly_value("numbers");
    check(read_only.value<std::int32_t>(0)==1);
    record.return_loaned_value(read_only);
    check(read_only.is_nil());
    auto loan=record.loan_value("numbers");
    bool wrong_owner=false;
    try {wrong_parent.return_loaned_value(loan);}
    catch(const dds::xtypes::detail::binding_candidate::modern::PreconditionNotMetError&) {wrong_owner=true;}
    check(wrong_owner && loan.value<std::int32_t>(0)==1);
    record.return_loaned_value(loan);
    check(loan.is_nil());
    bool retired_type=false;
    try {(void)loan.type();}
    catch(const dds::xtypes::detail::binding_candidate::modern::PreconditionNotMetError&) {retired_type=true;}
    check(retired_type);
    record.value<DynamicData>(0,by_id);
    check(record.value<std::vector<std::int32_t>>(0)==std::vector<std::int32_t>({7,2,3}));
    by_id.value<std::int32_t>(0,19);
    check(record.value<DynamicData>(0).value<std::int32_t>(0)==7);
    const auto accepted=record.value<DynamicData>("numbers",by_name);
    check(accepted.value<std::int32_t>(0)==1 && record.value<std::vector<std::int32_t>>(0)==input);
    bool inactive_source=false;
    try {record.value<DynamicData>(0,loan);}
    catch(const dds::xtypes::detail::binding_candidate::modern::PreconditionNotMetError&){inactive_source=true;}
    check(inactive_source && record.value<std::vector<std::int32_t>>(0)==input);
}
