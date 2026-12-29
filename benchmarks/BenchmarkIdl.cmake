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
  if(NOT TARGET generate_access_types)
    add_executable(generate_access_types EXCLUDE_FROM_ALL "${dir}/generate_bindings.cpp")
    target_link_libraries(generate_access_types PRIVATE dds::xtypes_dynamic_primitive_xcdr2)
    xtypes_benchmark_idl(generate_access_types)
  endif()
  set(records Record1 Record8 Record9 Record32 Record128 GnssFix Imu6 Battery12)
  set(calls "${CMAKE_CURRENT_BINARY_DIR}/binding_calls.cpp")
  set(headers "")
  foreach(record IN LISTS records)
    list(APPEND headers "${CMAKE_CURRENT_BINARY_DIR}/Type_${record}.hpp")
  endforeach()
  add_custom_command(OUTPUT "${calls}" ${headers}
    COMMAND generate_access_types ${records}
    DEPENDS generate_access_types "${dir}/vendors/Telemetry.idl" VERBATIM)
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
