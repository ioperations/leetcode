#!/bin/sh
# Repeatable measurement procedure.
#
# Each sample is a separate process invocation (so no sample inherits the cache
# or branch-predictor state of the previous one) and each process interleaves
# A/B/C within every repetition (so frequency drift hits all three equally).
# Results land in results_<OPT>.csv; aggregate.py folds the samples into a table.
#
#   ./measure.sh [samples] [core] [reps]
#   ./measure.sh 5 5 21
set -eu

SAMPLES=${1:-5}
CORE=${2:-5}
REPS=${3:-21}
DIR=$(dirname "$0")
cd "$DIR"

for OPT in -O2 -O3; do
  TAG=$(echo "$OPT" | tr -d '-')
  echo "=== building $OPT with $(clang++ --version | head -1) ==="
  make clean >/dev/null
  make OPT="$OPT" >/dev/null
  ./vm_dispatch_bench --verify | sed -n '/^program /,$p'
  : > "results_$TAG.csv"
  i=1
  while [ "$i" -le "$SAMPLES" ]; do
    ./vm_dispatch_bench --csv --core "$CORE" --reps "$REPS" --sample "$i" >> "results_$TAG.csv"
    printf 'sample %s/%s done (%s, core %s, %s reps)\n' "$i" "$SAMPLES" "$OPT" "$CORE" "$REPS"
    i=$((i + 1))
  done
  # Keep one human-readable dump as well.
  ./vm_dispatch_bench --core "$CORE" --reps "$REPS" > "report_$TAG.txt"
  echo "--- $OPT aggregate ---"
  python3 aggregate.py "results_$TAG.csv"
  echo
done
