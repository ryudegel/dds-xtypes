# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
# Windows x64 only. The workflow loads the VS 2022 developer environment first.
# Build the same vendor revisions as Linux, without changing the source checkouts.
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

function Invoke-B32Native([string] $Program) {
    & $Program @args
    if ($LASTEXITCODE -ne 0) {
        throw "$Program failed with exit code $LASTEXITCODE"
    }
}

if (-not $IsWindows -or $env:VSCMD_ARG_TGT_ARCH -notin @('x64', 'amd64')) {
    throw 'A native x64 MSVC environment is required'
}
$revisions = Join-Path $PWD 'revisions.txt'
$sources = [ordered]@{
    '_fastcdr' = $env:FASTCDR_SHA
    '_fastdds' = $env:FASTDDS_SHA
    '_cyclone' = $env:CYCLONE_SHA
    '_fastgen' = $env:FASTDDSGEN_SHA
}
foreach ($source in $sources.Keys) {
    $reuse = if ($source -eq '_fastgen') { $env:WIN_GENERATOR_REUSED } else { $env:WIN_SDK_REUSED }
    if ($reuse -eq 'true') {
        Add-Content $revisions "$source $($sources[$source]) (verified cache)"
        continue
    }
    $sha = Invoke-B32Native git -C $source rev-parse HEAD
    if ($sha -cne $sources[$source]) { throw "Unexpected revision in $source" }
    Add-Content $revisions "$source $sha"
}

# windows_cache.py sets the same SDK and DLL paths on hits and misses.
$prefix = $env:CMAKE_PREFIX_PATH
$toolchain = $env:CMAKE_TOOLCHAIN_FILE
if ($env:WIN_SDK_REUSED -ne 'true') {
    # Match eProsima's Windows build, using the two gitlinks in the pinned Fast DDS
    # revision. Avoid picking up a different Asio from the host or a second Fast CDR.
    Invoke-B32Native git -C _fastdds submodule update --init --depth 1 -- thirdparty/asio thirdparty/tinyxml2
    Invoke-B32Native git -C _fastdds submodule status -- thirdparty/asio thirdparty/tinyxml2 | Add-Content $revisions

    function Build-B32Vendor([string] $Source, [string[]] $Options) {
        $build = Join-Path $env:RUNNER_TEMP "b32$Source"
        $common = @(
            '-G', 'Ninja', '-DCMAKE_BUILD_TYPE=Release', '-DBUILD_SHARED_LIBS=ON',
            '-DBUILD_TESTING=OFF', '-DCMAKE_INSTALL_LIBDIR=lib',
            "-DCMAKE_INSTALL_PREFIX=$prefix", "-DCMAKE_PREFIX_PATH=$prefix",
            "-DCMAKE_TOOLCHAIN_FILE=$toolchain", '-DVCPKG_TARGET_TRIPLET=x64-windows'
        )
        Invoke-B32Native cmake -S $Source -B $build @common @Options
        Invoke-B32Native cmake --build $build --parallel 3
        Invoke-B32Native cmake --install $build
    }

    Build-B32Vendor '_fastcdr' @()
    Build-B32Vendor '_fastdds' @(
        '-DCOMPILE_TOOLS=OFF', '-DTHIRDPARTY_fastcdr=OFF', '-DTHIRDPARTY_UPDATE=OFF',
        '-DTHIRDPARTY_Asio=FORCE', '-DTHIRDPARTY_TinyXML2=FORCE'
    )
    Build-B32Vendor '_cyclone' @(
        '-DBUILD_IDLC=ON', '-DBUILD_DDSPERF=OFF', '-DENABLE_LTO=OFF', '-DINSTALL_PDB=OFF'
    )
}

if ($env:WIN_GENERATOR_REUSED -ne 'true') {
    Push-Location _fastgen
    try {
        Invoke-B32Native .\gradlew.bat --no-daemon jar
        Invoke-B32Native git submodule status | Add-Content $revisions
    } finally {
        Pop-Location
    }
}
