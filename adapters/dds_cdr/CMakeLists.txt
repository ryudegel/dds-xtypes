if(NOT TARGET dds_cdr)
  add_subdirectory("${XTYPES_DDS_CDR_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/core" EXCLUDE_FROM_ALL)
endif()
add_library(xtypes_type_object_xcdr2 INTERFACE)
add_library(dds::xtypes_type_object_xcdr2 ALIAS xtypes_type_object_xcdr2)
# Package the pinned Core object files once; no new CDR implementation or shared ABI.
add_library(xtypes_wire_core STATIC $<TARGET_OBJECTS:dds_cdr>)
target_compile_features(xtypes_wire_core PUBLIC cxx_std_17)
target_include_directories(xtypes_wire_core PUBLIC
  "$<BUILD_INTERFACE:${XTYPES_DDS_CDR_SOURCE_DIR}/include>" "$<INSTALL_INTERFACE:include>")
target_include_directories(xtypes_type_object_xcdr2 INTERFACE
  "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>" "$<INSTALL_INTERFACE:include/dds/xtypes/wire>")
target_link_libraries(xtypes_type_object_xcdr2 INTERFACE
  "$<BUILD_INTERFACE:dds::xtypes_type_object>" xtypes_wire_core)
if(XTYPES_BUILD_TESTS AND "type_object" IN_LIST selected_modules)
  add_executable(minimal_xcdr2_test minimal_xcdr2_test.cpp)
  target_link_libraries(minimal_xcdr2_test PRIVATE dds::xtypes_type_object_xcdr2)
  xtypes_strict(minimal_xcdr2_test)
  add_test(NAME minimal_xcdr2_test COMMAND minimal_xcdr2_test)
  set_tests_properties(minimal_xcdr2_test PROPERTIES LABELS "type_object;wire")
  add_executable(complete_xcdr2_test complete_xcdr2_test.cpp)
  target_link_libraries(complete_xcdr2_test PRIVATE dds::xtypes_type_object_xcdr2)
  xtypes_strict(complete_xcdr2_test)
  add_test(NAME complete_xcdr2_test COMMAND complete_xcdr2_test)
  set_tests_properties(complete_xcdr2_test PROPERTIES LABELS "type_object;wire")
endif()

# Optional public wire-to-type bridge, separate from either standard API preview.
if(XTYPES_ENABLE_TRADITIONAL_PREVIEW AND XTYPES_ENABLE_PSM2012_PREVIEW)
  add_library(xtypes_complete_binding_preview INTERFACE)
  add_library(dds::xtypes_complete_binding_preview ALIAS xtypes_complete_binding_preview)
  target_include_directories(xtypes_complete_binding_preview INTERFACE
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>" "$<INSTALL_INTERFACE:include>")
  target_link_libraries(xtypes_complete_binding_preview INTERFACE xtypes_type_object_xcdr2
    "$<BUILD_INTERFACE:dds::xtypes_traditional_preview>" "$<BUILD_INTERFACE:dds::xtypes_psm2012_preview>")
  # Standalone component: both binding header closures plus the optional wire archive.
  set(component complete_binding_preview)
  set(root "${PROJECT_SOURCE_DIR}/include")
  install(FILES MinimalXcdr2.hpp CompleteXcdr2.hpp DESTINATION include/dds/xtypes/wire COMPONENT ${component})
  install(FILES include/dds/xtypes/extensions/CompleteTypeObjectBinding.hpp
    "${root}/dds/xtypes/extensions/BindingInterop.hpp" DESTINATION include/dds/xtypes/extensions COMPONENT ${component})
  install(FILES "${root}/dds/xtypes/traditional/DynamicType.hpp"
    DESTINATION include/dds/xtypes/traditional COMPONENT ${component})
  foreach(header TypeKind.hpp DynamicType.hpp PrimitiveTypes.hpp CollectionTypes.hpp Annotations.hpp MemberType.hpp StructType.hpp UnionCase.hpp UnionType.hpp TypeProvider.hpp)
    install(FILES "${root}/dds/core/xtypes/${header}" DESTINATION include/dds/core/xtypes COMPONENT ${component})
  endforeach()
  foreach(module foundation graph arena annotations model_ref type_view dynamic_type type_object psm2012_bridge)
    foreach(header IN LISTS xtypes_headers_${module})
      install(FILES "${root}/dds/xtypes/detail/${header}" DESTINATION include/dds/xtypes/detail COMPONENT ${component})
    endforeach()
  endforeach()
  install(DIRECTORY "${XTYPES_DDS_CDR_SOURCE_DIR}/include/dds/cdr" DESTINATION include/dds
    COMPONENT ${component} FILES_MATCHING PATTERN "*.h")
  install(TARGETS xtypes_complete_binding_preview xtypes_type_object_xcdr2 xtypes_wire_core
    EXPORT xtypes_complete_binding_preview_export ARCHIVE DESTINATION lib COMPONENT ${component})
  install(EXPORT xtypes_complete_binding_preview_export NAMESPACE dds::
    FILE dds_xtypes_complete_binding_previewConfig.cmake
    DESTINATION lib/cmake/dds_xtypes_complete_binding_preview COMPONENT ${component})
  if(XTYPES_BUILD_TESTS AND "type_object" IN_LIST selected_modules)
    add_executable(complete_binding_consumer complete_binding_consumer.cpp)
    target_link_libraries(complete_binding_consumer PRIVATE dds::xtypes_complete_binding_preview)
    xtypes_strict(complete_binding_consumer)
    add_test(NAME complete_binding_consumer COMMAND complete_binding_consumer)
    set_tests_properties(complete_binding_consumer PROPERTIES LABELS "type_object;wire;public_preview")
  endif()
endif()
