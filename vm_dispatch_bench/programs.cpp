// The bytecode programs every implementation runs. Sizes are chosen so each
// program executes on the order of two million instructions.
#include "vm_common.hpp"

#include <cstdio>
#include <cstdlib>

namespace vm {

const std::vector<Instr> &Asm::Finish() {
  for (const Fixup &f : fixups_) {
    const int target = labels_[f.label];
    if (target < 0) {
      std::fprintf(stderr, "assembler: label %d was never bound\n", f.label);
      std::abort();
    }
    code_[f.at].imm = static_cast<int64_t>(target - f.at);
  }
  return code_;
}

namespace {

// sum of 1..N, straight down the countdown loop. The classic "tight arithmetic
// loop": two memory slots, one conditional branch, one unconditional back jump.
Program CountdownSum(int n) {
  Asm a;
  const int l_loop = a.NewLabel();
  const int l_done = a.NewLabel();
  a.Emit(OP_PUSH, n);
  a.Emit(OP_STORE, 0);  // i = N
  a.Emit(OP_PUSH, 0);
  a.Emit(OP_STORE, 1);  // acc = 0
  a.Bind(l_loop);
  a.Emit(OP_LOAD, 0);
  a.EmitBr(OP_JZ, l_done);
  a.Emit(OP_LOAD, 1);
  a.Emit(OP_LOAD, 0);
  a.Emit(OP_ADD);
  a.Emit(OP_STORE, 1);  // acc += i
  a.Emit(OP_LOAD, 0);
  a.Emit(OP_DEC);
  a.Emit(OP_STORE, 0);  // --i
  a.EmitBr(OP_JMP, l_loop);
  a.Bind(l_done);
  a.Emit(OP_LOAD, 1);
  a.Emit(OP_HALT);

  Program p;
  p.name = "countdown_sum";
  p.blurb = "acc += i; --i until 0 (arithmetic loop, 10 instr/iter)";
  p.code = a.Finish();
  return p;
}

// Iterative fibonacci, restarted many times. More opcode variety: two live
// variables, a compare-driven branch and an outer repeat counter.
Program FibIter(int n, int reps) {
  Asm a;
  const int l_inner = a.NewLabel();
  const int l_after_inner = a.NewLabel();
  const int l_outer = a.NewLabel();
  const int l_done = a.NewLabel();
  a.Emit(OP_PUSH, reps);
  a.Emit(OP_STORE, 3);  // outer counter
  a.Bind(l_outer);
  a.Emit(OP_LOAD, 3);
  a.EmitBr(OP_JZ, l_done);
  a.Emit(OP_PUSH, 0);
  a.Emit(OP_STORE, 0);  // f0 = 0
  a.Emit(OP_PUSH, 1);
  a.Emit(OP_STORE, 1);  // f1 = 1
  a.Emit(OP_PUSH, n);
  a.Emit(OP_STORE, 2);  // steps
  a.Bind(l_inner);
  a.Emit(OP_LOAD, 2);
  a.EmitBr(OP_JZ, l_after_inner);
  a.Emit(OP_LOAD, 0);
  a.Emit(OP_LOAD, 1);
  a.Emit(OP_ADD);
  a.Emit(OP_STORE, 4);  // next = f0 + f1
  a.Emit(OP_LOAD, 1);
  a.Emit(OP_STORE, 0);  // f0 = f1
  a.Emit(OP_LOAD, 4);
  a.Emit(OP_STORE, 1);  // f1 = next
  a.Emit(OP_LOAD, 2);
  a.Emit(OP_DEC);
  a.Emit(OP_STORE, 2);
  a.EmitBr(OP_JMP, l_inner);
  a.Bind(l_after_inner);
  a.Emit(OP_LOAD, 3);
  a.Emit(OP_DEC);
  a.Emit(OP_STORE, 3);
  a.EmitBr(OP_JMP, l_outer);
  a.Bind(l_done);
  a.Emit(OP_LOAD, 1);
  a.Emit(OP_HALT);

  Program p;
  p.name = "fib_iter";
  p.blurb = "fib(30) computed 6000 times over (adds, compares, nested loops)";
  p.code = a.Finish();
  return p;
}

// Walk a 1024-slot array with an *indirect* load (index comes off the stack),
// repeated. Adds a data-memory working set to the mix.
Program ArraySum(int len, int reps) {
  Asm a;
  const int l_inner = a.NewLabel();
  const int l_after_inner = a.NewLabel();
  const int l_outer = a.NewLabel();
  const int l_done = a.NewLabel();
  a.Emit(OP_PUSH, reps);
  a.Emit(OP_STORE, 2);
  a.Bind(l_outer);
  a.Emit(OP_LOAD, 2);
  a.EmitBr(OP_JZ, l_done);
  a.Emit(OP_PUSH, 0);
  a.Emit(OP_STORE, 0);  // sum = 0
  a.Emit(OP_PUSH, 0);
  a.Emit(OP_STORE, 1);  // idx = 0
  a.Bind(l_inner);
  a.Emit(OP_LOAD, 1);
  a.Emit(OP_PUSH, len);
  a.Emit(OP_GE);
  a.EmitBr(OP_JNZ, l_after_inner);
  a.Emit(OP_LOAD, 0);
  a.Emit(OP_LOAD, 1);
  a.Emit(OP_LOADI);
  a.Emit(OP_ADD);
  a.Emit(OP_STORE, 0);  // sum += mem[idx]
  a.Emit(OP_LOAD, 1);
  a.Emit(OP_INC);
  a.Emit(OP_STORE, 1);
  a.EmitBr(OP_JMP, l_inner);
  a.Bind(l_after_inner);
  a.Emit(OP_LOAD, 2);
  a.Emit(OP_DEC);
  a.Emit(OP_STORE, 2);
  a.EmitBr(OP_JMP, l_outer);
  a.Bind(l_done);
  a.Emit(OP_LOAD, 0);
  a.Emit(OP_HALT);

  Program p;
  p.name = "array_sum";
  p.blurb = "sum of a 1024-element array, 120 passes (indirect load, 4 KiB set)";
  p.code = a.Finish();
  p.mem.resize(16 + static_cast<size_t>(len));
  uint64_t x = 88172645463325252ull;
  for (int i = 0; i < len; ++i) {
    x = x * 6364136223846793005ull + 1442695040888963407ull;
    p.mem[16 + static_cast<size_t>(i)] = static_cast<int64_t>(x >> 40);
  }
  return p;
}

// A 4-way data-dependent dispatch on (i & 3). The branches themselves are
// close to unpredictable, which is the situation where interpreter dispatch
// costs show up worst.
Program BranchHeavy(int n) {
  Asm a;
  const int l_loop = a.NewLabel();
  const int l_b0 = a.NewLabel();
  const int l_b1 = a.NewLabel();
  const int l_b2 = a.NewLabel();
  const int l_next = a.NewLabel();
  const int l_done = a.NewLabel();
  a.Emit(OP_PUSH, n);
  a.Emit(OP_STORE, 0);
  a.Emit(OP_PUSH, 1);
  a.Emit(OP_STORE, 1);
  a.Bind(l_loop);
  a.Emit(OP_LOAD, 0);
  a.EmitBr(OP_JZ, l_done);
  a.Emit(OP_LOAD, 0);
  a.Emit(OP_PUSH, 3);
  a.Emit(OP_AND);
  a.Emit(OP_STORE, 2);  // k = i & 3
  a.Emit(OP_LOAD, 2);
  a.EmitBr(OP_JZ, l_b0);
  a.Emit(OP_LOAD, 2);
  a.Emit(OP_PUSH, 1);
  a.Emit(OP_EQ);
  a.EmitBr(OP_JNZ, l_b1);
  a.Emit(OP_LOAD, 2);
  a.Emit(OP_PUSH, 2);
  a.Emit(OP_EQ);
  a.EmitBr(OP_JNZ, l_b2);
  // k == 3
  a.Emit(OP_LOAD, 1);
  a.Emit(OP_LOAD, 0);
  a.Emit(OP_XOR);
  a.Emit(OP_STORE, 1);
  a.EmitBr(OP_JMP, l_next);
  a.Bind(l_b0);
  a.Emit(OP_LOAD, 1);
  a.Emit(OP_LOAD, 0);
  a.Emit(OP_ADD);
  a.Emit(OP_STORE, 1);
  a.EmitBr(OP_JMP, l_next);
  a.Bind(l_b1);
  a.Emit(OP_LOAD, 1);
  a.Emit(OP_LOAD, 0);
  a.Emit(OP_SUB);
  a.Emit(OP_STORE, 1);
  a.EmitBr(OP_JMP, l_next);
  a.Bind(l_b2);
  a.Emit(OP_LOAD, 1);
  a.Emit(OP_LOAD, 0);
  a.Emit(OP_OR);
  a.Emit(OP_STORE, 1);
  a.Bind(l_next);  // falls through for k == 2, jumps here otherwise
  a.Emit(OP_LOAD, 0);
  a.Emit(OP_DEC);
  a.Emit(OP_STORE, 0);
  a.EmitBr(OP_JMP, l_loop);
  a.Bind(l_done);
  a.Emit(OP_LOAD, 1);
  a.Emit(OP_HALT);

  Program p;
  p.name = "branch_heavy";
  p.blurb = "4-way data-dependent branch per iteration (unpredictable control flow)";
  p.code = a.Finish();
  // l_next is bound after the k==2 arm; the k==3 arm jumps forward to it.
  return p;
}

// Real subroutine calls: a VM-level CALL/RET per loop iteration.
Program CallSquareSum(int n) {
  Asm a;
  const int l_loop = a.NewLabel();
  const int l_done = a.NewLabel();
  const int l_body = a.NewLabel();
  a.Emit(OP_PUSH, n);
  a.Emit(OP_STORE, 0);
  a.Emit(OP_PUSH, 0);
  a.Emit(OP_STORE, 1);
  a.Bind(l_loop);
  a.Emit(OP_LOAD, 0);
  a.EmitBr(OP_JZ, l_done);
  a.Emit(OP_LOAD, 0);
  a.Emit(OP_STORE, 2);  // arg slot
  a.EmitBr(OP_CALL, l_body);
  a.Emit(OP_LOAD, 2);
  a.Emit(OP_LOAD, 1);
  a.Emit(OP_ADD);
  a.Emit(OP_STORE, 1);  // acc += result
  a.Emit(OP_LOAD, 0);
  a.Emit(OP_DEC);
  a.Emit(OP_STORE, 0);
  a.EmitBr(OP_JMP, l_loop);
  a.Bind(l_done);
  a.Emit(OP_LOAD, 1);
  a.Emit(OP_HALT);
  a.Bind(l_body);
  a.Emit(OP_LOAD, 2);
  a.Emit(OP_LOAD, 2);
  a.Emit(OP_MUL);
  a.Emit(OP_STORE, 2);
  a.Emit(OP_RET);

  Program p;
  p.name = "call_square_sum";
  p.blurb = "acc += i*i through a VM-level CALL/RET every iteration";
  p.code = a.Finish();
  return p;
}

// Wide dispatch: the body of the loop is one instance of every filler opcode, so
// the interpreter touches all 256 dispatch targets on every pass. This is the
// program where a single central indirect branch is expected to hurt most.
Program OpcodeScan(int reps) {
  Asm a;
  const int l_loop = a.NewLabel();
  const int l_done = a.NewLabel();
  a.Emit(OP_PUSH, reps);
  a.Emit(OP_STORE, 0);
  a.Bind(l_loop);
  a.Emit(OP_LOAD, 0);
  a.EmitBr(OP_JZ, l_done);
  for (int op = OP_NUM_REAL; op < OP_NUM_OPCODES; ++op) {
    a.Emit(op);
    if ((op - OP_NUM_REAL) % 32 == 31) {
      a.Emit(OP_PUSH, 1);
      a.Emit(OP_POP);
    }
  }
  a.Emit(OP_LOAD, 0);
  a.Emit(OP_DEC);
  a.Emit(OP_STORE, 0);
  a.EmitBr(OP_JMP, l_loop);
  a.Bind(l_done);
  a.Emit(OP_LOAD, 0);
  a.Emit(OP_HALT);

  Program p;
  p.name = "opcode_scan";
  p.blurb = "loop body touches all 221 filler opcodes + stack ops (256-target dispatch)";
  p.code = a.Finish();
  return p;
}

}  // namespace

std::vector<Program> BuildPrograms() {
  std::vector<Program> out;
  out.push_back(CountdownSum(150000));
  out.push_back(FibIter(30, 6000));
  out.push_back(ArraySum(1024, 120));
  out.push_back(BranchHeavy(120000));
  out.push_back(CallSquareSum(120000));
  out.push_back(OpcodeScan(8000));
  return out;
}

}  // namespace vm
