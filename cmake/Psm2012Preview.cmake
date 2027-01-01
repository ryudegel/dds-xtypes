# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
# Opt-in installed consumer preview, not a complete ISO C++ PSM distribution.
if(XTYPES_ENABLE_PSM2012_PREVIEW)
  add_library(xtypes_psm2012_preview INTERFACE)
  add_library(dds::xtypes_psm2012_preview ALIAS xtypes_psm2012_preview)
  target_compile_features(xtypes_psm2012_preview INTERFACE cxx_std_17)
  target_include_directories(xtypes_psm2012_preview INTERFACE
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>" "$<INSTALL_INTERFACE:include>")
  target_link_libraries(xtypes_psm2012_preview INTERFACE "$<BUILD_INTERFACE:dds::xtypes_psm2012_bridge>"
    "$<BUILD_INTERFACE:dds::xtypes_dynamic_type>" "$<BUILD_INTERFACE:dds::xtypes_type_parser>"
    "$<INSTALL_INTERFACE:${xtypes_dat_runtime_import}>")
  set(psm_headers TypeKind.hpp DynamicType.hpp DynamicData.hpp PrimitiveTypes.hpp CollectionTypes.hpp Annotations.hpp MemberType.hpp StructType.hpp UnionCase.hpp UnionType.hpp TypeProvider.hpp)
  if(NOT XTYPES_BUILD_SDK)
    foreach(header IN LISTS psm_headers)
      install(FILES "include/dds/core/xtypes/${header}" DESTINATION include/dds/core/xtypes COMPONENT psm2012_preview)
    endforeach()
    # Internal declarations and template bodies require the transitive header closure.
    # These files are installed dependencies, not supported public API.
    xtypes_install_detail_closure(psm2012_preview psm2012_bridge dynamic_type type_parser)
    install(TARGETS xtypes_psm2012_preview EXPORT xtypes_psm2012_preview_export COMPONENT psm2012_preview)
    install(EXPORT xtypes_psm2012_preview_export NAMESPACE dds::
      FILE dds_xtypes_psm2012_previewTargets.cmake DESTINATION lib/cmake/dds_xtypes_psm2012_preview COMPONENT psm2012_preview)
    xtypes_install_dat_preview_config(dds_xtypes_psm2012_preview psm2012_preview)
  endif()
  if(XTYPES_BUILD_TESTS)
    set(psm_header_sources)
    foreach(header IN LISTS psm_headers)
      set(source "${CMAKE_CURRENT_BINARY_DIR}/header_checks/psm_${header}.cpp")
      file(GENERATE OUTPUT "${source}" CONTENT "#include <dds/core/xtypes/${header}>\n")
      list(APPEND psm_header_sources "${source}")
    endforeach()
    add_library(xtypes_header_check_psm2012_preview OBJECT ${psm_header_sources})
    target_link_libraries(xtypes_header_check_psm2012_preview PRIVATE dds::xtypes_psm2012_preview)
    xtypes_strict(xtypes_header_check_psm2012_preview)
    add_executable(psm2012_data_consumer public_api_tests/psm2012_data_consumer.cpp)
    target_link_libraries(psm2012_data_consumer PRIVATE dds::xtypes_psm2012_preview)
    xtypes_strict(psm2012_data_consumer)
    add_test(NAME psm2012_data_consumer COMMAND psm2012_data_consumer)
    add_executable(psm2012_public_consumer public_api_tests/psm2012_consumer.cpp)
    target_link_libraries(psm2012_public_consumer PRIVATE dds::xtypes_psm2012_preview)
    xtypes_strict(psm2012_public_consumer)
    add_test(NAME psm2012_public_consumer COMMAND psm2012_public_consumer)
    add_executable(psm2012_public_aggregate_consumer public_api_tests/psm2012_aggregate_consumer.cpp)
    target_link_libraries(psm2012_public_aggregate_consumer PRIVATE dds::xtypes_psm2012_preview)
    xtypes_strict(psm2012_public_aggregate_consumer)
    add_test(NAME psm2012_public_aggregate_consumer COMMAND psm2012_public_aggregate_consumer)
  endif()
endif()
