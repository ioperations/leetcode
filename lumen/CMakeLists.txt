cmake_minimum_required(VERSION 3.19)
project(lumen LANGUAGES CXX)

# Lumen 是独立的多文件工程，**不能**放进 cc/：cc/CMakeLists.txt 用 file(GLOB "*.cc")
# 把每个 .cc 变成一个可执行 + CTest 用例，那对单文件解题是对的，对 VM 是灾难。
add_library(lumen_core STATIC)
target_compile_features(lumen_core PUBLIC cxx_std_20)
target_include_directories(lumen_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

file(GLOB LUMEN_SRCS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cc")
target_sources(lumen_core PRIVATE ${LUMEN_SRCS})

if(CMAKE_SYSTEM_PROCESSOR MATCHES "arm64|aarch64")
  file(GLOB LUMEN_JIT_SRCS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/arch/arm64/*.cc")
  target_sources(lumen_core PRIVATE ${LUMEN_JIT_SRCS})
  target_include_directories(lumen_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src/arch/arm64)
  # 打开真正的机器码执行；不开这个宏时 jit_stub.cc 提供同名替身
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
target_link_libraries(lumen_test PRIVATE lumen_core GTest::gtest GTest::gtest_main)
add_test(NAME lumen_test COMMAND lumen_test WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})

find_package(benchmark QUIET)
if(benchmark_FOUND)
  add_executable(lumen_bench bench/bench_jit.cc)
  target_link_libraries(lumen_bench PRIVATE lumen_core benchmark::benchmark benchmark::benchmark_main)
endif()
