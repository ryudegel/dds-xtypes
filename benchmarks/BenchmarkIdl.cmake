# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
# Both executables consume the same file as Cyclone idlc. Embed it so the
# executable cannot accidentally pick up another checkout at run time.
function(xtypes_benchmark_idl target)
  set(source "${PROJECT_SOURCE_DIR}/benchmarks/vendors/Telemetry.idl")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${source}")
  file(READ "${source}" schema)
  file(SHA256 "${source}" digest)
  configure_file("${PROJECT_SOURCE_DIR}/benchmarks/benchmark_idl.hpp.in"
                 "${CMAKE_CURRENT_BINARY_DIR}/benchmark_idl.hpp" @ONLY)
  target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
  target_link_libraries(${target} PRIVATE dds::xtypes_type_parser)
endfunction()

# Compile the generated consumer separately, with the same static-only
# include allowlist as generated_static_consumer.
function(xtypes_binding_benchmark target)
  set(dir "${PROJECT_SOURCE_DIR}/benchmarks")
  find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)
  set(pygen "${PROJECT_SOURCE_DIR}/tools/codegen")
  set(records Record1 Record8 Record9 Record32 Record128 GnssFix Imu6 Battery12)
  set(calls "${CMAKE_CURRENT_BINARY_DIR}/binding_calls.cpp")
  set(headers "${CMAKE_CURRENT_BINARY_DIR}/AccessTypes.hpp")
  add_custom_command(OUTPUT "${calls}" "${headers}"
    COMMAND "${Python3_EXECUTABLE}" -S -B "${dir}/generate_bindings.py" "${CMAKE_CURRENT_BINARY_DIR}" ${records}
    DEPENDS "${dir}/generate_bindings.py" "${dir}/vendors/Telemetry.idl"
            "${pygen}/xtypes_idlgen.py" "${pygen}/cpp_emitter.py" "${pygen}/idl_model.py" VERBATIM)
  add_library(${target}_typed OBJECT EXCLUDE_FROM_ALL "${calls}" ${headers})
  target_include_directories(${target}_typed PRIVATE "${dir}")
  target_link_libraries(${target}_typed PRIVATE dds::xtypes_static_primitive_xcdr2)
  add_executable(${target} EXCLUDE_FROM_ALL "${dir}/binding_access.cpp" $<TARGET_OBJECTS:${target}_typed>)
  target_link_libraries(${target} PRIVATE dds::xtypes_dynamic_primitive_xcdr2 dds::xtypes_traditional_preview)
  if(XTYPES_ENABLE_PSM2012_PREVIEW)
    target_compile_definitions(${target} PRIVATE XTYPES_BENCH_MODERN=1)
    target_link_libraries(${target} PRIVATE dds::xtypes_psm2012_preview)
  endif()
  xtypes_benchmark_idl(${target})
endfunction()
