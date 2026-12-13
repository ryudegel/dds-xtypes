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
# Use one staging rule for independently consumable adapter header sets.
# Do not link both copies and original project headers into the same consumer.
function(xtypes_stage_cdr_headers root adapter_headers detail_headers)
  # Synchronize only the generated build-tree allowlists. Removed headers must
  # not survive an incremental configure and mask a forbidden dependency.
  if(NOT "${root}" STREQUAL "${CMAKE_CURRENT_BINARY_DIR}/type_object_wire/include" AND
     NOT "${root}" STREQUAL "${CMAKE_CURRENT_BINARY_DIR}/primitive_xcdr2_static/include")
    message(FATAL_ERROR "Unexpected generated XTypes CDR staging root: ${root}")
  endif()
  file(MAKE_DIRECTORY "${root}/dds/xtypes/wire" "${root}/dds/xtypes/detail")
  file(GLOB staged_wire LIST_DIRECTORIES false "${root}/dds/xtypes/wire/*.hpp")
  foreach(path IN LISTS staged_wire)
    get_filename_component(name "${path}" NAME)
    if(NOT "${name}" IN_LIST adapter_headers)
      file(REMOVE "${path}")
    endif()
  endforeach()
  file(GLOB staged_detail LIST_DIRECTORIES false "${root}/dds/xtypes/detail/*.hpp")
  foreach(path IN LISTS staged_detail)
    get_filename_component(name "${path}" NAME)
    if(NOT "${name}" IN_LIST detail_headers)
      file(REMOVE "${path}")
    endif()
  endforeach()
  foreach(header IN LISTS adapter_headers)
    configure_file("${CMAKE_CURRENT_SOURCE_DIR}/${header}" "${root}/dds/xtypes/wire/${header}" COPYONLY)
  endforeach()
  foreach(header IN LISTS detail_headers)
    configure_file("${PROJECT_SOURCE_DIR}/include/dds/xtypes/detail/${header}"
      "${root}/dds/xtypes/detail/${header}" COPYONLY)
  endforeach()
endfunction()

# Build-only wire leaf. The include path contains the exact XTypes allowlist.
set(wire_leaf_root "${CMAKE_CURRENT_BINARY_DIR}/type_object_wire/include")
set(wire_leaf_headers CompleteXcdr2Wire.hpp MinimalXcdr2Wire.hpp OrdinaryWireEvidence.hpp TypeIdentifierWireExtent.hpp)
set(wire_leaf_detail_headers AnnotationValue.hpp BitsetLayout.hpp CompleteAggregateValidation.hpp MemberId.hpp
  MinimalTypeObject.hpp NameValidation.hpp Representation.hpp ScopeDefaults.hpp
  TypeMetadata.hpp TypeObjectDto.hpp UnionCases.hpp)
xtypes_stage_cdr_headers("${wire_leaf_root}" "${wire_leaf_headers}" "${wire_leaf_detail_headers}")
add_library(xtypes_type_object_wire INTERFACE)
add_library(dds::xtypes_type_object_wire ALIAS xtypes_type_object_wire)
target_include_directories(xtypes_type_object_wire INTERFACE "${wire_leaf_root}")
target_link_libraries(xtypes_type_object_wire INTERFACE xtypes_wire_core)

# Initial typed primitive codec boundaries. These targets are build-only.
set(static_leaf_root "${CMAKE_CURRENT_BINARY_DIR}/primitive_xcdr2_static/include")
set(static_leaf_headers FixedScalarKeyWriter.hpp PrimitiveSequenceXcdr2.hpp PrimitiveArrayXcdr2.hpp
  Int32SequenceXcdr2.hpp BooleanSequenceXcdr2.hpp Int32ArrayXcdr2.hpp BooleanArrayXcdr2.hpp)
set(static_leaf_detail_headers CanonicalBoolean.hpp KeyHash.hpp MemberId.hpp NameValidation.hpp
  Representation.hpp ScopeDefaults.hpp)
xtypes_stage_cdr_headers("${static_leaf_root}" "${static_leaf_headers}" "${static_leaf_detail_headers}")
add_library(xtypes_static_primitive_xcdr2 INTERFACE)
add_library(dds::xtypes_static_primitive_xcdr2 ALIAS xtypes_static_primitive_xcdr2)
target_include_directories(xtypes_static_primitive_xcdr2 INTERFACE "${static_leaf_root}")
target_link_libraries(xtypes_static_primitive_xcdr2 INTERFACE xtypes_wire_core)

