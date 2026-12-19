### gb_O2.json
context: build=O2 flags=clang++ -std:c++17 -O2 -DNDEBUG repetitions=11 min_time=0.2s pin=core 5
host: HostMachine 16 cpus @ 4680 MHz, cpu_scaling=True, aslr=True

| program | insns | A ns/instr | B ns/instr | C ns/instr | B/A | C/A | B M instr/s | B cv | B rep range |
|---|---|---|---|---|---|---|---|---|---|
| countdown_sum | 1,500,008 | 1.198 | 1.021 | 1.112 | 1.173x | 1.077x | 979 | 9.45% | 0.89..1.15 |
| fib_iter | 2,604,006 | 1.783 | 1.637 | 1.755 | 1.089x | 1.016x | 611 | 5.24% | 1.49..1.74 |
| array_sum | 1,599,126 | 1.230 | 0.886 | 1.214 | 1.388x | 1.013x | 1,128 | 6.09% | 0.76..0.97 |
| branch_heavy | 2,610,008 | 1.396 | 1.350 | 1.240 | 1.034x | 1.126x | 741 | 4.68% | 1.21..1.42 |
| call_square_sum | 2,160,008 | 1.206 | 0.997 | 1.133 | 1.209x | 1.065x | 1,003 | 3.93% | 0.91..1.05 |
| opcode_scan | 1,912,006 | 1.708 | 0.493 | 0.993 | 3.468x | 1.720x | 2,030 | 1.72% | 0.48..0.50 |

- geometric-mean ns/instruction: A 1.401  B 0.997  C 1.220
- geometric-mean **B/A speedup: 1.405x**  (C/A 1.148x)
- B faster than A on 6/6 programs
- best: opcode_scan 3.468x   worst: branch_heavy 1.034x

