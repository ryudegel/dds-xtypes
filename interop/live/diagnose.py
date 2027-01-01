# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""B31 contrasts only. Never feed these results into the release matrix."""
import argparse
import csv
import importlib.util
import os
from pathlib import Path

spec = importlib.util.spec_from_file_location("matrix", Path(__file__).with_name("matrix.py"))
matrix = importlib.util.module_from_spec(spec)
spec.loader.exec_module(matrix)


def cases():
    for version in (1, 2):
        for mode in ("immediate", "reader_marker", "after_startup", "immediate_repeat"):
            for writer in ("smart", "fast"):
                yield writer, "cyclone", version, mode, "DDS-XTypes"
        for label in ("DDS-XTypes", "DDS-XTypesX", "DDS-XTyp", "DDS-XType"):
            for reader in ("smart", "fast"):
                yield "opendds", reader, version, "length", label
        yield "opendds", "cyclone", version, "external_only", "DDS-XTypes"
        yield "cyclone", "smart", version, "reverse", "DDS-XTypes"


def main():
    parser = argparse.ArgumentParser()
    for name in ("build", "opendds", "out"):
        parser.add_argument("--" + name, required=True, type=Path)
    paths = parser.parse_args()
    paths.build, paths.opendds, paths.out = (p.resolve() for p in (paths.build, paths.opendds, paths.out))
    paths.out.mkdir(parents=True, exist_ok=False)
    with (paths.out / "contrasts.csv").open("x", newline="") as stream:
        report = csv.DictWriter(stream, fieldnames=("mode", "label") + matrix.COLUMNS)
        report.writeheader()
        for domain, (writer, reader, version, mode, label) in enumerate(cases(), 101):
            env = dict(os.environ, B31_TRACE="1", B31_LABEL=label)
            if reader == "cyclone":
                trace = paths.out / f"cyclone-{domain}.trace"
                env["CYCLONEDDS_URI"] = (
                    "<CycloneDDS><Domain><Tracing><Verbosity>finest</Verbosity>"
                    f"<OutputFile>{trace}</OutputFile></Tracing></Domain></CycloneDDS>")
            if mode in ("reader_marker", "after_startup"):
                env["B31_READER_READY"] = str(paths.out / f"matched-{domain}")
            if mode == "after_startup":
                env["B31_LATE_SEND"] = "1"
            row = matrix.run_pair(paths, writer, reader, version, domain, env=env, label=label)
            report.writerow(dict(row, mode=mode, label=label))
            stream.flush()
    # Completion means all contrasts were recorded, not that any direction passed.
    if domain != 136:
        raise RuntimeError("incomplete diagnostic matrix")


if __name__ == "__main__":
    main()
