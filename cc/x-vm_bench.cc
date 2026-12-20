// 256-Opcode Stack VM: 公平对比 Switch vs Tail-Call Elimination
// 改进点:
//   1. RunSwitchVm 全部展开为显式 case (移除 default: if/else if 范围判断噪声)
//   2. 双方均将 tos (栈顶) 与 cnt (循环计数) 放进寄存器，Tail 额外按值传递
//   steps
//   3. 新增 Dynamic 16x4 Markov 负载: 每次按 tos 低 4 位动态跳转进 16 个 4B
//   块之一，
//      块内连续 3 条固定转移 (MIX_{3k} -> MIX_{3k+1} -> MIX_{3k+2} ->
//      JMP_HASH_BLOCK)， 专门检验「单点 switch PC」与「256 独立尾跳转 PC」的
//      BTB 分支预测差异！
//   4. 保留 kChainLen=1024 回弹机制，兼容 ASan / -O0 / 无 musttail 编译器

#include <benchmark/benchmark.h>

#include <cstddef>
#include <cstdint>
#include <vector>

#include "gtest/gtest.h"

namespace {

#if defined(__clang__) && __has_attribute(preserve_none)
#define PRESERVE_NONE __attribute__((preserve_none))
#else
#define PRESERVE_NONE
#endif

#if defined(__clang__) && __has_attribute(musttail)
#define MUSTTAIL __attribute__((musttail))
#else
#define MUSTTAIL
#endif

#define DO16(M)                                                           \
    M(0)                                                                  \
    M(1)                                                                  \
    M(2) M(3) M(4) M(5) M(6) M(7) M(8) M(9) M(10) M(11) M(12) M(13) M(14) \
        M(15)
#define DO32(M)                                                             \
    DO16(M)                                                                 \
    M(16)                                                                   \
    M(17) M(18) M(19) M(20) M(21) M(22) M(23) M(24) M(25) M(26) M(27) M(28) \
        M(29) M(30) M(31)
#define DO48(M)                                                             \
    DO32(M)                                                                 \
    M(32)                                                                   \
    M(33) M(34) M(35) M(36) M(37) M(38) M(39) M(40) M(41) M(42) M(43) M(44) \
        M(45) M(46) M(47)

constexpr int32_t kSeed = static_cast<int32_t>(0x811c9dc5);
constexpr int32_t kShortLoopCount = 2000000;
constexpr int32_t kMarkovLoopCount = 4000000;

inline uint32_t Rotl32(uint32_t x, int r) {
    r &= 31;
    return (x << r) | (x >> (32 - r));
}

inline uint32_t MixConst(int k) {
    return (static_cast<uint32_t>(k + 1) * 0x9e3779b1u) ^ 0x85ebca6bu;
}

struct VM;

// 全部热状态 (ip / sp / tos / cnt / steps) 按值走寄存器传递
typedef int32_t(PRESERVE_NONE* Handler)(VM* vm, const uint8_t* ip, int32_t* sp,
                                        int32_t tos, int32_t cnt,
                                        uint64_t steps);

enum : int32_t {
    kVmHalt = -0x40000000,
    kVmStep = -0x20000000,
};

struct VM {
    const uint8_t* code;
    size_t code_len;
    int32_t stack[4096];
    int32_t locals[16];
    int32_t globals[64];
    const uint8_t* ip;
    int32_t* sp;
    int32_t tos;
    int32_t cnt;
    uint64_t steps;
    int32_t result;
};

// =========================================================================
// 实现 A: 显式展开全部操作码的巨型 switch (无 default: if/else 噪声)
// =========================================================================
#define SW_CONST(K)    \
    case (0x80 + (K)): \
        *sp++ = tos;   \
        tos = (K);     \
        break;
#define SW_AIMM(K)        \
    case (0xa0 + (K)):    \
        tos += ((K) + 1); \
        break;
#define SW_SIMM(K)        \
    case (0xb0 + (K)):    \
        tos -= ((K) + 1); \
        break;
#define SW_MIX(K)                                                              \
    case (0xd0 + (K)):                                                         \
        tos = static_cast<int32_t>(                                            \
            Rotl32(static_cast<uint32_t>(tos) ^ MixConst(K), ((K) % 27) + 1)); \
        break;

__attribute__((noinline)) int32_t RunSwitchVm(VM* vm, uint64_t* out_steps) {
    const uint8_t* code = vm->code;
    const uint8_t* ip = code;
    int32_t* stack = vm->stack;
    int32_t* sp = stack;
    int32_t tos = stack[0];
    int32_t cnt = vm->locals[0];
    uint64_t steps = 0;

    for (;;) {
        steps++;
        uint8_t op = *ip++;
        switch (op) {
            case 0x00:
                *out_steps = steps;
                return tos;
            case 0x01:
                break;
            case 0x02:
                tos = sp > stack ? *--sp : 0;
                break;
            case 0x03:
                *sp++ = tos;
                break;
            case 0x05: {
                int32_t t = sp[-1];
                sp[-1] = tos;
                tos = t;
                break;
            }
            case 0x10:
                tos = *--sp + tos;
                break;
            case 0x11:
                tos = *--sp - tos;
                break;
            case 0x12:
                tos = *--sp * tos;
                break;
            case 0x16:
                tos += 1;
                break;
            case 0x17:
                tos -= 1;
                break;
            case 0x22:
                tos = *--sp ^ tos;
                break;
            case 0x4c: {  // LOOP_DEC_JNZ
                int16_t off = static_cast<int16_t>(ip[0] | (ip[1] << 8));
                ip += 2;
                if (--cnt != 0) ip += off;
                break;
            }
            case 0x4e: {  // JMP_HASH_BLOCK: 按 tos 低 4 位动态跳转到 16 个 4B
                          // 块之一
                if (--cnt == 0) {
                    *out_steps = steps;
                    return tos;
                }
                ip = code + (static_cast<uint32_t>(tos) & 15u) * 4u;
                break;
            }
            case 0x50:
                *sp++ = tos;
                tos = vm->locals[0];
                break;
            case 0x51:
                *sp++ = tos;
                tos = vm->locals[1];
                break;
            case 0x52:
                *sp++ = tos;
                tos = vm->locals[2];
                break;
            case 0x58:
                vm->locals[0] = tos;
                tos = sp > stack ? *--sp : 0;
                break;
            case 0x59:
                vm->locals[1] = tos;
                tos = sp > stack ? *--sp : 0;
                break;
            case 0x5a:
                vm->locals[2] = tos;
                tos = sp > stack ? *--sp : 0;
                break;
            case 0xce: {  // EXT_HASH_STEP
                uint32_t h = static_cast<uint32_t>(tos);
                h ^= h >> 16;
                h *= 0x85ebca6bu;
                h ^= h >> 13;
                h *= 0xc2b2ae35u;
                h ^= h >> 16;
                tos = static_cast<int32_t>(h);
                break;
            }
            case 0xcf: {  // EXT_CRC_STEP
                uint32_t c = static_cast<uint32_t>(tos);
                c = (c >> 1) ^ (-(c & 1u) & 0xedb88320u);
                tos = static_cast<int32_t>(c);
                break;
            }
                DO32(SW_CONST)
                DO16(SW_AIMM)
                DO16(SW_SIMM)
                DO48(SW_MIX)
            default:
                break;
        }
    }
}

// =========================================================================
// 实现 B: 尾调用消除分发 (每个操作码拥有独立的间接尾跳转 PC)
// =========================================================================
Handler tail_table[256];

constexpr uint64_t kChainLen = 1024;
constexpr uint64_t kChainMask = kChainLen - 1;

#define DISPATCH_NEXT()                                                   \
    do {                                                                  \
        if (((++steps) & kChainMask) == 0) {                              \
            vm->ip = ip;                                                  \
            vm->sp = sp;                                                  \
            vm->tos = tos;                                                \
            vm->cnt = cnt;                                                \
            vm->steps = steps;                                            \
            return kVmStep;                                               \
        }                                                                 \
        uint8_t next_op = *ip++;                                          \
        MUSTTAIL return tail_table[next_op](vm, ip, sp, tos, cnt, steps); \
    } while (0)

PRESERVE_NONE int32_t OpHalt(VM* vm, const uint8_t* ip, int32_t* sp,
                             int32_t tos, int32_t cnt, uint64_t steps) {
    (void)ip;
    (void)sp;
    (void)cnt;
    vm->result = tos;
    vm->steps = steps;
    return kVmHalt;
}
PRESERVE_NONE int32_t OpNop(VM* vm, const uint8_t* ip, int32_t* sp, int32_t tos,
                            int32_t cnt, uint64_t steps) {
    DISPATCH_NEXT();
}
PRESERVE_NONE int32_t OpLoopDecJnz(VM* vm, const uint8_t* ip, int32_t* sp,
                                   int32_t tos, int32_t cnt, uint64_t steps) {
    int16_t off = static_cast<int16_t>(ip[0] | (ip[1] << 8));
    ip += 2;
    if (--cnt != 0) ip += off;
    DISPATCH_NEXT();
}
PRESERVE_NONE int32_t OpJmpHashBlock(VM* vm, const uint8_t* ip, int32_t* sp,
                                     int32_t tos, int32_t cnt, uint64_t steps) {
    (void)ip;
    (void)sp;
    if (--cnt == 0) {
        vm->result = tos;
        vm->steps = steps;
        return kVmHalt;
    }
    ip = vm->code + (static_cast<uint32_t>(tos) & 15u) * 4u;
    DISPATCH_NEXT();
}
PRESERVE_NONE int32_t OpHash(VM* vm, const uint8_t* ip, int32_t* sp,
                             int32_t tos, int32_t cnt, uint64_t steps) {
    uint32_t h = static_cast<uint32_t>(tos);
    h ^= h >> 16;
    h *= 0x85ebca6bu;
    h ^= h >> 13;
    h *= 0xc2b2ae35u;
    h ^= h >> 16;
    tos = static_cast<int32_t>(h);
    DISPATCH_NEXT();
}
PRESERVE_NONE int32_t OpCrc(VM* vm, const uint8_t* ip, int32_t* sp, int32_t tos,
                            int32_t cnt, uint64_t steps) {
    uint32_t c = static_cast<uint32_t>(tos);
    c = (c >> 1) ^ (-(c & 1u) & 0xedb88320u);
    tos = static_cast<int32_t>(c);
    DISPATCH_NEXT();
}

#define TC_CONST(K)                                                           \
    PRESERVE_NONE int32_t OpConst_##K(VM* vm, const uint8_t* ip, int32_t* sp, \
                                      int32_t tos, int32_t cnt,               \
                                      uint64_t steps) {                       \
        *sp++ = tos;                                                          \
        tos = (K);                                                            \
        DISPATCH_NEXT();                                                      \
    }
