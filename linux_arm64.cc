// Linux arm64 freestanding runtime, shared by solve_linux_arm64.cc and
// generate_linux_arm64.cc: process entry, raw syscalls, memory, and the
// mem* functions the compiler may call. No libc.
//
// The including layer defines entrypoint(uz *stack), which receives the
// initial stack pointer (argc, argv..., 0, envp..., 0) and must not return.
//
// This is free and unencumbered software released into the public domain.

enum : i32 {
    SYS_read       = 63,
    SYS_write      = 64,
    SYS_exit_group = 94,
    SYS_getrandom  = 278,
};

asm (
    "        .globl _start\n"
    "_start: mov   x0, sp\n"
    "        bl    entrypoint\n"
);

static iz sys3(i64 n, i64 a, i64 b, i64 c)
{
    register i64 x8 asm("x8") = n;
    register i64 x0 asm("x0") = a;
    register i64 x1 asm("x1") = b;
    register i64 x2 asm("x2") = c;
    asm volatile ("svc 0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2) : "memory");
    return x0;
}

[[noreturn]] static void os_exit(i32 status)
{
    sys3(SYS_exit_group, status, 0, 0);
    __builtin_unreachable();
}

static b32 os_write(i32 fd, Str s)
{
    for (iz off = 0; off < s.len;) {
        iz n = sys3(SYS_write, fd, (i64)(s.data+off), s.len-off);
        if (n == -4) continue;  // EINTR
        if (n < 0) return 0;
        off += n;
    }
    return 1;
}

// Read all of fd into the arena's free space, then commit it.
static Str os_slurp(i32 fd, Arena *a)
{
    Str r  = {};
    r.data = (u8 *)a->beg;
    for (;;) {
        iz avail = a->end - a->beg - r.len;
        iz want  = avail<(1<<30) ? avail : (1<<30);
        if (!want) {
            os_oom();
        }
        iz n = sys3(SYS_read, fd, (i64)(r.data+r.len), want);
        if (n == -4) {
            continue;  // EINTR
        } else if (n < 0) {
            os_write(2, "aoc: error reading input\n");
            os_exit(1);
        } else if (!n) {
            break;
        }
        r.len += n;
    }
    allocbytes(a, r.len);
    return r;
}

[[noreturn]] static void os_oom()
{
    os_write(2, "aoc: out of memory\n");
    os_exit(2);
}

static Arena os_heap()
{
    static byte heap[(iz)1<<30];  // bss: pages only cost when touched
    byte *mem = heap;
    asm ("" : "+r"(mem));  // hide its origin from the optimizer
    Arena r = {};
    r.beg = mem;
    r.end = mem + countof(heap);
    return r;
}

// The compiler emits calls to these even when freestanding. The empty asm
// in each loop keeps it from turning them back into calls to themselves.

extern "C" void *memcpy(void *dst, void const *src, uz len)
{
    u8 *d = (u8 *)dst;
    u8 *s = (u8 *)src;
    for (uz i = 0; i < len; i++) {
        d[i] = s[i];
        asm ("");
    }
    return dst;
}

extern "C" void *memmove(void *dst, void const *src, uz len)
{
    u8 *d = (u8 *)dst;
    u8 *s = (u8 *)src;
    if ((uz)d - (uz)s >= len) {  // no forward overlap
        for (uz i = 0; i < len; i++) {
            d[i] = s[i];
            asm ("");
        }
    } else {
        for (uz i = len; i > 0; i--) {
            d[i-1] = s[i-1];
            asm ("");
        }
    }
    return dst;
}

extern "C" void *memset(void *dst, int c, uz len)
{
    u8 *d = (u8 *)dst;
    for (uz i = 0; i < len; i++) {
        d[i] = (u8)c;
        asm ("");
    }
    return dst;
}

extern "C" int memcmp(void const *a, void const *b, uz len)
{
    u8 *x = (u8 *)a;
    u8 *y = (u8 *)b;
    for (uz i = 0; i < len; i++) {
        if (x[i] != y[i]) {
            return x[i] - y[i];
        }
        asm ("");
    }
    return 0;
}
