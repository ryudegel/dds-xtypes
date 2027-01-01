# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""One independent reader and writer per direction. Never reuse a result."""
import argparse
import csv
import os
from pathlib import Path
import signal
import subprocess
import time

SOURCE = Path(__file__).resolve().parent
PEERS = ("fast", "cyclone", "opendds")
COLUMNS = ("writer", "reader", "xcdr", "domain", "topic", "reliability", "durability",
           "writer_rc", "reader_rc", "writer_verified", "reader_verified", "result")


def command(paths, peer):
    if peer == "opendds":
        return ["bash", str(SOURCE / "opendds/peer.sh"), "run", str(paths.opendds)]
    return [str(paths.build / ("live_" + peer))]


def check_log(path, peer, role, version, label="DDS-XTypes"):
    expected = (f"peer={peer} role={role} xcdr={version} matched=1 "
                f"serial_no=-73 flags=0x12345678 label={label} verified=1")
    lines = path.read_text(errors="replace").splitlines()
    return [line for line in lines if line.startswith("peer=")] == [expected]


def stop(process):
    if process.poll() is not None:
        return
    try:
        os.killpg(process.pid, signal.SIGTERM)
        process.wait(timeout=3)
    except ProcessLookupError:
        process.wait()
    except subprocess.TimeoutExpired:
        os.killpg(process.pid, signal.SIGKILL)
        process.wait()


def run_pair(paths, writer, reader, version, domain, *, env=None, label="DDS-XTypes"):
    topic = f"Reading_{writer}_{reader}_{version}_{domain}"
    row = dict(writer=writer, reader=reader, xcdr=version, domain=domain, topic=topic,
               reliability="RELIABLE", durability="VOLATILE", result="ERROR")
    roles = (("reader", reader), ("writer", writer))
    logs = {role: paths.out / f"{topic}_{role}.log" for role, _ in roles}
    processes = {}
    deadline = time.monotonic() + 45
    try:
        for role, peer in roles:
            args = command(paths, peer) + [role, str(version), str(domain), topic]
            with logs[role].open("w") as log:
                processes[role] = subprocess.Popen(
                    args, env=env, stdin=subprocess.DEVNULL, stdout=log, stderr=subprocess.STDOUT,
                    start_new_session=True)
        while any(p.poll() is None for p in processes.values()):
            if any(p.poll() not in (0, None) for p in processes.values()):
                break
            if time.monotonic() > deadline:
                row["result"] = "TIMEOUT"
                break
            time.sleep(0.05)
    except OSError as error:
        print(topic, error, flush=True)
        row["result"] = "UNAVAILABLE"
    finally:
        for p in processes.values():
            stop(p)
    for role, peer in roles:
        p = processes.get(role)
        row[role + "_rc"] = "not-run" if p is None else p.returncode
        row[role + "_verified"] = int(p is not None and p.returncode == 0 and
                                      check_log(logs[role], peer, role, version, label))
    if row["result"] == "ERROR" and row["reader_verified"] and row["writer_verified"]:
        row["result"] = "PASS"
    print(topic, row["result"], row["writer_rc"], row["reader_rc"], flush=True)
    if row["result"] != "PASS":
        for path in logs.values():
            if path.exists():
                print(path.name, path.read_text(errors="replace")[-1250:], flush=True)
    return row


def main():
    parser = argparse.ArgumentParser()
    for name in ("build", "opendds", "out"):
        parser.add_argument("--" + name, required=True, type=Path)
    paths = parser.parse_args()
    paths.build = paths.build.resolve()
    paths.opendds = paths.opendds.resolve()
    paths.out.mkdir(parents=True, exist_ok=False)
    rows = []
    with (paths.out / "directions.csv").open("w", newline="") as stream:
        report = csv.DictWriter(stream, fieldnames=COLUMNS)
        report.writeheader()
        for peer in PEERS:
            for version in (1, 2):
                for writer, reader in (("smart", peer), (peer, "smart")):
                    row = run_pair(paths, writer, reader, version, 81 + len(rows))
                    report.writerow(row)
                    stream.flush()
                    rows.append(row)
    successes = sum(row["result"] == "PASS" for row in rows)
    print(f"{successes}/{len(rows)} directions passed")
    return 0 if successes == len(rows) == 12 else 1


if __name__ == "__main__":
    raise SystemExit(main())
