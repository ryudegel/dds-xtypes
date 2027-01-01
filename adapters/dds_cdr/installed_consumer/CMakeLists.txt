# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
cmake_minimum_required(VERSION 3.15)
project(complete_binding_installed_consumer LANGUAGES CXX)
find_package(dds_xtypes_complete_binding_preview CONFIG REQUIRED)
add_executable(complete_binding_installed_consumer "${CMAKE_CURRENT_LIST_DIR}/../complete_binding_consumer.cpp")
target_link_libraries(complete_binding_installed_consumer PRIVATE dds::xtypes_complete_binding_preview)
if(MSVC)
  target_compile_options(complete_binding_installed_consumer PRIVATE /W4 /WX /permissive-)
else()
  target_compile_options(complete_binding_installed_consumer PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Werror)
endif()
enable_testing()
add_test(NAME complete_binding_installed_consumer COMMAND complete_binding_installed_consumer)
