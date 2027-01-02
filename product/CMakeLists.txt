# Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-ryudegel-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
# Shared distribution. Only the headers under this directory are shipped.
find_package(Python3 REQUIRED COMPONENTS Interpreter)
file(GLOB engine_headers CONFIGURE_DEPENDS
  "${PROJECT_SOURCE_DIR}/include/dds/core/xtypes/*.hpp"
  "${PROJECT_SOURCE_DIR}/include/dds/xtypes/detail/*.hpp")
# The manifest controls installation. A glob may flag a discrepancy, never
# authorize an extra file. Run the contract check again when either side changes.
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/public-headers.txt" sdk_headers)
file(GLOB_RECURSE sdk_tree CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}/include"
     "${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp")
list(SORT sdk_headers)
list(SORT sdk_tree)
if(NOT "${sdk_tree}" STREQUAL "${sdk_headers}")
  message(FATAL_ERROR "SDK header set differs from product/public-headers.txt")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
  ${engine_headers} backend.py check_contract.py public-headers.txt)
foreach(header IN LISTS sdk_headers)
  if(IS_SYMLINK "${CMAKE_CURRENT_SOURCE_DIR}/include/${header}" OR
      header MATCHES "/detail/|Impl")
    message(FATAL_ERROR "Invalid SDK public header: ${header}")
  endif()
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/include/${header}")
endforeach()
execute_process(COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/backend.py"
  "${CMAKE_CURRENT_BINARY_DIR}/backend" RESULT_VARIABLE generated)
if(NOT generated EQUAL 0)
  message(FATAL_ERROR "Could not prepare private reference mapping")
endif()
add_library(xtypes_api OBJECT Traditional.cpp Frontend.cpp Modern.cpp ModernData.cpp)
target_include_directories(xtypes_api PRIVATE include "${CMAKE_CURRENT_BINARY_DIR}"
  "${PROJECT_SOURCE_DIR}/include" "${PROJECT_SOURCE_DIR}/adapters/dds_cdr"
  "${XTYPES_DDS_CDR_SOURCE_DIR}/include")
target_compile_definitions(xtypes_api PRIVATE DDS_XTYPES_BUILD DDS_CDR_PORTABLE_ONLY=1)
target_compile_features(xtypes_api PRIVATE cxx_std_17)
set_target_properties(xtypes_api PROPERTIES CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN ON)
if(MSVC)
  target_compile_options(xtypes_api PRIVATE /bigobj /utf-8)
  # OrdinaryTypeInformation.cpp can exceed the COFF section limit in Debug.
  target_compile_options(xtypes_wire_core PRIVATE /bigobj)
endif()
# Reuse the compiled native, wire and XML objects with a separate export surface.
add_library(xtypes_sdk SHARED $<TARGET_OBJECTS:xtypes_api>
  $<TARGET_OBJECTS:dds_cdr> $<TARGET_OBJECTS:xtypes_dat_objects> ${xtypes_module_objects}
  $<TARGET_OBJECTS:xtypes_wire_core>)
target_link_libraries(xtypes_sdk PRIVATE Threads::Threads)
set_target_properties(xtypes_sdk PROPERTIES OUTPUT_NAME dds_xtypes LINKER_LANGUAGE CXX
  ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/lib"
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/bin"
  LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/lib")
if(WIN32)
  enable_language(RC)
  target_sources(xtypes_sdk PRIVATE sdk-version.rc)
elseif(UNIX AND NOT APPLE)
  set_target_properties(xtypes_sdk PROPERTIES VERSION 2.4.0 SOVERSION 2)
  target_link_options(xtypes_sdk PRIVATE "LINKER:--no-undefined" "LINKER:--version-script=${CMAKE_CURRENT_SOURCE_DIR}/public.map")
  set_property(TARGET xtypes_sdk APPEND PROPERTY LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/public.map")
endif()
install(TARGETS xtypes_sdk
  RUNTIME DESTINATION bin COMPONENT shared_sdk
  LIBRARY DESTINATION lib COMPONENT shared_sdk
  ARCHIVE DESTINATION lib COMPONENT shared_sdk)
foreach(header IN LISTS sdk_headers)
  get_filename_component(dir "${header}" DIRECTORY)
  install(FILES "include/${header}" DESTINATION "include/${dir}" COMPONENT shared_sdk)
endforeach()

if(XTYPES_BUILD_TESTS)
  add_library(sdk_static_baseline STATIC $<TARGET_OBJECTS:dds_cdr>
    $<TARGET_OBJECTS:xtypes_dat_objects> ${xtypes_module_objects} $<TARGET_OBJECTS:xtypes_wire_core>)
  target_link_libraries(sdk_static_baseline PRIVATE Threads::Threads)
  add_executable(sdk_baseline ../release/compare.cpp)
  target_compile_features(sdk_baseline PRIVATE cxx_std_17)
  target_include_directories(sdk_baseline PRIVATE "${PROJECT_SOURCE_DIR}/include")
  target_link_libraries(sdk_baseline PRIVATE sdk_static_baseline)
endif()

foreach(document IN LISTS xtypes_license_notices)
  install(FILES "${PROJECT_SOURCE_DIR}/${document}" DESTINATION share/licenses/dds_xtypes
          COMPONENT shared_sdk)
  # SDK에 직접 포함한 CDR 객체와 같은 소스 트리에서 원문을 설치한다.
  install(FILES "${XTYPES_DDS_CDR_SOURCE_DIR}/${document}" DESTINATION share/licenses/dds_cdr
          COMPONENT shared_sdk)
endforeach()

if(XTYPES_BUILD_TESTS)
  add_executable(sdk_extended_baseline ../release/extended.cpp)
  target_compile_features(sdk_extended_baseline PRIVATE cxx_std_17)
  target_compile_definitions(sdk_extended_baseline PRIVATE DDS_CDR_PORTABLE_ONLY=1)
  target_include_directories(sdk_extended_baseline PRIVATE "${PROJECT_SOURCE_DIR}/include"
    "${PROJECT_SOURCE_DIR}/adapters/dds_cdr" "${XTYPES_DDS_CDR_SOURCE_DIR}/include")
  target_link_libraries(sdk_extended_baseline PRIVATE sdk_static_baseline)
  if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    # Diagnostic control only. Link the SO's public wrappers into the executable
    # so the same consumer can be timed with and without dynamic linking.
    add_executable(sdk_public_static EXCLUDE_FROM_ALL ../release/extended.cpp
      $<TARGET_OBJECTS:xtypes_api>)
    target_compile_features(sdk_public_static PRIVATE cxx_std_17)
    target_compile_definitions(sdk_public_static PRIVATE PRODUCT)
    target_include_directories(sdk_public_static PRIVATE include)
    target_link_libraries(sdk_public_static PRIVATE sdk_static_baseline Threads::Threads)
  endif()
  if(MSVC)
    # Link separately so TARGET_OBJECTS:xtypes_wire_core stays free of test hooks.
    add_library(sdk_fault_bridge STATIC ../release/allocation_bridge.cpp)
    target_compile_features(sdk_fault_bridge PRIVATE cxx_std_17)
    add_dependencies(xtypes_wire_core sdk_fault_bridge)
    target_link_options(xtypes_wire_core PRIVATE "/WHOLEARCHIVE:$<TARGET_FILE:sdk_fault_bridge>")
    target_link_libraries(xtypes_wire_core PRIVATE sdk_fault_bridge)
  endif()
endif()
