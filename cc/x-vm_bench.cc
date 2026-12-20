// 256-Opcode Stack VM: Giant Switch vs Tail-Call Elimination (musttail)
// 源自仓库根目录 vm_bench.c，移植到 C++ 并用 Google Benchmark 封装:
//   - TEST 校验两种实现结果一致
//   - BENCHMARK 对比 Switch VM 与 Tail-Call VM 的吞吐 (op/s)
// main 先跑 GoogleTest 再跑 benchmark::RunSpecifiedBenchmarks，
// 因此直接运行二进制或 `ctest` 都能同时得到正确性与基准结果。

#include <benchmark/benchmark.h>

#include <cstddef>
#include <cstdint>

#include "gtest/gtest.h"

namespace {

#if defined(__clang__) && __has_attribute(preserve_none)
  #define PRESERVE_NONE __attribute__((preserve_none))
#else
  #define PRESERVE_NONE
#endif

// musttail 只有 clang 提供: 有的话 handler 之间共享同一个栈帧，链条再长也不涨栈。
#if defined(__clang__) && __has_attribute(musttail)
  #define MUSTTAIL __attribute__((musttail))
#else
  #define MUSTTAIL
#endif

constexpr int32_t kSeed = static_cast<int32_t>(0x811c9dc5);
constexpr int32_t kLoopCount = 2000000;

inline uint32_t Rotl32(uint32_t x, int r) {
    r &= 31;
    return (x << r) | (x >> (32 - r));
}

inline uint32_t MixConst(int k) {
    return (static_cast<uint32_t>(k + 1) * 0x9e3779b1u) ^ 0x85ebca6bu;
}

struct VM;

// 状态 (ip/sp/steps) 一律走参数，让寄存器把它们在尾跳转之间传递 ——
// 若改成存在 vm 里，每个操作码都要多几次读写，尾调用分发的优势就被抹平了。
// 返回值只用来告诉驱动循环「停机」还是「该重启链条」，真正的停机值在 vm->result。
typedef int32_t (PRESERVE_NONE *Handler)(
    VM *vm, const uint8_t *ip, int32_t *sp, uint64_t *steps
);

enum : int32_t {
    kVmHalt = -0x40000000,  // 已 HALT，结果在 vm->result
    kVmStep = -0x20000000,  // 链条跑满，游标已写回 vm->ip / vm->sp，继续跑
};

struct VM {
    const uint8_t *code;
    size_t code_len;
    int32_t stack[4096];
    int32_t locals[16];
    int32_t globals[64];
    int32_t call_stack[1024];
    // 尾调用链重启时暂存的分发游标与停机返回值
    const uint8_t *ip;
    int32_t *sp;
    int32_t result;
};

// =========================================================================
// 实现 A: 传统的巨型 256-case switch 单点分发循环
// 瓶颈: 所有 256 个操作码共用同一个间接跳转指令 (Single-Point BTB Conflict)
// =========================================================================
__attribute__((noinline))
int32_t RunSwitchVm(VM *vm, uint64_t *out_steps) {
    const uint8_t *code = vm->code;
    int32_t *stack = vm->stack;
    int32_t *locals = vm->locals;
    int32_t *globals = vm->globals;
    size_t ip = 0;
    int sp = 1;
    uint64_t steps = 0;

    for (;;) {
        steps++;
        uint8_t op = code[ip++];
        switch (op) {
            case 0x00: *out_steps = steps; return sp > 0 ? stack[sp - 1] : 0;
            case 0x01: break; // NOP
            case 0x02: if (sp > 0) sp--; break; // POP
            case 0x03: stack[sp] = stack[sp - 1]; sp++; break; // DUP
            case 0x05: { int32_t t = stack[sp-1]; stack[sp-1] = stack[sp-2]; stack[sp-2] = t; break; }
            case 0x10: { int32_t b = stack[--sp]; stack[sp-1] += b; break; } // ADD
            case 0x11: { int32_t b = stack[--sp]; stack[sp-1] -= b; break; } // SUB
            case 0x12: { int32_t b = stack[--sp]; stack[sp-1] *= b; break; } // MUL
            case 0x16: stack[sp-1] += 1; break; // INC
            case 0x17: stack[sp-1] -= 1; break; // DEC
            case 0x22: { int32_t b = stack[--sp]; stack[sp-1] ^= b; break; } // BXOR
            case 0x4c: { // LOOP_DEC_JNZ
                int16_t off = static_cast<int16_t>(code[ip] | (code[ip+1] << 8));
                ip += 2;
                if (--locals[0] != 0) ip += off;
                break;
            }
            case 0x50: stack[sp++] = locals[0]; break;
            case 0x51: stack[sp++] = locals[1]; break;
            case 0x52: stack[sp++] = locals[2]; break;
            case 0x58: locals[0] = stack[--sp]; break;
            case 0x59: locals[1] = stack[--sp]; break;
            case 0x5a: locals[2] = stack[--sp]; break;
            case 0xce: { // EXT_HASH_STEP
                uint32_t h = static_cast<uint32_t>(stack[sp-1]);
                h ^= h >> 16; h *= 0x85ebca6bu;
                h ^= h >> 13; h *= 0xc2b2ae35u;
                h ^= h >> 16;
                stack[sp-1] = static_cast<int32_t>(h);
                break;
            }
            case 0xcf: { // EXT_CRC_STEP
                uint32_t c = static_cast<uint32_t>(stack[sp-1]);
                c = (c >> 1) ^ (-(c & 1u) & 0xedb88320u);
                stack[sp-1] = static_cast<int32_t>(c);
                break;
            }
            // 其余 0x80..0xFF 扩展与超指令 (完整覆盖全部 256 个入口)
            default:
                if (op >= 0x80 && op <= 0x9f) stack[sp++] = op - 0x80;
                else if (op >= 0xa0 && op <= 0xaf) stack[sp-1] += (op - 0xa0 + 1);
                else if (op >= 0xb0 && op <= 0xbf) stack[sp-1] -= (op - 0xb0 + 1);
                else if (op >= 0xd0) {
                    int k = op - 0xd0;
                    stack[sp-1] = static_cast<int32_t>(Rotl32(static_cast<uint32_t>(stack[sp-1]) ^ MixConst(k), (k % 27) + 1));
                } else {
                    (void)globals;
                }
                break;
        }
    }
}

// =========================================================================
// 实现 B: 尾调用消除分发 (Tail-Call Elimination + preserve_none)
// 优势: 每个操作码末尾都有独立的间接尾跳转，CPU 分支目标缓冲 (BTB) 可独立预测
//       (opcode_i -> opcode_j) 的转移概率，大幅降低分支预测失败率！
// 注意: 链条每跑满 kChainLen 步就主动退回 RunTailVm 的驱动循环重启，因此即使
//       编译器没做尾调用 (GCC 无 musttail，只靠 -O1+ 的兄弟调用优化；-O0 更是
//       纯递归)，栈深也被钉在 kChainLen 帧以内 —— 这正是 -fsanitize=address 下
//       不再 stack-overflow 的原因。有 musttail 时这条分支只是每次分发一次可预测
//       的按位与，开销可忽略。
// =========================================================================
Handler tail_table[256];

constexpr uint64_t kChainLen = 1024;        // 单次尾调用链的最大步数
constexpr uint64_t kChainMask = kChainLen - 1;

#define DISPATCH_NEXT()                                                        \
    do {                                                                       \
        if (((++(*steps)) & kChainMask) == 0) {                                \
            vm->ip = ip;  /* 指向下一条指令的操作码，交给驱动循环取走 */       \
            vm->sp = sp;                                                       \
            return kVmStep;                                                    \
        }                                                                      \
        uint8_t next_op = *(ip)++;                                             \
        MUSTTAIL return tail_table[next_op]((vm), (ip), (sp), (steps));        \
    } while (0)

PRESERVE_NONE int32_t OpHalt(VM *vm, const uint8_t *ip, int32_t *sp, uint64_t *steps) {
    (void)ip; (void)steps;
    vm->result = sp > vm->stack ? sp[-1] : 0;
    return kVmHalt;
}

PRESERVE_NONE int32_t OpNop(VM *vm, const uint8_t *ip, int32_t *sp, uint64_t *steps) {
    DISPATCH_NEXT();
}

PRESERVE_NONE int32_t OpDup(VM *vm, const uint8_t *ip, int32_t *sp, uint64_t *steps) {
    sp[0] = sp[-1]; sp++;
    DISPATCH_NEXT();
}

PRESERVE_NONE int32_t OpPop(VM *vm, const uint8_t *ip, int32_t *sp, uint64_t *steps) {
    if (sp > vm->stack) sp--;
    DISPATCH_NEXT();
}

PRESERVE_NONE int32_t OpAdd(VM *vm, const uint8_t *ip, int32_t *sp, uint64_t *steps) {
    sp[-2] += sp[-1]; sp--;
    DISPATCH_NEXT();
}

PRESERVE_NONE int32_t OpBxor(VM *vm, const uint8_t *ip, int32_t *sp, uint64_t *steps) {
    sp[-2] ^= sp[-1]; sp--;
    DISPATCH_NEXT();
}

PRESERVE_NONE int32_t OpLoad1(VM *vm, const uint8_t *ip, int32_t *sp, uint64_t *steps) {
    *sp++ = vm->locals[1];
    DISPATCH_NEXT();
}

PRESERVE_NONE int32_t OpLoad2(VM *vm, const uint8_t *ip, int32_t *sp, uint64_t *steps) {
    *sp++ = vm->locals[2];
    DISPATCH_NEXT();
}

PRESERVE_NONE int32_t OpStore1(VM *vm, const uint8_t *ip, int32_t *sp, uint64_t *steps) {
    vm->locals[1] = *--sp;
    DISPATCH_NEXT();
}

PRESERVE_NONE int32_t OpStore2(VM *vm, const uint8_t *ip, int32_t *sp, uint64_t *steps) {
    vm->locals[2] = *--sp;
    DISPATCH_NEXT();
}

PRESERVE_NONE int32_t OpLoopDecJnz(VM *vm, const uint8_t *ip, int32_t *sp, uint64_t *steps) {
    int16_t off = static_cast<int16_t>(ip[0] | (ip[1] << 8));
    ip += 2;
    if (--vm->locals[0] != 0) ip += off;
    DISPATCH_NEXT();
}

PRESERVE_NONE int32_t OpHash(VM *vm, const uint8_t *ip, int32_t *sp, uint64_t *steps) {
    uint32_t h = static_cast<uint32_t>(sp[-1]);
    h ^= h >> 16; h *= 0x85ebca6bu;
    h ^= h >> 13; h *= 0xc2b2ae35u;
    h ^= h >> 16;
    sp[-1] = static_cast<int32_t>(h);
    DISPATCH_NEXT();
}

PRESERVE_NONE int32_t OpCrc(VM *vm, const uint8_t *ip, int32_t *sp, uint64_t *steps) {
    uint32_t c = static_cast<uint32_t>(sp[-1]);
    c = (c >> 1) ^ (-(c & 1u) & 0xedb88320u);
    sp[-1] = static_cast<int32_t>(c);
    DISPATCH_NEXT();
}

#define DEFINE_MIX(K)                                                          \
    PRESERVE_NONE int32_t OpMix_##K(                                           \
        VM *vm, const uint8_t *ip, int32_t *sp, uint64_t *steps                \
    ) {                                                                        \
        sp[-1] = static_cast<int32_t>(                                         \
            Rotl32(static_cast<uint32_t>(sp[-1]) ^ MixConst(K), (K%27)+1));    \
        DISPATCH_NEXT();                                                       \
    }

