# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Check actual loads and stores in a separate Lackey run of the Release binary."""
import sys
from pathlib import Path

label, address_file, trace_file = sys.argv[1:]
begin, end, src, dst, calls = map(int, Path(address_file).read_text().strip().splitlines()[-1].split())
if abs(src - dst) < 64 or calls < 100000:
    raise ValueError("invalid Block64 address ranges or iteration count")
reads, writes = [0]*64, [0]*64
active = finished = False
with open(trace_file, "rb") as trace:
    for line in trace:
        if line[:2] not in (b" L", b" S", b" M"):
            continue
        address, length = line[2:].split(b",")
        addr, size = int(address, 16), int(length)
        if line[1:2] != b"L" and addr == begin:
            active = True
            continue
        if not active:
            continue
        if line[1:2] != b"L" and addr == end:
            finished = True
            break
        if line[1:2] != b"S" and addr < src + 64 and addr + size > src:
            for i in range(max(0, addr-src), min(64, addr+size-src)):
                reads[i] += 1
        if line[1:2] != b"L" and addr < dst + 64 and addr + size > dst:
            for i in range(max(0, addr-dst), min(64, addr+size-dst)):
                writes[i] += 1
print(f"- {label} · Block64 XCDR2 · {calls} calls including warm-up · "
      f"minimum loads/byte {min(reads)}, stores/byte {min(writes)}")
if not finished or min(reads + writes) < calls:
    raise SystemExit("Block64 access counts incomplete. Inspect the generated assembly.")
