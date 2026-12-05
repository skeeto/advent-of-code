// Generator platform layer for Linux arm64: take a seed from the first
// argument (or getrandom, reported on standard error), call generate(),
// and write the result to standard output. Raw syscalls, no libc.
// $ make 2015/01/generate
// $ 2015/01/generate 1 | 2015/01/solve
//
// This is free and unencumbered software released into the public domain.
#include "linux_arm64.cc"

// Defined by each day's generator.cc: a representative puzzle input.
static Str generate(u64 seed, Arena *perm);

static Str cstrtostr(u8 *s)
{
    Str r = {};
    r.data = s;
    for (; r.data[r.len]; r.len++) {}
    return r;
}

extern "C" [[gnu::used]] [[noreturn]] void entrypoint(uz *stack)
{
    Arena a    = os_heap();
    iz    argc = (iz)stack[0];
    u8  **argv = (u8 **)(stack + 1);

    u64 seed = 0;
    if (argc > 2) {
        os_write(2, "usage: generate [SEED]\n");
        os_exit(1);
    } else if (argc == 2) {
        U64Parsed p = parseu64(cstrtostr(argv[1]));
        if (!p.ok) {
            os_write(2, "usage: generate [SEED]\n");
            os_exit(1);
        }
        seed = p.value;
    } else {
        if (sys3(SYS_getrandom, (i64)&seed, sizeof(seed), 0) != sizeof(seed)) {
            os_write(2, "generate: getrandom failed\n");
            os_exit(1);
        }
        seed >>= 1;  // 63 bits, so print(Buf *, i64) can report it
        Arena t = a;
        Buf   b(&t, 64);
        print(&b, "seed ");
        print(&b, (i64)seed);
        putbyte(&b, '\n');
        os_write(2, finish(&b));
    }

    os_exit(!os_write(1, generate(seed, &a)));
}
