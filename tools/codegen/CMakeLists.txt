add_executable(xtypes_idlgen EXCLUDE_FROM_ALL idlgen.cpp)
target_compile_features(xtypes_idlgen PRIVATE cxx_std_17)
target_link_libraries(xtypes_idlgen PRIVATE dds::xtypes_type_parser)
if(TARGET dds::xtypes_dynamic_primitive_xcdr2)
  target_link_libraries(xtypes_idlgen PRIVATE dds::xtypes_dynamic_primitive_xcdr2)
endif()
if(NOT XTYPES_TEST_IDLGEN)
  return()
endif()

set(test_dir "${PROJECT_SOURCE_DIR}/tests/idlgen")
set(schema "${PROJECT_SOURCE_DIR}/benchmarks/vendors/Telemetry.idl")
foreach(mode IN ITEMS traditional modern)
  set(dir "${CMAKE_CURRENT_BINARY_DIR}/${mode}")
  file(MAKE_DIRECTORY "${dir}")
  set(headers "${dir}/Telemetry.hpp" "${dir}/BlockSupport.hpp" "${dir}/OctetSupport.hpp")
  add_custom_command(OUTPUT ${headers}
    COMMAND xtypes_idlgen --${mode} "${schema}" "${dir}/Telemetry.hpp"
    COMMAND xtypes_idlgen --${mode} "${schema}" "${dir}/BlockSupport.hpp" --support Bench::Block1048576
    COMMAND xtypes_idlgen --${mode} "${test_dir}/Octets.idl" "${dir}/OctetSupport.hpp" --support Sample::Octets
    DEPENDS xtypes_idlgen "${schema}" "${test_dir}/Octets.idl" VERBATIM)
  add_executable(idlgen_${mode} "${test_dir}/use_cpp.cpp" ${headers})
  target_include_directories(idlgen_${mode} PRIVATE "${dir}")
  target_link_libraries(idlgen_${mode} PRIVATE dds::xtypes_static_primitive_xcdr2)
  add_test(NAME idlgen_${mode} COMMAND idlgen_${mode})
endforeach()
target_compile_definitions(idlgen_modern PRIVATE CHECK_MODERN=1)
add_test(NAME idlgen_unknown_root COMMAND xtypes_idlgen --traditional "${schema}" missing.hpp --support Bench::Missing)
set_tests_properties(idlgen_unknown_root PROPERTIES WILL_FAIL TRUE)

# New generator has no host-compiler or third-party Python requirement.
find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)
set(generator "${CMAKE_CURRENT_SOURCE_DIR}/xtypes_idlgen.py")
foreach(mode IN ITEMS traditional modern)
  set(dir "${CMAKE_CURRENT_BINARY_DIR}/python/${mode}")
  set(outputs "${dir}/Telemetry.xml" "${dir}/Telemetry.json" "${dir}/TelemetryPython.hpp" "${dir}/Device.hpp"
      "${dir}/xtypes_generated.hpp" "${dir}/xtypes_metadata.hpp")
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
  add_executable(python_idl_${mode} "${test_dir}/use_python_output.cpp" ${outputs})
  target_include_directories(python_idl_${mode} PRIVATE "${dir}")
  target_link_libraries(python_idl_${mode} PRIVATE dds::xtypes_type_parser dds::xtypes_type_object_xcdr2
      dds::xtypes_dynamic_primitive_xcdr2)
  if(XTYPES_ENABLE_XML_FRONTEND)
    target_link_libraries(python_idl_${mode} PRIVATE dds::xtypes_xml_frontend)
    target_compile_definitions(python_idl_${mode} PRIVATE XTYPES_SAMPLE_XML="${dir}/Telemetry.xml")
  endif()
  add_test(NAME python_idl_${mode} COMMAND python_idl_${mode})
endforeach()
target_compile_definitions(python_idl_modern PRIVATE CHECK_MODERN=1)
