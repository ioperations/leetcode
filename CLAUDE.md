# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

Multi-language LeetCode solutions repo. Each language lives in its own top-level directory and is built/tested independently. See `AGENTS.md` for the full C++ build reference; the essentials are repeated here.

## C++ (`cc/`) — primary language

```sh
cmake -S . -B cmake_build && ninja -C cmake_build test   # configure, build, run all
./cmake_build/cc/23_merge_k_sorted_list                   # single solution (gtest binary)
ctest -C cmake_build -R 23_merge_k_sorted_list            # single test via CTest
ctest -C cmake_build -j <n>                               # parallel
```

- **No registration needed for a new solution**: `cc/CMakeLists.txt` globs `cc/*.cc` and turns each file into its own executable + CTest test (named after the file). Create `cc/<num>_<snake_case_title>.cc`, rebuild, done.
- Every executable links `GTest::gtest`, `GTest::gtest_main`, and `benchmark::benchmark` — write `TEST(Suite, name)` and optionally `BENCHMARK(...)` in the same file; running the binary executes both.
- Shared data structures live in `cc/datastruct_base.hh` (`Tree::TreeNode`, `List::ListNode`, ...). Include it instead of redefining nodes.
- File naming: `<problem_number>_<snake_case_name>.cc`; `x-` prefix marks non-LeetCode/WIP entries (e.g. `x-niuke-hj31.cc` for Nowcoder). Solutions must include at least all LeetCode example test cases (per README).
- C++17 via CMake with `-O3`, `-Wall -Wextra -Wpedantic`, and **address sanitizer on by default** on Linux (disable with `-DNO_ASAN`). GoogleTest/GoogleBenchmark are fetched by CMake FetchContent; clang++ is the default compiler.
- Coverage: `cmake -S . -B cmake_build -D ENABLE_COVERAGE=ON`.
- `cc/Makefile` is a legacy standalone path (compiles directly with clang++, C++20, `-DTEST_ADQ`); the top-level `make` just runs `ninja -C build` (CI uses `-B build`, local docs use `cmake_build`).
- Lint: `.clang-tidy` at the repo root has `WarningsAsErrors: true` and enforces naming — Classes/Functions `CamelCase`, members `lower_case` with `m_` prefix, parameters/variables `lower_case`. Run `scripts/run-clang-tidy.py` (needs `compile_commands.json`, symlinked from the build tree).

## Rust (`rs/`, `rs_le/`) — Cargo workspace at repo root

```sh
cargo test --benches                 # workspace tests (what CI runs)
cargo test -p leetcode leetcode_100  # filter by test name
cargo fmt                            # rustfmt.toml uses nightly-only options; toolchain is nightly
```

- Workspace members: `rs` (lib name `rs`, entry `rs/lib.rs`) and `rs_le` (proc-macro crate providing `#[derive(Hello)]` and `#[lru_cache]` attribute).
- **New solutions are auto-discovered**: `rs/lib.rs` does `automod::dir!("leetcode/")`, so dropping `rs/leetcode/leetcode_<num>_<snake_case_title>.rs` in is enough. `rs/classic/` holds non-problem algorithm notes and benches, wired via `mod classic;`.
- Tests are inline `#[cfg(test)] mod tests` in each solution file. Nightly is required (`#![feature(test)]` for benches; `rust-toolchain` pins nightly). Edition 2024, `max_width = 80`.

## Go (`go/`)

Module `leetcode` rooted at the repo top level, so run from the root:

```sh
go test ./...
go test -cover ./...
```

Files pair `x.go` / `x_test.go` under `go/`.

## TypeScript (`ts/`)

From `ts/`: `npm test` (vitest), `npm run build` (tsc). Tests live in `ts/test/*.test.ts`.

## Other languages

`hs/` (Haskell, stack), `py/` (misc scripts only), `ra/` (Vite/React playground) are not covered by CI — use their native tooling. CI workflows are in `.github/workflows/` (cc, rust, go, ts) and are the authoritative command list.

## Commit message style

Bracketed tags, usually `[<language>]` first, followed by optional provenance/tool tags and a short summary — match the existing history, e.g.:
`[rs] [claude code] [qwen] refactor`, `[cc] [opencode] [DeepSeek V4.1 Flash] prefer \`operator[]\``, `[rs] [rs/leetcode/leetcode_3963_create_grid_with_exactly_one_path.rs] add` (file path tag + `add` for new solutions).
