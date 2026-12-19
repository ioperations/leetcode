// lumen CLI：跑程序、切 tier、导出 AST/字节码/机器码、打统计。
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "bytecode.hpp"
#include "emit.hpp"
#include "jit.hpp"
#include "vm.hpp"

namespace {

using namespace lumen;

void Usage() {
  std::printf(
      "用法：lumen [选项] 文件.lm ...\n"
      "  --jit=off|base|spec   解释器 / 只基线 JIT / 允许特化 JIT（默认 spec）\n"
      "  --jit-threshold=N     tier1 触发：调用次数（默认 8）\n"
      "  --jit2-threshold=N    tier2 触发：回边热度（默认 12）\n"
      "  --dump-ast            打印语法树\n"
      "  --dump-bc             打印字节码\n"
      "  --dump-asm            打印 JIT 生成的机器码汇编\n"
      "  --switch              用 switch 分派（与线索化对照测速）\n"
      "  --stats               打印执行统计\n"
      "  --self-test-jit       发射并执行 mov w0,#42; ret，验证可执行内存通路\n"
      "  --repl                逐行求值\n");
}

bool ReadFile(const std::string& path, std::string* out) {
  std::ifstream f(path, std::ios::binary);
  if (!f) return false;
  std::ostringstream ss;
  ss << f.rdbuf();
  *out = ss.str();
  return true;
}

void PrintStats(const Vm& vm) {
  std::printf("--- 统计 ---\n");
  for (uint32_t i = 0; i < kStatCount; i++) {
    std::printf("%-14s %llu\n", kStatName[i], static_cast<unsigned long long>(vm.jv.stats[i]));
  }
  std::printf("%-14s %s\n", "execmem", ExecMemMode());
  std::printf("%-14s %llu KiB\n", "arena_used",
              static_cast<unsigned long long>(vm.arena.used() >> 10));
  std::printf("%-14s %llu\n", "objects",
              static_cast<unsigned long long>(vm.arena.alloc_count()));
}

void PrintAsm(const std::vector<std::unique_ptr<Proto>>& protos) {
  for (const std::unique_ptr<Proto>& p : protos) {
    if (!p->asm_base.empty()) {
      std::printf("; ---- tier1 %s ----\n%s", p->name.c_str(), p->asm_base.c_str());
    }
    if (!p->asm_spec.empty()) {
      std::printf("; ---- tier2 %s ----\n%s", p->name.c_str(), p->asm_spec.c_str());
    }
  }
}

}  // namespace

int main(int argc, char** argv) {
  Options opt;
  std::vector<std::string> files;
  bool self_test = false;
  bool repl = false;
  bool want_asm = false;

  for (int i = 1; i < argc; i++) {
    const std::string a = argv[i];
    if (a == "--help" || a == "-h") {
      Usage();
      return 0;
    } else if (a == "--jit=off") {
      opt.jit = 0;
    } else if (a == "--jit=base") {
      opt.jit = 1;
    } else if (a == "--jit=spec") {
      opt.jit = 2;
    } else if (a == "--dump-ast") {
      opt.dump_ast = true;
    } else if (a == "--dump-bc") {
      opt.dump_bc = true;
    } else if (a == "--dump-asm") {
      want_asm = true;
    } else if (a == "--switch") {
      opt.force_switch = true;
    } else if (a == "--stats") {
      opt.stats = true;
    } else if (a == "--self-test-jit") {
      self_test = true;
    } else if (a == "--repl") {
      repl = true;
    } else if (a.rfind("--jit-threshold=", 0) == 0) {
      opt.tier1_calls = static_cast<uint32_t>(std::atoi(a.c_str() + 16));
    } else if (a.rfind("--jit2-threshold=", 0) == 0) {
      opt.tier2_iters = static_cast<uint32_t>(std::atoi(a.c_str() + 17));
    } else if (!a.empty() && a[0] == '-') {
      std::fprintf(stderr, "未知选项 %s\n", a.c_str());
      return 2;
    } else {
      files.push_back(a);
    }
  }

  if (self_test) {
    std::string err;
    uint64_t used = 0;
    if (ExecMemProbe(&err, &used)) {
      std::printf("jit ok: 42 (execmem mode=%s, bytes=%llu)\n", ExecMemMode(),
                  static_cast<unsigned long long>(used));
      return 0;
    }
    std::fprintf(stderr, "jit 自检失败: %s\n", err.c_str());
    return 1;
  }

  if (files.empty() && !repl) {
    Usage();
    return 0;
  }

  Vm vm;
  vm.opt = opt;
  std::string err;
  if (!vm.Init(&err)) {
    std::fprintf(stderr, "初始化失败: %s\n", err.c_str());
    return 1;
  }

  if (repl) {
    std::printf("Lumen REPL  (输入 quit 退出)\n");
    std::string line;
    while (std::printf("> "), std::getline(std::cin, line)) {
      if (line == "quit" || line == "exit") break;
      if (line.empty()) continue;
      const std::string src = "print(" + line + ")";
      if (!vm.Run(src, &err)) {
        std::printf("错误: %s\n", err.c_str());
        vm.has_error = false;
        vm.error.clear();
        continue;
      }
      std::printf("%s", vm.out.c_str());
      vm.out.clear();
    }
    return 0;
  }

  int rc = 0;
  for (const std::string& path : files) {
    std::string src;
    if (!ReadFile(path, &src)) {
      std::fprintf(stderr, "读不到文件 %s\n", path.c_str());
      rc = 1;
      break;
    }
    if (!vm.Run(src, &err)) {
      std::fprintf(stderr, "%s: %s\n", path.c_str(), err.c_str());
      rc = 1;
      break;
    }
    if (want_asm && vm.comp != nullptr) PrintAsm(vm.comp->protos());
    if (opt.stats) PrintStats(vm);
  }
  std::fputs(vm.out.c_str(), stdout);
  return rc;
}