DEFINE_MIX(0)  DEFINE_MIX(1)  DEFINE_MIX(2)  DEFINE_MIX(3)  DEFINE_MIX(4)  DEFINE_MIX(5)
DEFINE_MIX(6)  DEFINE_MIX(7)  DEFINE_MIX(8)  DEFINE_MIX(9)  DEFINE_MIX(10) DEFINE_MIX(11)
DEFINE_MIX(12) DEFINE_MIX(13) DEFINE_MIX(14) DEFINE_MIX(15) DEFINE_MIX(16) DEFINE_MIX(17)
DEFINE_MIX(18) DEFINE_MIX(19) DEFINE_MIX(20) DEFINE_MIX(21) DEFINE_MIX(22) DEFINE_MIX(23)
DEFINE_MIX(24) DEFINE_MIX(25) DEFINE_MIX(26) DEFINE_MIX(27) DEFINE_MIX(28) DEFINE_MIX(29)
DEFINE_MIX(30) DEFINE_MIX(31) DEFINE_MIX(32) DEFINE_MIX(33) DEFINE_MIX(34) DEFINE_MIX(35)
DEFINE_MIX(36) DEFINE_MIX(37) DEFINE_MIX(38) DEFINE_MIX(39) DEFINE_MIX(40) DEFINE_MIX(41)
DEFINE_MIX(42) DEFINE_MIX(43) DEFINE_MIX(44) DEFINE_MIX(45) DEFINE_MIX(46) DEFINE_MIX(47)

