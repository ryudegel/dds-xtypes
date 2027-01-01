# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Additional FINAL samples. Construct expected LE bytes independently of the codecs."""
from struct import pack

WIDTHS = {"Record1": 1, "Record8": 8, "Record9": 9, "Record32": 32,
          "Record128": 128, "GnssFix": 4, "Imu6": 6, "Battery12": 12}
EXTRA = (*WIDTHS, "Telemetry", "PositionData")


def expected_body(name, version):
    if version not in (1, 2):
        raise ValueError(version)
    if name == "Telemetry":
        return pack("<i4xq?" if version == 1 else "<iq?", -17, 0x102030405060708, True)
    if name == "PositionData":
        return pack("<ddf", 37.5, -126.75, 123.25)
    n = WIDTHS[name]
    return pack(f"<{n}i", *(i * (-1009 if i % 2 else 1009) for i in range(1, n+1)))
