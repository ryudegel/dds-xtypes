# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
cmake_minimum_required(VERSION 3.15)
project(installed_codegen LANGUAGES CXX)
enable_testing()
option(XTYPES_CHECK_XML "Parse IDL-generated XML via the installed XML frontend" OFF)
find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)

# This project consumes only the relocated installation. Do not let a
# globally installed XTypes or a build-tree package hide missing exports.
if(NOT IS_ABSOLUTE "${XTYPES_INSTALL_PREFIX}" OR NOT DEFINED XTYPES_EXPECT_PRODUCT)
  message(FATAL_ERROR "Set XTYPES_INSTALL_PREFIX to the absolute install path and XTYPES_EXPECT_PRODUCT to ON or OFF")
endif()
get_filename_component(prefix "${XTYPES_INSTALL_PREFIX}" REALPATH)
set(packages dds_xtypes_traditional_preview dds_xtypes_psm2012_preview)
if(XTYPES_EXPECT_PRODUCT)
  list(APPEND packages dds_xtypes)
  set(generator_option --metadata)
endif()
if(XTYPES_CHECK_XML)
  list(APPEND packages dds_xtypes_xml_frontend)
endif()
foreach(package IN LISTS packages)
  set(package_dir "${prefix}/lib/cmake/${package}")
  set(${package}_DIR "${package_dir}")
  find_package(${package} REQUIRED CONFIG NO_DEFAULT_PATH)
  get_filename_component(actual_config "${${package}_CONFIG}" REALPATH)
  if(NOT actual_config STREQUAL "${package_dir}/${package}Config.cmake")
    message(FATAL_ERROR "${package} was resolved outside the installation: ${actual_config}")
  endif()
endforeach()
if(XTYPES_EXPECT_PRODUCT)
  if(NOT TARGET dds::xtypes OR TARGET dds::xtypes_dat_runtime)
    message(FATAL_ERROR "Expected one product archive behind both preview packages")
  endif()
elseif(NOT TARGET dds::xtypes_dat_runtime OR TARGET dds::xtypes)
  message(FATAL_ERROR "Expected the separate DAT runtime behind both preview packages")
endif()

set(tool "${prefix}/share/dds_xtypes/codegen")
set(inputs "${CMAKE_CURRENT_SOURCE_DIR}/Sample.idl")
set(tool_files xtypes_idlgen.py idl_model.py cpp_emitter.py support_emitter.py)
if(XTYPES_EXPECT_PRODUCT)
  list(APPEND tool_files xtypes_generated.hpp xtypes_metadata.hpp)
endif()
foreach(file IN LISTS tool_files)
  if(NOT EXISTS "${tool}/${file}")
    message(FATAL_ERROR "Missing installed generator file: ${file}")
  endif()
  list(APPEND inputs "${tool}/${file}")
endforeach()

if(XTYPES_CHECK_XML)
  # Both consumers use the same XML document, generated independently of
  # the C++ mapping. In particular this needs no wire or metadata headers.
  set(document "${CMAKE_CURRENT_BINARY_DIR}/Sample.xml")
  add_custom_command(OUTPUT "${document}"
    COMMAND "${Python3_EXECUTABLE}" -E -B -S "${tool}/xtypes_idlgen.py"
            --xml "${CMAKE_CURRENT_SOURCE_DIR}/Sample.idl" -o "${document}"
    DEPENDS ${inputs} VERBATIM)
  add_custom_target(installed_xml DEPENDS "${document}")
endif()

foreach(mode IN ITEMS traditional modern)
  set(dir "${CMAKE_CURRENT_BINARY_DIR}/${mode}")
  set(outputs "${dir}/Sample.hpp")
  if(XTYPES_EXPECT_PRODUCT)
    list(APPEND outputs "${dir}/xtypes_generated.hpp" "${dir}/xtypes_metadata.hpp")
  endif()
  add_custom_command(OUTPUT ${outputs}
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${dir}"
    COMMAND "${Python3_EXECUTABLE}" -E -B -S "${tool}/xtypes_idlgen.py"
            --${mode} "${CMAKE_CURRENT_SOURCE_DIR}/Sample.idl" ${generator_option} -o "${dir}/Sample.hpp"
    DEPENDS ${inputs} VERBATIM)
  add_executable(installed_${mode} consumer.cpp ${outputs})
  target_include_directories(installed_${mode} PRIVATE "${dir}")
  if(mode STREQUAL "modern")
    target_compile_definitions(installed_${mode} PRIVATE CHECK_MODERN)
    target_link_libraries(installed_${mode} PRIVATE dds::xtypes_psm2012_preview)
  else()
    target_link_libraries(installed_${mode} PRIVATE dds::xtypes_traditional_preview)
  endif()
  if(XTYPES_EXPECT_PRODUCT)
    target_compile_definitions(installed_${mode} PRIVATE CHECK_PRODUCT)
    target_link_libraries(installed_${mode} PRIVATE dds::xtypes)
  endif()
  if(XTYPES_CHECK_XML)
    add_dependencies(installed_${mode} installed_xml)
    target_compile_definitions(installed_${mode} PRIVATE CHECK_XML="${document}")
    target_link_libraries(installed_${mode} PRIVATE dds::xtypes_xml_frontend)
  endif()
  add_test(NAME installed_${mode} COMMAND installed_${mode})
endforeach()