add_library(xtypes_dynamic_primitive_xcdr2 INTERFACE)
add_library(dds::xtypes_dynamic_primitive_xcdr2 ALIAS xtypes_dynamic_primitive_xcdr2)
target_include_directories(xtypes_dynamic_primitive_xcdr2 INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(xtypes_dynamic_primitive_xcdr2 INTERFACE dds::xtypes_dynamic_data xtypes_wire_core)
if(XTYPES_BUILD_TESTS AND "dynamic_data" IN_LIST selected_modules)
  # Build-only DYN fixture. 기존 pinned wire_core를 그대로 링크한다.
  add_executable(native_dynamic_codec_extended_test native_dynamic_codec_extended_test.cpp)
  target_link_libraries(native_dynamic_codec_extended_test PRIVATE dds::xtypes_dynamic_primitive_xcdr2)
  xtypes_strict(native_dynamic_codec_extended_test)
  add_test(NAME native_dynamic_codec_extended_test COMMAND native_dynamic_codec_extended_test)
  set_tests_properties(native_dynamic_codec_extended_test PROPERTIES LABELS "dynamic_data;wire;integration")
  add_executable(native_dynamic_codec_test native_dynamic_codec_test.cpp)
  target_link_libraries(native_dynamic_codec_test PRIVATE dds::xtypes_dynamic_primitive_xcdr2)
  xtypes_strict(native_dynamic_codec_test)
  add_test(NAME native_dynamic_codec_test COMMAND native_dynamic_codec_test)
  set_tests_properties(native_dynamic_codec_test PROPERTIES LABELS "dynamic_data;wire;integration")
  add_executable(primitive_collection_decode_test primitive_collection_decode_test.cpp)
  target_link_libraries(primitive_collection_decode_test PRIVATE dds::xtypes_dynamic_primitive_xcdr2)
  xtypes_strict(primitive_collection_decode_test)
  add_test(NAME primitive_collection_decode_test COMMAND primitive_collection_decode_test)
  set_tests_properties(primitive_collection_decode_test PROPERTIES LABELS "dynamic_data;wire;integration")
endif()

add_library(xtypes_fixed_scalar_key_hash INTERFACE)
add_library(dds::xtypes_fixed_scalar_key_hash ALIAS xtypes_fixed_scalar_key_hash)
target_include_directories(xtypes_fixed_scalar_key_hash INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(xtypes_fixed_scalar_key_hash INTERFACE dds::xtypes_key_layout dds::xtypes_dynamic_data xtypes_wire_core)
if(XTYPES_BUILD_TESTS AND "key_layout" IN_LIST selected_modules AND "dynamic_data" IN_LIST selected_modules)
  add_executable(fixed_scalar_key_hash_test fixed_scalar_key_hash_test.cpp)
  target_link_libraries(fixed_scalar_key_hash_test PRIVATE dds::xtypes_fixed_scalar_key_hash)
  xtypes_strict(fixed_scalar_key_hash_test)
  add_test(NAME fixed_scalar_key_hash_test COMMAND fixed_scalar_key_hash_test)
  set_tests_properties(fixed_scalar_key_hash_test PROPERTIES LABELS "key_layout;dynamic_data;wire;integration")
endif()
if(XTYPES_BUILD_TESTS AND "foundation" IN_LIST selected_modules)
  add_executable(key_hash_cdr_test key_hash_cdr_test.cpp)
  target_link_libraries(key_hash_cdr_test PRIVATE dds::xtypes_foundation xtypes_wire_core)
  xtypes_strict(key_hash_cdr_test)
  add_test(NAME key_hash_cdr_test COMMAND key_hash_cdr_test)
  set_tests_properties(key_hash_cdr_test PROPERTIES LABELS "foundation;wire;key_hash")
endif()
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
  install(FILES MinimalXcdr2.hpp CompleteXcdr2.hpp ${wire_leaf_headers} DESTINATION include/dds/xtypes/wire COMPONENT ${component})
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
