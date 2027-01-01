# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
# The host tool is Python. C++ targets consume its output only.
set(generator_files xtypes_idlgen.py idl_model.py cpp_emitter.py support_emitter.py
                    xtypes_generated.hpp xtypes_metadata.hpp)
foreach(source IN LISTS generator_files)
  configure_file("${source}" "${CMAKE_CURRENT_BINARY_DIR}/${source}" COPYONLY)
endforeach()
add_custom_target(xtypes_idlgen SOURCES ${generator_files})
# Keep the host scripts and the version-matched templates together. This
# component can be installed on its own, without a C++ runtime or test build.
if(NOT XTYPES_BUILD_SDK)
  install(FILES ${generator_files} DESTINATION share/dds_xtypes/codegen COMPONENT xtypes_idlgen)
endif()
if(NOT XTYPES_TEST_IDLGEN)
  return()
endif()
find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)
set(generator "${CMAKE_CURRENT_SOURCE_DIR}/xtypes_idlgen.py")
set(idl_tool "${Python3_EXECUTABLE}" -S -B "${generator}")
set(test_dir "${PROJECT_SOURCE_DIR}/tests/idlgen")
set(schema "${PROJECT_SOURCE_DIR}/benchmarks/vendors/Telemetry.idl")
add_test(NAME idlgen_publication COMMAND "${Python3_EXECUTABLE}" -S -B "${test_dir}/publication_test.py")
foreach(mode IN ITEMS traditional modern)
  set(dir "${CMAKE_CURRENT_BINARY_DIR}/${mode}")
  file(MAKE_DIRECTORY "${dir}")
  set(headers "${dir}/Telemetry.hpp" "${dir}/BlockSupport.hpp" "${dir}/OctetSupport.hpp")
  if(NOT XTYPES_CI_VERIFIED_IDL)
    add_custom_command(OUTPUT ${headers}
      COMMAND ${idl_tool} --${mode} "${schema}" -o "${dir}/Telemetry.hpp"
      COMMAND ${idl_tool} --${mode} "${schema}" -o "${dir}/BlockSupport.hpp" --support Bench::Block1048576
      COMMAND ${idl_tool} --${mode} "${test_dir}/Octets.idl" -o "${dir}/OctetSupport.hpp" --support Sample::Octets
      DEPENDS "${generator}" idl_model.py cpp_emitter.py support_emitter.py "${schema}" "${test_dir}/Octets.idl" VERBATIM)
  endif()
  add_executable(idlgen_${mode} "${test_dir}/use_cpp.cpp" ${headers})
  target_include_directories(idlgen_${mode} PRIVATE "${dir}")
  target_link_libraries(idlgen_${mode} PRIVATE dds::xtypes_static_primitive_xcdr2)
  add_test(NAME idlgen_${mode} COMMAND idlgen_${mode})
endforeach()
target_compile_definitions(idlgen_modern PRIVATE CHECK_MODERN=1)
add_test(NAME idlgen_unknown_root COMMAND ${idl_tool} --traditional "${schema}" -o missing.hpp --support Bench::Missing)
set_tests_properties(idlgen_unknown_root PROPERTIES WILL_FAIL TRUE)

foreach(mode IN ITEMS traditional modern)
  set(dir "${CMAKE_CURRENT_BINARY_DIR}/python/${mode}")
  set(outputs "${dir}/Telemetry.xml" "${dir}/Telemetry.json" "${dir}/TelemetryPython.hpp" "${dir}/Device.hpp"
      "${dir}/xtypes_generated.hpp" "${dir}/xtypes_metadata.hpp")
  if(NOT XTYPES_CI_VERIFIED_IDL)
    add_custom_command(OUTPUT ${outputs}
      COMMAND "${Python3_EXECUTABLE}" -S -B "${generator}" --xml "${schema}" -o "${dir}/Telemetry.xml"
      COMMAND "${Python3_EXECUTABLE}" -S -B "${generator}" --json "${schema}" -o "${dir}/Telemetry.json"
      COMMAND "${Python3_EXECUTABLE}" -S -B "${generator}" --${mode} "${schema}"
              --metadata -o "${dir}/TelemetryPython.hpp"
      COMMAND "${Python3_EXECUTABLE}" -S -B "${generator}" --${mode} -I "${test_dir}/shared"
              "${test_dir}/Device.idl" --wire -o "${dir}/Device.hpp"
      DEPENDS "${generator}" idl_model.py cpp_emitter.py xtypes_generated.hpp xtypes_metadata.hpp
              "${schema}" "${test_dir}/Device.idl" "${test_dir}/shared/Types.idl"
      VERBATIM)
  endif()
  add_executable(python_idl_${mode} "${test_dir}/use_python_output.cpp" ${outputs})
  target_include_directories(python_idl_${mode} PRIVATE "${dir}")
  if(MSVC)
    # The fixture contains UTF-8 strings. Match the generated source encoding.
    target_compile_options(python_idl_${mode} PRIVATE /utf-8)
  endif()
  target_link_libraries(python_idl_${mode} PRIVATE dds::xtypes_type_parser dds::xtypes_type_object_xcdr2
      dds::xtypes_dynamic_primitive_xcdr2)
  if(XTYPES_ENABLE_XML_FRONTEND)
    target_link_libraries(python_idl_${mode} PRIVATE dds::xtypes_xml_frontend)
    target_compile_definitions(python_idl_${mode} PRIVATE XTYPES_SAMPLE_XML="${dir}/Telemetry.xml")
  endif()
  add_test(NAME python_idl_${mode} COMMAND python_idl_${mode})
endforeach()
target_compile_definitions(python_idl_modern PRIVATE CHECK_MODERN=1)
