#!/usr/bin/env bash
# 三级阶梯测速表。端到端计时（含编译成本）——只测稳态热循环是在给自己贴金。
set -euo pipefail
cd "$(dirname "$0")/.."
REPO=$(cd .. && pwd)
L=${LUMEN_BIN:-$REPO/cmake_build/lumen/lumen}
[ -x "$L" ] || { echo "找不到 $L，先 cmake --build cmake_build --target lumen"; exit 1; }

timeit() { # runs n times, prints best in ms
  "$L" --jit="$2" "$1" >/dev/null
  python3 - "$L" "$1" "$2" <<'PY'
import subprocess, sys, time
lumen, f, t = sys.argv[1], sys.argv[2], sys.argv[3]
best = float("inf")
for _ in range(5):
    s = time.perf_counter()
    subprocess.run([lumen, f"--jit={t}", f], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    best = min(best, time.perf_counter() - s)
print(f"{best*1000:.1f}")
PY
}

printf "%-14s %10s %10s %10s %10s\n" program tier0 tier1 tier2 "tier2/tier0"
printf '%.0s-' {1..60}; echo
for b in bench/*.lm; do
  [ -f "$b" ] || continue
  n=$(basename "$b" .lm)
  a=$(timeit "$b" off); m=$(timeit "$b" base); s=$(timeit "$b" spec)
  r=$(python3 -c "print(f'{$a/$s:.2f}x')" 2>/dev/null || echo -)
  printf "%-14s %8s ms %8s ms %8s ms %10s\n" "$n" "$a" "$m" "$s" "$r"
done
echo
echo "JIT 是否真的在工作（任一计数为 0 说明差分测试是空的）："
"$L" --jit=spec --stats bench/loop_num.lm 2>&1 | grep -E "compile_|exec_|deopts|guard_fails" || true
echo
command -v luajit >/dev/null && { echo "外部对照（LuaJIT 是 20 年的 trace JIT，仅作参照）："; luajit -v | head -1; } || echo "（未安装 luajit，跳过外部对照：brew install luajit）"