void InitTailTable(void) {
    for (int i = 0; i < 256; i++) tail_table[i] = OpNop;
    tail_table[0x00] = OpHalt;
    tail_table[0x02] = OpPop;
    tail_table[0x03] = OpDup;
    tail_table[0x10] = OpAdd;
    tail_table[0x22] = OpBxor;
    tail_table[0x4c] = OpLoopDecJnz;
    tail_table[0x51] = OpLoad1;
    tail_table[0x52] = OpLoad2;
    tail_table[0x59] = OpStore1;
    tail_table[0x5a] = OpStore2;
    tail_table[0xce] = OpHash;
    tail_table[0xcf] = OpCrc;
    #define REG_MIX(K) tail_table[0xd0 + K] = OpMix_##K;
    REG_MIX(0)  REG_MIX(1)  REG_MIX(2)  REG_MIX(3)  REG_MIX(4)  REG_MIX(5)
    REG_MIX(6)  REG_MIX(7)  REG_MIX(8)  REG_MIX(9)  REG_MIX(10) REG_MIX(11)
    REG_MIX(12) REG_MIX(13) REG_MIX(14) REG_MIX(15) REG_MIX(16) REG_MIX(17)
    REG_MIX(18) REG_MIX(19) REG_MIX(20) REG_MIX(21) REG_MIX(22) REG_MIX(23)
    REG_MIX(24) REG_MIX(25) REG_MIX(26) REG_MIX(27) REG_MIX(28) REG_MIX(29)
    REG_MIX(30) REG_MIX(31) REG_MIX(32) REG_MIX(33) REG_MIX(34) REG_MIX(35)
    REG_MIX(36) REG_MIX(37) REG_MIX(38) REG_MIX(39) REG_MIX(40) REG_MIX(41)
    REG_MIX(42) REG_MIX(43) REG_MIX(44) REG_MIX(45) REG_MIX(46) REG_MIX(47)
}

