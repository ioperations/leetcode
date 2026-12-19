### gb_O3_align.json
context: build=O3 flags=clang++ -std:c++17 -O3 -DNDEBUG repetitions=11 min_time=0.2s pin=core 5
host: HostMachine 16 cpus @ 4680 MHz, cpu_scaling=True, aslr=True

| program | insns | A ns/instr | B ns/instr | C ns/instr | B/A | C/A | B M instr/s | B cv | B rep range |
|---|---|---|---|---|---|---|---|---|---|
| countdown_sum | 1,500,008 | 0.921 | 0.778 | 1.168 | 1.183x | 0.788x | 1,285 | 21.35% | 0.49..1.02 |
| fib_iter | 2,604,006 | 1.046 | 1.776 | 1.754 | 0.589x | 0.597x | 563 | 5.04% | 1.64..1.97 |
| array_sum | 1,599,126 | 0.772 | 0.655 | 1.185 | 1.178x | 0.651x | 1,526 | 20.80% | 0.48..0.91 |
| branch_heavy | 2,610,008 | 1.231 | 1.171 | 1.271 | 1.051x | 0.968x | 854 | 5.21% | 1.07..1.27 |
| call_square_sum | 2,160,008 | 0.912 | 0.583 | 1.180 | 1.565x | 0.773x | 1,716 | 3.72% | 0.58..0.65 |
| opcode_scan | 1,912,006 | 0.778 | 0.479 | 0.994 | 1.623x | 0.782x | 2,087 | 4.51% | 0.45..0.53 |

- geometric-mean ns/instruction: A 0.931  B 0.816  C 1.239
- geometric-mean **B/A speedup: 1.140x**  (C/A 0.751x)
- B faster than A on 5/6 programs
- best: opcode_scan 1.623x   worst: fib_iter 0.589x

