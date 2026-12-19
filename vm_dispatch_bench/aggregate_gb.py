#!/usr/bin/env python3
"""Turn Google Benchmark JSON into the comparison tables used in RESULTS_gb.md.

Google Benchmark computes the statistics (--benchmark_repetitions -> median/mean/
stddev/cv rows, plus counters aggregated the same way); this script only folds those
aggregate rows into one row per program and derives the A/B/C ratios. Every timing
number it prints is the framework's own.

Usage:
    python3 aggregate_gb.py gb_O3.json [gb_O2.json ...]
"""

import json
import math
import sys
from collections import defaultdict

IMPLS = ["Switch", "Tailcall", "Goto"]


def geo(xs):
    return math.exp(sum(math.log(x) for x in xs) / len(xs))


def load(path):
    with open(path, encoding="utf-8") as handle:
        data = json.load(handle)
    rows = defaultdict(lambda: defaultdict(dict))
    order = []
    fam = {}
    for run in data["benchmarks"]:
        name = run.get("run_name", run["name"])
        if not name.startswith("BM_"):
            continue
        body = name[3:]
        impl = next((i for i in IMPLS if body.startswith(i + "_")), None)
        if impl is None:
            continue  # BM_Reset_* rows are bookkeeping, not interpreters
        program = body[len(impl) + 1:].split("/")[0]
        idx = run.get("family_index", len(order))
        if program not in order:
            order.append(program)
            fam[program] = idx
        fam[program] = min(fam[program], idx)
        agg = run.get("aggregate_name")
        if agg is None:
            if run.get("run_type") == "iteration":
                rows[program][impl].setdefault("reps", []).append(run)
        else:
            rows[program][impl][agg] = run
    order.sort(key=lambda p: fam[p])  # registration order, not random-run order
    return rows, data.get("context", {}), order


def main(paths):
    for path in paths:
        rows, ctx, order = load(path)
        programs = [p for p in order if p in rows]
        print(f"### {path}")
        print(f"context: build={ctx.get('build', '?')} flags={ctx.get('flags', '?')} "
              f"repetitions={ctx.get('repetitions', '?')} min_time={ctx.get('min_time', '?')} "
              f"pin={ctx.get('pin', '?')}")
        print(f"host: {ctx.get('host_name')} {ctx.get('num_cpus')} cpus @ {ctx.get('mhz_per_cpu')} MHz, "
              f"cpu_scaling={ctx.get('cpu_scaling_enabled')}, aslr={ctx.get('aslr_enabled')}")
        print()
        print("| program | insns | A ns/instr | B ns/instr | C ns/instr | B/A | C/A | "
              "B M instr/s | B cv | B rep range |")
        print("|---|---|---|---|---|---|---|---|---|---|")
        per = {impl: [] for impl in IMPLS}
        ratios = {"B/A": [], "C/A": []}
        wins = 0
        for program in programs:
            cells = rows[program]
            ns = {i: cells[i]["median"]["ns_per_instr"] for i in IMPLS}
            for i in IMPLS:
                per[i].append(ns[i])
            # ratio of the framework's median real_time per full program run
            ba = cells["Switch"]["median"]["real_time"] / cells["Tailcall"]["median"]["real_time"]
            ca = cells["Switch"]["median"]["real_time"] / cells["Goto"]["median"]["real_time"]
            ratios["B/A"].append(ba)
            ratios["C/A"].append(ca)
            wins += ba > 1.0
            cv = cells["Tailcall"]["cv"]["real_time"] * 100.0
            reps = sorted(r["ns_per_instr"] for r in cells["Tailcall"]["reps"])
            rng = f"{reps[0]:.2f}..{reps[-1]:.2f}" if reps else "-"
            insns = cells["Switch"]["median"]["insns"]
            mips = cells["Tailcall"]["median"]["items_per_second"] / 1e6
            print(f"| {program} | {insns:,.0f} | {ns['Switch']:.3f} | {ns['Tailcall']:.3f} | "
                  f"{ns['Goto']:.3f} | {ba:.3f}x | {ca:.3f}x | {mips:,.0f} | {cv:.2f}% | {rng} |")
        print()
        print(f"- geometric-mean ns/instruction: A {geo(per['Switch']):.3f}  "
              f"B {geo(per['Tailcall']):.3f}  C {geo(per['Goto']):.3f}")
        print(f"- geometric-mean **B/A speedup: {geo(ratios['B/A']):.3f}x**  "
              f"(C/A {geo(ratios['C/A']):.3f}x)")
        print(f"- B faster than A on {wins}/{len(programs)} programs")
        pairs = list(zip(ratios["B/A"], programs))
        best, worst = max(pairs), min(pairs)
        print(f"- best: {best[1]} {best[0]:.3f}x   worst: {worst[1]} {worst[0]:.3f}x")
        print()


if __name__ == "__main__":
    main(sys.argv[1:])