#define TC_AIMM(K)                                                             \
    PRESERVE_NONE int32_t OpAddImm_##K(VM* vm, const uint8_t* ip, int32_t* sp, \
                                       int32_t tos, int32_t cnt,               \
                                       uint64_t steps) {                       \
        tos += ((K) + 1);                                                      \
        DISPATCH_NEXT();                                                       \
    }
#define TC_SIMM(K)                                                             \
    PRESERVE_NONE int32_t OpSubImm_##K(VM* vm, const uint8_t* ip, int32_t* sp, \
                                       int32_t tos, int32_t cnt,               \
                                       uint64_t steps) {                       \
        tos -= ((K) + 1);                                                      \
        DISPATCH_NEXT();                                                       \
    }
#define TC_MIX(K)                                                              \
    PRESERVE_NONE int32_t OpMix_##K(VM* vm, const uint8_t* ip, int32_t* sp,    \
                                    int32_t tos, int32_t cnt,                  \
                                    uint64_t steps) {                          \
        tos = static_cast<int32_t>(                                            \
            Rotl32(static_cast<uint32_t>(tos) ^ MixConst(K), ((K) % 27) + 1)); \
        DISPATCH_NEXT();                                                       \
    }

DO32(TC_CONST)
DO16(TC_AIMM)
DO16(TC_SIMM) DO48(TC_MIX)

    void InitTailTable(void) {
    for (int i = 0; i < 256; i++) tail_table[i] = OpNop;
    tail_table[0x00] = OpHalt;
    tail_table[0x4c] = OpLoopDecJnz;
    tail_table[0x4e] = OpJmpHashBlock;
    tail_table[0xce] = OpHash;
    tail_table[0xcf] = OpCrc;
#define REG_CONST(K) tail_table[0x80 + (K)] = OpConst_##K;
#define REG_AIMM(K) tail_table[0xa0 + (K)] = OpAddImm_##K;
#define REG_SIMM(K) tail_table[0xb0 + (K)] = OpSubImm_##K;
#define REG_MIX(K) tail_table[0xd0 + (K)] = OpMix_##K;
    DO32(REG_CONST) DO16(REG_AIMM) DO16(REG_SIMM) DO48(REG_MIX)
}

