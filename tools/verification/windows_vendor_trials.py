# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Windows-specific checks and process affinity for vendor_bench.py."""
from contextlib import contextmanager
import ctypes


@contextmanager
def measurement_cpu():
    # Match taskset's first permitted CPU. Only this launcher and its spawned
    # measurements inherit the mask. Do not change the runner or build process.
    api = ctypes.WinDLL("kernel32", use_last_error=True)
    handle, mask = ctypes.c_void_p, ctypes.c_size_t
    api.GetCurrentProcess.restype = handle
    api.GetProcessAffinityMask.argtypes = (handle, ctypes.POINTER(mask), ctypes.POINTER(mask))
    api.SetProcessAffinityMask.argtypes = (handle, mask)
    process = api.GetCurrentProcess()
    old, system = mask(), mask()
    if not api.GetProcessAffinityMask(process, ctypes.byref(old), ctypes.byref(system)):
        raise ctypes.WinError(ctypes.get_last_error())
    cpu = old.value & -old.value
    if not api.SetProcessAffinityMask(process, cpu):
        raise ctypes.WinError(ctypes.get_last_error())
    try:
        yield cpu.bit_length() - 1
    finally:
        if not api.SetProcessAffinityMask(process, old):
            raise ctypes.WinError(ctypes.get_last_error())


def verify_build(paths):
    for path in sorted(paths):
        with path.open("rb") as stream:
            if stream.read(2) != b"MZ":
                raise ValueError(f"invalid Windows executable: {path}")
            stream.seek(60)
            stream.seek(int.from_bytes(stream.read(4), "little"))
            # PE signature followed by IMAGE_FILE_MACHINE_AMD64 (0x8664).
            if stream.read(6) != b"PE\0\0\x64\x86":
                raise ValueError(f"expected x64 Windows executable: {path}")
        print(path.name)
