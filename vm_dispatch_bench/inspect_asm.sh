#!/bin/sh
# Show what the compiler actually did to each dispatch strategy. This is the
# evidence behind the claims in RESULTS.md; run it with the flags you timed.
#
#   ./inspect_asm.sh [-O2|-O3] [clang++]
set -eu

OPT=${1:--O3}
CXX=${2:-clang++}
STD=-std=c++17
FLAGS="$STD $OPT -Wall -Wextra -Wpedantic -DNDEBUG"
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

for impl in switch tailcall goto; do
  $CXX $FLAGS -S -o "$TMP/$impl.s" "vm_$impl.cpp"
done

count() { grep -cE "$2" "$TMP/$1.s" || true; }

echo "compiler: $CXX, flags: $FLAGS"
echo
echo "A vm_switch.cpp"
echo "  indirect dispatch jumps ......... $(count switch '^[[:space:]]*jmpq?[[:space:]]+\*')"
echo "  real calls in the interpreter ... $(count switch '^[[:space:]]*callq?[[:space:]]')"
echo "  jump-table rows ................. $(count switch '^[[:space:]]*\.long[[:space:]]+\.L')"
echo "  (two switch instantiations exist: the plain one and the instruction-counting one)"
echo
echo "B vm_tailcall.cpp"
echo "  tail jumps to a handler ......... $(count tailcall '^[[:space:]]*jmpq?[[:space:]]+\*\(')"
echo "  real calls in the interpreter ... $(count tailcall '^[[:space:]]*callq?[[:space:]]')"
echo "  functions emitted (256 handlers + entry + Publish) ... $(count tailcall '^[[:space:]]*\.size')"

echo
echo "C vm_goto.cpp"
echo "  indirect dispatch jumps ......... $(count goto '^[[:space:]]*jmpq?[[:space:]]+\*')"
echo "  real calls in the interpreter ... $(count goto '^[[:space:]]*callq?[[:space:]]')"
echo
echo "Reading the numbers: in B every transfer of control between opcodes is a"
echo "'jmp *%reg' through the handler table and no 'call' is emitted at all, which is"
echo "what [[clang::musttail]] guarantees. In A at -O3 clang copies the dispatch"
echo "sequence to the end of each case block (many indirect jumps, no loop-back"
echo "branch); at -O2 it keeps one central dispatch (few indirect jumps)."
