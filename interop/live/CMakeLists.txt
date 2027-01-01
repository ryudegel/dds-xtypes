# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
cmake_minimum_required(VERSION 3.21)
project(xtypes_live LANGUAGES C CXX)
get_filename_component(XTYPES_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." REALPATH)
if(NOT IS_ABSOLUTE "${XTYPES_DDS_CDR_SOURCE_DIR}" OR NOT EXISTS "${FASTDDSGEN_JAR}")
  message(FATAL_ERROR "Supply the absolute pinned Core path and Fast DDS-Gen jar")
endif()
find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)
find_package(Java REQUIRED COMPONENTS Runtime)
find_package(Threads REQUIRED)
find_package(fastcdr 2 CONFIG REQUIRED)
find_package(fastdds 3 CONFIG REQUIRED)
add_subdirectory("${XTYPES_ROOT}" product EXCLUDE_FROM_ALL)
include(fast.cmake)
include(cyclone.cmake)

enable_testing()
add_executable(provider_lifetime "${XTYPES_ROOT}/binding_internal_tests/provider_lifetime.cpp")
target_link_libraries(provider_lifetime PRIVATE dds::xtypes_dynamic_primitive_xcdr2 Threads::Threads)
add_test(NAME provider_lifetime COMMAND provider_lifetime)
set_tests_properties(provider_lifetime PROPERTIES TIMEOUT 60)
