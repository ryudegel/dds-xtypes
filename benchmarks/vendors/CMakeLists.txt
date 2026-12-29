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