__attribute__((noinline))
int32_t RunTailVm(VM *vm, uint64_t *out_steps) {
    const uint8_t *ip = vm->code;
    int32_t *sp = vm->stack + 1;
    uint64_t steps = 1;  // 首条指令自身

    Handler h = tail_table[*ip++];
    for (;;) {
        int32_t r = h(vm, ip, sp, &steps);  // 尾调用链在内部自己走完 kChainLen 步
        if (r == kVmHalt) break;            // 期间返回 kVmStep 只是链条重启信号
        ip = vm->ip;
        sp = vm->sp;
        h = tail_table[*ip++];
    }

    *out_steps = steps;
    return vm->result;
}

// 构建包含 20M 次循环的哈希混洗字节码 (与原 vm_bench.c main 相同)
size_t BuildProgram(uint8_t *prog) {
    size_t n = 0;
    size_t loop_start = n;
    prog[n++] = 0xce; // EXT_HASH_STEP
    prog[n++] = 0xcf; // EXT_CRC_STEP
    for (int i = 0; i < 24; i++) prog[n++] = static_cast<uint8_t>(0xd0 + i * 2);
    prog[n++] = 0x4c; // LOOP_DEC_JNZ
    int16_t rel = static_cast<int16_t>(static_cast<int>(loop_start) - static_cast<int>(n + 2));
    prog[n++] = static_cast<uint8_t>(rel & 0xff);
    prog[n++] = static_cast<uint8_t>((rel >> 8) & 0xff);
    prog[n++] = 0x00; // HALT
    return n;
}

