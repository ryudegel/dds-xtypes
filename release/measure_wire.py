# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Compare three codec paths. Write samples to stdout and summaries to stderr."""
import argparse
import csv
import itertools
import math
import statistics
import subprocess
import sys


METRICS = tuple(f'{direction}.xcdr{version}.{fields}' for fields in (1, 8, 128)
                for version in (1, 2) for direction in ('tx', 'rx'))


def run(executable):
    output = subprocess.check_output([executable, '--wire'], text=True)
    values = {}
    for name, raw in csv.reader(output.splitlines()):
        value = float(raw)
        if name not in METRICS or name in values or not math.isfinite(value) or value <= 0:
            raise ValueError(f'{executable}: invalid measurement {name!r} {raw!r}')
        values[name] = value
    if values.keys() != set(METRICS):
        raise ValueError(f'{executable}: missing measurements')
    return values


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('engine', help='sdk_extended_baseline')
    parser.add_argument('public', help='sdk_public_static')
    parser.add_argument('shared', help='extended linked to the extracted SDK')
    paths = vars(parser.parse_args())
    samples = {key: [] for key in METRICS}
    for path in paths.values():
        run(path)
    writer = csv.writer(sys.stdout, lineterminator='\n')
    writer.writerow(['round', 'order', 'metric', 'engine_ns', 'public_static_ns', 'shared_ns'])
    # Each executable occupies each position equally, including after a reversal.
    orders = list(itertools.permutations(paths)) * 10
    for i, order in enumerate(orders):
        results = {name: run(paths[name]) for name in order}
        for key in METRICS:
            row = tuple(results[name][key] for name in paths)
            writer.writerow([i, '-'.join(order), key, *row])
            samples[key].append(row)

    for key, rows in samples.items():
        for a, b, label in ((0, 1, 'engine->public_static'), (1, 2, 'public_static->shared'),
                            (0, 2, 'engine->shared')):
            changes = [(r[b] / r[a] - 1) * 100 for r in rows]
            middle = statistics.median(changes)
            mad = statistics.median(abs(v - middle) for v in changes)
            slower = sum(v > 0 for v in changes)
            print(f'{key} {label} {middle:+.2f}% paired median, MAD {mad:.2f} pp, '
                  f'slower in {slower}/{len(rows)}', file=sys.stderr)


if __name__ == '__main__':
    main()
