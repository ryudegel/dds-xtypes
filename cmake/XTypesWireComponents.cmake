# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
# Direct adapter includes only. The detail-module graph remains in XTypesModules.cmake.
# Each header and translation unit has one owner. Earlier groups are lower layers.
set(xtypes_wire_groups value_codec static_codec dynamic_codec key_projection support conversion psm object_wire object_native discovery compat)

set(wire_value_codec_headers SampleProfile.hpp NativeSequence.hpp AggregateSize.hpp ScalarPrint.hpp StaticScalarCodec.hpp StaticTextCodec.hpp PrimitiveArrayXcdr2.hpp PrimitiveSequenceXcdr2.hpp)
set(wire_value_codec_sources)
set(wire_value_codec_requires)

set(wire_static_codec_headers StaticFinalStructCodec.hpp StaticUnionCodec.hpp)
set(wire_static_codec_sources)
set(wire_static_codec_requires value_codec)

set(wire_dynamic_codec_headers DynamicCodec.hpp)
set(wire_dynamic_codec_sources DynamicCodec.cpp DynamicDecode.cpp)
set(wire_dynamic_codec_requires value_codec)

set(wire_key_projection_headers StaticKeyProjection.hpp FixedScalarKeyWriter.hpp CanonicalKeyProjection.hpp)
set(wire_key_projection_sources CanonicalKeyProjection.cpp)
set(wire_key_projection_requires static_codec dynamic_codec)

set(wire_support_headers StaticTypeSupport.hpp DynamicTypeSupport.hpp BuiltinExecutionTypeSupport.hpp)
set(wire_support_sources DynamicTypeSupport.cpp)
set(wire_support_requires value_codec static_codec dynamic_codec key_projection)

set(wire_conversion_headers ScalarTypeSupportConversion.hpp TextTypeSupportConversion.hpp CollectionTypeSupportConversion.hpp StructureTypeSupportConversion.hpp)
set(wire_conversion_sources ../../support/TypeSupportConversion.cpp)
set(wire_conversion_requires support)

set(wire_psm_headers ModernDynamicCodec.hpp TraditionalDynamicCodec.hpp PsmDynamicCodec.hpp)
set(wire_psm_sources)
set(wire_psm_requires support)

set(wire_object_wire_headers CompleteXcdr2Wire.hpp MinimalXcdr2Wire.hpp OrdinaryWireEvidence.hpp OrdinaryLeafIdentifierMapping.hpp OrdinaryTypeInformation.hpp TypeIdentifierWireExtent.hpp)
set(wire_object_wire_sources TypeObjectWire.cpp)
set(wire_object_wire_requires)

set(wire_object_native_headers CompleteXcdr2.hpp MinimalXcdr2.hpp)
set(wire_object_native_sources OrdinaryTypeInformation.cpp VerifiedTypeImport.cpp VerifiedBindingImport.cpp)
set(wire_object_native_requires object_wire)

set(wire_discovery_headers TypeDiscoveryXcdr2.hpp TypeLookupService.hpp)
set(wire_discovery_sources TypeDiscoveryXcdr2.cpp ../../discovery/TypeLookupService.cpp)
set(wire_discovery_requires object_native object_wire)

set(wire_compat_headers BooleanArrayXcdr2.hpp BooleanSequenceXcdr2.hpp Int32ArrayXcdr2.hpp Int32SequenceXcdr2.hpp DynamicExecutionTypeSupport.hpp)
set(wire_compat_sources)
set(wire_compat_requires value_codec support)

set(xtypes_wire_headers "")
set(xtypes_wire_sources "")
set(_wire_seen "")
set(_wire_files "")
foreach(_owner IN LISTS xtypes_wire_groups)
  foreach(_dep IN LISTS wire_${_owner}_requires)
    if(NOT _dep IN_LIST _wire_seen)
      message(FATAL_ERROR "Wire dependency must precede ${_owner}: ${_dep}")
    endif()
  endforeach()
  foreach(_file IN LISTS wire_${_owner}_headers wire_${_owner}_sources)
    if(_file IN_LIST _wire_files)
      message(FATAL_ERROR "Multiple wire owners: ${_file}")
    endif()
    list(APPEND _wire_files "${_file}")
  endforeach()
  list(APPEND xtypes_wire_headers ${wire_${_owner}_headers})
  list(APPEND xtypes_wire_sources ${wire_${_owner}_sources})
  list(APPEND _wire_seen "${_owner}")
endforeach()

# Frozen build-only subsets. Never stage DAT, PSM or discovery in a static consumer.
set(wire_leaf_headers ${wire_object_wire_headers})
set(static_leaf_headers ${wire_value_codec_headers} ${wire_static_codec_headers}
    StaticKeyProjection.hpp StaticTypeSupport.hpp FixedScalarKeyWriter.hpp
    Int32SequenceXcdr2.hpp BooleanSequenceXcdr2.hpp Int32ArrayXcdr2.hpp BooleanArrayXcdr2.hpp)
