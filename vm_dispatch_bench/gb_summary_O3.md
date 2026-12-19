### gb_O3.json
context: build=O3 flags=clang++ -std:c++17 -O3 -DNDEBUG repetitions=11 min_time=0.2s pin=core 5
host: HostMachine 16 cpus @ 4680 MHz, cpu_scaling=True, aslr=True

| program | insns | A ns/instr | B ns/instr | C ns/instr | B/A | C/A | B M instr/s | B cv | B rep range |
|---|---|---|---|---|---|---|---|---|---|
| countdown_sum | 1,500,008 | 1.067 | 0.935 | 1.101 | 1.142x | 0.970x | 1,070 | 8.04% | 0.80..1.00 |
| fib_iter | 2,604,006 | 1.214 | 1.599 | 1.798 | 0.759x | 0.675x | 625 | 3.88% | 1.49..1.73 |
| array_sum | 1,599,126 | 1.108 | 0.902 | 1.169 | 1.228x | 0.947x | 1,109 | 8.98% | 0.75..1.00 |
| branch_heavy | 2,610,008 | 1.483 | 1.304 | 1.257 | 1.137x | 1.180x | 767 | 3.52% | 1.20..1.36 |
| call_square_sum | 2,160,008 | 1.132 | 0.926 | 1.106 | 1.224x | 1.024x | 1,081 | 6.83% | 0.88..1.12 |
| opcode_scan | 1,912,006 | 0.773 | 0.466 | 1.053 | 1.658x | 0.734x | 2,145 | 5.06% | 0.44..0.50 |

- geometric-mean ns/instruction: A 1.109  B 0.955  C 1.225
- geometric-mean **B/A speedup: 1.161x**  (C/A 0.905x)
- B faster than A on 5/6 programs
- best: opcode_scan 1.658x   worst: fib_iter 0.759x

