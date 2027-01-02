# Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-ryudegel-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
cmake_minimum_required(VERSION 3.16)
project(installed_original LANGUAGES CXX)
set(SDK "" CACHE PATH "Relocated DDS XTypes binary SDK")
if(NOT IS_DIRECTORY "${SDK}/include")
  message(FATAL_ERROR "Specify the extracted DDS XTypes SDK")
endif()

# 이 프로젝트에는 압축을 푼 공개 SDK만 연결한다.
add_library(runtime_sdk SHARED IMPORTED)
if(WIN32)
  set_target_properties(runtime_sdk PROPERTIES
    IMPORTED_LOCATION "${SDK}/bin/dds_xtypes.dll"
    IMPORTED_IMPLIB "${SDK}/lib/dds_xtypes.lib")
else()
  set_target_properties(runtime_sdk PROPERTIES IMPORTED_LOCATION "${SDK}/lib/libdds_xtypes.so")
endif()
target_include_directories(runtime_sdk INTERFACE "${SDK}/include")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_CXX_EXTENSIONS OFF)
add_executable(public_import ../public_import/main.cpp)
add_executable(original_index ../umaa/idl_index.cpp)
add_executable(original_build ../umaa/idl_index_build.cpp)
foreach(app IN ITEMS public_import original_index original_build)
  target_compile_features(${app} PRIVATE cxx_std_17)
  target_link_libraries(${app} PRIVATE runtime_sdk)
  if(MSVC)
    target_link_options(${app} PRIVATE /STACK:16777216)
  endif()
endforeach()
if(WIN32)
  add_custom_command(TARGET public_import POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "$<TARGET_FILE:runtime_sdk>" "$<TARGET_FILE_DIR:public_import>" VERBATIM)
endif()
