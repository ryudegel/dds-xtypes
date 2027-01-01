# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
cmake_minimum_required(VERSION 3.15)
project(installed_dat_preview_consumer LANGUAGES CXX)

# This consumer project intentionally uses the installed package targets only.
# Do not add the source tree to include paths or link a build-tree DAT archive.
option(TEST_TRADITIONAL "Verify the installed Traditional C++ DAT preview" ON)
option(TEST_MODERN "Verify the installed Modern C++ DAT preview" ON)
if(NOT TEST_TRADITIONAL AND NOT TEST_MODERN)
  message(FATAL_ERROR "Select at least one installed preview")
endif()

enable_testing()
function(add_dat_consumer name source target)
  add_executable(${name} "${source}")
  target_link_libraries(${name} PRIVATE ${target})
  if(MSVC)
    target_compile_options(${name} PRIVATE /W4 /WX /permissive-)
  else()
    target_compile_options(${name} PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Werror)
  endif()
  add_test(NAME ${name} COMMAND ${name})
endfunction()

if(TEST_TRADITIONAL)
  find_package(dds_xtypes_traditional_preview CONFIG REQUIRED)
  add_dat_consumer(installed_traditional_dat
    "${CMAKE_CURRENT_LIST_DIR}/../../traditional_api_tests/data_consumer.cpp"
    dds::xtypes_traditional_preview)
endif()
if(TEST_MODERN)
  find_package(dds_xtypes_psm2012_preview CONFIG REQUIRED)
  add_dat_consumer(installed_modern_dat
    "${CMAKE_CURRENT_LIST_DIR}/../../public_api_tests/psm2012_data_consumer.cpp"
    dds::xtypes_psm2012_preview)
endif()
if(TEST_TRADITIONAL AND TEST_MODERN)
  # Both imported preview targets must resolve the same actual runtime.
  add_executable(installed_dat_multi_tu
    ../native_data_link_test.cpp ../native_data_link_peer.cpp)
  set_target_properties(installed_dat_multi_tu PROPERTIES UNITY_BUILD OFF)
  target_link_libraries(installed_dat_multi_tu PRIVATE
    dds::xtypes_traditional_preview dds::xtypes_psm2012_preview)
  if(MSVC)
    target_compile_options(installed_dat_multi_tu PRIVATE /W4 /WX /permissive-)
  else()
    target_compile_options(installed_dat_multi_tu PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Werror)
  endif()
  add_test(NAME installed_dat_multi_tu COMMAND installed_dat_multi_tu)
endif()
