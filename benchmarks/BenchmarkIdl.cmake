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
