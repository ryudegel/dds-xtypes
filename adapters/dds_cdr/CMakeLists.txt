# Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-ryudegel-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
# Use the same source root for object files, public includes and installed
# headers even when the parent project already owns the Core target.
if(NOT TARGET dds_cdr)
  if(XTYPES_BUILD_TESTS OR XTYPES_BUILD_SDK)
    option(DDS_CDR_PORTABLE_ONLY "Use the standard C++17 CDR implementation for tests and SDK" ON)
  endif()
  add_subdirectory("${XTYPES_DDS_CDR_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/core" EXCLUDE_FROM_ALL)
endif()
get_target_property(xtypes_core_kind dds_cdr TYPE)
get_target_property(xtypes_core_root dds_cdr SOURCE_DIR)
get_filename_component(xtypes_core_root "${xtypes_core_root}" REALPATH)
if(NOT xtypes_core_kind STREQUAL "OBJECT_LIBRARY" OR NOT xtypes_core_root STREQUAL XTYPES_DDS_CDR_SOURCE_DIR)
  message(FATAL_ERROR "dds_cdr objects and headers must come from the same pinned Core source directory")
endif()
if(XTYPES_BUILD_SDK AND DDS_CDR_PORTABLE_ONLY)
  # SDK 래퍼에만 매크로가 지정되고 실제 CDR 객체가 다른 설정으로 빌드되는 경우를 막는다.
  get_target_property(core_definitions dds_cdr COMPILE_DEFINITIONS)
  if(NOT "DDS_CDR_PORTABLE_ONLY=1" IN_LIST core_definitions)
    message(FATAL_ERROR "Expected a portable C++17 dds_cdr object library for the SDK")
  endif()
endif()
add_library(xtypes_type_object_xcdr2 INTERFACE)
add_library(dds::xtypes_type_object_xcdr2 ALIAS xtypes_type_object_xcdr2)
include("${PROJECT_SOURCE_DIR}/cmake/XTypesWireComponents.cmake")
set(xtypes_product_wire_headers "${xtypes_wire_headers}" PARENT_SCOPE)
# One archive and one pinned Core. Ownership does not introduce extra public link targets.
if(XTYPES_SHARED)
  set_target_properties(dds_cdr PROPERTIES CXX_VISIBILITY_PRESET default)
  add_library(xtypes_wire_core SHARED $<TARGET_OBJECTS:dds_cdr> ${xtypes_wire_sources})
  set_target_properties(xtypes_wire_core PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)
else()
  add_library(xtypes_wire_core STATIC $<TARGET_OBJECTS:dds_cdr> ${xtypes_wire_sources})
