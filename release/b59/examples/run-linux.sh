#!/bin/sh
# Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-ryudegel-Proprietary
set -eu
cd "$(dirname "$0")/.."
if [ "${1:-}" = "--build" ]; then
    mkdir -p build-gcc
    for target in traditional_idl modern_xml; do
        g++ -std=c++17 -O3 -DNDEBUG -Iinclude "examples/$target.cpp" -Llib -ldds_xtypes \
            -Wl,-rpath,'$ORIGIN/../lib' -o "build-gcc/$target"
    done
    where=build-gcc
elif [ "$#" = 0 ]; then
    where=bin
else
    echo "Usage: sh examples/run-linux.sh [--build]" >&2
    exit 2
fi
"./$where/traditional_idl" examples/Reading.idl
"./$where/modern_xml" examples/Reading.xml
