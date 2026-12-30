# Benchmarks

Workload: `examples/mb.bf` (mandelbrot), output sent to `/dev/null`.

- CPU: Intel Core Ultra 7 155H, pinned to CPU 0 (a performance core, 4.5 GHz max)
- Compiler: GCC 16.2.1, `-O3`
- OS: Linux

## Results

| Version | Time | Speedup | Bytecode ops | Cycles | Instructions | Instructions per op |
|---|---|---|---|---|---|---|
| Naive `switch` interpreter | 12.38 s | 1.0x | 10.71 B | 54.97 B | 181.24 B | 16.9 |
| + folded runs | 7.42 s | 1.7x | 3.02 B | 32.98 B | 63.34 B | 21.0 |
| + clear, scan and multiply loops | 3.46 s | 3.6x | 1.96 B | 15.22 B | 43.58 B | 22.2 |
| + pointer offsets | 2.82 s | 4.4x | 1.51 B | 12.38 B | 39.32 B | 26.0 |
| Final VM, after cleanup | **2.57 s** | 4.8x | 1.51 B | 11.62 B | 33.07 B | 21.9 |
| x86-64 JIT | 0.48 s | 26x | 1.51 B | 1.93 B | 4.57 B | 3.0 |
| Final JIT, with guard pages | **0.43 s** | **29x** | 1.51 B | 1.94 B | 4.52 B | 3.0 |

The two final times are from `hyperfine` with a warm core (2.574 s ± 0.012 s and
427.9 ms ± 1.2 ms). Everything else is from `perf stat -r 5`. See
[Method](#method).

## What each step changed

**Folded runs** `+++++` -> `ADD 5` and `>>>` -> `MOV 3`. This cut
ops by 3.5x but was only 1.7x faster, because each remaining op took about
twice as many cycles. 

**Loops** `[-]` -> `SET0`, `[>]` -> `SCAN`, and loops like
`[->+++<]` become `MUL`. The tape pointer also moved from a global to a local
variable in this step.

**Pointer offsets** At this point 38% of all ops were `MOV`. Giving each
instruction its own offset removed 448 M ops:

| Op | Before | After |
|---|---|---|
| `MOV` | 747 M | 299 M |
| `MUL` | 359 M | 359 M |
| `SET0` | 351 M | 351 M |
| `JNZ` | 260 M | 260 M |
| `ADD` | 171 M | 171 M |
| `JZ` | 47 M | 47 M |
| `SCAN` | 24 M | 24 M |

**Cleanup** Splitting the code into files and simplifying the VM's bounds
checks cut its instructions by 16% and its cycles by 6%.

**JIT** Each op in the VM still costs about 22 machine instructions, mostly to fetch,
dispatch, and check bounds. Emitting machine code directly cut down to 3.

**Guard pages** These replaced the bounds checks in the JIT compiler. The cycle count
stayed within 1% (1.93 B to 1.94 B).

## Where the cycles go

Top-down breakdown from `perf stat`:

| Version | Retiring | Frontend bound | Backend bound | Bad speculation |
|---|---|---|---|---|
| Naive | 45.8% | 45.3% | 2.3% | 6.6% |
| Folded | 33.9% | 11.9% | 40.3% | 13.9% |
| Loops | 47.1% | 40.7% | 3.5% | 8.7% |
| Offsets | 46.9% | 34.0% | 4.8% | 14.3% |
| Final VM | 43.4% | 31.1% | 7.0% | 18.5% |
| JIT | 44.1% | 28.6% | 13.1% | 14.2% |

## Method

```sh
# cycles, instructions and top-down breakdown
perf stat -r 5 taskset -c 0 ./build/bf examples/mb.bf --jit > /dev/null

# wall time
hyperfine -S --warmup 3 'taskset -c 0 ./build/bf examples/mb.bf --jit > /dev/null'
```

Runs are pinned for consistency and because the CPU has both performance and efficiency cores.

The warmup matters for a program this short. The same JIT build takes about
0.67 s on an idle core and 0.43 s on a warm one, most likely because the clock
speed is still ramping up (this CPU idles at 400 MHz). Without a warmup, `perf stat` reported ±10%. Cycle
counts are steady in both cases, so they are the better number for comparing
versions.

Op counts come from a separate build with `BENCHMARK` defined, since counting
slows the VM down.
