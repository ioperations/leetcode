#!/bin/sh
# Hardware-counter evidence behind the explanation in RESULTS.md.
#
# --solo runs one implementation without the interleaved gate, so the counters
# describe only that interpreter. Branch misses are the whole story here: both
# implementations retire about the same work, and the one whose dispatch jumps
# are predicted better wins.
#
#   ./profile.sh [reps] [core]
set -eu
cd "$(dirname "$0")"

REPS=${1:-60}
for PROG in countdown_sum fib_iter array_sum branch_heavy call_square_sum opcode_scan; do
  echo "=== $PROG ==="
  for W in a b c; do
    printf '  %s ' "$W"
    perf stat -e cycles:u,instructions:u,branch-misses:u \
      ./vm_dispatch_bench --solo "$W" --filter "$PROG" --reps "$REPS" 2>&1 |
      awk '/cycles:u|instructions:u|branch-misses:u/ {printf "%s=%s ", $2, $1}'
    echo
  done
done
