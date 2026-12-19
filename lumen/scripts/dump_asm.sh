#!/usr/bin/env bash
# 导出 JIT 发射的汇编文本，可直接管给 llvm-objdump 做独立反汇编核对。
set -euo pipefail
cd "$(dirname "$0")/.."
REPO=$(cd .. && pwd)
L=${LUMEN_BIN:-$REPO/cmake_build/lumen/lumen}
exec "$L" --jit=spec --dump-asm "$@"
