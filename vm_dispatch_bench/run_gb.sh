#!/bin/sh
# Google Benchmark measurement run.
#
# Timing, repetitions, median/mean/stddev/cv and interleaving are all delegated to
# Google Benchmark; the custom clock_gettime harness (measure.sh) is left in place
# so the two can be compared.
#
#   ./run_gb.sh [repetitions] [min_time] [core] [suffix]
#   ./run_gb.sh 9 0.2s 5
#   ./run_gb.sh 11 0.2s 5 _align          # with EXTRA=-falign-... below
# EXTRA is forwarded to make, so the same sweep can be repeated with different
# code-layout flags:
#   EXTRA="-falign-functions=64 -falign-jumps=32 -falign-loops=32" ./run_gb.sh 11 0.2s 5 _align
set -eu
cd "$(dirname "$0")"

REPS=${1:-9}
MIN_TIME=${2:-0.2s}
CORE=${3:-5}
SFX=${4:-}
EXTRA=${EXTRA:-}
CC=$(clang++ --version | head -1)

for OPT in -O2 -O3; do
  TAG=$(echo "$OPT" | tr -d '-')
  echo "=== $OPT ==="
  make clean >/dev/null
  make OPT="$OPT" EXTRA="$EXTRA" all bench_gb >/dev/null

  # The gate exists twice (bench.cpp inline, gate.hpp for this driver). They must
  # agree program-by-program and hash-by-hash, or one of them has drifted.
  ./vm_dispatch_bench --verify > "verify_$TAG$SFX.txt" 2>&1
  awk '/^[a-z][a-z_]+ +[0-9]+ +[0-9]+ +[0-9a-f]+/ {print $1, $4}' "verify_$TAG$SFX.txt" | sort > "/tmp/gate_harness.$TAG$SFX"
  : > "gb_$TAG$SFX.txt"
  # NOTE: a --benchmark_context value may not contain another '=' (google-benchmark
  # rejects the whole argument), hence "-std:c++17" below.
  taskset -c "$CORE" ./vm_dispatch_bench_gb \
    --benchmark_repetitions="$REPS" \
    --benchmark_min_time="$MIN_TIME" \
    --benchmark_enable_random_interleaving=true \
    --benchmark_counters_tabular=true \
    --benchmark_context="build=$TAG,compiler=$CC,flags=clang++ -std:c++17 $OPT -DNDEBUG,pin=core $CORE,repetitions=$REPS,min_time=$MIN_TIME" \
    --benchmark_out="gb_$TAG$SFX.json" --benchmark_out_format=json \
    > "gb_$TAG$SFX.txt" 2>&1

  awk '/A==B==C$/ {for (i = 1; i <= NF; ++i) if ($i ~ /^hash=/) {sub("hash=", "", $i); print $1, $i}}' \
    "gb_$TAG$SFX.txt" | sort > "/tmp/gate_gb.$TAG$SFX"
  if ! diff -u "/tmp/gate_harness.$TAG$SFX" "/tmp/gate_gb.$TAG$SFX" > "/tmp/gate_diff.$TAG$SFX"; then
    echo "FATAL: the two gates disagree:"
    cat "/tmp/gate_diff.$TAG$SFX"
    exit 1
  fi
  echo "gate cross-check: harness hashes == google-benchmark driver hashes"

  python3 aggregate_gb.py "gb_$TAG$SFX.json" > "gb_summary_$TAG$SFX.md"
  cat "gb_summary_$TAG$SFX.md"
done
