# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Extract only the B31 synthetic Reading sample from an offline loopback pcap."""
import csv
import struct
import sys


# Classic pcap, microsecond and nanosecond timestamps, either byte order.
CLOCKS = {
    b'\xd4\xc3\xb2\xa1': ('<', 1000),
    b'\xa1\xb2\xc3\xd4': ('>', 1000),
    b'\x4d\x3c\xb2\xa1': ('<', 1),
    b'\xa1\xb2\x3c\x4d': ('>', 1),
}


def frames(stream):
    head = stream.read(24)
    if len(head) != 24 or head[:4] not in CLOCKS:
        raise ValueError('expected a classic pcap file')
    endian, scale = CLOCKS[head[:4]]
    major, minor, _, _, snaplen, link = struct.unpack_from(endian + 'HHIIII', head, 4)
    if (major, minor) != (2, 4) or link & 0xffff != 1:
        raise ValueError('expected pcap 2.4 Ethernet frames')
    while True:
        record = stream.read(16)
        if not record:
            return
        if len(record) != 16:
            raise ValueError('truncated pcap record header')
        seconds, fraction, captured, original = struct.unpack(endian + 'IIII', record)
        if captured > min(snaplen, 1024 * 1024) or captured > original:
            raise ValueError('invalid capture length')
        frame = stream.read(captured)
        if len(frame) != captured:
            raise ValueError('truncated pcap record')
        if captured == original:
            yield seconds * 1_000_000_000 + fraction * scale, frame


def is_reading(payload):
    # Plain XCDR1/2. Retain both physical padding and the original option bits
    # so a discrepancy can be observed without changing the bytes.
    if not 25 <= len(payload) <= 31 or payload[0] or payload[1] not in (0, 1, 6, 7):
        return False
    order = '<' if payload[1] & 1 else '>'
    serial, flags, length = struct.unpack_from(order + 'iII', payload, 4)
    if (serial, flags) != (-73, 0x12345678) or not 9 <= length <= 12:
        return False
    end = 16 + length
    if not 0 <= len(payload) - end <= 3 or payload[end - 1] != 0:
        return False
    label = payload[16:end - 1]
    return label.startswith(b'DDS-XTyp') and all(32 <= c < 127 for c in label)


def data_payload(data, flags, order):
    # D=1, K=0. Exclude built-in writers and walk only the inline QoS list.
    if flags & 0x0c != 4 or len(data) < 20 or data[11] & 0xc0:
        return None
    offset = 4 + struct.unpack_from(order + 'H', data, 2)[0]
    if offset < 20 or offset > len(data):
        return None
    if flags & 2:
        while offset + 4 <= len(data):
            pid, size = struct.unpack_from(order + 'HH', data, offset)
            offset += 4
            if pid == 1:
                if size:
                    return None
                break
            if size % 4:
                return None
            offset += size
        else:
            return None
    payload = data[offset:]
    return payload if is_reading(payload) else None


def readings(frame):
    if len(frame) < 42 or frame[12:14] != b'\x08\x00':
        return
    ip = frame[14:]
    ihl = (ip[0] & 15) * 4
    total = int.from_bytes(ip[2:4], 'big')
    if ip[0] >> 4 != 4 or ihl < 20 or not ihl + 8 <= total <= len(ip):
        return
    if ip[9] != 17 or int.from_bytes(ip[6:8], 'big') & 0x3fff:
        return
    port, length = struct.unpack_from('!HH', ip, ihl + 2)
    domain = (port - 7400) // 250
    if not 101 <= domain <= 136 or length < 28 or length != total - ihl:
        return
    rtps = ip[ihl + 8:total]
    if rtps[:4] != b'RTPS':
        return
    vendor = rtps[6:8].hex()
    pos = 20
    while pos + 4 <= len(rtps):
        kind, flags = rtps[pos:pos + 2]
        order = '<' if flags & 1 else '>'
        declared = struct.unpack_from(order + 'H', rtps, pos + 2)[0]
        pos += 4
        # Zero extends through end of message except for PAD and INFO_TS.
        end = pos + declared if declared or kind in (1, 9) else len(rtps)
        if end > len(rtps):
            return
        if kind == 0x15:
            payload = data_payload(rtps[pos:end], flags, order)
            if payload is not None:
                yield port, domain, vendor, declared, len(payload), payload.hex()
        pos = end


def main():
    if len(sys.argv) != 2:
        raise SystemExit('usage: rtps_evidence.py file.pcap')
    out = csv.writer(sys.stdout, lineterminator='\n')
    out.writerow(['timestamp_ns', 'dest_port', 'domain', 'vendor_id',
                  'submessage_length', 'payload_length', 'payload_hex'])
    with open(sys.argv[1], 'rb') as stream:
        for stamp, frame in frames(stream):
            for row in readings(frame):
                out.writerow((stamp, *row))


if __name__ == '__main__':
    main()