__attribute__((noinline)) int32_t RunTailVm(VM* vm, uint64_t* out_steps) {
    const uint8_t* ip = vm->code;
    int32_t* sp = vm->stack;
    int32_t tos = vm->stack[0];
    int32_t cnt = vm->locals[0];
    uint64_t steps = 1;

    Handler h = tail_table[*ip++];
    for (;;) {
        int32_t r = h(vm, ip, sp, tos, cnt, steps);
        if (r == kVmHalt) break;
        ip = vm->ip;
        sp = vm->sp;
        tos = vm->tos;
        cnt = vm->cnt;
        steps = vm->steps;
        h = tail_table[*ip++];
    }
    *out_steps = vm->steps;
    return vm->result;
}

std::vector<uint8_t> BuildShortProgram() {
    std::vector<uint8_t> p;
    p.push_back(0xce);
    p.push_back(0xcf);
    for (int i = 0; i < 24; i++)
        p.push_back(static_cast<uint8_t>(0xd0 + i * 2));
    p.push_back(0x4c);
    int16_t rel = static_cast<int16_t>(0 - static_cast<int>(p.size() + 2));
    p.push_back(static_cast<uint8_t>(rel & 0xff));
    p.push_back(static_cast<uint8_t>((rel >> 8) & 0xff));
    p.push_back(0x00);
    return p;
}

