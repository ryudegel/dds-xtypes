# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
cmake_minimum_required(VERSION 3.15)
project(installed_xtypes_product_consumer LANGUAGES CXX)
find_package(dds_xtypes CONFIG REQUIRED)
if(NOT TARGET dds::xtypes OR TARGET dds::xtypes_dat_runtime OR TARGET dds::xtypes_wire_core)
  message(FATAL_ERROR "Expected one canonical installed XTypes archive")
endif()
get_target_property(product_kind dds::xtypes TYPE)
if(NOT product_kind STREQUAL "STATIC_LIBRARY")
  message(FATAL_ERROR "This fixture verifies the source-consumer static archive only")
endif()
option(TEST_TRADITIONAL "Check optional installed Traditional preview" OFF)
option(TEST_MODERN "Check optional installed Modern preview" OFF)
option(TEST_COMPLETE_BINDING "Check optional installed complete binding" OFF)
option(TEST_XML "Check optional installed XML frontend" OFF)
enable_testing()
function(strict target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /WX /permissive-)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Werror)
  endif()
endfunction()
function(consumer name source)
  add_executable(${name} "${source}")
  target_link_libraries(${name} PRIVATE ${ARGN})
  strict(${name})
  add_test(NAME ${name} COMMAND ${name})
endfunction()
add_executable(installed_product_dat ../native_data_link_test.cpp ../native_data_link_peer.cpp)
set_target_properties(installed_product_dat PROPERTIES UNITY_BUILD OFF)
target_link_libraries(installed_product_dat PRIVATE dds::xtypes)
strict(installed_product_dat)
add_test(NAME installed_product_dat COMMAND installed_product_dat)
# Installed archive의 out-of-line semantic DYN/SIZE symbol을 실제 소비자가 호출한다.
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/dynamic_plan.cpp" CONTENT [=[
#include <dds/xtypes/wire/DynamicCodec.hpp>
int main(){
    using namespace dds::xtypes::detail;
    OperationBudget budget({10000,10000,32,65536});
    std::vector<WireSchemaNode> nodes(1);nodes[0].kind=Kind::Int32;
    WireSchema schema;SerializationIR ir;WirePlan plan;GraphSizeBound proof;
    if(WireSchema::validate_graph(nodes,0,budget,schema)!=Status::Ok ||
       SerializationIR::lower_full_sample(schema,budget,ir)!=Status::Ok ||
       WirePlan::compile(ir,{dds::cdr::Endianness::BIG,64,4,dds::cdr::CdrVersion::XCDR2},
           dds::cdr::Xcdr2MapProfile::XTYPES_1_3_PRINTED,budget,plan)!=Status::Ok ||
       GraphMaximum::prove(plan,budget,proof)!=Status::Ok || plan.layout() ||
       proof.knowledge!=GraphSizeBound::Knowledge::Exact || proof.bytes!=4)return 1;
    return 0;
}
]=])
consumer(installed_product_dynamic_plan "${CMAKE_CURRENT_BINARY_DIR}/dynamic_plan.cpp" dds::xtypes)
# SUP_DYNAMIC의 out-of-line vtable/create/codec/owner symbol을 설치 제품에서 검증한다.
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/dynamic_support.cpp" CONTENT [=[
#include <dds/xtypes/wire/DynamicTypeSupport.hpp>
#include <dds/xtypes/wire/DynamicExecutionTypeSupport.hpp>
#include <type_traits>
int main(){
    using namespace dds::xtypes::detail;
    static_assert(std::is_same_v<DynamicTypeSupport,DynamicExecutionTypeSupport>);
    static_assert(std::is_base_of_v<TypeSupport,DynamicTypeSupport>);
    OperationBudget budget({1000000,1000000,64,16*1024*1024});
    TypeArenaBuilder builder({{1,1},1000});
    builder.reserve_node();builder.define_node(0,PrimitiveSpec{Kind::Boolean});
    const TypeRef type(builder.freeze(),0);
    const BarePrimitiveProfile profile{dds::cdr::Endianness::BIG,64,4,dds::cdr::CdrVersion::XCDR2};
    const DynamicSupportOptions options{profile,profile,{1,0,0,128},true};
    std::shared_ptr<const DynamicTypeSupport> support;
    if(DynamicTypeSupport::create("InstalledBoolean",type,options,budget,support)!=Status::Ok || !support)return 1;
    const TypeSupport& common=*support;
    const std::uint8_t input=1;
    OwnedSample sample;
    if(from_cdr_buffer(common,{&input,1},budget,sample)!=Status::Ok)return 2;
    std::vector<std::uint8_t> wire;
    if(to_cdr_buffer(common,sample,budget,wire)!=Status::Ok || wire!=std::vector<std::uint8_t>{1})return 3;
    GraphSizeBound bound;
    if(support->maximum_serialized_size(budget,bound)!=Status::Ok ||
       bound.knowledge!=GraphSizeBound::Knowledge::Exact || bound.bytes!=1)return 4;
    DynamicTypeSupport bare;
    if(DynamicTypeSupport::create(support->layout(),options,budget,bare)!=Status::Ok)return 5;
    OwnedSample denied;
    if(bare.create_data(budget,denied)!=Status::Precondition || denied)return 6;
    return 0;
}
]=])
consumer(installed_product_dynamic_support "${CMAKE_CURRENT_BINARY_DIR}/dynamic_support.cpp" dds::xtypes)
# 설치된 KEY 및 실제 graph sample sizing symbol의 단독 소비 경계.
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/dynamic_key.cpp" CONTENT [=[
#include <dds/xtypes/wire/CanonicalKeyProjection.hpp>
int main(){
    using namespace dds::xtypes::detail;
    OperationBudget budget({1000000,1000000,64,16*1024*1024});
    TypeArenaBuilder builder({{2,2},1000});
    builder.reserve_node();builder.reserve_node();
    builder.define_node(0,PrimitiveSpec{Kind::Int32});
    builder.define_node(1,StructSpec{"InstalledKey",AggregateExt::Final,{},{{1,"id",0,true,false,true}}});
    const TypeRef type(builder.freeze(),1);
    ValueLayout layout;
    if(ValueLayout::compile(type,budget,layout)!=Status::Ok)return 1;
    NativeData sample;
    const ValueSelector member{{MemberSelector{1}}};
    if(NativeData::create(layout,{{member,{Kind::Int32,std::int64_t{0x01020304}}}},
        {4,0,1,65536},budget,sample)!=Status::Ok)return 2;
    CanonicalKeyProjection projection;
    if(CanonicalKeyProjection::lower(layout,64,budget,projection)!=Status::Ok)return 3;
    BoundKeyHash hash;
    if(BoundKeyHash::bind(projection,layout,budget,hash)!=Status::Ok || hash.maximum_size()!=4)return 4;
    KeyHash result{};
    if(hash.calculate(sample,budget,result)!=Status::Ok || result!=KeyHash{1,2,3,4})return 5;
    SerializationIR ir;WirePlan plan;DynamicEncoder encoder;
    const BarePrimitiveProfile profile{dds::cdr::Endianness::BIG,64,4,dds::cdr::CdrVersion::XCDR2};
    if(SerializationIR::lower_native(layout,budget,ir)!=Status::Ok ||
       WirePlan::compile(ir,profile,dds::cdr::Xcdr2MapProfile::XTYPES_1_3_PRINTED,budget,plan)!=Status::Ok ||
       DynamicEncoder::bind(plan,layout,budget,encoder)!=Status::Ok)return 6;
    std::size_t measured=0;std::vector<std::uint8_t> wire;
    if(encoder.size(sample,budget,measured)!=Status::Ok || measured!=4 ||
       encoder.encode_atomic(sample,budget,wire)!=Status::Ok ||
       wire!=std::vector<std::uint8_t>{1,2,3,4})return 7;
    return 0;
}
]=])
consumer(installed_product_dynamic_key "${CMAKE_CURRENT_BINARY_DIR}/dynamic_key.cpp" dds::xtypes)
# 실제 out-of-line IDL/descriptor/annotation symbol을 단일 설치 archive에서 호출한다.
consumer(installed_product_parser "../../tests/type_parser_boundary_test.cpp" dds::xtypes)
consumer(installed_product_descriptor "../../tests/descriptor_comparison_test.cpp" dds::xtypes)
consumer(installed_product_literals "../../tests/annotation_string_descriptor_test.cpp" dds::xtypes)
# Exact static allowlist, copied only from installed package; not producer include root.
get_filename_component(prefix "${dds_xtypes_DIR}/../../.." ABSOLUTE)
set(staged "${CMAKE_CURRENT_BINARY_DIR}/static_product/include")
set(wire ScalarPrint.hpp StaticTypeSupport.hpp StaticScalarCodec.hpp StaticTextCodec.hpp StaticFinalStructCodec.hpp FixedScalarKeyWriter.hpp PrimitiveSequenceXcdr2.hpp PrimitiveArrayXcdr2.hpp Int32SequenceXcdr2.hpp BooleanSequenceXcdr2.hpp Int32ArrayXcdr2.hpp BooleanArrayXcdr2.hpp)
set(detail OperationBudget.hpp ByteView.hpp TypeSupport.hpp CanonicalBoolean.hpp KeyHash.hpp MemberId.hpp NameValidation.hpp Representation.hpp ScopeDefaults.hpp)
foreach(group wire detail)
  file(GLOB stale "${staged}/dds/xtypes/${group}/*.hpp")
  foreach(path IN LISTS stale)
    get_filename_component(name "${path}" NAME)
    if(NOT name IN_LIST ${group})
      file(REMOVE "${path}")
    endif()
  endforeach()
  foreach(name IN LISTS ${group})
    configure_file("${prefix}/include/dds/xtypes/${group}/${name}" "${staged}/dds/xtypes/${group}/${name}" COPYONLY)
  endforeach()
