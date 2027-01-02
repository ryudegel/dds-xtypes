# Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-ryudegel-Proprietary
$ErrorActionPreference = 'Stop'
$checked = 0
foreach ($line in Get-Content -LiteralPath (Join-Path $PSScriptRoot 'SHA256SUMS') -Encoding UTF8) {
    if ($line -cnotmatch '^([a-f0-9]{64})  ([A-Za-z0-9_.-]+(?:/[A-Za-z0-9_.-]+)*)$') { throw 'Invalid manifest record' }
    $expected = $Matches[1]
    $name = $Matches[2]
    if ($name.Split('/') -contains '..') { throw 'Invalid path' }
    $file = Join-Path $PSScriptRoot $name
    if ((Get-FileHash -Algorithm SHA256 -LiteralPath $file).Hash -ne $expected) {
        throw "Checksum mismatch: $name"
    }
    $checked++
}
if ($checked -eq 0) { throw 'Empty checksum list' }
Write-Host "SHA-256 OK ($checked files)"
