#!/usr/bin/env python3
"""Fold repeated --csv samples into one table with the run-to-run spread visible.

Usage:
    python3 aggregate.py results_O3.csv          # one optimization level
    python3 aggregate.py results_O2.csv results_O3.csv
"""

import statistics
import sys
from collections import defaultdict

IMPL = {0: "A switch", 1: "B tailcall", 2: "C goto"}


def read(paths):
    # rows[(program, impl)] -> list of (median_ns, min_ns, max_ns) per sample
    rows = defaultdict(list)
    steps = {}
    order = []
    for path in paths:
        with open(path, encoding="utf-8") as handle:
            for line in handle:
                parts = line.strip().split(",")
                if len(parts) != 8 or parts[0] != "vmdb":
                    continue
                _, _, program, impl, n, med, lo, hi = parts
                impl = int(impl)
                n = int(n)
                if program not in order:
                    order.append(program)
                steps[program] = n
                rows[(program, impl)].append((float(med), float(lo), float(hi)))
    return rows, steps, order


def main(paths):
    rows, steps, order = read(paths)
    print(f"samples per cell: {len(rows[(order[0], 0)])}\n")
    print(
        "| program | instructions | A ns/instr | B ns/instr | C ns/instr | B/A | C/A | B spread "
        "(min..max of sample medians) |"
    )
    print("|---|---|---|---|---|---|---|---|")
    logs = {"B/A": [], "C/A": []}
    per_impl = {0: [], 1: [], 2: []}
    for program in order:
        med = {}
        for impl in (0, 1, 2):
            cells = rows[(program, impl)]
            med[impl] = statistics.median(c[0] for c in cells)
            per_impl[impl].append(med[impl] / steps[program])
        b_cells = rows[(program, 1)]
        spread = f"{min(c[0] for c in b_cells) / steps[program]:.2f}..{max(c[0] for c in b_cells) / steps[program]:.2f}"
        ratio_ba = med[0] / med[1]
        ratio_ca = med[0] / med[2]
        logs["B/A"].append(ratio_ba)
        logs["C/A"].append(ratio_ca)
        print(
            f"| {program} | {steps[program]:,} | {med[0] / steps[program]:.3f} | "
            f"{med[1] / steps[program]:.3f} | {med[2] / steps[program]:.3f} | "
            f"{ratio_ba:.3f}x | {ratio_ca:.3f}x | {spread} |"
        )
    geo = lambda xs: __import__("math").exp(sum(__import__("math").log(x) for x in xs) / len(xs))
    print()
    print(f"- geometric-mean **B/A speedup: {geo(logs['B/A']):.3f}x**")
    print(f"- geometric-mean C/A speedup: {geo(logs['C/A']):.3f}x")
    for impl in (0, 1, 2):
        print(
            f"- {IMPL[impl]}: geometric-mean {geo(per_impl[impl]):.3f} ns/instruction "
            f"({geo([1e9 / v for v in per_impl[impl]]) / 1e6:,.0f} M instr/s)"
        )
    wins = sum(1 for r in logs["B/A"] if r > 1.0)
    print(f"- B faster than A on {wins} of {len(logs['B/A'])} programs")


if __name__ == "__main__":
    main(sys.argv[1:] or ["results.csv"])
