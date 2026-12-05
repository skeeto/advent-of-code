# Advent of Code, skeeto style

Solutions to Advent of Code puzzles across years, written as minimal
freestanding C++20 used as "C with a few templates": no libc, no `std::`,
no headers. Follow the **skeeto-style** skill (load it before writing
code); its C++ reference and `skeeto.github.com/_ssg/base.cpp` are the
model for `utils.cc`.

## Layout

```
utils.cc                  library: types, arena, Str, cut, parsing, Slice,
                          Map, Buf, PRNG, sort (force-included first)
linux_arm64.cc            freestanding runtime: _start, syscalls, heap, mem*
solve_linux_arm64.cc      solver platform layer (includes linux_arm64.cc)
generate_linux_arm64.cc   generator platform layer (includes linux_arm64.cc)
GNUmakefile
YYYY/DD/solve.cc          the day's solver
YYYY/DD/generator.cc      representative input generator
YYYY/DD/solve, generate   built binaries, in-tree, gitignored
```

## Never check in puzzle text or inputs

Advent of Code forbids redistributing them. Don't commit, quote, or
paraphrase at length the puzzle text, and keep real inputs out of the
tree (`input*.txt` and `day*.txt` are gitignored). Each day has a `generator.cc` instead.
It produces a representative input (same format, similar size and
character) from a seed, for testing and benchmarking.

## Contracts

A day's files include nothing and define only `static` functions and types.
They see everything in `utils.cc` and the platform layer.

```cpp
// YYYY/DD/solve.cc
static Answer solve(Str input, Arena scratch);  // Answer {i64 part1, part2}

// YYYY/DD/generator.cc
static Str generate(u64 seed, Arena *perm);
```

- The solver gets all of standard input, and the rest of a 1 GiB heap as
  scratch. The platform prints `part1\npart2\n`. A part not yet solved
  returns 0.
- The input is trusted to be valid. Parse it with `cut`, `trim` and
  `parsei64`, and `assert` every assumption the parser makes (expected
  delimiters, characters, ranges). These assertions catch bugs in the
  parser, not bad input, and they trap in debug builds. `parsei64` asserts
  on its own.
- `generate` takes a seed: `generate 42` is reproducible, and plain
  `generate` picks a random seed and prints `seed N` to stderr. It uses
  `rand64`, `randrange(&rng, lo, hi)` (half-open) and `shuffle`, and builds
  its output in a `Buf` in `perm`.

## Build

Each binary is one translation unit: the library, the platform layer and
the day's file, force-included into an empty main file:

```
cc -std=c++20 -ffreestanding -fno-exceptions -fno-rtti -fno-threadsafe-statics
   -fno-asynchronous-unwind-tables -fno-stack-protector -static -nostdlib
   -g3 -O1 -Wall -Wextra -Wconversion -Wno-sign-conversion -Wno-unused-function
   -fsanitize=undefined -fsanitize-trap
   -include utils.cc -include solve_linux_arm64.cc -include YYYY/DD/solve.cc
   -o YYYY/DD/solve -x c++ /dev/null
```

```
make                          # all days, debug (-O1, UBSan trapping)
make 2015/01/solve 2015/01/generate
make CFLAGS=-O2               # release: asserts become optimizer hints
make CC=clang                 # gcc and clang must both build warning-free
2015/01/generate 42 | 2015/01/solve
```

A failed assertion or UB is a SIGTRAP (exit 133). Run it under gdb to stop
on the line. Keep builds warning-free under both compilers.

## Style, briefly

- Arenas own all memory, and allocations are zeroed. `Arena *perm` holds
  results; `Arena scratch` is passed by value for temporaries. Zero is a
  valid empty state for every struct.
- `Str` is counted and never null-terminated. Sizes are signed (`iz`).
  Unsigned types are only for hashing and bits.
- `Slice<T>` with `s = push(&a, s, v)`, and the hash trie `Map<K, V>` with
  `V *upsert(&m, key, &a)` (a null arena means lookup only). For a custom
  key type, define `hash(K)` and `operator==` next to it.
- Line loop:
  `for (Cut c = {.tail=input, .ok=1}; c.ok;) { c = cut(c.tail, '\n'); ... }`.
- No `const`, `auto`, methods (except `operator[]`/`operator==`),
  references, lambdas or range-for. Use literal `0` for null and `0`/`1`
  for `b32`. 4-space indents, the function's brace on its own line, and
  lowercase run-together names.

## Growing the library

`utils.cc` grows as days need things: move a helper there once a second
day wants it, written in the same style and placed under its section
heading. Keep templates few and shallow, so `-O0` stays fast and
compiles instantly. Unused library functions are expected (hence
`-Wno-unused-function`).

## Platforms

One solver layer and one generator layer per OS/architecture:
`solve_<os>_<arch>.cc` and `generate_<os>_<arch>.cc`, which may share a
`<os>_<arch>.cc` runtime. Select one with `make PLT=<os>_<arch>`. A layer
does only raw OS work: getting memory, reading stdin, writing output,
exiting, and supplying a seed. It defines `os_oom` and any mem* functions
the compiler may call. Formatting and parsing belong in `utils.cc`.