endforeach()
file(COPY "${prefix}/include/dds/cdr" DESTINATION "${staged}/dds" FILES_MATCHING PATTERN "*.h")
add_library(installed_static_leaf INTERFACE)
target_compile_features(installed_static_leaf INTERFACE cxx_std_17)
target_include_directories(installed_static_leaf INTERFACE "${staged}")
target_link_libraries(installed_static_leaf INTERFACE "$<LINK_ONLY:dds::xtypes>")
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/static_header.cpp" CONTENT "#include <dds/xtypes/wire/StaticTypeSupport.hpp>\n")
add_library(installed_static_header OBJECT "${CMAKE_CURRENT_BINARY_DIR}/static_header.cpp")
target_link_libraries(installed_static_header PRIVATE installed_static_leaf)
set_target_properties(installed_static_header PROPERTIES UNITY_BUILD OFF)
strict(installed_static_header)
consumer(installed_static_cdr "../../adapters/dds_cdr/key_hash_cdr_test.cpp" installed_static_leaf)
if(TEST_TRADITIONAL)
  find_package(dds_xtypes_traditional_preview CONFIG REQUIRED)
  consumer(installed_product_traditional "../../traditional_api_tests/data_consumer.cpp" dds::xtypes_traditional_preview)
endif()
if(TEST_MODERN)
  find_package(dds_xtypes_psm2012_preview CONFIG REQUIRED)
  consumer(installed_product_modern "../../public_api_tests/psm2012_data_consumer.cpp" dds::xtypes_psm2012_preview)
endif()
if(TEST_COMPLETE_BINDING)
  find_package(dds_xtypes_complete_binding_preview CONFIG REQUIRED)
  consumer(installed_product_complete "../../adapters/dds_cdr/complete_binding_consumer.cpp" dds::xtypes_complete_binding_preview)
endif()
if(TEST_XML)
  if(NOT TEST_TRADITIONAL OR NOT TEST_MODERN)
    message(FATAL_ERROR "XML fixture requires both preview bindings")
  endif()
  find_package(dds_xtypes_xml_frontend CONFIG REQUIRED)
  add_executable(installed_product_xml "../../traditional_api_tests/installed_xml_consumer.cpp")
  target_link_libraries(installed_product_xml PRIVATE dds::xtypes_xml_frontend dds::xtypes_traditional_preview dds::xtypes_psm2012_preview)
  strict(installed_product_xml)
  add_test(NAME installed_product_xml COMMAND installed_product_xml "${CMAKE_CURRENT_LIST_DIR}/../../traditional_api_tests/installed_types.xml")
endif()
if(TARGET dds::xtypes_dat_runtime OR TARGET dds::xtypes_wire_core)
  message(FATAL_ERROR "A preview loaded a second XTypes archive")
endif()