// 16 个 4B 块，覆盖全部 48 个 OpMix: [MIX_{3k}, MIX_{3k+1}, MIX_{3k+2},
// JMP_HASH_BLOCK]
std::vector<uint8_t> BuildMarkovProgram() {
    std::vector<uint8_t> p;
    for (int k = 0; k < 16; k++) {
        p.push_back(static_cast<uint8_t>(0xd0 + k * 3));
        p.push_back(static_cast<uint8_t>(0xd0 + k * 3 + 1));
        p.push_back(static_cast<uint8_t>(0xd0 + k * 3 + 2));
        p.push_back(0x4e);
    }
    return p;
}

void ResetVm(VM* vm, int32_t loops) {
    vm->stack[0] = kSeed;
    vm->locals[0] = loops;
}

TEST(VmBench, ShortAndMarkovMatch) {
    for (bool is_markov : {false, true}) {
        auto prog = is_markov ? BuildMarkovProgram() : BuildShortProgram();
        int32_t loops = is_markov ? kMarkovLoopCount : kShortLoopCount;
        VM vm{};
        vm.code = prog.data();
        vm.code_len = prog.size();

        uint64_t steps_sw = 0, steps_tc = 0;
        ResetVm(&vm, loops);
        int32_t r_sw = RunSwitchVm(&vm, &steps_sw);
        ResetVm(&vm, loops);
        int32_t r_tc = RunTailVm(&vm, &steps_tc);

        EXPECT_EQ(steps_sw, steps_tc);
        EXPECT_EQ(r_sw, r_tc);
    }
}

static void BenchSwitchShort(
    benchmark::State& state) {  // NOLINT(runtime/references)
    auto prog = BuildShortProgram();
    VM vm{};
    vm.code = prog.data();
    vm.code_len = prog.size();
    uint64_t steps = 0;
    for (auto _ : state) {
        ResetVm(&vm, kShortLoopCount);
        benchmark::DoNotOptimize(RunSwitchVm(&vm, &steps));
    }
    state.SetItemsProcessed(state.iterations() * static_cast<int64_t>(steps));
}
BENCHMARK(BenchSwitchShort);

static void BenchTailShort(
    benchmark::State& state) {  // NOLINT(runtime/references)
    auto prog = BuildShortProgram();
    VM vm{};
    vm.code = prog.data();
    vm.code_len = prog.size();
    uint64_t steps = 0;
    for (auto _ : state) {
        ResetVm(&vm, kShortLoopCount);
        benchmark::DoNotOptimize(RunTailVm(&vm, &steps));
    }
    state.SetItemsProcessed(state.iterations() * static_cast<int64_t>(steps));
}
BENCHMARK(BenchTailShort);

static void BenchSwitchMarkov(
    benchmark::State& state) {  // NOLINT(runtime/references)
    auto prog = BuildMarkovProgram();
    VM vm{};
    vm.code = prog.data();
    vm.code_len = prog.size();
    uint64_t steps = 0;
    for (auto _ : state) {
        ResetVm(&vm, kMarkovLoopCount);
        benchmark::DoNotOptimize(RunSwitchVm(&vm, &steps));
    }
    state.SetItemsProcessed(state.iterations() * static_cast<int64_t>(steps));
}
BENCHMARK(BenchSwitchMarkov);

static void BenchTailMarkov(
    benchmark::State& state) {  // NOLINT(runtime/references)
    auto prog = BuildMarkovProgram();
    VM vm{};
    vm.code = prog.data();
    vm.code_len = prog.size();
    uint64_t steps = 0;
    for (auto _ : state) {
        ResetVm(&vm, kMarkovLoopCount);
        benchmark::DoNotOptimize(RunTailVm(&vm, &steps));
    }
    state.SetItemsProcessed(state.iterations() * static_cast<int64_t>(steps));
}
BENCHMARK(BenchTailMarkov);

}  // namespace

int main(int argc, char** argv) {
    InitTailTable();
    ::testing::InitGoogleTest(&argc, argv);
    benchmark::Initialize(&argc, argv);
    if (benchmark::ReportUnrecognizedArguments(argc, argv)) return 1;
    const int rc = RUN_ALL_TESTS();
    benchmark::RunSpecifiedBenchmarks();
    benchmark::Shutdown();
    return rc;
}
