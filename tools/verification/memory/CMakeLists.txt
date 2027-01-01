# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
cmake_minimum_required(VERSION 3.21)
project(xtypes_memory_checks LANGUAGES CXX)
enable_testing()
get_filename_component(root "${CMAKE_CURRENT_SOURCE_DIR}/../../.." REALPATH)
add_subdirectory("${root}" candidate)
find_package(Threads REQUIRED)
add_executable(provider_lifetime "${root}/binding_internal_tests/provider_lifetime.cpp")
target_link_libraries(provider_lifetime PRIVATE dds::xtypes_dynamic_primitive_xcdr2 Threads::Threads)
add_test(NAME provider_lifetime COMMAND provider_lifetime)
set_tests_properties(provider_lifetime PROPERTIES TIMEOUT 60)
