// 2015/03: a single line of a few thousand random arrow moves, an
// unbiased random walk over the grid.
// This is free and unencumbered software released into the public domain.

static Str generate(u64 seed, Arena *perm)
{
    u64 rng = seed;
    Buf b(perm, 1<<13);

    i64 len = randrange(&rng, 6000, 10000);
    for (i64 i = 0; i < len; i++) {
        i64 d = randrange(&rng, 0, 4);
        putbyte(&b, d==0 ? '^' : d==1 ? 'v' : d==2 ? '>' : '<');
    }
    putbyte(&b, '\n');
    return finish(&b);
}
