# Standalone build for the VM dispatch benchmark. Not wired into the repo's
# CMake/CMakeLists.txt on purpose: it must not be compiled with the repo's
# default address-sanitizer settings, which would swamp dispatch differences.
#
#   make                 build with clang++ -O3
#   make OPT=-O2         build with -O2 instead
#   make check           build + correctness gate only (no timing)
#   make bench_gb        build the Google Benchmark driver
#   ./run_gb.sh          run it at -O2 and -O3, capture console + JSON, aggregate
#   make run             build + benchmark
#   make asm             dump the generated dispatch code for inspection
#   make clean

# GNU make's built-in default for CXX is g++, and `?=` never overrides a default.
# This benchmark needs clang++ for [[clang::musttail]], so replace the default
# explicitly; `make CXX=g++` on the command line still wins.
ifeq ($(origin CXX),default)
CXX := clang++
endif
OPT  ?= -O3
STD  ?= -std=c++17
WARN := -Wall -Wextra -Wpedantic
EXTRA :=              # e.g. make EXTRA=-DVM_RESTRICT to qualify B's pointer params
FLAGS := $(STD) $(OPT) $(WARN) -DNDEBUG $(EXTRA)
DEFS  := -DVM_BUILD_FLAGS='"$(CXX) $(FLAGS)"'

BIN  := vm_dispatch_bench
OBJS := bench.o programs.o vm_switch.o vm_tailcall.o vm_goto.o
HDRS := vm_common.hpp gate.hpp reserved.def

# Google Benchmark: the repo already fetches it for cc/ (see cmake_build/_deps),
# and a system copy is installed here, so prefer pkg-config and fall back to a
# bare -lbenchmark.
GB_BIN      := vm_dispatch_bench_gb
GB_OBJS     := bench_gb.o programs.o vm_switch.o vm_tailcall.o vm_goto.o
GB_CFLAGS   := $(shell pkg-config --cflags benchmark 2>/dev/null)
GB_LIBS     := $(shell pkg-config --libs benchmark 2>/dev/null || echo -lbenchmark)

all: $(BIN)

$(BIN): $(OBJS)
	$(CXX) $(FLAGS) -o $@ $(OBJS)

%.o: %.cpp $(HDRS)
	$(CXX) $(FLAGS) $(DEFS) -c $< -o $@

# reserved.def is checked in; this is how it was made (see the script header).
reserved.def: gen_reserved.py
	python3 gen_reserved.py > reserved.def

bench_gb: $(GB_BIN)

$(GB_BIN): $(GB_OBJS)
	$(CXX) $(FLAGS) $(GB_CFLAGS) -o $@ $(GB_OBJS) $(GB_LIBS)

check: $(BIN)
	./$(BIN) --verify

run: $(BIN)
	./$(BIN) --reps 21

asm: $(BIN)
	./inspect_asm.sh $(OPT) $(CXX)

clean:
	rm -f $(OBJS) $(GB_OBJS) $(BIN) $(GB_BIN)

.PHONY: all check run asm bench_gb clean
