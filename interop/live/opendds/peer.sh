#!/usr/bin/env bash
# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
# Use the release image for both compilation and execution, on Linux/amd64.
set -euo pipefail
image=ghcr.io/opendds/opendds:v3.34.0@sha256:b7f209071dd6f09184f8851a040236ec486752fd2b51d075f12305e2202658e7
src=$(cd "$(dirname "$0")" && pwd)
mode=${1:?expected build or run}
out=${2:?expected an absolute build directory}
shift 2
[[ $out == /* && $out != / ]] || exit 2
common=(--rm --user "$(id -u):$(id -g)" --env HOME=/tmp --workdir /opt/workspace)
case "$mode" in
  build)
    [[ $# == 0 ]] || exit 2
    mkdir -p "$out"
    [[ -z "$(ls -A "$out")" ]] || { echo 'Build directory must be empty' >&2; exit 2; }
    cp "$src/../Reading.idl" "$src/Peer.cpp" "$src/Live.mpc" "$src/rtps.ini" "$out/"
    docker pull "$image"
    docker run "${common[@]}" --network none \
      --mount "type=bind,src=$out,dst=/opt/workspace" "$image" bash -ec '
        source /opt/OpenDDS/setenv.sh
        mwc.pl -type gnuace
        make -j2
        test -x ./live_opendds
      '
    cmp "$src/../Reading.idl" "$out/Reading.idl"
    ;;
  run)
    [[ $# == 4 && -x "$out/live_opendds" ]] || exit 2
    exec docker run "${common[@]}" --env B31_TRACE --env B31_LABEL --network host \
      --mount "type=bind,src=$out,dst=/opt/workspace,readonly" "$image" bash -ec '
        source /opt/OpenDDS/setenv.sh
        exec timeout 35s ./live_opendds "$@"
      ' peer "$@"
    ;;
  *) exit 2 ;;
esac
