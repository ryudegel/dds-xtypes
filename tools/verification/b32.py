# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""B32 Linux Release evidence. Keep timing, allocation probes and CTest separate."""
import csv
import itertools
from pathlib import Path
import re
import resource
import subprocess
import sys
import xml.etree.ElementTree as ET

TESTS = (
    "native_octet_stress_test", "static_evolution_test", "matched_receive_test",
    "type_object_import_test", "minimal_type_object_test", "type_object_metadata_copy_test",
    "type_object_scalar_sample_test", "xtypes_type_information_isolated",
    "minimal_xcdr2_test", "complete_xcdr2_test", "complete_binding_consumer",
    "type_lookup_boundary_test", "model_allocation_failure_test",
    "scoped_annotation_allocation_test", "type_graph_draft_allocation_test",
    "loan_clone_allocation_test",
)
FIELDS = ("octets", "version", "order", "framing", "charged", "peak")
LINE = re.compile(" ".join(name + r"=(\d+)" for name in FIELDS))


def storage(output):
    rows = [tuple(map(int, match.groups())) for line in output.splitlines()
            if (match := LINE.fullmatch(line.strip()))]
    expected = set(itertools.product((65536, 1048576, 10485760), (0, 1), (0, 1), (0, 1)))
    if len(rows) != len(expected) or {row[:4] for row in rows} != expected:
        raise ValueError("missing or duplicate octet stress combination")
    if any(peak < charged for *_, charged, peak in rows):
        raise ValueError("peak below current storage charge")
    return rows


def verify(junit, last_log):
    cases = ET.parse(junit).findall("testcase")
    if len(cases) != len(TESTS) or {case.get("name") for case in cases} != set(TESTS):
        raise ValueError("unexpected B32 test inventory")
    for case in cases:
        if case.get("status") != "run" or any(case.find(k) is not None
                                               for k in ("skipped", "failure", "error")):
            raise ValueError("incomplete B32 test: " + case.get("name"))
    # CTest truncates successful test output in JUnit at 1024 bytes.
    return storage(last_log.read_text(errors="replace"))


def measure_rss(executable, out):
    # Fresh Linux Python process with a single child. Do not include build or CTest.
    if sys.platform != "linux" or resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss:
        raise RuntimeError("RSS measurement requires a fresh Linux process")
    with (out / "rss-run.log").open("w") as log:
        subprocess.run([str(executable)], stdout=log, check=True, timeout=180)
    peak = resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss
    storage((out / "rss-run.log").read_text())
    if peak <= 0:
        raise ValueError("missing peak RSS")
    (out / "rss.csv").write_text(f"executable,max_rss_kib\n{executable.name},{peak}\n")
    print(f"Separate native octet process maximum RSS (KiB) = {peak}", flush=True)


def run():
    build = Path("build").resolve()
    out = Path("b32").resolve()
    out.mkdir()
    junit = out / "tests.xml"
    pattern = "^(" + "|".join(TESTS) + ")$"
    subprocess.run(["cmake", "--build", str(build), "--parallel", "2", "--target", *TESTS],
                   check=True)
    subprocess.run(["ctest", "--test-dir", str(build), "-C", "Release", "--no-tests=error",
                    "-V", "-R", pattern, "--output-junit", str(junit)], check=True)
    rows = verify(junit, build / "Testing/Temporary/LastTest.log")
    with (out / "storage.csv").open("w", newline="") as stream:
        writer = csv.writer(stream, lineterminator="\n")
        writer.writerow(FIELDS)
        writer.writerows(rows)
    print(f"CTest {len(TESTS)} passed, octet cases {len(rows)}, "
          f"max peak storage charge (bytes) = {max(row[-1] for row in rows)}", flush=True)
    subprocess.run([sys.executable, "-I", "-B", __file__, "--rss",
                    str(build / "adapters/dds_cdr/native_octet_stress_test"), str(out)], check=True)


if __name__ == "__main__":
    if len(sys.argv) == 1:
        run()
    elif len(sys.argv) == 4 and sys.argv[1] == "--rss":
        measure_rss(Path(sys.argv[2]).resolve(), Path(sys.argv[3]))
    else:
        raise SystemExit("run b32.py in the configured project root")
