# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
cmake_minimum_required(VERSION 3.15)
project(installed_psm LANGUAGES CXX)
enable_testing()

# A split-archive install of one component must stand alone. Reuse the public
# API tests but supply no include path, generated code or build-tree targets.
if(NOT IS_ABSOLUTE "${XTYPES_INSTALL_PREFIX}")
  message(FATAL_ERROR "Set XTYPES_INSTALL_PREFIX to the relocated component's absolute path")
endif()
get_filename_component(prefix "${XTYPES_INSTALL_PREFIX}" REALPATH)
if(XTYPES_COMPONENT STREQUAL "traditional_preview")
  set(other psm2012_preview)
  set(other_headers dds/core/xtypes)
  set(consumers traditional_api_tests/data_consumer.cpp traditional_api_tests/consumer.cpp)
elseif(XTYPES_COMPONENT STREQUAL "psm2012_preview")
  set(other traditional_preview)
  set(other_headers dds/xtypes/traditional)
  set(consumers public_api_tests/psm2012_data_consumer.cpp public_api_tests/psm2012_consumer.cpp
                public_api_tests/psm2012_aggregate_consumer.cpp)
else()
  message(FATAL_ERROR "Use XTYPES_COMPONENT=traditional_preview or psm2012_preview")
endif()
if(EXISTS "${prefix}/include/${other_headers}" OR EXISTS "${prefix}/lib/cmake/dds_xtypes_${other}"
   OR EXISTS "${prefix}/include/dds/xtypes/extensions/BindingInterop.hpp")
  message(FATAL_ERROR "Expected an isolated installation of ${XTYPES_COMPONENT}")
endif()

set(package "dds_xtypes_${XTYPES_COMPONENT}")
set(package_dir "${prefix}/lib/cmake/${package}")
set(${package}_DIR "${package_dir}")
find_package(${package} REQUIRED CONFIG NO_DEFAULT_PATH)
get_filename_component(loaded "${${package}_CONFIG}" REALPATH)
if(NOT loaded STREQUAL "${package_dir}/${package}Config.cmake")
  message(FATAL_ERROR "Unexpected package location: ${loaded}")
endif()
if(NOT TARGET dds::xtypes_dat_runtime OR TARGET dds::xtypes OR TARGET dds::xtypes_${other})
  message(FATAL_ERROR "Expected only the split DAT runtime and ${XTYPES_COMPONENT}")
endif()

foreach(source IN LISTS consumers)
  get_filename_component(name "${source}" NAME_WE)
  add_executable(${name} "${CMAKE_CURRENT_SOURCE_DIR}/../../${source}")
  target_link_libraries(${name} PRIVATE dds::xtypes_${XTYPES_COMPONENT})
  add_test(NAME ${name} COMMAND ${name})
endforeach()
