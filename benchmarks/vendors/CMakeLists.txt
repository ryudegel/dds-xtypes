# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
option(XTYPES_STATIC_COMPARE "Compare only generated IDL codecs" OFF)
if(MSVC)
  # Generated C descriptors require C11. Large generated record templates
  # may exceed the section count of a standard COFF object.
  set(CMAKE_C_STANDARD 11)
  add_compile_options(/bigobj /utf-8)
  add_compile_definitions(NOMINMAX)
endif()
if(XTYPES_STATIC_COMPARE)
  find_package(fastcdr 2 CONFIG REQUIRED)
  find_package(CycloneDDS CONFIG REQUIRED)
  find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)
  find_package(Java REQUIRED COMPONENTS Runtime)
  set(idl "${CMAKE_CURRENT_SOURCE_DIR}/Telemetry.idl")
  set(gen "${PROJECT_SOURCE_DIR}/tools/codegen")
  idlc_generate(TARGET bench_telemetry FILES "${idl}")
  add_custom_command(OUTPUT XTelemetry.hpp xtypes_generated.hpp
    COMMAND "${Python3_EXECUTABLE}" -S -B "${gen}/xtypes_idlgen.py" --modern --wire "${idl}" -o XTelemetry.hpp
    DEPENDS "${idl}" "${gen}/xtypes_idlgen.py" "${gen}/idl_model.py" "${gen}/cpp_emitter.py" "${gen}/xtypes_generated.hpp"
    VERBATIM)
  add_custom_command(OUTPUT traditional/XTelemetry.hpp traditional/xtypes_generated.hpp
    COMMAND "${Python3_EXECUTABLE}" -S -B "${gen}/xtypes_idlgen.py" --traditional --wire "${idl}" -o traditional/XTelemetry.hpp
    DEPENDS "${idl}" "${gen}/xtypes_idlgen.py" "${gen}/idl_model.py" "${gen}/cpp_emitter.py" "${gen}/xtypes_generated.hpp"
    VERBATIM)
  file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/fast")
  add_custom_command(OUTPUT fast/Telemetry.hpp fast/TelemetryCdrAux.hpp fast/TelemetryCdrAux.ipp
    COMMAND "${Java_JAVA_EXECUTABLE}" -jar "${FASTDDSGEN_JAR}" -replace -no-typeobjectsupport -d fast "${idl}"
    DEPENDS "${idl}" "${FASTDDSGEN_JAR}" VERBATIM)
  foreach(v IN ITEMS XTYPES TRADITIONAL FAST CYCLONE)
    add_executable(static_${v} EXCLUDE_FROM_ALL static_generated.cpp)
    if(XTYPES_UMAA_PROFILE)
      target_compile_definitions(static_${v} PRIVATE BENCH_UMAA=1)
    endif()
    target_compile_features(static_${v} PRIVATE cxx_std_17)
    target_compile_definitions(static_${v} PRIVATE BENCH_${v}=1)
  endforeach()
  target_sources(static_XTYPES PRIVATE XTelemetry.hpp)
  target_include_directories(static_XTYPES PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
  target_link_libraries(static_XTYPES PRIVATE dds::xtypes_dynamic_primitive_xcdr2)
  target_sources(static_TRADITIONAL PRIVATE traditional/XTelemetry.hpp)
  target_include_directories(static_TRADITIONAL PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/traditional")
  target_link_libraries(static_TRADITIONAL PRIVATE dds::xtypes_dynamic_primitive_xcdr2)
  target_compile_definitions(static_TRADITIONAL PRIVATE BENCH_XTYPES=1)
  target_sources(static_FAST PRIVATE fast/Telemetry.hpp)
  target_include_directories(static_FAST PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/fast")
  target_link_libraries(static_FAST PRIVATE fastcdr)
  target_sources(static_CYCLONE PRIVATE cyclone.c)
  target_link_libraries(static_CYCLONE PRIVATE bench_telemetry CycloneDDS::ddsc)
  return()
endif()

find_package(fastcdr 2 CONFIG REQUIRED)
find_package(fastdds 3 CONFIG REQUIRED)
find_package(CycloneDDS CONFIG REQUIRED)
idlc_generate(TARGET bench_telemetry FILES "${CMAKE_CURRENT_SOURCE_DIR}/Telemetry.idl")
add_executable(vendor_latency EXCLUDE_FROM_ALL ../application_latency.cpp cyclone.c)
target_compile_features(vendor_latency PRIVATE cxx_std_17 c_std_11)
target_compile_definitions(vendor_latency PRIVATE XTYPES_VENDOR_RUN=1)
target_link_libraries(vendor_latency PRIVATE dds::xtypes_dynamic_primitive_xcdr2
  fastcdr fastdds bench_telemetry CycloneDDS::ddsc)

include("${PROJECT_SOURCE_DIR}/benchmarks/BenchmarkIdl.cmake")
xtypes_benchmark_idl(vendor_latency)

if(XTYPES_ENABLE_TRADITIONAL_PREVIEW AND NOT CMAKE_CROSSCOMPILING)
  xtypes_binding_benchmark(vendor_access)
  if(XTYPES_UMAA_PROFILE)
    target_compile_definitions(vendor_access PRIVATE BENCH_UMAA=1)
    target_compile_definitions(vendor_access_typed PRIVATE BENCH_UMAA=1)
  endif()
  foreach(target IN ITEMS vendor_access vendor_access_typed)
    target_compile_definitions(${target} PRIVATE XTYPES_VENDOR_RUN=1)
    target_link_libraries(${target} PRIVATE CycloneDDS::ddsc)
  endforeach()
  target_link_libraries(vendor_access_typed PRIVATE bench_telemetry)
  target_include_directories(vendor_access PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
  target_sources(vendor_access PRIVATE cyclone.c)
  target_link_libraries(vendor_access PRIVATE fastcdr fastdds)
  add_dependencies(vendor_access vendor_access_typed)
endif()
