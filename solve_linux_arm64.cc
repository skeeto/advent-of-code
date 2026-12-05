// Solver platform layer for Linux arm64: slurp standard input, call
// solve(), print both answers, one per line. Raw syscalls, no libc.
// $ make 2015/01/solve
// $ 2015/01/generate 1 | 2015/01/solve
//
// This is free and unencumbered software released into the public domain.
#include "linux_arm64.cc"

struct Answer {
    i64 part1;
    i64 part2;
};

// Defined by each day's solve.cc. The input is trusted; scratch is
// everything left of the heap.
static Answer solve(Str input, Arena scratch);

extern "C" [[gnu::used]] [[noreturn]] void entrypoint(uz *)
{
    Arena  a     = os_heap();
    Str    input = os_slurp(0, &a);
    Answer r     = solve(input, a);

    Buf b(&a, 64);
    print(&b, r.part1);
    putbyte(&b, '\n');
    print(&b, r.part2);
    putbyte(&b, '\n');
    os_exit(!os_write(1, finish(&b)));
}
