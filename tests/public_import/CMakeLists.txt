# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
cmake_minimum_required(VERSION 3.15)
project(installed_public_import LANGUAGES CXX)
find_package(dds_xtypes_traditional_preview CONFIG REQUIRED)
find_package(dds_xtypes_psm2012_preview CONFIG REQUIRED)
find_package(dds_xtypes_xml_frontend CONFIG REQUIRED)
add_executable(public_import main.cpp)
target_link_libraries(public_import PRIVATE dds::xtypes_traditional_preview
    dds::xtypes_psm2012_preview dds::xtypes_xml_frontend)
if(MSVC)
  target_link_options(public_import PRIVATE /STACK:16777216)
endif()