endif()
target_include_directories(xtypes_wire_core PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
# DYN/SIZE/SUP_DYNAMIC 비템플릿 구현은 기존 wire archive가 유일하게 소유한다.
# static/wire leaf 소비자의 staged header allowlist에는 DAT/model을 노출하지 않는다.
target_include_directories(xtypes_wire_core PRIVATE "${PROJECT_SOURCE_DIR}/include")
if(XTYPES_BUILD_SINGLE_PRODUCT_ARCHIVE)
  target_sources(xtypes_wire_core PRIVATE $<TARGET_OBJECTS:xtypes_dat_objects> ${xtypes_module_objects})
  add_library(dds::xtypes ALIAS xtypes_wire_core)
  if(XTYPES_BUILD_SDK)
    # Consumers must never accidentally load the white-box test runtime.
    set_target_properties(xtypes_wire_core PROPERTIES OUTPUT_NAME dds_xtypes_internal)
  else()
    set_target_properties(xtypes_wire_core PROPERTIES OUTPUT_NAME dds_xtypes EXPORT_NAME xtypes)
  endif()
  target_include_directories(xtypes_wire_core PUBLIC
    "$<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>"
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>"
    "$<INSTALL_INTERFACE:include/dds/xtypes/wire>")
  if(XTYPES_ENABLE_TRADITIONAL_PREVIEW AND XTYPES_ENABLE_PSM2012_PREVIEW)
    target_include_directories(xtypes_wire_core PUBLIC "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
  endif()
endif()
target_compile_features(xtypes_wire_core PUBLIC cxx_std_17)
target_include_directories(xtypes_wire_core PUBLIC
  "$<BUILD_INTERFACE:${XTYPES_DDS_CDR_SOURCE_DIR}/include>" "$<INSTALL_INTERFACE:include>")
target_include_directories(xtypes_type_object_xcdr2 INTERFACE
  "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>" "$<INSTALL_INTERFACE:include/dds/xtypes/wire>")
target_link_libraries(xtypes_type_object_xcdr2 INTERFACE
  "$<BUILD_INTERFACE:dds::xtypes_type_object>" xtypes_wire_core "$<BUILD_INTERFACE:dds::xtypes_native_schema>")
# Use one staging rule for independently consumable adapter header sets.
# Do not link both copies and original project headers into the same consumer.
function(xtypes_stage_cdr_headers root adapter_headers detail_headers)
  # Synchronize only the generated build-tree allowlists. Removed headers must
  # not survive an incremental configure and mask a forbidden dependency.
  if(NOT "${root}" STREQUAL "${CMAKE_CURRENT_BINARY_DIR}/type_object_wire/include" AND
     NOT "${root}" STREQUAL "${CMAKE_CURRENT_BINARY_DIR}/primitive_xcdr2_static/include")
    message(FATAL_ERROR "Unexpected generated XTypes CDR staging root: ${root}")
  endif()
  file(MAKE_DIRECTORY "${root}/dds/xtypes/wire" "${root}/dds/xtypes/detail")
  file(GLOB staged_wire LIST_DIRECTORIES false "${root}/dds/xtypes/wire/*.hpp")
  foreach(path IN LISTS staged_wire)
    get_filename_component(name "${path}" NAME)
    if(NOT "${name}" IN_LIST adapter_headers)
      file(REMOVE "${path}")
    endif()
  endforeach()
  file(GLOB staged_detail LIST_DIRECTORIES false "${root}/dds/xtypes/detail/*.hpp")
  foreach(path IN LISTS staged_detail)
    get_filename_component(name "${path}" NAME)
    if(NOT "${name}" IN_LIST detail_headers)
      file(REMOVE "${path}")
    endif()
  endforeach()
  foreach(header IN LISTS adapter_headers)
    configure_file("${CMAKE_CURRENT_SOURCE_DIR}/${header}" "${root}/dds/xtypes/wire/${header}" COPYONLY)
  endforeach()
  foreach(header IN LISTS detail_headers)
    configure_file("${PROJECT_SOURCE_DIR}/include/dds/xtypes/detail/${header}"
      "${root}/dds/xtypes/detail/${header}" COPYONLY)
  endforeach()
endfunction()

# Build-only wire leaf. The include path contains the exact XTypes allowlist.
set(wire_leaf_root "${CMAKE_CURRENT_BINARY_DIR}/type_object_wire/include")
set(wire_leaf_detail_headers AnnotationValue.hpp BitsetLayout.hpp CompleteAggregateValidation.hpp MemberId.hpp
  MinimalTypeObject.hpp NameValidation.hpp OperationBudget.hpp Representation.hpp ScopeDefaults.hpp
  TypeLookupDto.hpp TypeMetadata.hpp TypeObjectDto.hpp TypeIdentityEvidence.hpp UnionCases.hpp UnionMemberIds.hpp
  WireSchema.hpp WireAssignability.hpp WireLeafAssignment.hpp)
xtypes_stage_cdr_headers("${wire_leaf_root}" "${wire_leaf_headers}" "${wire_leaf_detail_headers}")
add_library(xtypes_type_object_wire INTERFACE)
add_library(dds::xtypes_type_object_wire ALIAS xtypes_type_object_wire)
target_compile_features(xtypes_type_object_wire INTERFACE cxx_std_17)
target_include_directories(xtypes_type_object_wire INTERFACE "${wire_leaf_root}" "${XTYPES_DDS_CDR_SOURCE_DIR}/include")
# LINK_ONLY suppresses the full product include root; staged allowlist remains authoritative.
target_link_libraries(xtypes_type_object_wire INTERFACE "$<LINK_ONLY:xtypes_wire_core>")

# Initial typed primitive codec boundaries. These targets are build-only.
set(static_leaf_root "${CMAKE_CURRENT_BINARY_DIR}/primitive_xcdr2_static/include")
set(static_leaf_detail_headers OperationBudget.hpp ByteView.hpp TypeSupport.hpp CanonicalBoolean.hpp KeyHash.hpp MemberId.hpp NameValidation.hpp
  Representation.hpp ScopeDefaults.hpp)
xtypes_stage_cdr_headers("${static_leaf_root}" "${static_leaf_headers}" "${static_leaf_detail_headers}")
add_library(xtypes_static_primitive_xcdr2 INTERFACE)
add_library(dds::xtypes_static_primitive_xcdr2 ALIAS xtypes_static_primitive_xcdr2)
target_compile_features(xtypes_static_primitive_xcdr2 INTERFACE cxx_std_17)
target_include_directories(xtypes_static_primitive_xcdr2 INTERFACE "${static_leaf_root}" "${XTYPES_DDS_CDR_SOURCE_DIR}/include")
# LINK_ONLY suppresses the full product include root; staged allowlist remains authoritative.
target_link_libraries(xtypes_static_primitive_xcdr2 INTERFACE "$<LINK_ONLY:xtypes_wire_core>")
if(XTYPES_BUILD_TESTS)
  add_test(NAME xtypes_wire_component_boundaries
    COMMAND ${CMAKE_COMMAND} -P "${PROJECT_SOURCE_DIR}/cmake/CheckWireComponents.cmake")
  set_tests_properties(xtypes_wire_component_boundaries PROPERTIES LABELS "module_contract;wire")
endif()
if(XTYPES_BUILD_TESTS AND "type_support_contract" IN_LIST selected_modules)
  # 정적 실행은 DAT/model을 제공하지 않는 기존 생성 allowlist에서만 컴파일한다.
  set(static_support_source "${CMAKE_CURRENT_BINARY_DIR}/static_support_isolated.cpp")
  file(GENERATE OUTPUT "${static_support_source}"
    CONTENT "#include <dds/xtypes/wire/StaticTypeSupport.hpp>\n")
  add_library(xtypes_static_support_isolated OBJECT "${static_support_source}")
  set_target_properties(xtypes_static_support_isolated PROPERTIES UNITY_BUILD OFF)
  target_link_libraries(xtypes_static_support_isolated PRIVATE dds::xtypes_static_primitive_xcdr2)
  xtypes_strict(xtypes_static_support_isolated)
  add_executable(static_evolution_test static_evolution_test.cpp)
  target_link_libraries(static_evolution_test PRIVATE dds::xtypes_static_primitive_xcdr2)
  xtypes_strict(static_evolution_test)
  add_test(NAME static_evolution_test COMMAND static_evolution_test)
endif()

add_library(xtypes_dynamic_primitive_xcdr2 INTERFACE)
add_library(dds::xtypes_dynamic_primitive_xcdr2 ALIAS xtypes_dynamic_primitive_xcdr2)
target_include_directories(xtypes_dynamic_primitive_xcdr2 INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
# 분리형 archive에서 wire/support의 DAT 미해결 symbol을 뒤의 DAT runtime이 해소한다.
target_link_libraries(xtypes_dynamic_primitive_xcdr2 INTERFACE xtypes_wire_core dds::xtypes_dynamic_data)
if(NOT XTYPES_BUILD_SINGLE_PRODUCT_ARCHIVE)
  # DYN의 binding reference symbol은 parser를 가져오지 않는 독립 runtime에서 해소한다.
  target_link_libraries(xtypes_dynamic_primitive_xcdr2 INTERFACE xtypes_dynamic_type_runtime)
endif()
if(XTYPES_BUILD_TESTS AND "dynamic_data" IN_LIST selected_modules)
  # No host C++ binary is required to generate fixture headers.
  if(NOT CMAKE_CROSSCOMPILING AND "type_support_contract" IN_LIST selected_modules)
    find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)
    set(fixture_source "${PROJECT_SOURCE_DIR}/tests/idlgen")
    set(pygen "${PROJECT_SOURCE_DIR}/tools/codegen")
    set(fixture_dir "${CMAKE_CURRENT_BINARY_DIR}/generated_static")
    set(fixture_headers "${fixture_dir}/Type_Classic.hpp" "${fixture_dir}/Type_Modern.hpp"
                        "${fixture_dir}/Type_Choice.hpp" "${fixture_dir}/Type_Bound.hpp"
                        "${fixture_dir}/Type_BoundChoice.hpp" "${fixture_dir}/Type_BoundArray.hpp"
                        "${fixture_dir}/Type_BoundOctets.hpp")
    if(NOT XTYPES_CI_VERIFIED_IDL)
      add_custom_command(OUTPUT ${fixture_headers}
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${fixture_dir}"
        COMMAND "${Python3_EXECUTABLE}" -S -B "${fixture_source}/generate_fixture.py" "${fixture_dir}"
        DEPENDS "${fixture_source}/generate_fixture.py" "${fixture_source}/StaticFixture.idl"
                "${pygen}/xtypes_idlgen.py" "${pygen}/idl_model.py" "${pygen}/support_emitter.py"
                "${pygen}/cpp_emitter.py" VERBATIM)
    endif()
    add_custom_target(generate_static_fixture DEPENDS ${fixture_headers})
    add_executable(generated_static_consumer "${PROJECT_SOURCE_DIR}/tests/${xtypes_static_consumer_source}"
                   ${fixture_headers})
    target_include_directories(generated_static_consumer PRIVATE "${fixture_dir}")
    target_link_libraries(generated_static_consumer PRIVATE dds::xtypes_static_primitive_xcdr2)
    xtypes_strict(generated_static_consumer)
    add_test(NAME generated_static_consumer COMMAND generated_static_consumer)
    set_tests_properties(generated_static_consumer PROPERTIES LABELS "type_support_contract;wire;integration")
  endif()
  # Build-only DYN fixture. 기존 pinned wire_core를 그대로 링크한다.
  add_executable(native_final_aggregate_codec_test native_final_aggregate_codec_test.cpp)
  target_link_libraries(native_final_aggregate_codec_test PRIVATE dds::xtypes_dynamic_primitive_xcdr2 dds::xtypes_dynamic_type)
  xtypes_strict(native_final_aggregate_codec_test)
  add_test(NAME native_final_aggregate_codec_test COMMAND native_final_aggregate_codec_test)
  add_executable(native_text_codec_test native_text_codec_test.cpp)
  target_link_libraries(native_text_codec_test PRIVATE dds::xtypes_dynamic_primitive_xcdr2 dds::xtypes_dynamic_type)
  xtypes_strict(native_text_codec_test)
  add_test(NAME native_text_codec_test COMMAND native_text_codec_test)
  add_executable(native_dynamic_codec_extended_test native_dynamic_codec_extended_test.cpp)
  target_link_libraries(native_dynamic_codec_extended_test PRIVATE dds::xtypes_dynamic_primitive_xcdr2)
  xtypes_strict(native_dynamic_codec_extended_test)
  add_test(NAME native_dynamic_codec_extended_test COMMAND native_dynamic_codec_extended_test)
  set_tests_properties(native_dynamic_codec_extended_test PROPERTIES LABELS "dynamic_data;wire;integration")
  add_executable(native_octet_stress_test native_octet_stress_test.cpp)
  target_link_libraries(native_octet_stress_test PRIVATE dds::xtypes_dynamic_primitive_xcdr2)
  xtypes_strict(native_octet_stress_test)
  add_test(NAME native_octet_stress_test COMMAND native_octet_stress_test)
  set_tests_properties(native_octet_stress_test PROPERTIES LABELS "dynamic_data;wire;integration;stress" TIMEOUT 180)
  add_executable(matched_receive_test matched_receive_test.cpp)
  target_link_libraries(matched_receive_test PRIVATE dds::xtypes_dynamic_primitive_xcdr2)
  xtypes_strict(matched_receive_test)
  add_test(NAME matched_receive_test COMMAND matched_receive_test)
  set_tests_properties(matched_receive_test PROPERTIES LABELS "dynamic_data;wire;integration")
  add_executable(xtypes_application_latency EXCLUDE_FROM_ALL
    "${PROJECT_SOURCE_DIR}/benchmarks/application_latency.cpp")
  target_link_libraries(xtypes_application_latency PRIVATE dds::xtypes_dynamic_primitive_xcdr2)
  include("${PROJECT_SOURCE_DIR}/benchmarks/BenchmarkIdl.cmake")
  xtypes_benchmark_idl(xtypes_application_latency)
  xtypes_strict(xtypes_application_latency)
  if(XTYPES_ENABLE_TRADITIONAL_PREVIEW AND NOT CMAKE_CROSSCOMPILING)
    xtypes_binding_benchmark(application_access)
  endif()

  add_executable(native_dynamic_codec_test native_dynamic_codec_test.cpp)
  target_link_libraries(native_dynamic_codec_test PRIVATE dds::xtypes_dynamic_primitive_xcdr2)
  xtypes_strict(native_dynamic_codec_test)
  add_test(NAME native_dynamic_codec_test COMMAND native_dynamic_codec_test)
  set_tests_properties(native_dynamic_codec_test PROPERTIES LABELS "dynamic_data;wire;integration")
  add_executable(primitive_collection_decode_test primitive_collection_decode_test.cpp)
  target_link_libraries(primitive_collection_decode_test PRIVATE dds::xtypes_dynamic_primitive_xcdr2)
  xtypes_strict(primitive_collection_decode_test)
  add_test(NAME primitive_collection_decode_test COMMAND primitive_collection_decode_test)
  set_tests_properties(primitive_collection_decode_test PROPERTIES LABELS "dynamic_data;wire;integration")
endif()

if(XTYPES_BUILD_TESTS AND "key_layout" IN_LIST selected_modules AND "dynamic_data" IN_LIST selected_modules)
  add_executable(fixed_scalar_key_hash_test fixed_scalar_key_hash_test.cpp)
  target_link_libraries(fixed_scalar_key_hash_test PRIVATE dds::xtypes_dynamic_primitive_xcdr2)
  xtypes_strict(fixed_scalar_key_hash_test)
  add_test(NAME fixed_scalar_key_hash_test COMMAND fixed_scalar_key_hash_test)
  set_tests_properties(fixed_scalar_key_hash_test PROPERTIES LABELS "key_layout;dynamic_data;wire;integration")
endif()
if(XTYPES_BUILD_TESTS AND "foundation" IN_LIST selected_modules)
  add_executable(key_hash_cdr_test key_hash_cdr_test.cpp)
  target_link_libraries(key_hash_cdr_test PRIVATE dds::xtypes_foundation xtypes_wire_core)
  xtypes_strict(key_hash_cdr_test)
  add_test(NAME key_hash_cdr_test COMMAND key_hash_cdr_test)
  set_tests_properties(key_hash_cdr_test PROPERTIES LABELS "foundation;wire;key_hash")
endif()
if(XTYPES_BUILD_TESTS AND "type_object" IN_LIST selected_modules)
  # Compile against the staged wire-only include root, never the native model root.
  set(type_information_source "${CMAKE_CURRENT_BINARY_DIR}/type_information_isolated.cpp")
  file(GENERATE OUTPUT "${type_information_source}" CONTENT [=[
#include <dds/xtypes/wire/OrdinaryTypeInformation.hpp>
#include <type_traits>
#include <utility>
namespace d = dds::xtypes::detail;
namespace w = dds::xtypes::type_object_preview;
template<class T, class = void> struct is_complete : std::false_type {};
template<class T> struct is_complete<T, std::void_t<decltype(sizeof(T))>> : std::true_type {};
static_assert(!is_complete<d::ArenaLimits>::value, "wire leaf must not expose the native arena");
static_assert(std::is_same<decltype(w::TypeInformationWire::decode(std::declval<std::string_view>())),
                           w::TypeInformationAdvertisement>::value, "wire advertisement API");
int main() {
    const w::TypeIdentifier id{d::Kind::Int32};
    const auto minimal=w::MinimalXcdr2Wire::encode_identifier(id,w::TypeIdentifierEdition::PdfAnnexB13);
    const auto complete=w::CompleteXcdr2Wire::encode_identifier(id);
    const auto body=[](const auto& bytes) {
        return std::string_view(reinterpret_cast<const char*>(bytes.data()),bytes.size());
    };
    const auto m=w::MinimalXcdr2Wire::decode_identifier(body(minimal));
    const auto c=w::CompleteXcdr2Wire::decode_identifier(body(complete));
    const auto* mk=std::get_if<d::Kind>(&m.value);
    const auto* ck=std::get_if<d::Kind>(&c.value);
    return mk && ck && *mk==d::Kind::Int32 && *ck==d::Kind::Int32 ? 0 : 1;
}
]=])
  add_executable(xtypes_type_information_isolated "${type_information_source}")
  set_target_properties(xtypes_type_information_isolated PROPERTIES UNITY_BUILD OFF)
  target_link_libraries(xtypes_type_information_isolated PRIVATE dds::xtypes_type_object_wire)
  xtypes_strict(xtypes_type_information_isolated)
  add_test(NAME xtypes_type_information_isolated COMMAND xtypes_type_information_isolated)
  set_tests_properties(xtypes_type_information_isolated PROPERTIES LABELS "type_object;wire")
  add_executable(minimal_xcdr2_test minimal_xcdr2_test.cpp)
  target_link_libraries(minimal_xcdr2_test PRIVATE dds::xtypes_type_object_xcdr2)
  xtypes_strict(minimal_xcdr2_test)
  add_test(NAME minimal_xcdr2_test COMMAND minimal_xcdr2_test)
  set_tests_properties(minimal_xcdr2_test PROPERTIES LABELS "type_object;wire")
  add_executable(complete_xcdr2_test complete_xcdr2_test.cpp)
  # 이 fixture는 Complete wire 외에 실제 등록용 DynamicTypeSupport도 실행한다.
  target_link_libraries(complete_xcdr2_test PRIVATE dds::xtypes_type_object_xcdr2 dds::xtypes_dynamic_primitive_xcdr2)
  xtypes_strict(complete_xcdr2_test)
  add_test(NAME complete_xcdr2_test COMMAND complete_xcdr2_test)
  set_tests_properties(complete_xcdr2_test PROPERTIES LABELS "type_object;wire")
endif()

# Internal PSM-to-DYN fixture uses existing opt-in previews and shared Core.
if(XTYPES_BUILD_TESTS AND XTYPES_ENABLE_TRADITIONAL_PREVIEW AND XTYPES_ENABLE_PSM2012_PREVIEW)
  add_executable(psm_dynamic_codec_test psm_dynamic_codec_test.cpp)
  target_link_libraries(psm_dynamic_codec_test PRIVATE dds::xtypes_dynamic_primitive_xcdr2 dds::xtypes_traditional_preview dds::xtypes_psm2012_preview)
  xtypes_strict(psm_dynamic_codec_test)
  add_test(NAME psm_dynamic_codec_test COMMAND psm_dynamic_codec_test)
  set_tests_properties(psm_dynamic_codec_test PROPERTIES LABELS "dynamic_data;wire;integration;psm")
endif()

# Optional public wire-to-type bridge, separate from either standard API preview.
if(XTYPES_ENABLE_TRADITIONAL_PREVIEW AND XTYPES_ENABLE_PSM2012_PREVIEW)
  add_library(xtypes_complete_binding_preview INTERFACE)
  add_library(dds::xtypes_complete_binding_preview ALIAS xtypes_complete_binding_preview)
  target_include_directories(xtypes_complete_binding_preview INTERFACE
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>" "$<INSTALL_INTERFACE:include>")
  target_link_libraries(xtypes_complete_binding_preview INTERFACE
    "$<BUILD_INTERFACE:xtypes_type_object_xcdr2>" "$<BUILD_INTERFACE:dds::xtypes_binding_full>"
    "$<BUILD_INTERFACE:dds::xtypes_traditional_preview>" "$<BUILD_INTERFACE:dds::xtypes_psm2012_preview>"
    "$<INSTALL_INTERFACE:${xtypes_dat_runtime_import}>")
  target_include_directories(xtypes_complete_binding_preview INTERFACE "$<INSTALL_INTERFACE:include/dds/xtypes/wire>")
  if(NOT XTYPES_BUILD_SINGLE_PRODUCT_ARCHIVE)
    target_link_libraries(xtypes_complete_binding_preview INTERFACE "$<INSTALL_INTERFACE:dds::xtypes_type_object_xcdr2>")
  endif()
  # 제품 아카이브의 설치·공개 ABI는 별도로 검증한다. 기존 preview 구성은 유지한다.
  if(NOT XTYPES_BUILD_SINGLE_PRODUCT_ARCHIVE)
    # Standalone component: both binding header closures plus the optional wire archive.
    set(component complete_binding_preview)
    set(root "${PROJECT_SOURCE_DIR}/include")
    install(FILES MinimalXcdr2.hpp CompleteXcdr2.hpp ${wire_leaf_headers} DESTINATION include/dds/xtypes/wire COMPONENT ${component})
    install(FILES include/dds/xtypes/extensions/CompleteTypeObjectBinding.hpp
      "${root}/dds/xtypes/extensions/BindingInterop.hpp" DESTINATION include/dds/xtypes/extensions COMPONENT ${component})
    install(FILES "${root}/dds/xtypes/traditional/DynamicType.hpp"
      DESTINATION include/dds/xtypes/traditional COMPONENT ${component})
    foreach(header TypeKind.hpp DynamicType.hpp PrimitiveTypes.hpp CollectionTypes.hpp Annotations.hpp MemberType.hpp StructType.hpp UnionCase.hpp UnionType.hpp TypeProvider.hpp)
      install(FILES "${root}/dds/core/xtypes/${header}" DESTINATION include/dds/core/xtypes COMPONENT ${component})
    endforeach()
    xtypes_install_detail_closure(${component} type_object psm2012_bridge binding_full)
    install(DIRECTORY "${XTYPES_DDS_CDR_SOURCE_DIR}/include/dds/cdr" DESTINATION include/dds
      COMPONENT ${component} FILES_MATCHING PATTERN "*.h")
    install(TARGETS xtypes_complete_binding_preview xtypes_type_object_xcdr2 xtypes_wire_core
      EXPORT xtypes_complete_binding_preview_export ARCHIVE DESTINATION lib COMPONENT ${component})
    install(EXPORT xtypes_complete_binding_preview_export NAMESPACE dds::
      FILE dds_xtypes_complete_binding_previewTargets.cmake
      DESTINATION lib/cmake/dds_xtypes_complete_binding_preview COMPONENT ${component})
    xtypes_install_dat_preview_config(dds_xtypes_complete_binding_preview ${component})
  elseif(NOT XTYPES_BUILD_SDK)
    set(component complete_binding_preview)
    install(TARGETS xtypes_complete_binding_preview EXPORT xtypes_complete_binding_preview_export COMPONENT ${component})
    install(EXPORT xtypes_complete_binding_preview_export NAMESPACE dds::
      FILE dds_xtypes_complete_binding_previewTargets.cmake
      DESTINATION lib/cmake/dds_xtypes_complete_binding_preview COMPONENT ${component})
    xtypes_install_dat_preview_config(dds_xtypes_complete_binding_preview ${component})
  endif()
  if(XTYPES_BUILD_TESTS AND "type_object" IN_LIST selected_modules)
    add_executable(complete_binding_consumer complete_binding_consumer.cpp)
    target_link_libraries(complete_binding_consumer PRIVATE dds::xtypes_complete_binding_preview)
    xtypes_strict(complete_binding_consumer)
    add_test(NAME complete_binding_consumer COMMAND complete_binding_consumer)
    set_tests_properties(complete_binding_consumer PROPERTIES LABELS "type_object;wire;public_preview")
  endif()
endif()
