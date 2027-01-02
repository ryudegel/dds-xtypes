# Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-ryudegel-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
cmake_minimum_required(VERSION 3.20)
project(DDSXTypesExamples LANGUAGES CXX)
enable_testing()

get_filename_component(sdk "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
set(DDS_XTYPES_ROOT "${sdk}" CACHE PATH "DDS XTypes SDK root")
add_library(DDS::XTypes SHARED IMPORTED)
set_target_properties(DDS::XTypes PROPERTIES
    INTERFACE_INCLUDE_DIRECTORIES "${DDS_XTYPES_ROOT}/include")
if(WIN32)
    set_target_properties(DDS::XTypes PROPERTIES
        IMPORTED_IMPLIB "${DDS_XTYPES_ROOT}/lib/dds_xtypes.lib"
        IMPORTED_LOCATION "${DDS_XTYPES_ROOT}/bin/dds_xtypes.dll")
    # A single copy step avoids concurrent writes from the two build targets.
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>")
    add_custom_target(copy_runtime
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "$<TARGET_FILE:DDS::XTypes>" "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}"
        VERBATIM)
else()
    set_target_properties(DDS::XTypes PROPERTIES
        IMPORTED_LOCATION "${DDS_XTYPES_ROOT}/lib/libdds_xtypes.so")
endif()

function(add_example name input)
    add_executable(${name} "${name}.cpp")
    set_target_properties(${name} PROPERTIES
        CXX_STANDARD 17 CXX_STANDARD_REQUIRED YES CXX_EXTENSIONS NO)
    target_link_libraries(${name} PRIVATE DDS::XTypes)
    if(WIN32)
        add_dependencies(${name} copy_runtime)
    endif()
    add_test(NAME ${name} COMMAND ${name} "${input}"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
endfunction()

add_example(traditional_idl Reading.idl)
add_example(modern_xml Reading.xml)
