cmake_minimum_required(VERSION 3.14)
project(smartdds_xtypes VERSION 0.4.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(smartdds_xtypes INTERFACE)
target_include_directories(smartdds_xtypes INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

add_executable(example_schema_evolution examples/example_schema_evolution.cpp)
target_link_libraries(example_schema_evolution PRIVATE smartdds_xtypes)

add_executable(test_step1_xtypes tests/test_step1_xtypes.cpp)
target_link_libraries(test_step1_xtypes PRIVATE smartdds_xtypes)

add_executable(test_step2_discovery_typelookup tests/test_step2_discovery_typelookup.cpp)
target_link_libraries(test_step2_discovery_typelookup PRIVATE smartdds_xtypes)

add_executable(test_step3_parsers_builtins tests/test_step3_parsers_builtins.cpp)
target_link_libraries(test_step3_parsers_builtins PRIVATE smartdds_xtypes)

add_executable(test_step4_xcdr_interop tests/test_step4_xcdr_interop.cpp)
target_link_libraries(test_step4_xcdr_interop PRIVATE smartdds_xtypes)

enable_testing()
add_test(NAME example_schema_evolution COMMAND example_schema_evolution)
add_test(NAME test_step1_xtypes COMMAND test_step1_xtypes)
add_test(NAME test_step2_discovery_typelookup COMMAND test_step2_discovery_typelookup)
add_test(NAME test_step3_parsers_builtins COMMAND test_step3_parsers_builtins)
add_test(NAME test_step4_xcdr_interop COMMAND test_step4_xcdr_interop)
