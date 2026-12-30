[![CI](https://github.com/aj-008/bf/actions/workflows/ci.yml/badge.svg)](https://github.com/aj-008/bf/actions/workflows/ci.yml)

# bf  
An optimizing Brainfuck interpreter and x86-64 JIT compiler in C++20.

Improvements were tracked over iterations, bringing performance from 
12.4 s to 0.43 s, a 29x speedup. Measurements were taken on the 
mandelbrot program written by Erik Bosman.

| Version | Time | Machine instructions per op |
|---|---|---|
| Naive interpreter | 12.38 s | 17 |
| Optimized bytecode VM | 2.57 s | 22 |
| JIT | **0.43 s** | **3** |

[BENCH.md](BENCH.md) lists steps with cycle counts and method.

## Build and run

Needs Linux on x86-64, CMake 3.16+ and a C++20 compiler.

```sh
cmake -B build
cmake --build build

./build/bf examples/mb.bf          # bytecode VM
./build/bf examples/mb.bf --jit    # JIT
```

Run the tests, which put every brainfuck program through both backends:

```sh
ctest --test-dir build --output-on-failure
```

## How it works

```
source -> optimization passes -> bytecode -+-> VM
                                           +-> JIT
```

Each pass takes a list of instructions and returns an optimized version:

| Pass | Example | Becomes |
|---|---|---|
| Fold runs | `+++++` | `ADD [p], 5` |
| Scan loops | `[>]` | `SCAN 1` |
| Clear and multiply loops | `[->+++<]` | `MUL` by 3 into the next cell, then `SET0` |
| Pointer offsets | `>+>++<<` | `ADD [p+1], 1` and `ADD [p+2], 2` |
| Link brackets | `[` ... `]` | jump targets |

For example, `++++++++[->++++++++<]>+.` prints `A`. It compiles to five
instructions with no loop and no pointer moves:

```
ADD   [p], 8
MUL   [p+1], [p], 8     ; [p+1] += [p] * 8
SET0  [p]
ADD   [p+1], 1
OUT   [p+1]
```

`p` is the tape pointer, so `[p+1]` is the cell one to its right.

The JIT turns bytecode into machine code, with register `rbx` as `p`:

```asm
add    BYTE PTR [rbx+0x0],0x8
movzx  eax,BYTE PTR [rbx+0x0]
imul   eax,eax,0x8
add    BYTE PTR [rbx+0x1],al
mov    BYTE PTR [rbx+0x0],0x0
add    BYTE PTR [rbx+0x1],0x1
lea    rsi,[rbx+0x1]
mov    eax,0x1
mov    edi,0x1
mov    edx,0x1
syscall
```

### Memory safety without bounds checks

The VM checks every tape access, unlike the JIT compiler. Instead, it puts the
tape between two regions of memory that can't be read or written:

```
[ guard 64 KB ][ slack 4 KB ][ tape 32 KB ][ slack 4 KB ][ guard 64 KB ]
```

A brainfuck program that runs off the tape will hit a guard and stop, at no measurable cost.
The slack is added because `MUL` always writes to its target, even when it is
only adding 0. The compiler keeps offsets within the slack, and rejects any
move longer than the tape, since it could jump past a guard.

## Behavior

- 32,768 8 bit cells, which wrap around at 256
- Reading past the end of input stores 0
- Running off the tape is an error in the VM, a segfault in the JIT
- An overrun of less than 4 KB may go unnoticed in the JIT
- With `--jit`, terminal input is read a line at a time

## Credits

`examples/mb.bf` is the mandelbrot program by Erik Bosman.
