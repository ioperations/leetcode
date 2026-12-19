cmake_minimum_required(VERSION 3.19)
project(lumen LANGUAGES CXX)

# Lumen 是独立的多文件工程，**不能**放进 cc/：cc/CMakeLists.txt 用 file(GLOB "*.cc")
# 把每个 .cc 变成一个可执行 + CTest 用例，那对单文件解题是对的，对 VM 是灾难。
add_library(lumen_core STATIC)
target_compile_features(lumen_core PUBLIC cxx_std_20)
target_include_directories(lumen_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

file(GLOB LUMEN_SRCS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cc")
target_sources(lumen_core PRIVATE ${LUMEN_SRCS})

# 汇编器与 tier1/tier2 代码生成在**所有**平台都参与编译：它们是纯 C++ 位运算，
# 在任何平台都能编译，也就能在任何平台的 CI 里做字节级校验。
# LUM_JIT_NATIVE 只决定「是否真的执行机器码」：关掉时 jit_stub.cc 提供同名替身，
# 而 jit_emit.cc / jit_common.cc 自己把公开符号让出来，避免重复定义。
file(GLOB LUMEN_ARCH_SRCS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/arch/arm64/*.cc")
list(FILTER LUMEN_ARCH_SRCS INCLUDE REGEX "assembler\\.cc$")
target_sources(lumen_core PRIVATE ${LUMEN_ARCH_SRCS})
target_include_directories(lumen_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src/arch/arm64)
if(CMAKE_SYSTEM_PROCESSOR MATCHES "arm64|aarch64")
  file(GLOB LUMEN_JIT_SRCS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/arch/arm64/*.cc")
  list(FILTER LUMEN_JIT_SRCS EXCLUDE REGEX "assembler\\.cc$")
  target_sources(lumen_core PRIVATE ${LUMEN_JIT_SRCS})
  target_compile_definitions(lumen_core PUBLIC LUM_JIT_NATIVE=1)
endif()

# 与 cc/ 一致但不带 -fsanitize=address：ASan 追不到 JIT 出来的代码，且会把
# 永不释放的竞技场/代码区报成泄漏。需要时用 -DLUMEN_WITH_ASAN=ON 单独开。
target_compile_options(lumen_core PRIVATE -Wall -Wextra -Wno-unused-parameter -O2 -g
                       -fno-omit-frame-pointer)
option(LUMEN_WITH_ASAN "build lumen_core with address sanitizer" OFF)
if(LUMEN_WITH_ASAN)
  target_compile_options(lumen_core PRIVATE -fsanitize=address)
  target_link_options(lumen_core PUBLIC -fsanitize=address)
endif()

add_executable(lumen src/cli/main.cc)
target_link_libraries(lumen PRIVATE lumen_core)

enable_testing()
file(GLOB LUMEN_TEST_SRCS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/test/*.cc")
add_executable(lumen_test ${LUMEN_TEST_SRCS})
# *_main 已公开依赖各自的库，重复点名只会让链接器报 duplicate libraries
target_link_libraries(lumen_test PRIVATE lumen_core GTest::gtest_main)
add_test(NAME lumen_test COMMAND lumen_test WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})

# 根 CMakeLists 用 FetchContent 引入 gbenchmark，它只创建 imported target，
# 不保证 find_package() 能找到 config 包——用 find_package 守这个 target 会因环境而异
# （本地碰巧命中，CI 上直接 not found，于是 lumen_bench 不存在，CI 构建报 unknown target）。
# 正确做法是直接问 target 在不在。
if(TARGET benchmark::benchmark AND TARGET benchmark::benchmark_main)
  add_executable(lumen_bench bench/bench_jit.cc)
  target_link_libraries(lumen_bench PRIVATE lumen_core benchmark::benchmark_main)
endif()
