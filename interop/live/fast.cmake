# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
# Two separate programs use identically named IDL types. Only the SMART
# program uses the product's codec. The reference uses Fast DDS-Gen only.
set(live_idl "${CMAKE_CURRENT_SOURCE_DIR}/Reading.idl")
set(live_tool "${XTYPES_ROOT}/tools/codegen")
set(smart_dir "${CMAKE_CURRENT_BINARY_DIR}/smart")
set(fast_dir "${CMAKE_CURRENT_BINARY_DIR}/fast")
file(MAKE_DIRECTORY "${smart_dir}" "${fast_dir}")
add_custom_command(
  OUTPUT "${smart_dir}/SmartReading.hpp" "${smart_dir}/xtypes_generated.hpp"
  COMMAND "${Python3_EXECUTABLE}" -E -S -B "${live_tool}/xtypes_idlgen.py"
          --modern --wire "${live_idl}" -o "${smart_dir}/SmartReading.hpp"
  DEPENDS "${live_idl}" "${live_tool}/xtypes_idlgen.py" "${live_tool}/idl_model.py"
          "${live_tool}/cpp_emitter.py" "${live_tool}/support_emitter.py"
          "${live_tool}/xtypes_generated.hpp"
  VERBATIM)
add_executable(live_smart fast.cpp "${smart_dir}/SmartReading.hpp")
target_compile_definitions(live_smart PRIVATE SMART_CODEC)
target_compile_features(live_smart PRIVATE cxx_std_17)
target_include_directories(live_smart PRIVATE "${smart_dir}")
target_link_libraries(live_smart PRIVATE dds::xtypes_dynamic_primitive_xcdr2 fastdds fastcdr)

add_custom_command(
  OUTPUT "${fast_dir}/Reading.hpp" "${fast_dir}/ReadingPubSubTypes.hpp"
         "${fast_dir}/ReadingPubSubTypes.cxx" "${fast_dir}/ReadingCdrAux.hpp"
         "${fast_dir}/ReadingCdrAux.ipp" "${fast_dir}/ReadingTypeObjectSupport.hpp"
         "${fast_dir}/ReadingTypeObjectSupport.cxx"
  COMMAND "${Java_JAVA_EXECUTABLE}" -jar "${FASTDDSGEN_JAR}" -replace -d "${fast_dir}" "${live_idl}"
  DEPENDS "${live_idl}" "${FASTDDSGEN_JAR}"
  VERBATIM)
add_executable(live_fast fast.cpp "${fast_dir}/ReadingPubSubTypes.cxx" "${fast_dir}/ReadingTypeObjectSupport.cxx")
target_compile_features(live_fast PRIVATE cxx_std_17)
target_include_directories(live_fast PRIVATE "${fast_dir}")
target_link_libraries(live_fast PRIVATE fastdds fastcdr)
