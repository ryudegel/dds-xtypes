// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/xtypes/detail/NativeData.hpp>
#include <dds/xtypes/detail/TypeObjectImport.hpp>
#include <cstdlib>

namespace n=dds::xtypes::detail;
namespace w=dds::xtypes::type_object_preview;
namespace {
void check(bool ok){if(!ok)std::abort();}
n::ValueSelector member(n::MemberId id){return n::ValueSelector{{n::MemberSelector{id}}};}
n::ValueInput integer(std::int32_t v){return {n::Kind::Int32,std::int64_t{v}};}
constexpr n::DataAccessLimits cap{4,0,1,65536};
}

int main(){
    n::OperationBudget budget({100000,100000,64,1024*1024});
    const w::CompleteAliasType alias{{"M::Number"},{n::Kind::Int32}};
    const auto imported=n::CompleteObjectImport::import(alias,{},{{16,32},10000});
    n::ValueLayout scalar_layout;
    check(n::ValueLayout::compile(imported,budget,scalar_layout)==n::Status::Ok);
    n::NativeData sample;
    check(n::NativeData::create(scalar_layout,{},cap,budget,sample)==n::Status::InsufficientInformation && !sample);
    check(n::NativeData::create(scalar_layout,{{{},integer(12)}},cap,budget,sample)==n::Status::Ok);
    n::ValueInput value{};
    check(sample.read({},value,budget)==n::Status::Ok && std::get<std::int64_t>(value.scalar)==12);
    check(sample.layout().model_type().same_snapshot(imported));
    check(sample.write({},integer(25),budget)==n::Status::Ok);
    check(sample.clear(n::ClearMode::Value,{},budget)==n::Status::InsufficientInformation);
    check(sample.read({},value,budget)==n::Status::Ok && std::get<std::int64_t>(value.scalar)==25);

    const w::CompleteStructType object{4,{"M::Value"},{},{{18,1,{n::Kind::Int32},"required_number"},
        {5,9,{n::Kind::Boolean},"optional_flag"}}};
    const auto type=n::CompleteObjectImport::import(object,{},{{16,32},10000});
    n::ValueLayout layout;
    check(n::ValueLayout::compile(type,budget,layout)==n::Status::Ok);
    n::NativeData record;
    check(n::NativeData::create(layout,{},cap,budget,record)==n::Status::InsufficientInformation && !record);
    check(n::NativeData::create(layout,{{member(18),integer(-2)}},cap,budget,record)==n::Status::Ok);
    std::size_t count=0;
    check(record.read(member(18),value,budget)==n::Status::Ok && std::get<std::int64_t>(value.scalar)==-2);
    check(record.read(member(5),value,budget)==n::Status::NotFound);
    check(record.item_count({},count,budget)==n::Status::Ok && count==1);
    check(record.write(member(5),{n::Kind::Boolean,false},budget)==n::Status::Ok);
    check(record.clear(n::ClearMode::Value,member(18),budget)==n::Status::InsufficientInformation);
    check(record.read(member(18),value,budget)==n::Status::Ok && std::get<std::int64_t>(value.scalar)==-2);
    check(record.read(member(5),value,budget)==n::Status::Ok && !std::get<bool>(value.scalar));
    n::DataMemberHandle handle{};
    n::ValueSelector resolved;
    check(record.member_by_index(1,n::MemberLookupMode::ExistingOnly,budget,handle)==n::Status::Ok);
    check(record.resolve_member(handle,budget,resolved)==n::Status::Ok);
    check(record.read(resolved,value,budget)==n::Status::Ok && value.kind==n::Kind::Boolean);
    check(record.clear(n::ClearMode::Value,member(5),budget)==n::Status::Ok);
    check(record.read(member(5),value,budget)==n::Status::NotFound);
    check(record.item_count({},count,budget)==n::Status::Ok && count==1);
    // Scalar member loan from the old prototype is not a DAT compound loan.
    n::LoanLease borrowed;
    check(record.loan(member(18),borrowed,budget)!=n::Status::Ok);
    check(record.write(member(18),integer(8),budget)==n::Status::Ok);
    n::NativeData copied;
    check(record.clone(budget,copied)==n::Status::Ok);
    check(record.clear(n::ClearMode::Value,member(18),budget)==n::Status::InsufficientInformation);
    check(record.write(member(18),integer(9),budget)==n::Status::Ok);
    check(copied.read(member(18),value,budget)==n::Status::Ok && std::get<std::int64_t>(value.scalar)==8);
    check(record.read(member(18),value,budget)==n::Status::Ok && std::get<std::int64_t>(value.scalar)==9);
    check(copied.layout().model_type().same_snapshot(type));
}
