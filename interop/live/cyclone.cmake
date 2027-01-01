# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
find_package(CycloneDDS CONFIG REQUIRED)
idlc_generate(TARGET live_cyclone_types FILES "${CMAKE_CURRENT_SOURCE_DIR}/Reading.idl")
add_executable(live_cyclone cyclone.c)
target_compile_features(live_cyclone PRIVATE c_std_11)
target_link_libraries(live_cyclone PRIVATE live_cyclone_types CycloneDDS::ddsc)