void ResetVm(VM *vm) {
    vm->stack[0] = kSeed;
    vm->locals[0] = kLoopCount;
}

TEST(VmBench, SwitchMatchesTailCall) {
    uint8_t prog[128];
    size_t n = BuildProgram(prog);

    VM vm{};
    vm.code = prog;
    vm.code_len = n;

    uint64_t steps_sw = 0, steps_tc = 0;
    ResetVm(&vm);
    int32_t r_sw = RunSwitchVm(&vm, &steps_sw);
    ResetVm(&vm);
    int32_t r_tc = RunTailVm(&vm, &steps_tc);

    EXPECT_EQ(steps_sw, steps_tc);
    EXPECT_EQ(r_sw, r_tc);
    // 循环体 27 条指令 * 2M 次 + HALT
    EXPECT_EQ(steps_sw, static_cast<uint64_t>(kLoopCount) * 27 + 1);
}

static void BenchSwitchVm(benchmark::State &state) {  // NOLINT(runtime/references)
    uint8_t prog[128];
    size_t n = BuildProgram(prog);
    VM vm{};
    vm.code = prog;
    vm.code_len = n;
    uint64_t steps = 0;

    for (auto _ : state) {
        ResetVm(&vm);
        int32_t r = RunSwitchVm(&vm, &steps);
        benchmark::DoNotOptimize(r);
    }
    state.SetItemsProcessed(state.iterations() * static_cast<int64_t>(steps));
}
BENCHMARK(BenchSwitchVm);

static void BenchTailVm(benchmark::State &state) {  // NOLINT(runtime/references)
    uint8_t prog[128];
    size_t n = BuildProgram(prog);
    VM vm{};
    vm.code = prog;
    vm.code_len = n;
    uint64_t steps = 0;

    for (auto _ : state) {
        ResetVm(&vm);
        int32_t r = RunTailVm(&vm, &steps);
        benchmark::DoNotOptimize(r);
    }
    state.SetItemsProcessed(state.iterations() * static_cast<int64_t>(steps));
}
BENCHMARK(BenchTailVm);

}  // namespace

// 自定义 main: gtest_main / BENCHMARK_MAIN 各自只会跑一半，这里先跑正确性测试再跑基准
int main(int argc, char **argv) {
    InitTailTable();
    ::testing::InitGoogleTest(&argc, argv);
    benchmark::Initialize(&argc, argv);
    if (benchmark::ReportUnrecognizedArguments(argc, argv)) return 1;
    const int rc = RUN_ALL_TESTS();
    benchmark::RunSpecifiedBenchmarks();
    benchmark::Shutdown();
    return rc;
}
