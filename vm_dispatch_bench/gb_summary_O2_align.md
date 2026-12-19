### gb_O2_align.json
context: build=O2 flags=clang++ -std:c++17 -O2 -DNDEBUG repetitions=11 min_time=0.2s pin=core 5
host: HostMachine 16 cpus @ 4680 MHz, cpu_scaling=True, aslr=True

| program | insns | A ns/instr | B ns/instr | C ns/instr | B/A | C/A | B M instr/s | B cv | B rep range |
|---|---|---|---|---|---|---|---|---|---|
| countdown_sum | 1,500,008 | 1.188 | 0.653 | 1.199 | 1.819x | 0.990x | 1,532 | 26.90% | 0.49..1.04 |
| fib_iter | 2,604,006 | 1.760 | 1.850 | 1.888 | 0.951x | 0.932x | 541 | 3.82% | 1.76..2.01 |
| array_sum | 1,599,126 | 1.231 | 0.722 | 1.233 | 1.704x | 0.998x | 1,384 | 20.21% | 0.48..0.88 |
| branch_heavy | 2,610,008 | 1.414 | 0.781 | 1.290 | 1.812x | 1.096x | 1,281 | 7.79% | 0.66..0.88 |
| call_square_sum | 2,160,008 | 1.201 | 0.609 | 1.185 | 1.971x | 1.014x | 1,641 | 15.44% | 0.58..0.88 |
| opcode_scan | 1,912,006 | 1.717 | 0.473 | 0.943 | 3.631x | 1.820x | 2,115 | 5.29% | 0.44..0.52 |

- geometric-mean ns/instruction: A 1.399  B 0.762  C 1.261
- geometric-mean **B/A speedup: 1.835x**  (C/A 1.109x)
- B faster than A on 5/6 programs
- best: opcode_scan 3.631x   worst: fib_iter 0.951x

